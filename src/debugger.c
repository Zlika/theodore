/*
 * This file is part of theodore, a Thomson emulator
 * (https://github.com/Zlika/theodore).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

/* Rudimentary command-line debugger.
 *
 * Two I/O backends are available, selected at compile time:
 * - the default "console" backend reads the commands on stdin and prints
 *   the debugger output on stdout;
 * - the "TCP" backend (defined by THEODORE_DBG_TCP, see the DBG_TCP=1 make
 *   option) reads the commands from, and writes the output to, a TCP client
 *   connected on 127.0.0.1:6809 instead. It is usable on platforms where the
 *   core has no console attached (e.g. Windows): connect with any TCP client
 *   (telnet, netcat, ...).
 *   The TCP backend relies on the libretro-common network abstraction layer
 *   (net/net_socket.h), which provides the platform-specific socket code.
 */

#include "debugger.h"
#include "6809disasm.h"
#include "6809cpu.h"
#include "motoemulator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "boolean.h"

#ifdef THEODORE_DBG_TCP
#include <net/net_socket.h>
#endif

#define DBG_ARRAY_LENGTH 100
#define BP_LENGTH 20

static DebuggerMode dbg_mode = DEBUG_DISABLED;
static char dbg_instruction[DBG_ARRAY_LENGTH] = { 0 };
static char dbg_registers[DBG_ARRAY_LENGTH] = { 0 };
static char dbg_command[DBG_ARRAY_LENGTH] = { 0 };
static bool break_on_illegal_opcode = false;

// Breakpoints on the values of the program counter
static unsigned short bp_pc[BP_LENGTH] = { 0 };
static int bp_pc_numitems = 0;
// Breakpoints on memory read addresses
static unsigned short bp_read_mem[BP_LENGTH] = { 0 };
static int bp_read_mem_numitems = 0;
// Breakpoints on memory write addresses
static unsigned short bp_write_mem[BP_LENGTH] = { 0 };
static int bp_write_mem_numitems = 0;

/* ------------------------------------------------------------------ */
/* Debugger I/O backends                                               */
/* ------------------------------------------------------------------ */

static void dbg_write(const char *str);
static bool dbg_read_line(char *buf, int size);
static void dbg_wait_for_user(void);

/* Prints formatted data to the debugger output. */
static void dbg_printf(const char *fmt, ...)
{
  char buf[256];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  dbg_write(buf);
}

#ifndef THEODORE_DBG_TCP
/* Console backend: direct stdin/stdout access. */

static void dbg_write(const char *str)
{
  fputs(str, stdout);
  fflush(stdout);
}

static bool dbg_read_line(char *buf, int size)
{
  return fgets(buf, size, stdin) != NULL;
}

/* Waits for the debugger user if needed. Nothing to do with the console
   backend: the wait for a command on stdin happens in dbg_read_line(). */
static void dbg_wait_for_user(void)
{
}

void debugger_deinit(void)
{
  /* Nothing to clean up with the console backend. */
}

#else /* THEODORE_DBG_TCP */
/* TCP backend: the debugger commands are exchanged with a TCP client
   connected on localhost (by default on port 6809).
   When the debugger needs user input (step-by-step mode, breakpoints), the
   emulator blocks until a client is connected, similarly to the console
   backend which waits for a command on stdin. */

#ifndef THEODORE_DBG_TCP_PORT
#define THEODORE_DBG_TCP_PORT 6809
#endif

/* Sockets are handled as 'int' file descriptors, as in libretro-common;
   -1 means no socket. Including net/net_socket.h (see above) provides the
   platform-specific socket macros (socket, bind, listen, accept, send, recv)
   and defines MSG_NOSIGNAL to 0 on platforms where it does not exist. */
#define DBG_INVALID_SOCKET (-1)

/* Listening socket and connected client (DBG_INVALID_SOCKET when none). */
static int dbg_listen_fd = DBG_INVALID_SOCKET;
static int dbg_client_fd = DBG_INVALID_SOCKET;
/* Raw bytes received from the client, not yet returned as command lines. */
static char dbg_rx_buf[DBG_ARRAY_LENGTH];
static int dbg_rx_start = 0;
static int dbg_rx_end = 0;
/* Set when the listening socket could not be created: avoids retrying at
   each debugger input and only prints a single error message. */
static bool dbg_tcp_start_failed = false;

static void dbg_tcp_disconnect(void)
{
  if (dbg_client_fd != DBG_INVALID_SOCKET)
  {
    socket_close(dbg_client_fd);
    dbg_client_fd = DBG_INVALID_SOCKET;
  }
  dbg_rx_start = 0;
  dbg_rx_end = 0;
}

