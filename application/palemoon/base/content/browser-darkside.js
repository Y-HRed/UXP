# -*- indent-tabs-mode: nil; js-indent-level: 2 -*-
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at http://mozilla.org/MPL/2.0/.

// Darkside: the Netscape 7 / Mozilla Suite parts of the browser window.

/**
 * Toolbar grippies. Each toolbar in the navigator toolbox (grippy.xml) has a
 * grippy at its start; clicking it collapses the toolbar into a tab in the
 * tray under the toolbox. "moz-collapsed" is kept apart from "collapsed",
 * which View > Show/Hide uses, as in the Mozilla Suite.
 */
var DarksideGrippy = {
  get tray() {
    return document.getElementById("collapsed-tray");
  },

  init: function() {
    for (let toolbar of this._toolbars()) {
      if (toolbar.getAttribute("moz-collapsed") == "true") {
        this._addTab(toolbar);
      }
    }
  },

  _toolbars: function() {
    let toolbox = document.getElementById("navigator-toolbox");
    let list = Array.filter(toolbox.childNodes, n => n.localName == "toolbar");
    return list.concat(toolbox.externalToolbars || []);
  },

  collapse: function(aToolbar) {
    if (!aToolbar || !aToolbar.id || aToolbar.getAttribute("customizing") == "true") {
      return;
    }
    aToolbar.setAttribute("moz-collapsed", "true");
    document.persist(aToolbar.id, "moz-collapsed");
    this._addTab(aToolbar);
  },

  expand: function(aToolbarId) {
    let toolbar = document.getElementById(aToolbarId);
    let tab = document.getElementById("moz_tb_collapsed_" + aToolbarId);
    if (tab) {
      tab.parentNode.removeChild(tab);
    }
    if (toolbar) {
      toolbar.setAttribute("moz-collapsed", "false");
      document.persist(toolbar.id, "moz-collapsed");
    }
    this._updateTray();
  },

  _addTab: function(aToolbar) {
    if (document.getElementById("moz_tb_collapsed_" + aToolbar.id)) {
      return;
    }
    let tab = document.createElement("toolbargrippy");
    tab.id = "moz_tb_collapsed_" + aToolbar.id;
    tab.className = "toolbar-grippy";
    tab.setAttribute("tbgrippy-collapsed", "true");
    let name = aToolbar.getAttribute("toolbarname");
    if (name) {
      tab.setAttribute("tooltiptext", name);
    }
    let arrow = document.createElement("image");
    arrow.className = "toolbargrippy-arrow";
    tab.appendChild(arrow);
    let texture = document.createElement("spacer");
    texture.className = "toolbargrippy-texture";
    texture.setAttribute("flex", "1");
    tab.appendChild(texture);
    let toolbarId = aToolbar.id;
    tab.addEventListener("click", function(aEvent) {
      if (aEvent.button == 0) {
        DarksideGrippy.expand(toolbarId);
      }
    }, false);
    this.tray.appendChild(tab);
    this._updateTray();
  },

  _updateTray: function() {
    let holder = document.getElementById("collapsed-tray-holder");
    holder.hidden = !this.tray.hasChildNodes();
  }
};

/**
 * Back and Forward dropmarkers: each lists the pages behind or ahead of the
 * current one in this tab, nearest first, like Netscape 7.
 */
function DarksideFillHistoryPopup(aPopup, aForward) {
  while (aPopup.hasChildNodes()) {
    aPopup.removeChild(aPopup.lastChild);
  }
  let sessionHistory = gBrowser.webNavigation.sessionHistory;
  let index = sessionHistory.index;
  let count = sessionHistory.count;
  const MAX_ITEMS = 15;
  let items = 0;
  for (let j = aForward ? index + 1 : index - 1;
       j >= 0 && j < count && items < MAX_ITEMS;
       j += aForward ? 1 : -1, items++) {
    let entry = sessionHistory.getEntryAtIndex(j, false);
    let item = document.createElement("menuitem");
    let uri = entry.URI.spec;
    item.setAttribute("label", entry.title || uri);
    item.setAttribute("uri", uri);
    item.setAttribute("index", j);
    aPopup.appendChild(item);
  }
  return items > 0;
}

function DarksideBackForwardCommand(aEvent, aForward) {
  let button = aEvent.currentTarget;
  if (aEvent.target == button) {
    if (aForward) {
      BrowserForward(aEvent);
    } else {
      BrowserBack(aEvent);
    }
  } else {
    gotoHistoryIndex(aEvent);
  }
}

/**
 * The Search button next to the location bar searches for what is typed
 * there, with the engine picked from the round button on its left; with
 * nothing typed it opens that engine's home page.
 */
