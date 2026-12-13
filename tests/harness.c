/*
 * This file is part of theodore (https://github.com/Zlika/theodore).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
*/

/* Mini libretro frontend used by the non-regression tests of the core.
 * Implementation. Cf. harness.h.*/

#include "harness.h"

#include <libretro.h>

#include <dirent.h>
#include <dlfcn.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Maximum size of the captured core logs */
#define LOG_BUFFER_SIZE 65536
/* Maximum number of core options that can be set with harness_set_option() */
#define MAX_OPTIONS 32

/* ---- Core API pointers ---- */
static void *core_handle = NULL;
static void (*p_retro_set_environment)(retro_environment_t) = NULL;
static void (*p_retro_set_video_refresh)(retro_video_refresh_t) = NULL;
static void (*p_retro_set_audio_sample)(retro_audio_sample_t) = NULL;
static void (*p_retro_set_audio_sample_batch)(retro_audio_sample_batch_t) = NULL;
static void (*p_retro_set_input_poll)(retro_input_poll_t) = NULL;
static void (*p_retro_set_input_state)(retro_input_state_t) = NULL;
static void (*p_retro_init)(void) = NULL;
static void (*p_retro_deinit)(void) = NULL;
static bool (*p_retro_load_game)(const struct retro_game_info *) = NULL;
static void (*p_retro_unload_game)(void) = NULL;
static void (*p_retro_run)(void) = NULL;
static size_t (*p_retro_serialize_size)(void) = NULL;
static void *(*p_retro_get_memory_data)(unsigned) = NULL;
static size_t (*p_retro_get_memory_size)(unsigned) = NULL;

/* ---- Harness state ---- */
static struct retro_disk_control_ext_callback *disk_control = NULL;
static char log_buffer[LOG_BUFFER_SIZE];
static size_t log_length = 0;
static bool verbose = false;

/* Core options set by the tests */
static struct
{
  char key[128];
  char value[128];
} options[MAX_OPTIONS];
static int nb_options = 0;
static bool options_updated = false;

/* Assertion counters (per test) */
static int nb_passed_checks = 0;
static int nb_failed_checks = 0;
/* Abort point of the current test (REQUIRE) */
static jmp_buf test_jmp_buf;

/* Temporary directory holding the fixture files */
static char tmp_dir[512] = { 0 };

/* ---- Libretro callbacks ---- */

static void core_log(enum retro_log_level level, const char *fmt, ...)
{
  va_list va;
  char line[2048];
  (void) level;
  va_start(va, fmt);
  vsnprintf(line, sizeof(line), fmt, va);
  va_end(va);
  fputs(line, stdout);
  if (log_length + strlen(line) < sizeof(log_buffer))
  {
    strcpy(log_buffer + log_length, line);
    log_length += strlen(line);
  }
}

static bool environment_cb(unsigned cmd, void *data)
{
  switch (cmd)
  {
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
      ((struct retro_log_callback *) data)->log = core_log;
      return true;
    case RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT_INTERFACE:
      disk_control = (struct retro_disk_control_ext_callback *) data;
      return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
      return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
      *(bool *) data = options_updated;
      options_updated = false;
      return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE:
      {
        struct retro_variable *var = (struct retro_variable *) data;
        int i;
        for (i = 0; i < nb_options; i++)
        {
          if (strcmp(options[i].key, var->key) == 0)
          {
            var->value = options[i].value;
            return true;
          }
        }
      }
      return false;
    default:
      return false;
  }
}

static void video_cb(const void *data, unsigned w, unsigned h, size_t pitch)
{ (void) data; (void) w; (void) h; (void) pitch; }
static void audio_cb(int16_t l, int16_t r) { (void) l; (void) r; }
static size_t audio_batch_cb(const int16_t *data, size_t frames)
{ (void) data; return frames; }
static void input_poll_cb(void) {}
static int16_t input_state_cb(unsigned port, unsigned dev, unsigned idx, unsigned id)
{ (void) port; (void) dev; (void) idx; (void) id; return 0; }