/* Starts the listening socket, if not already started.
   The socket is blocking: accept() will wait for a client connection. */
static void dbg_tcp_start(void)
{
  struct sockaddr_in addr;
  int opt = 1;
  bool ok = false;

  if (dbg_listen_fd != DBG_INVALID_SOCKET || dbg_tcp_start_failed)
    return;

  if (network_init()
      && (dbg_listen_fd = (int) socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))
          != DBG_INVALID_SOCKET)
  {
    setsockopt(dbg_listen_fd, SOL_SOCKET, SO_REUSEADDR, (const char *) &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(THEODORE_DBG_TCP_PORT);

    ok = bind(dbg_listen_fd, (struct sockaddr *) &addr, sizeof(addr)) == 0
        && listen(dbg_listen_fd, 1) == 0;
  }

  if (!ok)
  {
    if (dbg_listen_fd != DBG_INVALID_SOCKET)
    {
      socket_close(dbg_listen_fd);
      dbg_listen_fd = DBG_INVALID_SOCKET;
    }
    dbg_tcp_start_failed = true;
    printf("Theodore debugger: failed to start TCP server on port %d\n",
        THEODORE_DBG_TCP_PORT);
    fflush(stdout);
  }
}

/* Blocks until a TCP client is connected, then registers it as the debugger
   client. */
static void dbg_tcp_wait_client(void)
{
  int fd;

  if (dbg_listen_fd == DBG_INVALID_SOCKET)
    dbg_tcp_start();
  if (dbg_listen_fd == DBG_INVALID_SOCKET)
    return; /* the server could not be started: no command available */

  /* This message goes to the console. */
  printf("Theodore debugger waiting TCP connection on port %d...\n",
      THEODORE_DBG_TCP_PORT);
  fflush(stdout);

  fd = (int) accept(dbg_listen_fd, NULL, NULL); /* blocking */
  if (fd == DBG_INVALID_SOCKET)
    return;

  dbg_client_fd = fd;
  dbg_rx_start = 0;
  dbg_rx_end = 0;
  dbg_write("Theodore debugger: client connected\n");
}

/* In step-by-step mode, waits for a client to connect if none is connected,
   before any debugger output is produced: the connection request is shown on
   the console first, and the first instructions are then displayed on the
   client. Does nothing in the other modes (no user input is needed there). */
static void dbg_wait_for_user(void)
{
  if (dbg_mode == DEBUG_STEP && dbg_client_fd == DBG_INVALID_SOCKET)
    dbg_tcp_wait_client();
}

static void dbg_write(const char *str)
{
  if (dbg_client_fd != DBG_INVALID_SOCKET)
  {
    size_t len = strlen(str);
    size_t sent = 0;
    while (sent < len)
    {
      int n = (int) send(dbg_client_fd, str + sent, (int) (len - sent), MSG_NOSIGNAL);
      if (n <= 0)
      {
        /* The client disconnected: fall back to the console. */
        dbg_tcp_disconnect();
        break;
      }
      sent += (size_t) n;
    }
    if (dbg_client_fd != DBG_INVALID_SOCKET)
      return;
  }
  fputs(str, stdout);
  fflush(stdout);
}

/* Reads one command line (terminated by '\n') from the connected client.
   Returns false when no command is available (no client connected or
   client disconnected). */
static bool dbg_read_line(char *buf, int size)
{
  if (dbg_client_fd == DBG_INVALID_SOCKET)
  {
    /* No client connected: wait for one, as the console backend waits for
       a command on stdin in step-by-step mode. */
    dbg_tcp_wait_client();
    if (dbg_client_fd == DBG_INVALID_SOCKET)
      return false; /* the TCP server could not be started */
  }

  for (;;)
  {
    int i;
    /* Look for a complete line in the bytes already received. */
    for (i = dbg_rx_start; i < dbg_rx_end; ++i)
    {
      if (dbg_rx_buf[i] == '\n')
      {
        int end = i;
        int len;
        /* Tolerate CRLF line ends (e.g. telnet clients). */
        if (end > dbg_rx_start && dbg_rx_buf[end - 1] == '\r')
          --end;
        len = end - dbg_rx_start;
        if (len > size - 2)
          len = size - 2;
        memcpy(buf, dbg_rx_buf + dbg_rx_start, (size_t) len);
        buf[len] = '\n';
        buf[len + 1] = '\0';
        dbg_rx_start = i + 1;
        return true;
      }
    }

    /* No complete line: keep the remaining bytes at the start of the
       buffer and read more data from the client. The read is blocking:
       in step-by-step mode the emulator waits for a command, as with
       the console backend. */
    if (dbg_rx_start > 0)
    {
      dbg_rx_end -= dbg_rx_start;
      memmove(dbg_rx_buf, dbg_rx_buf + dbg_rx_start, (size_t) dbg_rx_end);
      dbg_rx_start = 0;
    }
    if (dbg_rx_end >= (int) sizeof(dbg_rx_buf))
    {
      /* Line too long: discard the buffered data. */
      dbg_rx_start = 0;
      dbg_rx_end = 0;
      continue;
    }

    {
      int n = (int) recv(dbg_client_fd, dbg_rx_buf + dbg_rx_end,
          (int) sizeof(dbg_rx_buf) - dbg_rx_end, 0);
      if (n <= 0)
      {
        /* Client disconnected or read error: no more command. */
        dbg_tcp_disconnect();
        return false;
      }
      dbg_rx_end += n;
    }
  }
}