var DarksideSearch = {
  get engine() {
    return Services.search.currentEngine || Services.search.defaultEngine;
  },

  search: function(aEvent) {
    let text = gURLBar.value.trim();
    let typed = gBrowser.userTypedValue;
    let engine = this.engine;
    if (!engine) {
      return;
    }
    let where = whereToOpenLink(aEvent, false, true);
    if (!typed || !text) {
      let home = engine.searchForm;
      if (home) {
        openUILinkIn(home, where);
      }
      return;
    }
    let submission = engine.getSubmission(text, null, "searchbar");
    if (!submission) {
      return;
    }
    gURLBar.handleRevert();
    openUILinkIn(submission.uri.spec, where, { postData: submission.postData });
  },

  fillEngines: function(aPopup) {
    while (aPopup.hasChildNodes()) {
      aPopup.removeChild(aPopup.lastChild);
    }
    let current = this.engine;
    for (let engine of Services.search.getVisibleEngines()) {
      let item = document.createElement("menuitem");
      item.setAttribute("type", "radio");
      item.setAttribute("name", "darkside-search-engine");
      item.setAttribute("label", engine.name);
      if (engine.iconURI) {
        item.setAttribute("image", engine.iconURI.spec);
        item.className = "menuitem-iconic";
      }
      if (current && engine.name == current.name) {
        item.setAttribute("checked", "true");
      }
      item.engine = engine;
      aPopup.appendChild(item);
    }
  },

  selectEngine: function(aEvent) {
    if (aEvent.target.engine) {
      Services.search.currentEngine = aEvent.target.engine;
    }
  }
};

/**
 * My Sidebar: the selected panel fills the sidebar and the headers of the
 * other panels stack above and below it, as in Netscape 7. The panels are
 * the "sidebar" group broadcasters; Pale Moon's toggleSidebar loads them.
 */
var DarksideSidebar = {
  // Open My Sidebar on its Search panel and put the cursor in its box.
  openSearchPanel: function() {
    toggleSidebar("viewSearchSidebar", true);
    let focusBox = function() {
      let doc = document.getElementById("sidebar").contentDocument;
      let box = doc && doc.getElementById("search-text");
      if (box) {
        box.focus();
        box.select();
        return true;
      }
      return false;
    };
    if (!focusBox()) {
      let sidebar = document.getElementById("sidebar");
      sidebar.addEventListener("load", function onLoad() {
        sidebar.removeEventListener("load", onLoad, true);
        setTimeout(focusBox, 0);
      }, true);
    }
  },

  PANELS: ["viewSearchSidebar", "viewBookmarksSidebar", "viewHistorySidebar"],

  init: function() {
    let box = document.getElementById("sidebar-box");
    let top = document.getElementById("sidebar-panels-top");
    let bottom = document.getElementById("sidebar-panels-bottom");
    for (let id of this.PANELS) {
      let broadcaster = document.getElementById(id);
      if (!broadcaster) {
        continue;
      }
      // Laid out like the Mozilla Suite sidebar tab: left cap, text, and
      // the curved right end (top image over a stretchy bottom) for Modern;
      // twisty, text and grip texture for Classic. Each theme hides the
      // parts it doesn't use.
      let header = document.createElement("hbox");
      header.className = "sidebar-panel-header";
      header.setAttribute("panel", id);
      let twisty = document.createElement("image");
      twisty.className = "sidebar-tab-twisty";
      header.appendChild(twisty);
      let leftBox = document.createElement("hbox");
      leftBox.className = "sidebar-tab-left-box";
      let left = document.createElement("box");
      left.className = "sidebar-tab-left";
      leftBox.appendChild(left);
      let label = document.createElement("label");
      label.className = "sidebar-tab-text";
      label.setAttribute("value", broadcaster.getAttribute("sidebartitle") ||
                                  broadcaster.getAttribute("label"));
      label.setAttribute("crop", "end");
      leftBox.appendChild(label);
      header.appendChild(leftBox);
      let rightBox = document.createElement("vbox");
      rightBox.className = "sidebar-tab-right-box";
      rightBox.setAttribute("flex", "1");
      let rightTop = document.createElement("hbox");
      rightTop.className = "sidebar-tab-right-top-box";
      let rightImg = document.createElement("image");
      rightImg.className = "sidebar-tab-right-img";
      rightTop.appendChild(rightImg);
      let rightLine = document.createElement("vbox");
      rightLine.className = "sidebar-tab-right-line";
      rightLine.setAttribute("flex", "1");
      rightTop.appendChild(rightLine);
      rightBox.appendChild(rightTop);
      let rightBtm = document.createElement("box");
      rightBtm.className = "sidebar-tab-right-btm";
      rightBtm.setAttribute("flex", "1");
      rightBox.appendChild(rightBtm);
      header.appendChild(rightBox);
      let texture = document.createElement("box");
      texture.className = "sidebar-tab-texture";
      header.appendChild(texture);
      header.addEventListener("click", function() {
        toggleSidebar(id, true);
      }, false);
      bottom.appendChild(header);
    }
    let observer = new MutationObserver(() => this.update());
    observer.observe(box, { attributes: true, attributeFilter: ["sidebarcommand", "hidden"] });
    this.update();
  },

  update: function() {
    let box = document.getElementById("sidebar-box");
    let current = box.getAttribute("sidebarcommand");
    if (current) {
      box.setAttribute("darkside-lastpanel", current);
      document.persist("sidebar-box", "darkside-lastpanel");
    }
    let shown = !box.hidden && !!current;
    let mySidebar = document.getElementById("viewMySidebar");
    if (shown) {
      mySidebar.setAttribute("checked", "true");
    } else {
      mySidebar.removeAttribute("checked");
    }
    let top = document.getElementById("sidebar-panels-top");
    let bottom = document.getElementById("sidebar-panels-bottom");
    let headers = Array.slice(top.childNodes).concat(Array.slice(bottom.childNodes));
    let index = this.PANELS.indexOf(current);
    for (let header of headers) {
      let i = this.PANELS.indexOf(header.getAttribute("panel"));
      header.setAttribute("selected", i == index);
      (index >= 0 && i <= index ? top : bottom).appendChild(header);
    }
    // keep the stacking order of the panels
    for (let parent of [top, bottom]) {
      let sorted = Array.slice(parent.childNodes).sort((a, b) =>
        this.PANELS.indexOf(a.getAttribute("panel")) -
        this.PANELS.indexOf(b.getAttribute("panel")));
      for (let header of sorted) {
        parent.appendChild(header);
      }
    }
  },

  // F9, View > Show/Hide > My Sidebar and the tab on the Personal Toolbar
  toggle: function() {
    let box = document.getElementById("sidebar-box");
    if (!box.hidden && box.getAttribute("sidebarcommand")) {
      toggleSidebar();
      return;
    }
    let panel = box.getAttribute("darkside-lastpanel");
    if (this.PANELS.indexOf(panel) < 0) {
      panel = "viewSearchSidebar";
    }
    toggleSidebar(panel, true);
  },

  fillTabsMenu: function(aPopup) {
    while (aPopup.hasChildNodes()) {
      aPopup.removeChild(aPopup.lastChild);
    }
    let current = document.getElementById("sidebar-box").getAttribute("sidebarcommand");
    for (let id of this.PANELS) {
      let broadcaster = document.getElementById(id);
      if (!broadcaster) {
        continue;
      }
      let item = document.createElement("menuitem");
      item.setAttribute("type", "radio");
      item.setAttribute("label", broadcaster.getAttribute("sidebartitle") ||
                                 broadcaster.getAttribute("label"));
      if (id == current) {
        item.setAttribute("checked", "true");
      }
      item.setAttribute("oncommand", "toggleSidebar('" + id + "', true);");
      aPopup.appendChild(item);
    }
  }
};