/* ---- Core loading ---- */

static void *get_sym(const char *name)
{
  void *sym = dlsym(core_handle, name);
  if (sym == NULL)
  {
    fprintf(stderr, "Cannot find symbol %s in the core: %s\n", name, dlerror());
    exit(1);
  }
  return sym;
}

bool harness_setup(const char *core_path)
{
  if (core_handle == NULL)
  {
    core_handle = dlopen(core_path, RTLD_NOW);
    if (core_handle == NULL)
    {
      fprintf(stderr, "Cannot load the core '%s': %s\n", core_path, dlerror());
      return false;
    }
    p_retro_set_environment = get_sym("retro_set_environment");
    p_retro_set_video_refresh = get_sym("retro_set_video_refresh");
    p_retro_set_audio_sample = get_sym("retro_set_audio_sample");
    p_retro_set_audio_sample_batch = get_sym("retro_set_audio_sample_batch");
    p_retro_set_input_poll = get_sym("retro_set_input_poll");
    p_retro_set_input_state = get_sym("retro_set_input_state");
    p_retro_init = get_sym("retro_init");
    p_retro_deinit = get_sym("retro_deinit");
    p_retro_load_game = get_sym("retro_load_game");
    p_retro_unload_game = get_sym("retro_unload_game");
    p_retro_run = get_sym("retro_run");
    p_retro_serialize_size = get_sym("retro_serialize_size");
    p_retro_get_memory_data = get_sym("retro_get_memory_data");
    p_retro_get_memory_size = get_sym("retro_get_memory_size");
  }

  disk_control = NULL;
  log_length = 0;
  log_buffer[0] = '\0';
  nb_options = 0;
  options_updated = false;

  p_retro_set_environment(environment_cb);
  p_retro_set_video_refresh(video_cb);
  p_retro_set_audio_sample(audio_cb);
  p_retro_set_audio_sample_batch(audio_batch_cb);
  p_retro_set_input_poll(input_poll_cb);
  p_retro_set_input_state(input_state_cb);
  p_retro_init();
  return true;
}

void harness_teardown(void)
{
  p_retro_unload_game();
  p_retro_deinit();
}

/* ---- Core control ---- */

bool harness_load_content(const char *path)
{
  struct retro_game_info game = { path, NULL, 0, NULL };
  return p_retro_load_game(&game);
}

void harness_unload_content(void)
{
  p_retro_unload_game();
}

void harness_run_frames(unsigned int n)
{
  unsigned int i;
  for (i = 0; i < n; i++)
  {
    p_retro_run();
  }
}

/* ---- Inspectors / controls ---- */

struct retro_disk_control_ext_callback *harness_dc(void)
{
  return disk_control;
}

const char *harness_logs(void)
{
  return log_buffer;
}

void harness_clear_logs(void)
{
  log_length = 0;
  log_buffer[0] = '\0';
}

void harness_set_option(const char *key, const char *value)
{
  int i;
  for (i = 0; i < nb_options; i++)
  {
    if (strcmp(options[i].key, key) == 0)
    {
      snprintf(options[i].value, sizeof(options[i].value), "%s", value);
      options_updated = true;
      return;
    }
  }
  if (nb_options >= MAX_OPTIONS)
  {
    fprintf(stderr, "Too many options set (max %d)\n", MAX_OPTIONS);
    exit(1);
  }
  snprintf(options[nb_options].key, sizeof(options[0].key), "%s", key);
  snprintf(options[nb_options].value, sizeof(options[0].value), "%s", value);
  nb_options++;
  options_updated = true;
}

size_t harness_serialize_size(void)
{
  return p_retro_serialize_size();
}

size_t harness_ram_size(void)
{
  return p_retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
}

void *harness_ram_data(void)
{
  return p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
}

/* ---- Fixtures ---- */

