/*
 * This file is part of theodore (https://github.com/Zlika/theodore),
 * a Thomson emulator based on Daniel Coulom's DCTO8D/DCTO9P/DCMO5
 * emulators (http://dcmoto.free.fr/).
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

/* Media management: tray of media files (floppy disks, tapes, cartridges),
 * loading of the content (single file or m3u playlist) and support for
 * swapping media at runtime through libretro's disk control interface.
 * The emulated machine has one slot per media type: one media of each type
 * can be inserted at the same time (e.g. a Memo7 cartridge plus a tape).
 * See media.h for the public interface.
*/

// Includes from libretro-common
#include <libretro.h>
#include <boolean.h>
#include <formats/m3u_file.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "autostart.h"
#include "devices.h"
#include "logger.h"
#include "media.h"

// Maximum number of media files in the tray
#define MAX_MEDIA 32

// Paths of the media files available in the tray
static char *media_paths[MAX_MEDIA] = { NULL };
// Friendly names of the media files (from '#EXTINF' entries in m3u playlists)
static char *media_labels[MAX_MEDIA] = { NULL };
// Number of media files in the tray
static unsigned media_count = 0;
// Index of the currently selected media file (== media_count if none selected)
static unsigned media_index = 0;
// True when the tray is open (media ejected)
static bool media_ejected = false;
// True when a media of the given type is currently inserted in the emulated
// machine (indexed by the Media enum)
static bool media_inserted[] = { false, false, false, false };
// Initial media requested by the frontend (via set_initial_image),
// to be validated when the content is loaded
static unsigned initial_media_index = 0;
static char *initial_media_path = NULL;

// Returns a newly allocated copy of the string, or NULL on error.
static char *dup_string(const char *s)
{
  size_t len = strlen(s) + 1;
  char *copy = (char *) malloc(len);
  if (copy != NULL)
  {
    memcpy(copy, s, len);
  }
  return copy;
}

// Copies 'src' into the buffer 's' of size 'len' bytes.
// Returns false if 'src' is NULL or 'len' is 0.
static bool copy_to_buf(const char *src, char *s, size_t len)
{
  if ((src == NULL) || (len == 0)) return false;
  snprintf(s, len, "%s", src);
  return true;
}

// Removes all the media files from the tray and closes it.
static void clear_tray(void)
{
  unsigned int i;
  for (i = 0; i < media_count; i++)
  {
    free(media_paths[i]);
    media_paths[i] = NULL;
    free(media_labels[i]);
    media_labels[i] = NULL;
  }
  media_count = 0;
  media_index = 0;
  media_ejected = false;
}

// Forgets the initial media requested by the frontend.
static void clear_initial_image(void)
{
  free(initial_media_path);
  initial_media_path = NULL;
  initial_media_index = 0;
}

// Unloads the media of the given type currently inserted in the emulated
// machine (if any). Note: unloading a cartridge resets the machine (the
// Memo7 cartridge contains the boot code), unloading a floppy disk or a
// tape does not.
static void unload_slot(Media type)
{
  switch (type)
  {
    case MEDIA_FLOPPY:
      if (!media_inserted[type]) return;
      LOG_INFO("Unloading floppy disk.\n");
      UnloadFloppy();
      break;
    case MEDIA_TAPE:
      if (!media_inserted[type]) return;
      LOG_INFO("Unloading tape.\n");
      UnloadTape();
      break;
    case MEDIA_CARTRIDGE:
      if (!media_inserted[type]) return;
      LOG_INFO("Unloading cartridge.\n");
      UnloadMemo();
      break;
    default:
      return;
  }
  media_inserted[type] = false;
}

// Mount a media file (floppy disk, tape or cartridge) with auto-detection of
// its type based on the file extension. Returns false if the file type is
// unknown. Only the media of the same type is replaced: the media of the
// other types stay inserted. Does not trigger the autostart/autorun features.
bool media_mount(const char *filename)
{
  Media currentMedia = get_media_type(filename);
  switch (currentMedia)
  {
    case MEDIA_TAPE:
      unload_slot(MEDIA_TAPE);
      LoadTape(filename);
      break;
    case MEDIA_FLOPPY:
      unload_slot(MEDIA_FLOPPY);
      if (is_sap_file(filename))
      {
        LoadSap(filename);
      }
      else
      {
        LoadFd(filename);
      }
      break;
    case MEDIA_CARTRIDGE:
      unload_slot(MEDIA_CARTRIDGE);
      LoadMemo(filename);
      break;
    default:
      LOG_ERROR("Unknown file type for file %s.\n", filename);
      return false;
  }
  media_inserted[currentMedia] = true;
  LOG_INFO("Mounting media file %s.\n", filename);
  return true;
}