/**
 * Component bar (left end of the status bar) and Window menu: the parts of
 * the suite. Navigator only, for now.
 */
// View > Apply Theme, as in Netscape 7: the installed themes as radio
// items; picking one applies it at the next restart.
var DarksideThemes = {
  fillMenu: function(aPopup) {
    let sep = document.getElementById("applyThemeSeparator");
    while (sep.nextSibling) {
      sep.nextSibling.remove();
    }
    AddonManager.getAddonsByTypes(["theme"], function(aThemes) {
      // Modern and Classic first, in Netscape 7's order, then the rest
      const builtIn = ["modern@darkside", "classic@darkside"];
      let rank = t => (builtIn.indexOf(t.id) + 1) || builtIn.length + 1;
      aThemes.sort((a, b) => (rank(a) - rank(b)) || a.name.localeCompare(b.name));
      for (let theme of aThemes) {
        let item = document.createElement("menuitem");
        item.setAttribute("type", "radio");
        item.setAttribute("name", "applyTheme");
        item.setAttribute("label", theme.name);
        item.setAttribute("themeid", theme.id);
        // the theme that will be in use after a restart is the checked one;
        // exactly one theme is not user-disabled
        if (!theme.userDisabled) {
          item.setAttribute("checked", "true");
        }
        aPopup.appendChild(item);
      }
    });
  },

  onCommand: function(aEvent) {
    let id = aEvent.target.getAttribute("themeid");
    if (!id) {
      return;
    }
    AddonManager.getAddonByID(id, function(aTheme) {
      if (!aTheme || (aTheme.isActive && !aTheme.userDisabled)) {
        return;
      }
      aTheme.userDisabled = false;
      if (!(aTheme.pendingOperations & AddonManager.PENDING_ENABLE)) {
        return; // applied at once
      }
      let menu = document.getElementById("applyThemeMenu");
      let ps = Services.prompt;
      let flags = ps.BUTTON_POS_0 * ps.BUTTON_TITLE_IS_STRING +
                  ps.BUTTON_POS_1 * ps.BUTTON_TITLE_IS_STRING +
                  ps.BUTTON_POS_0_DEFAULT;
      let button = ps.confirmEx(window, menu.getAttribute("restarttitle"),
                                menu.getAttribute("restarttext"), flags,
                                menu.getAttribute("restartnow"),
                                menu.getAttribute("restartlater"),
                                null, null, {});
      if (button == 0) {
        DarksideThemes._restart();
      }
    });
  },

  _restart: function() {
    let cancel = Cc["@mozilla.org/supports-PRBool;1"]
                   .createInstance(Ci.nsISupportsPRBool);
    Services.obs.notifyObservers(cancel, "quit-application-requested", "restart");
    if (cancel.data) {
      return;
    }
    Services.startup.quit(Ci.nsIAppStartup.eAttemptQuit |
                          Ci.nsIAppStartup.eRestart);
  }
};