const char *harness_fixture(const char *name)
{
  static char path[1024];
  if (tmp_dir[0] == '\0')
  {
    snprintf(tmp_dir, sizeof(tmp_dir), "/tmp/theodore-test-XXXXXX");
    if (mkdtemp(tmp_dir) == NULL)
    {
      fprintf(stderr, "Cannot create the temporary directory\n");
      exit(1);
    }
  }
  snprintf(path, sizeof(path), "%s/%s", tmp_dir, name);
  return path;
}

static void write_file(const char *path, const unsigned char *data, size_t size)
{
  FILE *f = fopen(path, "wb");
  if (f == NULL)
  {
    fprintf(stderr, "Cannot create the fixture file %s\n", path);
    exit(1);
  }
  if ((size > 0) && (fwrite(data, 1, size, f) != size))
  {
    fprintf(stderr, "Cannot write the fixture file %s\n", path);
    exit(1);
  }
  fclose(f);
}

void harness_write_pattern(const char *name, unsigned char byte, size_t size)
{
  unsigned char *data = malloc(size);
  if (data == NULL)
  {
    fprintf(stderr, "Out of memory creating the fixture file %s\n", name);
    exit(1);
  }
  memset(data, byte, size);
  write_file(harness_fixture(name), data, size);
  free(data);
}

void harness_write_text(const char *name, const char *content)
{
  write_file(harness_fixture(name), (const unsigned char *) content, strlen(content));
}

/* Removes the temporary directory and its files (called at exit). */
static void cleanup_tmp_dir(void)
{
  DIR *dir;
  struct dirent *entry;
  if (tmp_dir[0] == '\0') return;
  dir = opendir(tmp_dir);
  if (dir != NULL)
  {
    while ((entry = readdir(dir)) != NULL)
    {
      if ((strcmp(entry->d_name, ".") == 0) || (strcmp(entry->d_name, "..") == 0)) continue;
      char path[1024];
      snprintf(path, sizeof(path), "%s/%s", tmp_dir, entry->d_name);
      unlink(path);
    }
    closedir(dir);
  }
  rmdir(tmp_dir);
}

/* ---- Assertions ---- */

static void print_failure(const char *message, const char *file, int line)
{
  nb_failed_checks++;
  printf("  # FAIL: %s (%s:%d)\n", message, file, line);
}

bool harness_check(bool cond, const char *cond_str, const char *file, int line)
{
  if (cond)
  {
    nb_passed_checks++;
  }
  else
  {
    print_failure(cond_str, file, line);
  }
  return cond;
}

bool harness_check_int_eq(long long actual, long long expected,
    const char *expr, const char *file, int line)
{
  char msg[512];
  bool cond = (actual == expected);
  if (cond)
  {
    nb_passed_checks++;
  }
  else
  {
    snprintf(msg, sizeof(msg), "%s = %lld, expected %lld", expr, actual, expected);
    print_failure(msg, file, line);
  }
  return cond;
}

bool harness_check_str_eq(const char *actual, const char *expected,
    const char *expr, const char *file, int line)
{
  char msg[1024];
  bool cond = (actual != NULL) && (expected != NULL) && (strcmp(actual, expected) == 0);
  if (cond)
  {
    nb_passed_checks++;
  }
  else
  {
    snprintf(msg, sizeof(msg), "%s = \"%s\", expected \"%s\"",
             expr, actual ? actual : "(null)", expected ? expected : "(null)");
    print_failure(msg, file, line);
  }
  return cond;
}

bool harness_check_str_contains(const char *haystack, const char *needle,
    const char *needle_expr, const char *file, int line)
{
  char msg[1024];
  bool cond = (haystack != NULL) && (needle != NULL) && (strstr(haystack, needle) != NULL);
  if (cond)
  {
    nb_passed_checks++;
  }
  else
  {
    snprintf(msg, sizeof(msg), "string does not contain %s: \"%s\"",
             needle_expr, haystack ? haystack : "(null)");
    print_failure(msg, file, line);
  }
  return cond;
}

