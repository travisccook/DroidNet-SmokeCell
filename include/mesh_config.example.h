// The settings of your droid's WCB mesh. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
//
// You don't need this file: the settings can be typed in over USB, see README.md. It builds them in instead, for a cell that has
// nothing stored yet. What is stored wins.
//
// Copy this file to include/mesh_config.h and fill that one in. Git ignores it, because it holds your mesh password: never
// commit or share it, nor a firmware image built with it. The values come from any WCB: send it ?BACKUP, which lists its
// settings, and copy these:
//   ?MAC,2,D3   -> MESH_MAC_OCT2, as 0xD3
//   ?MAC,3,3B   -> MESH_MAC_OCT3, as 0x3B
//   ?EPASS,...  -> MESH_PASSWORD
//   ?WCBQ,8     -> MESH_WCB_QUANTITY
// Don't send ?WCBQ by itself: it is a setting, not a question, and can store 0 boards.
// MESH_DEVICE_ID is this board's number on the mesh, 1 to 19. No WCB and no other board may have the same one: they would get
// the same radio address. ?WDP,LIST on a WCB shows who is there.
#pragma once

#define MESH_MAC_OCT2      0x00
#define MESH_MAC_OCT3      0x00
#define MESH_PASSWORD      "change-me"
#define MESH_WCB_QUANTITY  1
#define MESH_DEVICE_ID     18
