# Non-regression tests

Test suite of the core, executable on Linux only.

## How to run

```
python3 tests/run_tests.py
```

The script:
1. builds the core (`make` in the repository root, `--skip-build` to skip),
2. compiles the C test harness (`tests/build/harness`),
3. runs each test in a separate process (a crash in one test does not
   impact the others) and aggregates the TAP results,
4. exits with code 0 if all the tests passed, 1 otherwise.

Useful options:
```
python3 tests/run_tests.py -k disk         # only tests matching 'disk'
python3 tests/run_tests.py --list          # list the tests
python3 tests/run_tests.py --skip-build    # do not rebuild the core
python3 tests/run_tests.py -v              # show the core log of each test
```

This is the command used by the CI ("tests" job of the GitHub workflow).

## How to add a test

### Add a test to an existing suite

Add a function and reference it in the suite's test list, e.g. in
`test_disk_control.c`:

```c
static void test_my_new_case(void)
{
  make_fixtures();
  REQUIRE(harness_load_content(harness_fixture("game.m3u")));
  CHECK_EQ_INT(harness_dc()->get_num_images(), 2);
}

const test_case_t disk_control_cases[] = {
  ...
  { "my_new_case", test_my_new_case },
  { NULL, NULL }
};
```

### Add a new suite (new feature area)

1. Create `tests/test_<feature>.c` on the model of `test_emulator.c`:

```c
#include "harness.h"

static void test_something(void)
{
  CHECK(...);
}

const test_case_t feature_cases[] = {
  { "something", test_something },
  { NULL, NULL }
};

const test_suite_t feature_suite = { "feature", feature_suite_cases };
```

2. Reference the suite in `tests/tests_main.c`:

```c
extern const test_suite_t feature_suite;
...
static const test_suite_t *all_suites[] = {
  &disk_control_suite,
  &emulator_suite,
  &feature_suite,
  NULL
};
```

The runner automatically compiles all the `tests/test_*.c` files.

## The test harness

`harness.h`/`harness.c` is a mini libretro frontend that loads the compiled
core (`theodore_libretro.so`) and provides:

* **Core control**: `harness_setup()`, `harness_teardown()`,
  `harness_load_content(path)`, `harness_unload_content()`,
  `harness_run_frames(n)`.
* **Inspectors**: `harness_dc()` (disk control interface),
  `harness_logs()` (core log capture), `harness_serialize_size()`,
  `harness_ram_size()`, `harness_ram_data()`,
  `harness_set_option(key, value)` (core options).
* **Fixtures**: files created in a temporary directory, removed at exit
  (`harness_fixture()`, `harness_write_pattern()`, `harness_write_text()`).
* **Assertions**: `CHECK(cond)` (record failure and continue),
  `REQUIRE(cond)` (abort the test), `CHECK_EQ_INT()`, `CHECK_STR_EQ()`,
  `CHECK_STR_CONTAINS()`.

Before each test the harness calls `retro_init()` (fresh machine), and
`retro_unload_game()` + `retro_deinit()` after it. Note that the runner
executes each test in its own process anyway, so tests cannot interfere
with each other.