var DarksideComponents = {
  // Mozilla Suite's toNavigator()/toMessengerWindow(): bring the most recent
  // window of a component forward; from a window of that component, cycle to
  // the next one; with only one of them open, open a new one (Navigator) or
  // keep it (the others, which are single-window).
  _cycleOrOpen: function(aType, aOpen, aOpenAnother) {
    let topOfType = Services.wm.getMostRecentWindow(aType);
    let top = Services.wm.getMostRecentWindow(null);
    if (!topOfType) {
      aOpen();
      return;
    }
    if (topOfType != top) {
      topOfType.focus();
      return;
    }
    let wins = [];
    let e = Services.wm.getEnumerator(aType);
    while (e.hasMoreElements()) {
      wins.push(e.getNext());
    }
    if (wins.length < 2) {
      if (aOpenAnother) {
        aOpen();
      }
      return;
    }
    let i = wins.indexOf(top);
    wins[(i + 1) % wins.length].focus();
  },

  openNavigator: function() {
    this._cycleOrOpen("navigator:browser", () => OpenBrowserWindow(), true);
  },

  // Mail & Newsgroups (Ctrl+2) and Address Book (Ctrl+5), when built
  openMail: function() {
    this._cycleOrOpen("mail:3pane", function() {
      Services.ww.openWindow(null, "chrome://messenger/content/messenger.xul",
                             "_blank", "chrome,all,dialog=no", null);
    }, false);
  },

  openAddressBook: function() {
    this._cycleOrOpen("mail:addressbook", function() {
      Services.ww.openWindow(null,
                             "chrome://messenger/content/addressbook/addressbook.xul",
                             "_blank", "chrome,all,dialog=no", null);
    }, false);
  },

  fillWindowMenu: function(aPopup) {
    let sep = document.getElementById("windowMenuWindowsSeparator");
    while (sep.nextSibling) {
      aPopup.removeChild(sep.nextSibling);
    }
    let windows = Services.wm.getEnumerator(null);
    let n = 0;
    while (windows.hasMoreElements()) {
      let win = windows.getNext();
      if (win.closed || !win.document.documentElement ||
          win.document.documentElement.getAttribute("windowtype") == "navigator:hidden") {
        continue;
      }
      n++;
      let item = document.createElement("menuitem");
      item.setAttribute("type", "radio");
      item.setAttribute("label", (n < 10 ? n + " " : "") + win.document.title);
      if (n < 10) {
        item.setAttribute("accesskey", n);
      }
      if (win == window) {
        item.setAttribute("checked", "true");
      }
      item.addEventListener("command", function() { win.focus(); }, false);
      aPopup.appendChild(item);
    }
    sep.hidden = n == 0;
  }
};

/**
 * Debugging aid for Windows 9x, where there is no debugger to watch
 * OutputDebugString: with darkside.debug.consoleLog set to a file path, every
 * console message is appended to that file. The file is opened and closed
 * for each message so it survives a crash. Registered once per session.
 */
function DarksideConsoleLog() {
  let path = Services.prefs.getCharPref("darkside.debug.consoleLog", "");
  if (Services._darksideConsoleLog || !path) {
    return;
  }
  Services._darksideConsoleLog = true;
  let {FileUtils} = Cu.import("resource://gre/modules/FileUtils.jsm", {});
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

function DarksideDelayedStartup() {
  try {
    DarksideConsoleLog();
  } catch (e) {
    Cu.reportError(e);
  }
  try {
    DarksideGrippy.init();
  } catch (e) {
    Cu.reportError(e);
  }
  try {
    DarksideSidebar.init();
  } catch (e) {
    Cu.reportError(e);
  }
}
