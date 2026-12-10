Darkside, an internet suite for Windows 98 and Windows Me

Darkside has a web browser (Navigator), Mail & Newsgroups with an Address
Book, and an HTML editor (Composer). Switch between them with the Window
menu, the icons at the left of the status bar, or Ctrl+1 (Navigator),
Ctrl+2 (Mail & Newsgroups), Ctrl+4 (Composer) and Ctrl+5 (Address Book).

Built from the UXP / Pale Moon source with a Windows 9x compatibility layer,
so it runs without KernelEx. Not affiliated with or supported by Moonchild
Productions; please don't ask for help with it on the Pale Moon forum.

Install with the setup program, or unzip the zip anywhere and run
darkside.exe. unicows.dll (Microsoft Layer for Unicode) must stay next to
darkside.exe. Needs a Pentium III or newer. The first start takes a while;
the splash screen stays up until the first window appears.

To start in Mail & Newsgroups, run darkside.exe -mail; for Composer, run
darkside.exe -edit. The setup program adds Start menu shortcuts for both.
The first time Mail & Newsgroups opens, the Account Wizard sets up a mail
or news account. Mail is kept in the Darkside profile folder.

Two themes are included: Modern (the default) and Classic, in View > Apply
Theme or Tools > Add-ons > Themes. Themes and add-ons for Pale Moon 33 to 35
from addons.palemoon.org install normally, though most themes only cover
Navigator. The built-in Strata theme is used in Safe Mode.

Source and notes: https://github.com/Y-HRed/UXP/tree/darkside (darkside/README.md)
Problems: https://github.com/Y-HRed/UXP/issues
If it crashes, C:\w9xcrash.txt has the details.
