/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

// Suite-level mail prefs that SeaMonkey/iceape sets on top of the
// platform's mailnews.js.
pref("offline.startup_state", 0);
pref("offline.send.unsent_messages", 0);
pref("offline.download.download_messages", 0);
pref("mail.biff.show_new_alert", true);
pref("mailnews.ui.deleteMarksRead", true);

// SeaMonkey browser prefs that the suite's shared code (tabmail, toolbars,
// tasks overlay) reads; Darkside's own browser does not use them.
pref("general.startup.browser", true);
pref("general.startup.mail", false);
pref("general.startup.addressbook", false);
pref("browser.findbar.enabled", true);
pref("browser.tabs.opentabfor.doubleclick", false);
pref("browser.tabs.opentabfor.urlbar", true);
pref("browser.tabs.tooltippreview.enable", true);
pref("browser.tabs.tooltippreview.width", 300);
pref("browser.tabs.forceHide", false);
pref("browser.tabs.loadGroup", 1);
pref("browser.tabs.cache_popups", false);
pref("browser.tabs.tabMinWidth", 100);
pref("browser.tabs.tabMaxWidth", 250);
pref("browser.tabs.mouseScrollAdvancesTab", false);
pref("browser.tabs.loadOnNewTab", 0);
pref("browser.windows.loadOnNewWindow", 1);
pref("browser.link.open_external", 3);
pref("accessibility.typeaheadfind.usefindbar", true);
pref("browser.toolbars.grippyhidden", false);

