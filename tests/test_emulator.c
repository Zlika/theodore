/*
 * This file is part of theodore (https://github.com/Zlika/theodore).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
*/

/* Smoke tests of the core API of the emulated machine.
 * This suite is also the example to follow to add a new test suite
 * (cf. tests/README.md): create a 'test_<feature>.c' file, define the
 * test functions, export a test_suite_t, and reference it in tests_main.c. */

#include "harness.h"

static void test_savestate_size(void)
{
  /* The save state of the emulated machine must not be empty */
  CHECK(harness_serialize_size() > 0);
}

static void test_ram_size(void)
{
  /* RAM: 512 KB */
  CHECK_EQ_INT(harness_ram_size(), 0x80000);
  CHECK(harness_ram_data() != NULL);
}

const test_case_t emulator_cases[] = {
  { "savestate_size", test_savestate_size },
  { "ram_size", test_ram_size },
  { NULL, NULL }
};

const test_suite_t emulator_suite = { "emulator", emulator_cases };