void debugger_deinit(void)
{
  dbg_tcp_disconnect();
  if (dbg_listen_fd != DBG_INVALID_SOCKET)
  {
    socket_close(dbg_listen_fd);
    dbg_listen_fd = DBG_INVALID_SOCKET;
  }
  dbg_tcp_start_failed = false;
}

#endif /* THEODORE_DBG_TCP */

void debugger_setMode(DebuggerMode mode)
{
  dbg_mode = mode;
#ifdef THEODORE_DBG_TCP
  if (mode != DEBUG_DISABLED)
    dbg_tcp_start(); /* listen for debugger clients */
#endif
}

static void print_registers(char* string)
{
  sprintf(string, "A=%02X B=%02X X=%04X Y=%04X U=%04X S=%04X DP=%02X CC=%02X",
      *dc6809_a & 0xFF, *dc6809_b & 0xFF, dc6809_x & 0xFFFF, dc6809_y & 0xFFFF,
      dc6809_u & 0xFFFF, dc6809_s & 0xFFFF, *dc6809_dp & 0xFF, dc6809_cc & 0xFF);
}

static void list_breakpoints()
{
  int i;
  dbg_printf("Breakpoints at PC addresses:\n");
  for (i = 0; i < bp_pc_numitems; i++)
  {
    dbg_printf("%04x\n", bp_pc[i]);
  }
  dbg_printf("Breakpoints on memory read addresses:\n");
  for (i = 0; i < bp_read_mem_numitems; i++)
  {
    dbg_printf("%04x\n", bp_read_mem[i]);
  }
  dbg_printf("Breakpoints on memory write addresses:\n");
  for (i = 0; i < bp_write_mem_numitems; i++)
  {
    dbg_printf("%04x\n", bp_write_mem[i]);
  }
}

static void clear_breakpoints()
{
  memset(bp_pc, 0, BP_LENGTH * sizeof(bp_pc[0]));
  bp_pc_numitems = 0;
  memset(bp_read_mem, 0, BP_LENGTH * sizeof(bp_read_mem[0]));
  bp_read_mem_numitems = 0;
  memset(bp_write_mem, 0, BP_LENGTH * sizeof(bp_write_mem[0]));
  bp_write_mem_numitems = 0;
}

static void add_breakpoint(unsigned short *bp_list, int *bp_num_items, char *value)
{
  char *endptr;
  unsigned short val = (unsigned short) strtol(value, &endptr, 16);
  if (val == 0 && *endptr != '\n')
  {
    dbg_printf("Invalid address value\n");
    return;
  }
  if (*bp_num_items < BP_LENGTH)
  {
    bp_list[(*bp_num_items)++] = val;
  }
}