// ---- libretro disk control interface callbacks ----

static bool disk_set_eject_state(bool ejected)
{
  if (ejected == media_ejected) return true;
  media_ejected = ejected;
  if (ejected)
  {
    // Tray opened: unload the media of the selected slot's type. The media
    // of the other types (if any) stay inserted in the machine.
    if ((media_index < media_count) && (media_paths[media_index] != NULL))
    {
      unload_slot(get_media_type(media_paths[media_index]));
    }
    LOG_INFO("Media tray opened.\n");
  }
  else if ((media_index < media_count) && (media_paths[media_index] != NULL))
  {
    // Tray closed: insert the selected media
    LOG_INFO("Inserting media %s.\n", media_paths[media_index]);
    media_mount(media_paths[media_index]);
  }
  else
  {
    // Tray closed with no media selected: nothing is inserted
    media_index = media_count;
  }
  return true;
}

static bool disk_get_eject_state(void)
{
  return media_ejected;
}

static unsigned disk_get_image_index(void)
{
  return media_index;
}

static bool disk_set_image_index(unsigned index)
{
  // The selected media can only be changed while the tray is open.
  // 'index == media_count' means "no media selected".
  if (!media_ejected || (index > media_count)) return false;
  media_index = index;
  return true;
}

static unsigned disk_get_num_images(void)
{
  return media_count;
}

static bool disk_replace_image_index(unsigned index, const struct retro_game_info *info)
{
  Media previous_type;
  if (index >= MAX_MEDIA) return false;

  if ((info == NULL) || (info->path == NULL))
  {
    // Remove the media at 'index' (the following media are shifted)
    if (index >= media_count) return false;
    free(media_paths[index]);
    free(media_labels[index]);
    if (index < media_count - 1)
    {
      memmove(&media_paths[index], &media_paths[index + 1],
              (media_count - index - 1) * sizeof(char *));
      memmove(&media_labels[index], &media_labels[index + 1],
              (media_count - index - 1) * sizeof(char *));
    }
    media_count--;
    media_paths[media_count] = NULL;
    media_labels[media_count] = NULL;
    // If the removed media was the selected one, nothing is selected anymore
    if (media_index == index) media_index = media_count;
    else if (media_index > index) media_index--;
    return true;
  }

  // Replace the media at 'index', or add it if 'index' is a new empty slot
  if (index == media_count)
  {
    if (media_count >= MAX_MEDIA) return false;
    media_count++;
  }
  else if (index > media_count)
  {
    return false;
  }
  // Type of the media currently in that tray slot: if it is the one inserted
  // in the machine (tray closed, live swap), its slot must be unloaded before
  // mounting the new media (which may be of a different type).
  previous_type = (media_paths[index] != NULL) ? get_media_type(media_paths[index]) : NO_MEDIA;
  free(media_paths[index]);
  media_paths[index] = dup_string(info->path);
  free(media_labels[index]);
  media_labels[index] = NULL;

  // If the replaced media is the one currently inserted (tray closed),
  // swap it immediately.
  if (!media_ejected && (index == media_index) && (media_paths[index] != NULL))
  {
    LOG_INFO("Replacing inserted media with %s.\n", info->path);
    if (previous_type != NO_MEDIA) unload_slot(previous_type);
    media_mount(info->path);
  }
  return true;
}

static bool disk_add_image_index(void)
{
  if (media_count >= MAX_MEDIA) return false;
  media_paths[media_count] = NULL;
  media_labels[media_count] = NULL;
  media_count++;
  return true;
}

static bool disk_set_initial_image(unsigned index, const char *path)
{
  clear_initial_image();
  initial_media_index = index;
  initial_media_path = (path != NULL) ? dup_string(path) : NULL;
  return true;
}

static bool disk_get_image_path(unsigned index, char *s, size_t len)
{
  if (index >= media_count) return false;
  return copy_to_buf(media_paths[index], s, len);
}

static bool disk_get_image_label(unsigned index, char *s, size_t len)
{
  if (index >= media_count) return false;
  return copy_to_buf(media_labels[index], s, len);
}

static struct retro_disk_control_ext_callback disk_control_cb = {
  disk_set_eject_state,
  disk_get_eject_state,
  disk_get_image_index,
  disk_set_image_index,
  disk_get_num_images,
  disk_replace_image_index,
  disk_add_image_index,
  disk_set_initial_image,
  disk_get_image_path,
  disk_get_image_label
};

