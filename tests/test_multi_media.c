/*
 * This file is part of theodore (https://github.com/Zlika/theodore).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
*/

/* Tests of the multi-media support: the emulated machine has one slot per
 * media type (floppy, tape, cartridge), so a game needing several media at
 * the same time (e.g. a Memo7 cartridge plus a tape) can be loaded from an
 * m3u playlist containing all of them. */

#include "harness.h"

#include <stdio.h>
#include <string.h>

/* Fixture media files shared by the multi-media tests:
 * a tape game needing a Memo7 cartridge, plus an extra floppy disk. */
static void make_fixtures(void)
{
  harness_write_pattern("game.k7", 0x33, 65536);
  harness_write_pattern("game2.k7", 0x34, 65536);
  harness_write_pattern("memo7.rom", 0x44, 16384);
  harness_write_pattern("data.fd", 0x55, 655360);
}

/* Loads a mixed m3u (tape as primary media, cartridge as companion). */
static void load_mixed_m3u(void)
{
  harness_write_text("mixed.m3u",
    "#EXTM3U\n"
    "#EXTINF:0,Game tape\n"
    "game.k7\n"
    "#EXTINF:0,Memo7 cartridge\n"
    "memo7.rom\n");
  REQUIRE(harness_load_content(harness_fixture("mixed.m3u")));
}

static void test_mixed_m3u_mounts_all_types(void)
{
  char path[512];

  make_fixtures();
  load_mixed_m3u();
  REQUIRE(harness_dc() != NULL);

  /* All the media files are in the tray */
  CHECK_EQ_INT(harness_dc()->get_num_images(), 2);
  CHECK_EQ_INT(harness_dc()->get_image_index(), 0);
  CHECK(harness_dc()->get_image_path(0, path, sizeof(path)));
  CHECK_STR_CONTAINS(path, "game.k7");
  CHECK(harness_dc()->get_image_path(1, path, sizeof(path)));
  CHECK_STR_CONTAINS(path, "memo7.rom");

  /* Both the tape (primary) and the cartridge (companion) are mounted,
   * the tape first (the cartridge is mounted last as it reinitializes
   * the machine). */
  CHECK_STR_CONTAINS(harness_logs(), "Mounting media file ");
  CHECK(strstr(harness_logs(), "game.k7") != NULL);
  CHECK(strstr(harness_logs(), "memo7.rom") != NULL);
  CHECK(strstr(harness_logs(), "game.k7") < strstr(harness_logs(), "memo7.rom"));
}

static void test_companion_one_per_type(void)
{
  harness_write_text("multi.m3u",
    "#EXTM3U\n"
    "game.k7\n"
    "game2.k7\n"
    "memo7.rom\n");
  make_fixtures();
  REQUIRE(harness_load_content(harness_fixture("multi.m3u")));

  /* All the files are in the tray, but only one tape and the cartridge
   * are mounted (the second tape is not a companion). */
  CHECK_EQ_INT(harness_dc()->get_num_images(), 3);
  CHECK(strstr(harness_logs(), "game.k7") != NULL);
  CHECK(strstr(harness_logs(), "memo7.rom") != NULL);
  CHECK(strstr(harness_logs(), "game2.k7") == NULL);
  CHECK(!strstr(harness_logs(), "Unloading"));
}

static void test_eject_only_unloads_selected_type(void)
{
  make_fixtures();
  load_mixed_m3u();
  REQUIRE(harness_dc() != NULL);

  /* Ejecting the tape (selected media) must not unload the cartridge */
  harness_clear_logs();
  REQUIRE(harness_dc()->set_eject_state(true));
  CHECK(strstr(harness_logs(), "Unloading tape") != NULL);
  CHECK(strstr(harness_logs(), "Unloading cartridge") == NULL);

  /* Closing the tray re-inserts the tape, still without touching the
   * cartridge */
  harness_clear_logs();
  REQUIRE(harness_dc()->set_eject_state(false));
  CHECK(strstr(harness_logs(), "game.k7") != NULL);
  CHECK(strstr(harness_logs(), "Unloading cartridge") == NULL);
  CHECK(strstr(harness_logs(), "memo7.rom") == NULL);
}

static void test_insert_cartridge_replaces_cart_slot(void)
{
  make_fixtures();
  load_mixed_m3u();
  REQUIRE(harness_dc() != NULL);

  /* Eject, select the cartridge slot and close the tray: only the
   * cartridge slot is reloaded (the tape stays unloaded). */
  REQUIRE(harness_dc()->set_eject_state(true));
  REQUIRE(harness_dc()->set_image_index(1));
  harness_clear_logs();
  REQUIRE(harness_dc()->set_eject_state(false));
  CHECK(strstr(harness_logs(), "Unloading cartridge") != NULL);
  CHECK(strstr(harness_logs(), "memo7.rom") != NULL);
  CHECK(strstr(harness_logs(), "game.k7") == NULL);
  CHECK(strstr(harness_logs(), "Unloading tape") == NULL);
}

static void test_live_swap_to_other_type(void)
{
  char path[512];
  struct retro_game_info floppy;
  static char floppy_path[512];

  make_fixtures();
  load_mixed_m3u();
  REQUIRE(harness_dc() != NULL);

  snprintf(floppy_path, sizeof(floppy_path), "%s", harness_fixture("data.fd"));
  floppy.path = floppy_path;
  floppy.data = NULL;
  floppy.size = 0;
  floppy.meta = NULL;

  /* Replacing the inserted tape (tray closed) with a floppy disk: the tape
   * slot is unloaded, the floppy is mounted, the cartridge is untouched. */
  harness_clear_logs();
  REQUIRE(harness_dc()->replace_image_index(0, &floppy));
  CHECK(strstr(harness_logs(), "Unloading tape") != NULL);
  CHECK(strstr(harness_logs(), "data.fd") != NULL);
  CHECK(strstr(harness_logs(), "Unloading cartridge") == NULL);
  CHECK(harness_dc()->get_image_path(0, path, sizeof(path)));
  CHECK_STR_CONTAINS(path, "data.fd");
}

static void test_unload_all_slots(void)
{
  make_fixtures();
  load_mixed_m3u();
  REQUIRE(harness_dc() != NULL);

  /* Unloading the content unloads all the inserted media types */
  harness_clear_logs();
  harness_unload_content();
  CHECK_EQ_INT(harness_dc()->get_num_images(), 0);
  CHECK(strstr(harness_logs(), "Unloading tape") != NULL);
  CHECK(strstr(harness_logs(), "Unloading cartridge") != NULL);
}

const test_case_t multi_media_cases[] = {
  { "mixed_m3u_mounts_all_types", test_mixed_m3u_mounts_all_types },
  { "companion_one_per_type", test_companion_one_per_type },
  { "eject_only_unloads_selected_type", test_eject_only_unloads_selected_type },
  { "insert_cartridge_replaces_cart_slot", test_insert_cartridge_replaces_cart_slot },
  { "live_swap_to_other_type", test_live_swap_to_other_type },
  { "unload_all_slots", test_unload_all_slots },
  { NULL, NULL }
};

const test_suite_t multi_media_suite = { "multi_media", multi_media_cases };
