# UzeMOD

Four-channel ProTracker MOD player for Uzebox, based on [MODPlay](https://github.com/prochazkaml/MODPlay) by Michal Procházka.

## Features

- Scrolling song titles and eight PCM activity bars.
- SD browser and Uzenet network browser with directories, paging and search.
- UNFS downloads into expansion SPI RAM, with packet CRC16 and whole-file CRC32 validation.
- A bundled demo track inside the padded `.uze` image.

## Requirements and build

Use an Uzebox with expansion SPI RAM, a FAT16/FAT32 SD card, and the AVR toolchain. Use unmodified upstream Uzebox commit `0d8af44` or newer (`NO_CHANNELS` support), with `gconvert` and a dependency-capable `packrom` under `uzebox/bin`.

Place this checkout at `uzebox/demos/UzeMOD`, then run:

```sh
make -C default
```

The Makefile enables `NO_CHANNELS=1` and links the player-owned audio backend. The required Uzenet client sources are included under `third_party/uzenet`; a separate Uzenet checkout is unnecessary. Developers can override `UZENET_CLIENT_DIR` to use a compatible external client tree.

Copy **only `default/UzeMOD.uze` to the SD root as `UZEMOD.UZE`**. Its `DREAMOFF.MOD` payload is appended through packrom's `dependency=` support. The original MOD is a build input and is not copied separately to the card. Additional user MODs may be selected through the SD browser, or downloaded over Uzenet.

## Automatic GitHub builds

Every branch push and pull request builds and validates a padded `UzeMOD.uze`.
Download its single-file artifact from the [GitHub Actions run](https://github.com/weber21w/UzeMOD/actions/workflows/build.yml).
The workflow can also be started manually from that page.

Successful `main` builds update the public [Development build](https://github.com/weber21w/UzeMOD/releases/tag/development):
[download UzeMOD.uze](https://github.com/weber21w/UzeMOD/releases/download/development/UzeMOD.uze).
This rolling prerelease contains the latest successful `main` build. Versioned
stable releases remain available separately. Copy only the downloaded UZE to
the SD root as `UZEMOD.UZE`; its bundled music is already embedded.

CI builds the unmodified kernel and native packaging tools from upstream commit
`0d8af44811514105144bc61417394fdc4d13cdef`, checks flash/RAM limits, runs the host
sanitizer checks, and verifies the program CRC, padding and exact embedded MOD.
The build uses Ubuntu 22.04's AVR GCC 5.4.0, matching the compiler verified in emulation.
To reproduce it with that AVR toolchain, a C++ compiler and Python installed, run
`bash .github/scripts/build.sh /path/to/uzebox` with that upstream checkout.

## Network browser

Configure saved Wi-Fi, account and TLS settings with UNTool. Choose **Open → Network (R)** to mount `/music/mod`; access is determined by the server's export policy. Transfers run with audio silent and load directly into SPI RAM.

- D-pad: select rows or keyboard keys.
- A/Y: open a directory or download and play a song.
- X: search; START submits; SELECT clears; X deletes in the editor.
- L/R: previous/next page. B: back or cancel.
- Super Mouse: use the on-screen controls.

Search matches filenames, titles, instrument hints and curated metadata. Examples: `dream`, `tag:small`, `name:dreamoff`, `author:alice`. Unknown authors are not inferred from instrument text. Oversized files are rejected before download. Canceling before overwrite preserves the current song; canceling a partial download reloads the SD/bundled fallback.

The link temporarily switches from the saved 9600 baud to 115200 and restores 9600 before playback. Build with `make -C default PLAYER_NETWORK_BAUD=9600` to retain the default baud throughout.

## Validation

```sh
make -C default test check-package
```

These checks cover title scrolling/activity display and the padded single-file image, executable CRC and exact bundled payload. `tests/test_network_emulator.py` provides an optional AVR/UART integration fixture; run it with `--help` for the emulator and server-source requirements.

See [Wiki.md](Wiki.md) for player details and the UNFS service design. [Uzebox forum discussion](https://uzebox.org/forums/viewtopic.php?t=11717).

Thanks to danboid for testing and feedback:

[![Watch the demo](https://img.youtube.com/vi/CSrFbTvUJGQ/0.jpg)](https://youtu.be/CSrFbTvUJGQ)

## Shared networking

Open the SD browser and press **R** to browse the player’s UNFS music mount.
Use UNTool to configure the saved Wi-Fi/account/TLS connection. Search includes
filenames, embedded GD3 metadata and curated server descriptions; for example,
`author:alice` or `game:demo`. Transfers pause audio and validate packet and file
checksums. Cancelling a partial download reloads the bundled fallback.

`make -C default PLAYER_NETWORK=0` omits networking and its UART buffers.
The default uses 115200 baud temporarily; `PLAYER_NETWORK_BAUD=9600` keeps the
saved baud. Build flags, the PCM backend, GD3 decoding, title scrolling and the
network browser are maintained together in [player_common](player_common/README.md).
Every repository includes its own copy and builds with the unmodified upstream
kernel. Deploy only the padded `.uze`; packrom appends its bundled data using
`dependency=`. No separate runtime data file is required.

## Keyboard, mouse and joypad input

Port 1 accepts a joypad or SNES/Hyperkin mouse. Port 2 accepts an Uzebox keyboard
interface, or a second joypad/mouse. Mouse buttons and movement work on either
port; a mouse on port 1 can be used with the keyboard on port 2.

- **Arrows:** move the pointer; **Enter/Space:** activate the pointed control.
- **O:** open the bundled/SD browser; **Escape:** close the browser or cancel.
- **N:** open Network from the SD browser. In Network, **S** opens search
  and **Page Up/Page Down** change pages. Type the query directly; **Enter**
  accepts, **Backspace/Delete** erases, and **Escape** restores the old query.
- Shift and Caps Lock work for text, including punctuation such as `author:`.

Keyboard polling runs once per VSync and cannot relatch the controller bus
between a mouse's standard and extended words. Mouse events use separate UI
bits so a click cannot also become joypad X/A. The input implementation and
decoder are shared in `player_common/player_input.*` and `player_keyboard.*`.
Only the single padded `.uze` is needed on the SD card.
