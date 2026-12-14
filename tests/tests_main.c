/*
 * This file is part of theodore (https://github.com/Zlika/theodore).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
*/

/* Entry point of the non-regression test harness.
 * Runs the test suites and outputs results in the TAP format.
 *
 * Usage: harness [--core <path>] [--list] [--run <suite/test>] [--verbose]
 * The Python runner (run_tests.py) executes each test in a separate
 * process for isolation.*/

#include "harness.h"

/* Suites under test (add your new suites here) */
extern const test_suite_t disk_control_suite;
extern const test_suite_t emulator_suite;
extern const test_suite_t multi_media_suite;

static const test_suite_t *all_suites[] = {
  &disk_control_suite,
  &emulator_suite,
  &multi_media_suite,
  NULL
};

int main(int argc, char **argv)
{
  return harness_main(argc, argv, all_suites);
}
