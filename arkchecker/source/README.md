# arkcheck

A PSP homebrew that reports how ARK-4 or ARK-5 is installed and which files are missing. It also names other custom firmware. Website: https://ark-broke.xyz/

The source of the first release was lost, so version 2.0 is written from scratch to match how that EBOOT behaves.

## Install

Unzip `arkcheck_signed.zip` to the root of the memory stick (or the internal storage of a PSP Go). The app ends up in `PSP/GAME/arkcheck/EBOOT.PBP`. The EBOOT is signed.

## Use

Start arkcheck from the Game menu. Up and down scroll if the report is longer than the screen. Any other button exits, and so does HOME.

It writes two files to the root of the storage it was started from: `arkcheck_report.txt` and `screenshot.png`. It writes nothing else, and it never writes to flash.

`[ok]` found, `[ ]` not there and not needed, `[!]` look at this, `[x]` wrong, `[?]` unknown.

## How it recognises firmware

It asks the running firmware through its own user libraries. The imports are weak, so a missing library shows up as "none".

| Firmware | What the app looks at |
|---|---|
| ARK-4, ARK-5 | `sctrlArkGetConfig` (magic 0xB00B1E55), major version from `sctrlSEGetVersion` |
| PRO-C, PRO-D | `sctrlHENGetVersion` 0x1003 and 0x1004, no SE version |
| ME, LME | HEN 0x1000 and SE 0x0001xxxx |
| M33 | HEN 0x1000 and SE 0x0002xxxx |
| Adrenaline 7 | HEN 0x1000 and SE 0x0007xxxx |
| Adrenaline 8 and later | HEN 0x1000 and SE from 0x08000000 up |
| Infinity 2 | `infGetVersion`, or the start method in the ARK config |

The ME row is taken from the LME source, since ME itself is closed. Other values are printed as "unknown", with the raw numbers on the `api` line.

Kommander Shell has no public source to check against. The app only looks for its folder, `PSP/KOMMANDER/SHELL`.

PPSSPP 2 answers the ARK calls itself and says 4.0.0. The app shows that as "none".

## Build

Needs the pspdev toolchain in `PATH`, `zip`, and gcc for the tests.

    make         # out/EBOOT.PBP and out/arkcheck_signed.zip
    make test    # 24 made-up systems, run on the PC

`tools/badge.py` draws the "Works on ARK-5" badge from the ARK-4 one. It needs Pillow and numpy:

    python3 tools/badge.py assets/badge/works_on_ark4.png out/badges/works_on_ark5.png

## Sources

The font is `msx` from libpspdebug in PSPSDK. The ARK-5 repo is GPLv3.