static void read_debugger_command()
{
  char *endptr = NULL;
  unsigned short address;
  char value;

  while (dbg_read_line(dbg_command, DBG_ARRAY_LENGTH))
  {
    // Continue to next opcode
    if (strcmp(dbg_command, "\n") == 0)
    {
      debugger_setMode(DEBUG_STEP);
      break;
    }
    // Switch to RUN mode
    else if ((strcmp(dbg_command, "run\n") == 0) || (strcmp(dbg_command, "r\n") == 0))
    {
      debugger_setMode(DEBUG_RUN);
      break;
    }
    // Switch to TRACE mode
    else if ((strcmp(dbg_command, "trace\n") == 0) || (strcmp(dbg_command, "t\n") == 0))
    {
      debugger_setMode(DEBUG_TRACE);
      break;
    }
    // Disable debugger
    else if ((strcmp(dbg_command, "exit\n") == 0)
        || (strcmp(dbg_command, "quit\n") == 0) || (strcmp(dbg_command, "q\n") == 0))
    {
      debugger_setMode(DEBUG_DISABLED);
      break;
    }
    // Print the current list of breakpoints
    else if (strcmp(dbg_command, "bp list\n") == 0)
    {
      list_breakpoints();
    }
    // Clear the current list of breakpoints
    else if (strcmp(dbg_command, "bp clear\n") == 0)
    {
      clear_breakpoints();
    }
    // Add a breakpoint at the given program address (in hex)
    else if (strncmp(dbg_command, "bp pc ", 6) == 0)
    {
      add_breakpoint(bp_pc, &bp_pc_numitems, dbg_command + 6);
    }
    // Add a breakpoint when reading at the given address (in hex)
    else if (strncmp(dbg_command, "bp read ", 8) == 0)
    {
      add_breakpoint(bp_read_mem, &bp_read_mem_numitems, dbg_command + 8);
    }
    // Add a breakpoint when writing at the givent address (in hex)
    else if (strncmp(dbg_command, "bp write ", 9) == 0)
    {
      add_breakpoint(bp_write_mem, &bp_write_mem_numitems, dbg_command + 9);
    }
    // Read a memory location
    else if (strncmp(dbg_command, "read ", 5) == 0)
    {
      address = (unsigned short) strtol(dbg_command + 5, &endptr, 16);
      if (address == 0 && *endptr != '\n')
      {
        dbg_printf("Invalid address value\n");
        return;
      }
      dbg_printf("ram[%04x] = %02x\n", address, Mgetc(address) & 0xFF);
    }
    // Write a memory location
    else if (strncmp(dbg_command, "write ", 6) == 0)
    {
      address = (unsigned short) strtol(dbg_command + 6, &endptr, 16);
      if (address == 0 && *endptr != '\n')
      {
        dbg_printf("Invalid address value\n");
        return;
      }
      value = (char) strtol(dbg_command + 10, &endptr, 16);
      if (value == 0 && *endptr != '\n')
      {
        dbg_printf("Invalid value\n");
        return;
      }
      Mputc(address, value);
    }
    // Unknown command
    else
    {
      dbg_printf("Unknown command\n");
    }
  }
}

static bool check_breakpoint(unsigned short *bp_list, int bp_list_numitems, unsigned short address)
{
  int i = 0;
  while (i < bp_list_numitems)
  {
    if (bp_list[i] == address)
    {
      return true;
    }
    ++i;
  }
  return false;
}

void debug(unsigned short address)
{
  if (dbg_mode != DEBUG_DISABLED)
  {
    /* Wait for a debugger user before any output (TCP backend): the first
       instructions are then displayed on the client once it is connected. */
    dbg_wait_for_user();

    if (check_breakpoint(bp_pc, bp_pc_numitems, address))
    {
      debugger_setMode(DEBUG_STEP);
      dbg_wait_for_user();
      dbg_printf("Breakpoint at PC=%04x\n", address);
    }
    dasm6809(address, dbg_instruction);
    print_registers(dbg_registers);
    if (dbg_mode != DEBUG_RUN)
    {
      dbg_printf("%s %s\n", dbg_instruction, dbg_registers);
      if (dbg_mode == DEBUG_STEP)
      {
        read_debugger_command();
      }
    }
  }
}

static void debug_mem(unsigned short address, bool is_read)
{
  bool was_run;
  if (dbg_mode != DEBUG_DISABLED)
  {
    if (is_read ? check_breakpoint(bp_read_mem, bp_read_mem_numitems, address)
                : check_breakpoint(bp_write_mem, bp_write_mem_numitems, address))
    {
      was_run = (dbg_mode == DEBUG_RUN);
      debugger_setMode(DEBUG_STEP);
      dbg_wait_for_user();
      dbg_printf("Breakpoint: memory %s at %04x\n", is_read ? "read" : "write", address);
      // If in RUN mode, print the current instruction
      // (in other modes, it was already printed)
      if (was_run)
      {
        dbg_printf("%s %s\n", dbg_instruction, dbg_registers);
      }
      read_debugger_command();
    }
  }
}

void debug_mem_read(unsigned short address)
{
  debug_mem(address, true);
}

void debug_mem_write(unsigned short address)
{
  debug_mem(address, false);
}

void debugger_break(void)
{
  debugger_setMode(DEBUG_STEP);
  dbg_wait_for_user();
  dbg_printf("%s %s\n", dbg_instruction, dbg_registers);
  read_debugger_command();
}

void debugger_set_break_on_illegal_opcode(bool enabled)
{
  break_on_illegal_opcode = enabled;
}

void debugger_illegal_opcode(void)
{
  if (break_on_illegal_opcode)
  {
    dbg_printf("Break on illegal opcode\n");
    debugger_break();
  }
}