void harness_abort_test(void)
{
  longjmp(test_jmp_buf, 1);
}

/* ---- Test execution (called by tests_main.c) ---- */

void harness_test_begin(void)
{
  nb_passed_checks = 0;
  nb_failed_checks = 0;
  log_length = 0;
  log_buffer[0] = '\0';
}

bool harness_test_end(void)
{
  if (verbose && (log_length > 0))
  {
    printf("  # core log:\n");
    const char *line = log_buffer;
    while (*line != '\0')
    {
      const char *end = strchr(line, '\n');
      size_t len = (end != NULL) ? (size_t) (end - line + 1) : strlen(line);
      printf("  # %.*s", (int) len, line);
      line += len;
    }
  }
  return nb_failed_checks == 0;
}

/* Runs one test case with the REQUIRE abort protection.
 * Returns true if the test passed. */
static bool run_one_case(void (*fn)(void))
{
  harness_test_begin();
  if (setjmp(test_jmp_buf) == 0)
  {
    fn();
  }
  /* Else: the test was aborted by a failed REQUIRE */
  return harness_test_end();
}

int harness_main(int argc, char **argv, const test_suite_t **suites)
{
  const char *core_path = "theodore_libretro.so";
  const char *run_test = NULL;
  bool list_only = false;
  int i, j;
  int total_tests = 0;

  for (i = 1; i < argc; i++)
  {
    if (strcmp(argv[i], "--core") == 0)
    {
      if (++i >= argc) { fprintf(stderr, "Missing argument for --core\n"); return 2; }
      core_path = argv[i];
    }
    else if (strcmp(argv[i], "--run") == 0)
    {
      if (++i >= argc) { fprintf(stderr, "Missing argument for --run\n"); return 2; }
      run_test = argv[i];
    }
    else if (strcmp(argv[i], "--list") == 0)
    {
      list_only = true;
    }
    else if (strcmp(argv[i], "--verbose") == 0)
    {
      verbose = true;
    }
    else
    {
      fprintf(stderr, "Usage: %s [--core <path>] [--list] [--run <suite/test>] [--verbose]\n", argv[0]);
      return 2;
    }
  }

  atexit(cleanup_tmp_dir);

  if (list_only)
  {
    for (i = 0; suites[i] != NULL; i++)
    {
      for (j = 0; suites[i]->cases[j].name != NULL; j++)
      {
        printf("%s/%s\n", suites[i]->name, suites[i]->cases[j].name);
        total_tests++;
      }
    }
    return 0;
  }

  if (!harness_setup(core_path))
  {
    return 1;
  }

  printf("TAP version 14\n");
  /* Count the tests that will be run (all, or the one selected with --run) */
  for (i = 0; suites[i] != NULL; i++)
  {
    for (j = 0; suites[i]->cases[j].name != NULL; j++)
    {
      char full_name[256];
      snprintf(full_name, sizeof(full_name), "%s/%s",
               suites[i]->name, suites[i]->cases[j].name);
      if ((run_test == NULL) || (strcmp(run_test, full_name) == 0))
      {
        total_tests++;
      }
    }
  }
  printf("1..%d\n", total_tests);

  for (i = 0; suites[i] != NULL; i++)
  {
    for (j = 0; suites[i]->cases[j].name != NULL; j++)
    {
      char full_name[256];
      snprintf(full_name, sizeof(full_name), "%s/%s",
               suites[i]->name, suites[i]->cases[j].name);
      if ((run_test != NULL) && (strcmp(run_test, full_name) != 0))
      {
        continue;
      }
      printf("# Running %s\n", full_name);
      fflush(stdout);
      const bool passed = run_one_case(suites[i]->cases[j].fn);
      harness_teardown();
      printf("%s 1 - %s\n", passed ? "ok" : "not ok", full_name);
      fflush(stdout);
    }
  }

  return 0;
}
