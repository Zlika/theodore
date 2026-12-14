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
 *
 * The emulated machine has one slot per media type (floppy disk drive, tape
 * recorder, cartridge connector): one media of each type can be inserted at
 * the same time (e.g. a Memo7 cartridge plus a tape). Inserting a media only
 * replaces the media of the same type.
 *
 * The first media of the content is loaded by the caller (which handles the
 * game start features: autostart, autorun, model auto-detection), the media
 * inserted afterwards by the frontend are loaded by this module.
*/

#ifndef __MEDIA_H
#define __MEDIA_H

#include <libretro.h>
#include <stddef.h>

// Type of the function that loads the initial media of the content (with the
// game start features). It receives the primary media file and the list of
// 'companion' files (one media file of each other type present in the
// content, to be mounted with media_mount() after the model auto-detection).
// Returns false on error.
typedef bool (*media_initial_loader_t)(const char *filename,
    const char *const *companion_files, size_t nb_companion_files);

// Registers the disk control interface to the frontend. Must be called
// from retro_init().
void media_init(retro_environment_t environ_cb);

// Mounts a media file (floppy disk, tape or cartridge) in the emulated
// machine, with auto-detection of its type based on the file extension.
// Only the media of the same type is replaced: the media of the other types
// stay inserted. Does not trigger the game start features (autostart,
// autorun, model auto-detection). Returns false if the file type is unknown.
bool media_mount(const char *filename);

// Loads the content: either a single media file or an m3u playlist of media
// files (for multi-disk / multi-tape games, or games needing several media
// types at the same time, e.g. a cartridge plus a tape). The playlist media
// files are put in the tray and the first one (or the one requested by the
// frontend) is inserted in the emulated machine and loaded with
// 'initial_loader'. Additionally, the first media of each type different
// from the primary one is mounted as a companion media (without the game
// start features). 'initial_loader' may be NULL (no game start features on
// the first media). Returns false on error. Must be called from
// retro_load_game().
bool media_load_content(const char *path, media_initial_loader_t initial_loader);

// Unloads all the inserted media and removes all the media files from
// the tray. Must be called from retro_unload_game().
void media_unload(void);

#endif /* __MEDIA_H */
