/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef darksideSplash_h
#define darksideSplash_h

// Bitmap resource IDs (splash.rc)
#define IDB_DS_SPLASH   300
#define IDB_DS_THROBBER 301

#ifndef RC_INVOKED
// Shows the start-up splash on its own thread unless the command line asks
// for no UI or another instance (owning aRemoteWindowClass) is running.
void DarksideShowSplash(int argc, char** argv, const char* aRemoteWindowClass);
#endif

#endif
