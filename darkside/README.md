# Darkside

Darkside is an internet suite for Windows 98 and Windows Me, modelled on
Netscape 7 and the Mozilla Suite, built on the UXP platform that Pale Moon uses.
It runs natively on 9x without KernelEx.

Darkside is an unofficial build. It is not made, endorsed or supported by
Moonchild Productions or by roytam1. Please don't ask for help with it on the
Pale Moon forum; open an issue here instead.

## Download and install

Builds are on the [releases page](https://github.com/Y-HRed/UXP/releases).

- `darkside-<version>-setup.exe` installs into `C:\Program Files\Darkside`
  and adds Start menu and desktop shortcuts.
- `darkside-<version>.zip` is the same suite unpacked; extract it anywhere
  and run `darkside.exe`. Keep `unicows.dll` next to `darkside.exe`.

Requirements: Windows 98 SE or Me (also runs on NT-based Windows), a Pentium
III or newer. The first start creates a profile and
takes a while; the splash screen stays up until the Navigator window appears.

The profile lives in `C:\WINDOWS\Application Data\Darkside` (Windows 9x) or
`%APPDATA%\Darkside` (NT). Darkside does not share a profile with Pale Moon
or New Moon.

## The Navigator window

Navigator, the browser part of the suite, is laid out like Netscape 7:

- Back and Forward have a small round dropmarker on their corner that lists
  the pages behind or ahead. Reload and Stop are separate buttons.
- The location bar sits in one box with a search engine picker on its left
  and a Search button on its right. With an address typed in, Search looks
  it up with the chosen engine; with the page's own address there, it opens
  the engine's home page.
- Every toolbar has a grippy at its left end. Click it to fold the toolbar
  into a tab under the toolbars; click the tab to bring it back. View >
  Show/Hide still hides toolbars the usual way.
- The Personal Toolbar starts with the My Sidebar tab (F9 does the same),
  then Home and the Bookmarks menu, then the bookmarks toolbar folder.
- My Sidebar has Search, Bookmarks and History panels stacked as tabs.
- The tab strip sits on top of the page, with New Tab at its left and Close
  Tab at its right.
- The status bar starts with the component bar and, once a page has
  loaded, says "Document: Done" with the time it took.
- The window menu is File, Edit, View, Go, Bookmarks, Tools, Window, Help,
  with Preferences under Edit.
- Tools > Download Manager (Ctrl+J) opens a Download Manager window, which
  also opens by itself when a download starts.
- Clicking the site icon or padlock opens Page Info on its Security tab.
  Ctrl+I opens Page Info.
- Bookmarks > Manage Bookmarks (Ctrl+B) opens the bookmarks manager.
- Ctrl+1 brings up Navigator, as in Netscape; Ctrl+2 to Ctrl+5 are kept for
  the other suite components. Ctrl+1 to Ctrl+5 no longer pick tabs; use
  Ctrl+Page Up/Page Down or Ctrl+6 to Ctrl+9.

Reload and Stop can be merged into one button, Pale Moon style, by setting
`browser.toolbars.combineStopReload` to true in about:config.

Mail & Newsgroups, the Address Book, Composer and ChatZilla are planned
for later builds.

## Themes and add-ons

Darkside identifies itself to add-ons as Pale Moon 35, so themes and
extensions from [addons.palemoon.org](https://addons.palemoon.org/) install
normally. Add-ons that need a Pale Moon version newer than 35 won't.

The default theme is **Modern**, a copy of Lootyhoof's
[Past Modern Revisited](https://github.com/Lootyhoof/pastmodern-revisited)
(MPL 2.0) with Darkside's throbber. The Netscape 7 look of the Navigator
window (`chrome/browser/suite/` in the theme) uses images and rules from the
Mozilla 1.4 Modern theme (NPL 1.1 / GPL 2.0 / LGPL 2.1).

**Classic** is also built in: Netscape 7's Classic look, drawn in your
Windows colours. Switch with View > Apply Theme, as in Netscape 7 (the
change takes effect after a restart). It is based on
[XPFE-Classic](https://addons.palemoon.org/addon/xpfeclassic/) by 길고, a
fork of FranklinDM's Moonscape (GPL 3.0), with the Netscape 7 window layout
drawn from the Mozilla 1.4 Classic theme and the Darkside moon in place of
the Netscape throbber. The built-in Pale Moon theme, Strata, is
still there: pick it in Tools > Add-ons > Themes. Safe Mode always uses
Strata.

## Sync

Pale Moon Sync is a service run by Moonchild Productions for Pale Moon, so
Darkside has no sync server configured. If you run your own Sync 1.1 server,
enter its address in the "Use a custom server" field of the sync setup.

## Known limits on Windows 9x

- No CJK text unless a CJK TrueType font is installed.
- Bitmap fonts (MS Sans Serif and the like) are hidden from web pages and
  replaced with TrueType fonts.
- Video plays through the bundled FFmpeg decoders (H.264, VP8, VP9, AAC,
  MP3); 360p is about what a fast Pentium III manages. On a slower machine,
  try Preferences > Content > "Faster video decoding for slow computers",
  which skips H.264 deblocking: decoding takes about 40% of the time, the
  picture gets slightly blockier.
- Videos do not start playing until you press play (set
  `media.autoplay.enabled` to true in about:config to allow autoplay), and
  page animations run at 30 frames a second (`layout.frame_rate`). Both
  save a slow machine a lot of work on news and video sites.
- No automatic updates; check the releases page.
- If Darkside crashes, `C:\w9xcrash.txt` has details worth attaching to an
  issue.

## Tweak packs (UXPEP and the like)

Darkside ships Pale Moon's default preferences. UXPEP 3.0 and a smaller set
of 9x-minded tweaks were measured on Windows Me (QEMU, Pentium III, 256 MB):
startup time, page loads of a text, an image and a script-heavy page (six
runs each), and scrolling. Neither set beat the defaults; differences were
within run-to-run noise, and several runs were slower.

| Median, second start | Defaults | UXPEP 3.0 | 9x tweaks |
|---|---|---|---|
| Start to home page | 125 s | 139 s | 183 s |
| Text page | 6.1 s | 6.1 s | 8.2 s |
| Image page | 4.1 s | 4.9 s | 6.0 s |
| Script-heavy page | 6.5 s | 8.8 s | 9.1 s |
| Scroll, 60 steps | 20.3 s | 20.1 s | 17.9 s |

UXPEP also turns off WebM, the page visibility API, add-on update checks
and the add-on blocklist, and forces layer acceleration (there is none on
9x). The harness is in `w9x/vm/bench/`.

## Ads and trackers

Ad and tracking scripts are most of the work on many sites, so blocking them
was measured on real pages: CBS News, Fox News, Simply Recipes and wikiHow,
recorded as Darkside itself loaded them (scripts, ad auctions and all) and
replayed to Darkside in the Windows Me VM, with simulated DNS and server
delays. Each page was visited twice; the numbers are totals over the eight
visits.

| | No blocking | uBlock Origin (legacy) | HOSTS file | Same list in `network.dns.localDomains` |
|---|---|---|---|---|
| Total page load time | 1777 s | 2168 s | 1266 s | 1320 s |
| Longest freeze after a page loaded | 223 s | 220 s | 62 s | 73 s |
| Requests made | 728 | 699 | 572 | 571 |

The HOSTS file was Steven Black's unified list (about 80,000 host names,
[github.com/StevenBlack/hosts](https://github.com/StevenBlack/hosts)), copied
to `C:\WINDOWS\HOSTS`. Windows Me handled a file that size without trouble.
Putting the same names in `network.dns.localDomains` (what UXPEP does, with
its own 239 names) gave the same result inside the browser only. UXPEP's
short list would have blocked 9% of the requests on these pages; Steven
Black's blocked 22%.

uBlock Origin 1.16.4 (the legacy build, with today's default filter lists)
made pages slower on 9x: its filtering is JavaScript, and its default lists
are large. On a 9x machine a HOSTS file is the better ad blocker.

The harness (recording proxy, replay server, page timer) is in
`w9x/vm/replay/`.

## Startup

Darkside no longer reads all of its DLLs ahead of loading them on 9x. In
the Me VM that cut the first start from 115 to 97 s with 256 MB of RAM, and
from 161 to 121 s with 128 MB; later starts went from 42 to 40 s and from 86
to 68 s.

Tried and not kept: page-aligned DLLs that 9x can page in from the file
(`w9x/tools/align4k.py`) made warm starts slower, and building with `-Os` (keeping the JavaScript
engine and media code at `-O2`) shrank xul.dll from 59 to 41 MB but did not
start faster and made pages 7 to 25% slower.

## Building

See [w9x/README.md](../w9x/README.md). The branding art is generated by
`application/palemoon/branding/darkside/art/render.py`.

## Credits and licence

Darkside is built from roytam1's UXP tree and the Pale Moon source, both
under the Mozilla Public License 2.0, with a Windows 9x compatibility layer
partly adapted from KernelEx (GPL v2). "Pale Moon" and its logos are
trademarks of Moonchild Productions; Darkside uses neither.
