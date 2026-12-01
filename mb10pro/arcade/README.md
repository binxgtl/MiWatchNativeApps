# Wrist Arcade

One installer watchface for Xiaomi Smart Band 10 Pro Global **3.201.026**, DeviceType 567, 336×480. Its watchface ID is **193824677**. It loads a single firmware-specific C module that registers three launcher entries.

| Game | Controls |
| --- | --- |
| Chess | Tap a piece, then a highlighted square. **2P** switches to a basic offline bot and starts a new game. Promotion offers Q/R/B/N. **DRAW** claims a current draw or lets you select a move that qualifies. |
| Mosaic | Tap one of three pieces, then tap the anchor square on the 8×8 board. Full rows and columns clear together. Place all three pieces for a new set. |
| Dino Hop | Tap **START**, then **JUMP** to clear rocks. The score counts passed rocks. The session best resets after reboot. |

The chess game starts from the standard position and includes castling, en passant, promotion, king safety, mate, stalemate, common dead-material cases, threefold and 50-move claims, and automatic fivefold and 75-move draws. The bot uses a lightweight heuristic, and games start fresh on reopening. Clock and tournament adjudication are outside the scope of this build.

## Install and test

1. Import `wrist_arcade_193824677.face` with the same custom-face flow as NativeMgr. Select **Wrist Arcade**, tap **INSTALL ALL 3** once, and wait briefly for launcher registration.
2. Open **Chess**, **Mosaic** and **Dino Hop** from the band launcher. Confirm each icon, gameplay, and navigation back out. For Dino Hop also check that a run stops when you leave the page.
3. After reboot, tap **INSTALL ALL 3** again if you want the games back. Use reboot to remove the loaded launcher entries for the current boot. Avoid unloading registered modules.

All game code uses one module and three distinct app IDs. The module checks all three for conflicts before registration. If one firmware install call fails midway, some entries can already exist. Reboot before retrying. The installer verifies module loading, and the launcher is the check for all three registrations.

## Build

With GNU Arm Embedded GCC, Python 3 with Pillow, DejaVu fonts and Lua 5.4:

```sh
sh mb10pro/arcade/build.sh build/faces/arcade
```

The script renders the assets, checks the ARM relocatable ELF, then uses the existing standalone packer. GitHub Actions runs the game logic tests before packaging. Hardware installation, input behavior, and power consumption require on-band verification.
