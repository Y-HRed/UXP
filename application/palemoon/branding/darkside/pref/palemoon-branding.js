#filter substitution
#filter emptyLines
#include ../../shared/pref/preferences.inc
#include ../../shared/pref/uaoverrides.inc

// ===| Darkside |=============================================================
// Later entries override the shared Pale Moon defaults included above.

#define DS_HOME https://github.com/Y-HRed/UXP/tree/darkside

pref("startup.homepage_welcome_url", "");
pref("startup.homepage_override_url", "");
pref("app.vendorURL", "@DS_HOME@");
pref("app.releaseNotesURL", "https://github.com/Y-HRed/UXP/releases");
pref("app.support.baseURL", "https://github.com/Y-HRed/UXP/blob/darkside/darkside/README.md#");
pref("browser.feedback.url", "https://github.com/Y-HRed/UXP/issues");

// Pages Pale Moon sends users to for explanations
pref("browser.geolocation.warning.infoURL", "https://developer.mozilla.org/docs/Web/API/Geolocation_API");
pref("browser.mixedcontent.warning.infoURL", "https://developer.mozilla.org/docs/Web/Security/Mixed_content");
pref("browser.push.warning.infoURL", "https://developer.mozilla.org/docs/Web/API/Push_API");

// Pale Moon Sync is Moonchild's service; no default server for Darkside
pref("services.sync.serverURL", "");
pref("services.sync.jpake.serverURL", "");
pref("services.sync.termsURL", "");
pref("services.sync.privacyURL", "");
pref("services.sync.statusURL", "");
pref("services.sync.syncKeyHelpURL", "");
pref("services.sync.outdated.url", "");

// Updates disabled (no update server)
pref("app.update.enabled", false);
pref("app.update.url", "");

// Version reported to sites in the user agent
pref("general.useragent.app_version", "@MOZ_APP_VERSION@");

// New profiles start with the bundled Modern theme (modern@darkside).
// Safe mode and "Restore default" still use the built-in Strata theme.
pref("extensions.initialSkin", "darkside-modern");

// Performance on Windows 9x-era machines:
// - videos start only when you press play (news and video sites autoplay
//   clips that take most of the CPU of a Pentium II/III while a page loads)
pref("media.autoplay.enabled", false);
// - animations and requestAnimationFrame at 30 frames a second instead of
//   60; halves the work for pages that animate constantly (loading
//   placeholders, carousels)
pref("layout.frame_rate", 30);

// Netscape keeps "Document: Done" in the status bar until the next load
pref("status4evar.status.timeout", 0);
