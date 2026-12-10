/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/**
 * Debugging aid for Windows 9x, where there is no debugger to watch
 * OutputDebugString: with darkside.debug.consoleLog set to a file path, every
 * console message is appended to that file. The file is opened and closed for
 * each message so it survives a crash. Any window may call init(); the
 * listener is registered once per session.
 */

this.EXPORTED_SYMBOLS = ["DarksideConsoleLog"];

const {classes: Cc, interfaces: Ci, utils: Cu} = Components;
Cu.import("resource://gre/modules/Services.jsm");
Cu.import("resource://gre/modules/FileUtils.jsm");

var started = false;

this.DarksideConsoleLog = {
  init: function() {
    let path = Services.prefs.getCharPref("darkside.debug.consoleLog", "");
    if (started || !path) {
      return;
    }
    started = true;
    let file = new FileUtils.File(path);
    let write = function(aText) {
      let stream = FileUtils.openFileOutputStream(file,
        FileUtils.MODE_WRONLY | FileUtils.MODE_CREATE | FileUtils.MODE_APPEND);
      let data = unescape(encodeURIComponent(aText + "\r\n"));
      stream.write(data, data.length);
      stream.close();
    };
    Services.console.registerListener({
      observe: function(aMessage) {
        let text;
        if (aMessage instanceof Ci.nsIScriptError) {
          text = aMessage.errorMessage + " @ " + aMessage.sourceName + ":" +
                 aMessage.lineNumber;
        } else {
          text = aMessage.message;
        }
        try {
          write(text);
        } catch (e) {}
      }
    });
    write("--- console log started");
  }
};