// ---- Public interface (cf. media.h) ----

void media_init(retro_environment_t environ_cb)
{
  // Media swapping support (disk control interface)
  if (!environ_cb(RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT_INTERFACE, (void *) &disk_control_cb))
  {
    LOG_WARN("Disk control interface not supported by the frontend.\n");
  }
}

bool media_load_content(const char *path, media_initial_loader_t initial_loader)
{
  unsigned int insert_index = 0;
  // Companion media to mount at startup: one file per media type different
  // from the primary one (at most: floppy, tape and cartridge minus primary).
  const char *companion_files[3];
  size_t nb_companion_files = 0;

  // Clean slate: remove the media of the previous content and unload all
  // the media currently inserted in the machine.
  clear_tray();
  unload_slot(MEDIA_TAPE);
  unload_slot(MEDIA_FLOPPY);
  unload_slot(MEDIA_CARTRIDGE);

  if (m3u_file_is_m3u(path))
  {
    m3u_file_t *playlist = m3u_file_init(path);
    size_t nb_entries = (playlist != NULL) ? m3u_file_get_size(playlist) : 0;
    size_t i;
    if ((playlist == NULL) || (nb_entries == 0))
    {
      LOG_ERROR("Invalid or empty playlist file %s.\n", path);
      if (playlist != NULL) m3u_file_free(playlist);
      return false;
    }
    for (i = 0; (i < nb_entries) && (media_count < MAX_MEDIA); i++)
    {
      m3u_file_entry_t *entry = NULL;
      if (m3u_file_get_entry(playlist, i, &entry) && (entry != NULL)
          && (entry->full_path != NULL) && (entry->full_path[0] != '\0'))
      {
        media_paths[media_count] = dup_string(entry->full_path);
        media_labels[media_count] = (entry->label != NULL) ? dup_string(entry->label) : NULL;
        media_count++;
      }
    }
    m3u_file_free(playlist);
    if (media_count == 0)
    {
      LOG_ERROR("No media file found in playlist %s.\n", path);
      return false;
    }
    LOG_INFO("Playlist %s contains %u media file(s).\n", path, media_count);

    // If the frontend requested a specific initial media, check that it is
    // still the expected one (the playlist may have been modified), else
    // fall back to the first media of the list.
    if ((initial_media_path != NULL)
        && (initial_media_index < media_count)
        && (media_paths[initial_media_index] != NULL)
        && (strcmp(media_paths[initial_media_index], initial_media_path) == 0))
    {
      insert_index = initial_media_index;
    }
  }
  else
  {
    // Single media file
    media_paths[0] = dup_string(path);
    media_count = 1;
  }

  clear_initial_image();

  // Select the companion media: the first media file of each type different
  // from the primary one. They are mounted (without the game start features)
  // after the primary media, e.g. a game needing a Memo7 cartridge plus a
  // tape can be launched from an m3u playlist containing both files.
  if (media_paths[insert_index] != NULL)
  {
    Media primary_type = get_media_type(media_paths[insert_index]);
    unsigned int i;
    size_t j;
    for (i = 0; i < media_count; i++)
    {
      Media type;
      bool already_selected = false;
      if ((i == insert_index) || (media_paths[i] == NULL)) continue;
      type = get_media_type(media_paths[i]);
      if ((type == NO_MEDIA) || (type == primary_type)) continue;
      for (j = 0; j < nb_companion_files; j++)
      {
        if (get_media_type(companion_files[j]) == type)
        {
          already_selected = true;
          break;
        }
      }
      if (!already_selected && (nb_companion_files < sizeof(companion_files) / sizeof(companion_files[0])))
      {
        companion_files[nb_companion_files++] = media_paths[i];
      }
    }
  }

  // Insert the selected media and load it with the game start features
  // (or without any feature if the caller did not provide a loader).
  if (initial_loader != NULL)
  {
    if (!initial_loader(media_paths[insert_index], companion_files, nb_companion_files))
    {
      return false;
    }
  }
  else
  {
    size_t i;
    if (!media_mount(media_paths[insert_index]))
    {
      return false;
    }
    for (i = 0; i < nb_companion_files; i++)
    {
      if (!media_mount(companion_files[i]))
      {
        return false;
      }
    }
  }
  media_index = insert_index;
  media_ejected = false;
  return true;
}

void media_unload(void)
{
  unload_slot(MEDIA_TAPE);
  unload_slot(MEDIA_FLOPPY);
  unload_slot(MEDIA_CARTRIDGE);
  clear_tray();
  clear_initial_image();
}
