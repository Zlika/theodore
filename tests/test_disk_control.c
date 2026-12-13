/*
 * This file is part of theodore (https://github.com/Zlika/theodore).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
*/

/* Tests of the media swapping feature (libretro disk control interface). */

#include "harness.h"

#include <stdio.h>
#include <string.h>

/* Fixture media files shared by the disk control tests:
 * a two-disk game (with friendly labels) and a tape. */
static void make_fixtures(void)
{
  harness_write_pattern("disk1.fd", 0x11, 655360);
  harness_write_pattern("disk2.fd", 0x22, 655360);
  harness_write_pattern("tape1.k7", 0x33, 4096);
  harness_write_text("game.m3u",
    "#EXTM3U\n"
    "#EXTINF:0,Disk 1 - boot\n"
    "disk1.fd\n"
    "#EXTINF:0,Disk 2 - data\n"
    "disk2.fd\n");
}

static void test_m3u_playlist_parsing(void)
{
  char path[512];
  char label[256];

  make_fixtures();
  REQUIRE(harness_load_content(harness_fixture("game.m3u")));
  REQUIRE(harness_dc() != NULL);

  CHECK_EQ_INT(harness_dc()->get_num_images(), 2);
  CHECK(!harness_dc()->get_eject_state());
  CHECK_EQ_INT(harness_dc()->get_image_index(), 0);
  CHECK(harness_dc()->get_image_path(0, path, sizeof(path)));
  CHECK_STR_CONTAINS(path, "disk1.fd");
  CHECK(harness_dc()->get_image_path(1, path, sizeof(path)));
  CHECK_STR_CONTAINS(path, "disk2.fd");
  CHECK(harness_dc()->get_image_label(1, label, sizeof(label)));
  CHECK_STR_EQ(label, "Disk 2 - data");
  CHECK(harness_dc()->get_image_label(0, label, sizeof(label)));
  CHECK_STR_EQ(label, "Disk 1 - boot");
  CHECK(!harness_dc()->get_image_path(5, path, sizeof(path)));
}

static void test_eject_select_insert(void)
{
  make_fixtures();
  REQUIRE(harness_load_content(harness_fixture("game.m3u")));

  REQUIRE(harness_dc()->set_eject_state(true));
  CHECK(harness_dc()->get_eject_state());
  REQUIRE(harness_dc()->set_image_index(1));
  harness_clear_logs();
  REQUIRE(harness_dc()->set_eject_state(false));
  CHECK_EQ_INT(harness_dc()->get_image_index(), 1);
  /* The disk 2 must really be inserted in the emulated machine */
  CHECK_STR_CONTAINS(harness_logs(), "disk2.fd");
  /* The selected media cannot be changed while the tray is closed */
  CHECK(!harness_dc()->set_image_index(0));
}

static void test_replace_inserted_media(void)
{
  char tape_path[512];
  char path[512];
  struct retro_game_info tape;

  make_fixtures();
  /* Copy the path: harness_fixture() returns a shared buffer, invalidated
   * by the next call. */
  snprintf(tape_path, sizeof(tape_path), "%s", harness_fixture("tape1.k7"));
  tape.path = tape_path;
  tape.data = NULL;
  tape.size = 0;
  tape.meta = NULL;

  REQUIRE(harness_load_content(harness_fixture("game.m3u")));

  /* Replacing a slot that is not the inserted one: the tray is updated,
   * the inserted media is not touched. */
  harness_clear_logs();
  REQUIRE(harness_dc()->replace_image_index(1, &tape));
  CHECK_STR_EQ(harness_logs(), "");
  CHECK(harness_dc()->get_image_path(1, path, sizeof(path)));
  CHECK_STR_CONTAINS(path, "tape1.k7");
  CHECK_EQ_INT(harness_dc()->get_image_index(), 0);

  /* Replacing the inserted media while the tray is closed: live swap */
  harness_clear_logs();
  REQUIRE(harness_dc()->replace_image_index(0, &tape));
  CHECK_STR_CONTAINS(harness_logs(), "tape1.k7");
  CHECK_EQ_INT(harness_dc()->get_image_index(), 0);
  CHECK(harness_dc()->get_image_path(0, path, sizeof(path)));
  CHECK_STR_CONTAINS(path, "tape1.k7");
}

static void test_add_remove_slots(void)
{
  char path[512];

  make_fixtures();
  REQUIRE(harness_load_content(harness_fixture("game.m3u")));

  REQUIRE(harness_dc()->add_image_index());
  CHECK_EQ_INT(harness_dc()->get_num_images(), 3);
  /* Close the tray on the empty slot: no media inserted */
  REQUIRE(harness_dc()->set_eject_state(true));
  REQUIRE(harness_dc()->set_image_index(2));
  REQUIRE(harness_dc()->set_eject_state(false));
  CHECK_EQ_INT(harness_dc()->get_image_index(), 3);  /* == num_images: nothing inserted */
  /* Remove a slot: the following media are shifted */
  REQUIRE(harness_dc()->replace_image_index(1, NULL));
  CHECK_EQ_INT(harness_dc()->get_num_images(), 2);
  CHECK(!harness_dc()->get_image_path(1, path, sizeof(path)));
  CHECK(harness_dc()->get_image_path(0, path, sizeof(path)));
  CHECK_STR_CONTAINS(path, "disk1.fd");
}

static void test_initial_image_selection(void)
{
  char path[512];

  make_fixtures();
  /* The frontend restores the last used media before loading the content */
  REQUIRE(harness_dc()->set_initial_image(1, harness_fixture("disk2.fd")));
  REQUIRE(harness_load_content(harness_fixture("game.m3u")));
  CHECK_EQ_INT(harness_dc()->get_image_index(), 1);
  CHECK(harness_dc()->get_image_path(1, path, sizeof(path)));
  CHECK_STR_CONTAINS(path, "disk2.fd");

  /* Invalid initial image (media removed from the playlist): fallback to 0 */
  REQUIRE(harness_dc()->set_initial_image(1, harness_fixture("WRONG.fd")));
  REQUIRE(harness_load_content(harness_fixture("game.m3u")));
  CHECK_EQ_INT(harness_dc()->get_image_index(), 0);
}

static void test_single_file_content(void)
{
  make_fixtures();
  REQUIRE(harness_load_content(harness_fixture("disk2.fd")));
  CHECK_EQ_INT(harness_dc()->get_num_images(), 1);
  CHECK_EQ_INT(harness_dc()->get_image_index(), 0);

  harness_run_frames(2);
  REQUIRE(harness_dc()->set_eject_state(true));
  REQUIRE(harness_dc()->set_eject_state(false));
  CHECK_EQ_INT(harness_dc()->get_image_index(), 0);
}

static void test_unload_clears_tray(void)
{
  make_fixtures();
  REQUIRE(harness_load_content(harness_fixture("game.m3u")));
  CHECK_EQ_INT(harness_dc()->get_num_images(), 2);
  harness_unload_content();
  CHECK_EQ_INT(harness_dc()->get_num_images(), 0);
}

const test_case_t disk_control_cases[] = {
  { "m3u_playlist_parsing", test_m3u_playlist_parsing },
  { "eject_select_insert", test_eject_select_insert },
  { "replace_inserted_media", test_replace_inserted_media },
  { "add_remove_slots", test_add_remove_slots },
  { "initial_image_selection", test_initial_image_selection },
  { "single_file_content", test_single_file_content },
  { "unload_clears_tray", test_unload_clears_tray },
  { NULL, NULL }
};

const test_suite_t disk_control_suite = { "disk_control", disk_control_cases };
