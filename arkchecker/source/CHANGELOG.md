# Changelog

## 2.0

Rewritten, because the old source was lost.

Added

- ARK-5: full version number, how it was started, and its own file list for the lite, full and Vita installs
- Names for PRO-C, PRO-D, ME/LME, M33 and Adrenaline. PRO, LME and M33 used to share one label.
- Infinity 2 check through its own library
- PSP model, Vita ePSP and Adrenaline
- ARK modules in flash0, and Time Machine folders
- Kommander Shell folder
- Scrolling with up and down
- HOME exits the app. It did nothing before.

Fixed

- The normal 16,384 byte DC-ARK IPL was reported as too big
- `LANG.ARK` was reported missing on ARK-5 lite, which does not ship it
- "cluser" is now "cluster", and the Italian and Portuguese words for storage are right

Changed

- No kernel exploit any more. The app uses the firmware's user libraries.
- The splash lasts one second (was two) and a button skips it
- The screen is only redrawn when something changes
- The program is 27,806 bytes. The old one was a 978,952 byte ELF. The EBOOT stays at about 542 KB because the signing tool pads it to a fixed size.
