/*
 * This file is part of theodore (https://github.com/Zlika/theodore).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
*/

/* Mini libretro frontend used by the non-regression tests of the core.
 * It loads the compiled core (.so), provides the libretro environment
 * callbacks, and offers helpers (assertions, media fixtures) to write
 * test suites.
 *
 * Test-only code: this is NOT part of the libretro core.
 * Linux only (dlopen of the .so artifact).
 *
 * How to write a test suite: cf. tests/README.md and test_disk_control.c.
*/

#ifndef __TEST_HARNESS_H
#define __TEST_HARNESS_H

#include <libretro.h>
#include <stdbool.h>
#include <stddef.h>

/* ---- Test registration ---- */

typedef struct
{
  const char *name;      /* Name of the test (unique inside the suite) */
  void (*fn)(void);      /* Test function */
} test_case_t;

/* List of test cases, terminated by a {NULL, NULL} entry. */
typedef struct
{
  const char *name;             /* Name of the suite */
  const test_case_t *cases;
} test_suite_t;

/* ---- Assertions ----
 * CHECK records a failure and continues the test.
 * REQUIRE records a failure and aborts the current test immediately.
 * All the assertion helpers return 'true' if the check passed. */

#define CHECK(cond) \
  harness_check(!!(cond), #cond, __FILE__, __LINE__)
#define REQUIRE(cond) \
  do { if (!CHECK(cond)) harness_abort_test(); } while (0)
#define CHECK_EQ_INT(actual, expected) \
  harness_check_int_eq((long long) (actual), (long long) (expected), #actual, __FILE__, __LINE__)
#define CHECK_STR_EQ(actual, expected) \
  harness_check_str_eq((actual), (expected), #actual, __FILE__, __LINE__)
#define CHECK_STR_CONTAINS(haystack, needle) \
  harness_check_str_contains((haystack), (needle), #needle, __FILE__, __LINE__)

/* ---- Core control ---- */

/* Loads the core (.so), sets the frontend callbacks and calls retro_init().
 * Returns false if the core could not be loaded. */
bool harness_setup(const char *core_path);
/* Calls retro_unload_game() then retro_deinit(). */
void harness_teardown(void);
/* Calls retro_load_game() with the given content path.
 * Returns false if the core refused the content. */
bool harness_load_content(const char *path);
/* Calls retro_unload_game(). */
void harness_unload_content(void);
/* Runs n frames of the emulated machine. */
void harness_run_frames(unsigned int n);

/* ---- Inspectors / controls ---- */

/* Disk control interface registered by the core (NULL if not registered). */
struct retro_disk_control_ext_callback *harness_dc(void);
/* Logs emitted by the core since the last harness_clear_logs(). */
const char *harness_logs(void);
void harness_clear_logs(void);
/* Sets the value returned to the core for a core option (retro_variable).
 * Also flags the options as updated, so a subsequent harness_run_frames()
 * makes the core re-read its options. */
void harness_set_option(const char *key, const char *value);
/* Size of the libretro save state. */
size_t harness_serialize_size(void);
/* Size and address of the emulated machine's RAM (RETRO_MEMORY_SYSTEM_RAM). */
size_t harness_ram_size(void);
void *harness_ram_data(void);

/* ---- Fixtures ----
 * Test files are created in a temporary directory, removed when the
 * harness exits. */

/* Returns the path of the file 'name' in the temporary directory
 * (the file is not created by this call).
 * Note: the returned pointer is shared and invalidated by the next call
 * to harness_fixture(): copy it if you need to keep it. */
const char *harness_fixture(const char *name);
/* Creates a binary file filled with copies of 'byte'. */
void harness_write_pattern(const char *name, unsigned char byte, size_t size);
/* Creates a text file. */
void harness_write_text(const char *name, const char *content);

/* ---- Internals used by the assertion macros ---- */

/* Resets the assertion counters and the log capture (called before each test). */
void harness_test_begin(void);
/* Returns true if the current test passed (no failed assertion). */
bool harness_test_end(void);
bool harness_check(bool cond, const char *cond_str, const char *file, int line);
bool harness_check_int_eq(long long actual, long long expected,
    const char *expr, const char *file, int line);
bool harness_check_str_eq(const char *actual, const char *expected,
    const char *expr, const char *file, int line);
bool harness_check_str_contains(const char *haystack, const char *needle,
    const char *needle_expr, const char *file, int line);
/* Aborts the current test (used by REQUIRE). Does not return. */
void harness_abort_test(void);

/* ---- Test runner (used by tests_main.c) ---- */

/* Entry point of the test harness: parses the command line arguments,
 * runs the tests of the 'suites' list (terminated by NULL) and prints
 * the results in the TAP format.
 * Returns the process exit code. */
int harness_main(int argc, char **argv, const test_suite_t **suites);

#endif /* __TEST_HARNESS_H */
