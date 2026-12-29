/*
  TVTest
  Copyright(c) 2008-2020 DBCTRADO

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/


#ifndef TVTEST_VERSION_H
#define TVTEST_VERSION_H


// Project version shown in About, VERSIONINFO, TVTest.ini, and to plugins
// through MESSAGE_GETVERSION and MESSAGE_GETHOSTINFO.
// MakeVersion packs this as 2.1.0, which is newer than TVTest 0.10.0, so
// plugins that require TVTest 0.8 or 0.9 keep taking the current-host path.
// The plugin ABI is separate: TVTEST_PLUGIN_VERSION stays 0.0.15. TVTest
// refuses a plugin whose TVTGetVersion() major/minor does not match that ABI.
#define FORK_VERSION_MAJOR    2
#define FORK_VERSION_MINOR    1
#define FORK_VERSION_BUILD    0
#define FORK_VERSION_REVISION 0
#define FORK_VERSION_TEXT_A   "2.1"

#define VERSION_MAJOR    FORK_VERSION_MAJOR
#define VERSION_MINOR    FORK_VERSION_MINOR
#define VERSION_BUILD    FORK_VERSION_BUILD
#define VERSION_REVISION FORK_VERSION_REVISION
#define VERSION_TEXT_A   FORK_VERSION_TEXT_A
#define TVTEST_BASE_VERSION_TEXT_A "0.10.0"
#define TVTEST_BASE_BUILD_TEXT_A   "261205"

#ifndef RC_INVOKED
#if __has_include("TVTestVersionHash.h")
#include "TVTestVersionHash.h"
#define VERSION_HASH_W   LTEXT(VERSION_HASH_A)
#endif
#endif

#define VERSION_TEXT_W   LTEXT(VERSION_TEXT_A)
#define FORK_VERSION_TEXT_W LTEXT(FORK_VERSION_TEXT_A)
#define TVTEST_BASE_VERSION_TEXT_W LTEXT(TVTEST_BASE_VERSION_TEXT_A)
#ifdef VERSION_STATUS_A
#define VERSION_STATUS_W LTEXT(VERSION_STATUS_A)
#endif
#ifndef UNICODE
#define VERSION_TEXT     VERSION_TEXT_A
#define FORK_VERSION_TEXT FORK_VERSION_TEXT_A
#define TVTEST_BASE_VERSION_TEXT TVTEST_BASE_VERSION_TEXT_A
#ifdef VERSION_HASH_A
#define VERSION_HASH     VERSION_HASH_A
#endif
#ifdef VERSION_STATUS_A
#define VERSION_STATUS   VERSION_STATUS_A
#endif
#else
#define VERSION_TEXT     VERSION_TEXT_W
#define FORK_VERSION_TEXT FORK_VERSION_TEXT_W
#define TVTEST_BASE_VERSION_TEXT TVTEST_BASE_VERSION_TEXT_W
#ifdef VERSION_HASH_W
#define VERSION_HASH     VERSION_HASH_W
#endif
#ifdef VERSION_STATUS_W
#define VERSION_STATUS   VERSION_STATUS_W
#endif
#endif

#if defined(_M_IX86)
#define VERSION_PLATFORM TEXT("x86")
#elif defined(_M_X64)
#define VERSION_PLATFORM TEXT("x64")
#endif

#define ABOUT_VERSION_TEXT TEXT("TVTest-Multilang ver.") FORK_VERSION_TEXT TEXT(" (based on TVTest ") TVTEST_BASE_VERSION_TEXT TEXT(")")


#endif
