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
* Internal MOD title display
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

A typical SD-card layout is:

<pre>
/
├── UZEMOD.UZE
├── COMMANDO.MOD
├── DREAMOFF.MOD
├── TURRICAN.MOD
├── MUSIC/
│   ├── TITLE.MOD
│   ├── LEVEL1.MOD
│   └── ENDING.MOD
└── other MOD files...
</pre>

UZEMOD.UZE and the selected MOD files are the only required files.

MOD files may be stored in the root directory or organized into subdirectories.

No conversion or database-building step is required. Compatible MOD files can be copied directly to the SD card and opened from the file browser.

==Building==

Place the project under:

<pre>
uzebox-master/demos/UzeMOD/
</pre>

Navigate to:

<pre>
cd uzebox-master/demos/UzeMOD/default
</pre>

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
