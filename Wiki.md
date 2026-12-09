{{Gameinfo
|title          = UzeMOD
|image          = Image:UzeMODScreen.png
|caption        = ProTracker MOD music player for Uzebox
|genres         =
|genre          = Music Player / Utility
|developers     =
|developer      = Lee Weber (D3thAdd3r)
|code licenses  =
|code license   = [[Image:Gplv3.png|GNU General Public License version 3]] <span style="color:red"><br/>or (at your option) any later version.</span>
|media licenses =
|media license  =
|engines        =
|engine         = Uzebox 3.0
|video modes    =
|video mode     = 3
|latest release =
|release date   = 6/16/25
|languages      =
|language       = English
}}

'''UzeMOD''' is a ProTracker MOD music player for the Uzebox.

It plays compatible four-channel MOD files using a custom sample mixer designed for the ATmega644. Songs are loaded from an SD card into SPI expansion RAM and played at the native Uzebox audio rate.

Unlike UzeSID, UzeMOD does not require CPU emulation, pre-conversion, cached streams, or a writable song database. Compatible MOD files can be copied directly to the SD card and selected from the built-in file browser.

UzeMOD is based on MODPlay by Michal Procházka.

==Video==

[https://www.youtube.com/shorts/-xcCk6BH2_Y Watch UzeMOD running on Uzebox hardware]

==Current Features==

* Plays compatible four-channel ProTracker MOD files
* Native approximately 15.72 kHz audio output
* Four-channel sample mixing
* Support for up to 31 samples
* Sample looping
* Sample finetune and volume support
* Common ProTracker playback effects
* Speed and tempo changes
* Pattern jumps, breaks, loops, and delays
* Arpeggio, portamento, vibrato, tremolo, and volume slides
* Direct playback without desktop conversion
* FAT16 and FAT32 SD-card support
* Root-directory and subdirectory browsing
* Scrolling MOD title, with a hold before scrolling and a gap between repeats
* Eight audio-reactive display bars with peak hold and decay
* Playback timer
* Restart, pause, play, and fast-forward controls
* Master-volume adjustment
* SNES controller support
* Super Mouse cursor support
* Automatic SPI RAM capacity detection
* Support for 128 KiB and larger SPI RAM configurations
* Detection of unsupported or truncated MOD files
* Interface color-mask selection
* Persistent display preferences

==MOD Compatibility==

UzeMOD is intended for conventional four-channel ProTracker modules using the 31-sample MOD format.

The common '''M.K.''', '''M!K!''', '''FLT4''', and '''4CHN''' signatures are supported.

Compatibility can depend on:

* MOD format and signature
* Number of channels
* Tracker effects used by the song
* Available SPI RAM
* Module size
* Sample-loop information
* Unusual or tracker-specific playback behavior
* Malformed or truncated files

The following formats are not currently supported:

* 15-sample Soundtracker modules
* MOD files using more than four channels
* XM files
* S3M files
* IT files
* Other tracker formats with different file structures

Some modules may sound slightly different from original Amiga playback when they depend on undocumented or tracker-specific behavior.

==Audio Playback==

UzeMOD uses a custom four-channel mixer inspired by the Amiga Paula sound hardware.

Pattern and sample data are read from SPI expansion RAM while the song is playing. The mixer supports signed 8-bit samples, sample loops, finetune values, channel volumes, and variable playback periods.

Audio is generated at approximately 15.72 kHz, matching the normal Uzebox audio output rate.

==Controls==

* '''D-pad''' — Move the cursor
* '''R shoulder button''' — Move the cursor more slowly
* '''Super Mouse movement''' — Move the cursor
* '''Y''' — Activate the selected control
* '''Super Mouse left button''' — Activate the selected control

The player interface includes controls for:

* Previous song position
* Restart song
* Pause
* Play
* Fast-forward
* Next song position
* File browser
* Volume
* Display color mask
* Save preferences

The previous-song and next-song controls are currently reserved for future playlist support.

==Hardware Requirements==

* Uzebox with an ATmega644
* Uzenet-compatible SPI expansion RAM
  ** 128 KiB minimum
  ** Larger SPI RAM configurations support larger MOD files
* FAT16 or FAT32 SD card
* Uzebox bootloader or ISP programmer

Most of the SPI RAM is available for the currently loaded module. The maximum supported MOD size depends on the installed SPI RAM capacity.

A standard 128 KiB SPI RAM expansion can load MOD files slightly smaller than 128 KiB. Larger expansion RAM configurations permit larger songs.

==SD Card Layout==

Copy only the padded <code>default/UzeMOD.uze</code> to the SD root as
<code>UZEMOD.UZE</code>. The bundled demo MOD is already inside that image;
no separate runtime data file is required. Additional user MODs can be opened
from the SD browser, or downloaded through the Network browser.

==Building==

Place the project under:

<pre>
uzebox-master/demos/UzeMOD/
</pre>

Navigate to:

<pre>
cd uzebox-master/demos/UzeMOD/default
</pre>

Use unmodified upstream Uzebox commit <code>0d8af44</code> or newer. The
Makefile enables <code>NO_CHANNELS=1</code> and uses the included client SDK
under <code>third_party/uzenet</code>. <code>UZENET_CLIENT_DIR</code> can select
a compatible external SDK.

===Default build===

<pre>
make
</pre>

This builds the UzeMOD program and packages it as:

<pre>
UzeMOD.uze
</pre>

===Clean build===

<pre>
make clean
make
</pre>

The resulting UzeMOD.uze file can be copied to the SD card and launched using the Uzebox bootloader.

The project can also be flashed directly using UzeMOD.hex and an ISP programmer.

==Emulation==

UzeMOD can be tested in emulators that support Uzebox SPI expansion RAM and SD-card access.

* [https://github.com/Jubatian/cuzebox CUzeBox]
* [https://github.com/weber21w/cuzebox-8266 CUzeBoxESP8266]

The configured emulated SPI RAM capacity determines the largest MOD file that can be loaded.

An SD-card image or emulated SD directory containing UZEMOD.UZE and the desired MOD files must also be configured.

==ROM==

[https://uzebox.org/forums/viewtopic.php?t=11717 Download UzeMOD and example MOD files]

==Source==

[https://github.com/weber21w/UzeMOD UzeMOD source repository]

==Credits==

* '''Lee Weber (D3thAdd3r)''' — UzeMOD development and Uzebox port
* '''Michal Procházka''' — Original MODPlay implementation
* '''Alec Bourque''' — Uzebox kernel and original mixer infrastructure
* '''danboid''' — Hardware testing, feedback, and demonstration video

==Development Notes==

UzeMOD uses a custom mixer because standard Uzebox audio channels are not designed for continuous four-channel MOD sample playback.

The player temporarily reduces active rendering while generating the next audio buffer. The normal interface is restored before controller, mouse, and user-interface processing.

This allows music playback and the graphical interface to operate together within the CPU and memory limits of the ATmega644.

[[Category:Applications]]
[[Category:Music]]
[[Category:Uzebox software]]
[[Category:Games licensed under the GNU GPL v3]]
[[Category:Free software]]


==Player display and single-file build (2026-11-29)==

The cached title occupies 18 characters before the timer. MOD titles are at
most 20 bytes. Short titles stay still; long titles hold for 120 frames, then
move one character every eight frames, with a three-space wrap gap. Control
bytes display as spaces. The cache survives the browser overwriting MOD RAM.

The bars use the Uze2A03 display style: amplitude activity with peak markers and
decay, not frequency analysis or sound processing. Sparse analysis runs every
four frames; only one pair of bars redraws per frame. Pause silences the output
and lets the bars decay. Eight user RAM tiles plus four cursor tiles are
reserved. A 128-byte unused UART ring preserves AVR stack headroom.

Build with <code>make -C default</code>. The default dependency source is
<code>default/DREAMOFF.MOD</code>. Select another compatible song with
<code>make -C default BUNDLED_MOD=some-song.mod</code>, with the song path
relative to <code>default</code>. Source MODs are build inputs. Packrom's
<code>dependency=</code> support pads the program to 60 KiB and appends the song
after the 512-byte UZE header. Copy only <code>default/UzeMOD.uze</code> to the
SD root as <code>UZEMOD.UZE</code>. The player opens that filename and loads its
bundled song at byte 61,952 on startup. Keep this filename for bundled playback.
Additional user-selected MOD files are optional.

Host UI tests and package verification run with
<code>make -C default test check-package</code>. The display was also exercised
in CUzeBox with a single UZE and 128 KiB SPI RAM. Physical hardware timing
remains to be checked.

The browser now retains the successfully opened filename in reserved SPI RAM;
cancel restores it before reloading. Banked string copies honor the source
and destination banks. Build objects depend on the Makefile so kernel option
changes cannot silently reuse stale objects.

==Uzenet networking and search==

UzeMOD now implements the shared UNFS application file service on Room tunnel
10. This is separate from the bootloader's raw UNFS installation protocol.
The Open control offers SD or Network; L/R choose a source directly.

The network browser mounts <code>/music/mod</code>, shows six entries per page,
and supports directories, previous/next pages and search. D-pad selects rows
or keyboard keys; A/Y opens/selects, X opens search (and deletes a character in
the editor), Start accepts the query, Select clears it, and B goes back. The
Super Mouse works with the on-screen controls.

===Searching sparse MOD metadata===

Search runs on the server across filename/path, the embedded title,
instrument text, and curated author, collection and tags. Instrument names
are hints, not inferred authorship. Missing authors stay unknown. The catalog
accepts CSV columns <code>path,title,author,collection,tags</code>, with paths
relative to the export. Results can therefore have richer descriptive labels
than the MOD title displayed during playback.

Plain words match prefixes, ignoring case and diacritics. Examples include
<code>dream off</code>, <code>author:alice</code>, <code>collection:1994</code>,
<code>tag:chill</code>, <code>title:dream</code> and <code>name:dream</code>.
Multiple words narrow results. Queries search the current subtree; an empty
query browses its immediate children. The tiny interface accepts 40 bytes.

===Server configuration and reuse===

The shared Uzenet client snapshot is included under <code>third_party/uzenet</code>. The Room service and catalog tools live in the Uzenet server source tree:

* <code>uzenet-unfs/index_catalog.py</code> builds an atomically published
  SQLite/FTS5 catalog from JSON export settings and optional metadata CSV.
* <code>uzenet-unfs/unfs_service.c</code> serves bounded directory/search pages
  and offset reads directly inside Room, with per-connection mount/file state.
* <code>uzenet-common/unfs_protocol.h</code> defines the wire format.
* <code>uzenet-uzebox-client/unfs_client.c</code> is the reusable AVR client,
  independent of UzeMOD, its video mode and its storage sink.
* <code>uzenet-unfs/README.md</code> documents configuration, permissions,
  metadata, the complete wire format and validation commands.

A configured export maps <code>/music/mod</code> to a server directory. Set
<code>members</code>, <code>guests</code> and/or numeric <code>users</code> grants.
Access is checked from Room's authenticated principal and current export
policy, never from an account ID asserted by the AVR. Mounts and file handles
belong to their connection, not to all devices sharing a user ID. Symlinks
and host-path traversal are rejected. Listings use a stable catalog snapshot;
changed source files return STALE, and access revocation invalidates reads.

The default catalog is <code>/var/lib/uzenet/unfs/catalog.sqlite3</code>.
<code>UZENET_UNFS_CATALOG</code> overrides it. Building the source does not
deploy or restart a live Room service. Configure readable source directories,
build the catalog and deploy the updated Room binary through the server's
normal administration workflow. There is no additional file-service daemon.

UzeSID, UzeGBP and UzeVBP can reuse this client and service by choosing another
logical mount and providing format-specific loading/storage adapters. Their
players are not modified by this UzeMOD integration.

===Transport, loading and deployment===

UNTool retains ownership of saved Wi-Fi, host, credentials and TLS settings.
UzeMOD resets the ESP to its saved 9600-baud link, identifies
<code>UZEMOD01</code>, and temporarily switches only the live baud to 115200.
It restores 9600 before playback; a failed/partial link is reset for recovery.
<code>make -C default NETWORK_BAUD=9600</code> omits the baud switch.

Entering UNFS makes that connection file-only until reconnect/ESP reset and
clears unrelated queued service messages. Other account connections are
unaffected. UNMOUNT releases handles; it does not re-enable multiplexing.

The protocol has one outstanding request, at most 96 payload bytes and 64 data
bytes per read. The inactive 524-byte mixer arena holds the network workspace,
so the browser does not allocate permanent sector buffers. The custom mixer's
UART receive polling replaces its old padding with the same 24 cycles on
both paths, preserving sync timing. Incoming frames have CRC16, and the whole
file must match its catalog CRC32 before playback. A timeout ends the session
instead of queuing more replies behind a potentially stalled request.

Downloads run in the foreground with audio silent, directly into SPI RAM.
Oversized files are rejected before transfer. The same MOD header/sample
validation initializes local, bundled and downloaded songs. Cancel before
download preserves the current song; cancel after overwriting it reloads the
saved SD/bundled fallback. Persistent network caching and background streaming
are not implemented in this version.

Deployment still requires only the padded <code>UZEMOD.UZE</code>, with its
bundled MOD appended using packrom <code>dependency=</code>. Network files
require no additional runtime data on SD. Server source MODs and metadata
catalogs remain on the server.

===Validation===

<code>make -C default test check-package</code> verifies the display and final
UZE layout. <code>make -C uzenet-unfs test</code> in the server tree verifies
metadata/search, pages/directories, grants/revocation, stale files, symlink
replacement, checksums, EOF/offset bounds and the shared SDK. Its TLS fixture
checks real Room routing for concurrent connections sharing one account.
Existing Room browser, guest, Radio batch and boot exclusivity checks also run.

The optional <code>tests/test_network_emulator.py</code> drives actual UzeMOD
AVR code against a local UART/AT fixture using the real file service. It checks
connection setup, search, complete download, restored baud, exact SPI bytes and
playback with 128 KiB RAM. Run it with <code>--emulator</code> and
<code>--server-tree</code> paths; <code>--full</code> downloads the bundled demo
instead of a small synthetic MOD. This tests the UART/data path separately
from the real TLS routing fixture. Physical ESP/Uzebox timing and Internet
throughput still require hardware testing.

===Live hardware test export (2026-11-30 UTC)===

The Room server on <code>uzenet.us</code> now serves <code>/music/mod</code>
with 31 deduplicated MOD files. Signed-in members have access; guest access is
disabled. Thirteen tracks are tagged <code>small</code> and fit the player's
128 KiB RAM limit with its reserved workspace. Search <code>tag:small</code>
for that set, <code>dream</code> for three matches, or <code>name:dreamoff</code>
for the bundled demo. These are case-insensitive; the on-screen keyboard uses
uppercase. Authors are left blank where the source has no reliable credit.

Copy only the padded <code>default/UzeMOD.uze</code> to the SD root as
<code>UZEMOD.UZE</code>. With UNTool's saved Wi-Fi and account settings, choose
Open, then Network (R). X opens search; START submits it. A/Y selects a track,
L/R changes pages, and B goes back or cancels. Network playback downloads into
SPI RAM and does not create separate SD data files.

The deployed server passed the Room regression suite and the real TLS UNFS
routing fixture. A service-account canary checked the installed catalog,
member/guest policy, the searches above, and a complete 56,338-byte download
with matching CRC32. Physical hardware testing remains the next step.
