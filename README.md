# Sonix Player, ported to the Hidizs AP80 Pro Max

https://github.com/user-attachments/assets/0696cef4-4f2b-4466-b268-2802ee65116c

A port of [Sonix Player](https://github.com/Tartarus6/sonix-player), the modern
open-source music player, to the **Hidizs AP80 Pro Max**. It is fitted to the
player's 360x640 screen and adds Rockbox DSP effects, PEQdB targets for AutoEq,
skins (Mosaic, Not a Thing, Glass and more), fonts and icon packs, YouTube Music,
Navidrome, Audiobookshelf, a Game Boy emulator and a working USB DAC mode.

Sonix runs from the SD card and the original HiBy OS stays on the player:
when you switch it on, a small menu lets you pick Sonix or HiBy OS (or
[Rockbox](https://www.rockbox.org), if you have it).

[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20me%20a%20coffee-FFDD00?style=for-the-badge&logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/Fos4)

**Only for the AP80 Pro Max.** Not for the AP80, AP80 Pro or AP80 Pro-X.

> [!CAUTION]
> **Use at your own risk.** This is a hobby project. It has **not been thoroughly
> tested**, and only on one player. Installing it, and above all flashing the boot
> menu, can damage your player or leave it unable to start. The author gives
> **no warranty** and is **not responsible for any damage** to your device, your
> data or anything else. If you are not comfortable with that, do not install it.

| Home | Rockbox DSP | AutoEQ targets | YouTube Music |
|:---:|:---:|:---:|:---:|
| ![Home screen](ap80/screenshots/home.png) | ![Rockbox DSP](ap80/screenshots/rockbox-dsp.png) | ![AutoEQ target list, targets from AutoEq and PEQdB](ap80/screenshots/autoeq-targets.png) | ![YouTube Music](ap80/screenshots/ytm.png) |

| Not a Thing skin | Not a Thing Light skin | Glass skin | Mosaic skin |
|:---:|:---:|:---:|:---:|
| ![Not a Thing skin](ap80/screenshots/nothing-home.png) | ![Not a Thing Light skin](ap80/screenshots/nothing-light.png) | ![Glass skin](ap80/screenshots/glass-home.png) | ![Mosaic skin with flat square tiles](ap80/screenshots/mosaic-tiles.png) |

| Icon packs and fonts | Whole skin | More accent colours |
|:---:|:---:|:---:|
| ![Phosphor icons, Comfortaa font](ap80/screenshots/phosphor.png) | ![Appearance page with the Not a Thing theme and the Whole skin switch](ap80/screenshots/whole-skin.png) | ![Accent colour card with all 36 colours](ap80/screenshots/more-colours.png) |

Screenshots come from the PC simulator at the AP80's resolution (360x640). The tables above show version 2.0.7, the clocks below 2.1.3.

## What's new in 2.1.3

- **YouTube Music**: asks again by itself when YouTube refuses a song, and
  you can seek while a song is still downloading.
- **Crossfade** without a pause after the overlap.
- **Clock screensaver** in three styles. *Settings > Screen > Screensaver.*
- **Volume at startup**: the last used one or a level you set. *Music > gear icon > Volume.*
- **Library**: a *Single tracks* tile, folders on the card as playlists, and lists that keep their place.
- **Optional power on / off sound**, better USB DAC and DLNA support, and small fixes.

| Cards | Large | Dots |
|:---:|:---:|:---:|
| ![Clock screensaver, Cards style](ap80/screenshots/clock-cards.png) | ![Clock screensaver, Large style](ap80/screenshots/clock-large.png) | ![Clock screensaver, Dots style](ap80/screenshots/clock-dots.png) |

Older versions and all the details: [CHANGELOG.md](CHANGELOG.md).

## Install

You need the player, its microSD card, a card reader and a computer. Download the
files from the latest [release](https://github.com/Fos4ity/sonix-ap80/releases).

**1. Put Sonix on the card.** Unzip `sonix-ap80-sdcard.zip` to the **root of the
SD card**. Then check: `sonix.sh` and the `sonix` folder must sit directly on the
card (for example `E:\sonix.sh`). Windows' *Extract All* and macOS first put
everything into a folder called `sonix-ap80-sdcard`; if that happened, move its
contents up to the card root. Your music and other files are not touched.

**2. Start it.** Which way depends on what your player shows when you switch it on:

| Your player starts with | Do this | Flashing? |
|---|---|---|
| a menu with ROCKBOX / TOOLS / HIBY PLAYER (you installed Rockbox) | In the menu choose **TOOLS > Run script > sonix.sh**. Done. Optionally do the next row too, to get a SONIX entry. | No |
| straight into HiBy OS (no menu) | Flash the boot menu, below. | Yes, once |

**Flashing the boot menu.** Charge the player. Keep a copy of your original
firmware file. Copy `ap80max-v12-sonix-patched.upt` to the root of the card and
**rename it to `ap80max.upt`**. In HiBy OS go to *System Settings > Firmware
Update > via SD Card > Update System Firmware > OK* and wait until it restarts.
The menu now shows SONIX. Rename or delete `ap80max.upt` on the card afterwards.

The file contains **HiBy firmware 1.2** plus the boot menu: whatever version your
player has now is replaced by 1.2. Your music and the card are not touched.

## Using it

Every time you switch the player on you get **10 seconds** to choose, then your
last choice starts again.

**Straight into Sonix.** Since 1.8 Sonix has a switch, *Settings > System > Boot
straight into Sonix*. With it on, the menu is skipped and Sonix starts at once.
To get the menu back, hold any button other than Power while the player starts
(or delete `sonix/boot_direct.txt` from the card on a computer). The switch needs
the boot menu from the 1.8 release or later; with an older one it is greyed out.

The menu only offers what is really on the card:

| Menu entry | Shown when the card has | |
|---|---|---|
| HIBY PLAYER | always | the original firmware |
| TOOLS | always | Rockbox's tools: Run script, Recovery, Restart... |
| SONIX | `sonix.sh` | starts `sonix/sonix_player` |
| ROCKBOX | `.rockbox/rockbox.ap80max` from a [Rockbox build](https://www.rockbox.org/wiki/HidizsPort) | |

The `.rockbox` folder in the SD card package holds only a short note, not Rockbox,
so it does not add the ROCKBOX entry. You do **not** need Rockbox to use Sonix.

Sonix keeps its things on the card, in the `sonix` folder: the program, its
settings, sign-ins to streaming services and its log (`sonix_player.log`,
overwritten at every start). It does
not touch HiBy OS's settings. Only Wi-Fi networks are kept by the player's system
itself, so HiBy OS and Sonix share them. Remove the card, or the `sonix` folder,
and the player works as before, with HiBy OS from the menu.

**YouTube Music** works without an account: Wi-Fi is all it needs. What it shows
follows the language you pick in Sonix (English: US). Signing in (likes, your
playlists) needs your own Google OAuth client, see
[ap80/BUILD.md](ap80/BUILD.md#streaming-keys); without one there is no sign-in button.

**Updates** come straight from this repository's [Releases](https://github.com/Fos4ity/sonix-ap80/releases).
About half a minute after Sonix starts and Wi-Fi is connected, it asks GitHub once
whether a newer release is out and, if so, shows its notes with *Update* and *Later*.
You can also look yourself in *Settings > System > Update Sonix*, and switch the
automatic look off there. An update downloads the SD card package, checks its
SHA-256 against the one GitHub publishes, and replaces only the files in `sonix/`
and `sonix.sh` that changed. The old copies are moved, not deleted, into a folder
`sonix-zaloha-<old version>` on the card (*zaloha* is Czech for backup; the list of
moved files is `zmeny.txt`, *changes*), so you can put
any of them back. Your settings, sign-ins and anything else of yours in `sonix/`
are left alone. Then restart the player. The boot menu (the `.upt` firmware) is
never updated this way: that stays a manual step in HiBy OS.

## If something goes wrong

- **Sonix does not appear in the menu:** `sonix.sh` is not in the root of the card (see step 1).
- **HiBy OS stays on the menu picture:** switch off and on and pick HIBY PLAYER right
  away. The player has little memory and HiBy OS needs a large block of it.
- **The card does not show up on the computer** after you used *ADB start* in TOOLS:
  restart the player.
- **Sonix misbehaves:** right after it happens, leave Sonix and send `sonix/sonix_player.log`
  and `sonix/sonix_log.txt` from the card with your report. Both are overwritten
  at the next start.

### Going back

1. Delete `.rockbox/rb_bl_mode.txt` and `sonix/rb_bl_mode.txt` from the card (the
   last choice of this boot menu). An older menu does not know the SONIX entry: it
   would show TOOLS and wait for a key instead of starting a player.
2. Install the original firmware from [Hidizs](https://www.hidizs.net), or Rockbox's
   patched file, the same way as the boot menu above.
3. Delete `sonix.sh` and the `sonix` folder from the card if you no longer want them.

If the player shows nothing at all: put the original `ap80max.upt` in the root of
the card and switch the player on while holding **Power + Next**; this should start
the firmware update from the card. We have not needed this ourselves, so we cannot
confirm it.

## What you get

Everything Sonix already does is described in [FEATURES.md](FEATURES.md) and in the
original [README](README.sonix.md). On top of that:

- **Hidizs AP80 Pro Max support.** The 360x640 screen, and running from the SD card
  instead of from the firmware.
- **SONIX entry in the boot menu.** Rockbox, Tools, HiBy Player, Sonix.
- **Rockbox DSP.** Rockbox's sound effects inside Sonix: perceptual bass enhancement
  (PBE), bass and treble, auditory fatigue reduction and Haas surround.
  *Music > gear icon > Rockbox DSP.*
- **PEQdB targets for AutoEq.** Downloaded headphone corrections can be re-targeted
  from AutoEq's own target to any curve [PEQdB](https://peqdb.com/) lists in its studio:
  Diamond and Diamond β, PEQdB Ultra and HiFi, HiFiEndgame to MKV, Harman MoA 2025,
  IEF Preference 2025, JM-1, Moondrop VDSF, Knowles, KEMAR KB50xx, older Harman
  curves and plain diffuse field. *PEQ > gear icon > AutoEQ target.*
- **Bit-perfect in the control centre.** A button for the bit-perfect switch;
  add it in *Settings > Control centre*.
- **Skins.** Colour skins in the simple `.theme` format used by
  [Compas player](https://github.com/Starnished66/compas-player), with an
  optional accent colour. 27 are included: Mosaic, Mosaic Light, Not a Thing,
  Not a Thing Light, Glass and Glass Light made for this port, and 21 from
  Compas player (Arctic Glass, Game Boy, Terminal...). With the *Whole skin*
  switch on, Mosaic, Not a Thing and Glass change more than the colours: icons,
  font, Now Playing screen or control centre, depending on the skin.
  *Settings > Appearance.*
- **Accent colours.** 36 ready-made colours, plus hue and saturation sliders
  for any other. *Settings > Appearance > Accent colour.*
- **Fonts and icon packs.** 14 fonts and 8 icon packs to choose from, with previews.
- **YouTube Music.** Search, albums, artists, playlists and playback without an
  account (see [Using it](#using-it)).
- **Small fixes for the narrow screen**: scrolling labels, Flappy Bird, the top bar.
- **USB DAC mode** that plays from a Windows computer, with the equaliser and
  PEQ applied if you want.
- **Game Boy emulator** (Gearboy) that fills the 360-pixel screen.
- **Energy Saver**, smooth page animations, synced lyrics on every Now Playing
  screen, auto sleep timer, Last.fm and ListenBrainz scrobbling.
- **Listening statistics**, star ratings, a full-screen Cover player and
  **Discover** (new artists picked from what you play, played on YouTube Music).
- **Audiobooks** from any folder, with a chapter line and chapter buttons in
  every player.

## How it works

```
power on
   └── boot menu (Rockbox bootloader + our patch)
         ├── ROCKBOX       Rockbox, from the SD card
         ├── TOOLS         Rockbox's tools screen
         ├── HIBY PLAYER   the original firmware
         └── SONIX         runs sonix.sh from the SD card  ← added by this fork
```

This repository holds **source code, patches and scripts only**, no firmware.
The ready-made files are on the [Releases](https://github.com/Fos4ity/sonix-ap80/releases)
page; you can also build everything yourself.

## Build it yourself

You need a Linux PC (or WSL on Windows) to build. Allow an hour or two the first
time, most of it is the compiler building itself.

**0. Install Rockbox first.** Follow the official
[Rockbox guide for the AP80 Pro Max](https://www.rockbox.org/wiki/HidizsPort). After
this you already have a boot menu with ROCKBOX, TOOLS and HIBY PLAYER.

**1. Build Sonix.**

```
git clone -b ap80 https://github.com/Fos4ity/sonix-ap80.git
cd sonix-ap80/sonix-player
make -j8 target
```

**2. Put it on the SD card.**

```
cd ..
./ap80/make_sdcard.sh
```

Copy the *contents* of `ap80/out/` to the root of the SD card. You get `sonix.sh`
and a `sonix` folder there.

**3. Try it, without flashing anything.** In the boot menu choose
**TOOLS > Run script > sonix.sh**. Sonix starts. If this is enough for you, stop here.

**4. Optional: add SONIX to the boot menu.** This is the only step that writes to the
player's firmware. Read [ap80/BUILD.md](ap80/BUILD.md), it is short:

```
# build the boot menu from Rockbox + our patch   -> bootloader.ap80max
# then put it into YOUR firmware file:
./ap80/make_upt.sh ap80max.upt bootloader.ap80max
```

Put the resulting file on the SD card as `ap80max.upt` and install it in HiBy OS:
*System Settings > Firmware Update > via SD Card*.

Going back is the same as for the ready-made files, see [Going back](#going-back).
Everything here is provided **as is, with no warranty**, as the GPL says.

## What is in this repository

| Where | What |
|---|---|
| `sonix-player/` | Sonix Player source with the AP80 changes (one commit per feature on the `ap80` branch) |
| `ap80/bootloader/` | Patch for the Rockbox boot menu, and a script to try a build without flashing |
| `ap80/make_upt.sh` | Puts the boot menu into a firmware file you supply |
| `ap80/make_sdcard.sh` | Collects everything that goes on the SD card |
| `ap80/sdcard/` | `sonix.sh` and the extra resources: fonts, icon packs, skins |
| `ap80/tools/` | Scripts that generated the Not a Thing icon tiles and the Doto font variant |
| `docs/`, `tools/`, `screenshots/`, `scripts/` | Notes, host tests and pictures that came with the merged Sonix forks (Audiobookshelf, auto sleep timer) and upstream's language check |
| `ap80/BUILD.md` | Build details |

Want the changes against upstream Sonix? This branch is based on upstream Sonix 1.3.3
(commit `c54f8e4`): `git diff c54f8e4 ap80 -- sonix-player` gives you all of them as
one patch, and `git log --no-merges c54f8e4..ap80` lists the commits one by one.

## Online services and your privacy

Sonix works offline. Some features use the internet when you use them, and only
over Wi-Fi:

| Feature | Service | What is sent |
|---|---|---|
| Discover | [Deezer](https://www.deezer.com) public API (`api.deezer.com`), no account | the names of up to 8 of your most played artists, or the artist playing, to find similar artists; artist pictures are loaded from Deezer; only when you open Discover |
| Find tags online | [MusicBrainz](https://musicbrainz.org) | the album and artist name you look up |
| Download lyrics | [LRCLIB](https://lrclib.net), [NetEase Cloud Music](https://music.163.com) and YouTube Music | the title and artist of the track |
| Album covers in Find tags online | [Cover Art Archive](https://coverartarchive.org) | the MusicBrainz ID of the album you look up |
| YouTube Music, Tidal, Qobuz, Navidrome, Audiobookshelf, podcasts | the service you use | your searches and what you play there |
| Scrobbling | Last.fm or ListenBrainz, only if you sign in | what you listen to |
| Updates | GitHub | a check for a new release of this repository |
| Automatic time zone | ip-api.com / geojs.io | only the request (like any web request, it shows your IP address) |

Listening statistics, ratings and your library stay on the card.

## Credits: what we borrowed and from whom

This fork stands on other people's work. Thank you.

| What | From | Author(s) | Licence |
|---|---|---|---|
| The player itself | [Sonix Player](https://github.com/Tartarus6/sonix-player) | Tartarus6, started by Jepl4r / M4ttia | GPL v3 |
| Boot menu | Rockbox, [`bootloader/hibyos_linux.c`](https://github.com/Rockbox/rockbox/blob/master/bootloader/hibyos_linux.c) | Amaury Pouly, Marcin Bukat, Roman Stolyarov, Solomon Peachy | GPL v2 or later |
| AP80 Pro Max port of Rockbox | [Rockbox HidizsPort](https://www.rockbox.org/wiki/HidizsPort) | the Rockbox team | GPL v2 or later |
| Firmware repacking script | Rockbox, [`tools/r1_patcher/r1_patcher.sh`](https://github.com/Rockbox/rockbox/blob/master/tools/r1_patcher/r1_patcher.sh) | the Rockbox team | GPL v2 or later |
| Bass enhancement (PBE) | Rockbox, [`lib/rbcodec/dsp/pbe.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/pbe.c) | Chiwen Chang | GPL v2 or later |
| Auditory fatigue reduction | Rockbox, [`lib/rbcodec/dsp/afr.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/afr.c) | Chiwen Chang | GPL v2 or later |
| Haas surround | Rockbox, [`lib/rbcodec/dsp/surround.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/surround.c) | Chiwen Chang | GPL v2 or later |
| Bass / treble | Rockbox, [`lib/rbcodec/dsp/tone_controls.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/tone_controls.c) | Thom Johansen, Michael Sevakis | GPL v2 or later |
| Compiler toolchain | Rockbox, `rockboxdev.sh` (already used by Sonix) | the Rockbox team | GPL v2 or later |
| Crossfade, A-Z index, hold-to-seek, stop after track, hidden Wi-Fi, browser memory, lock screen date, duplicate prompt, MSEB fix, Navidrome / Subsonic | [CookieCaptainD/sonix-player](https://github.com/CookieCaptainD/sonix-player) | CookieCaptainD | GPL v3 |
| Theme presets, accent hue and saturation, wallpapers, player and menu style pages | [SonixOS HUE](https://github.com/Xkalin1990/SonixOS-HUE) | Xkalin1990 | GPL v3 |
| Audiobookshelf | [Sonix Audiobooks](https://github.com/yetisoldier/sonix-audiobooks) | yetisoldier | GPL v3 |
| Equaliser and PEQ in USB DAC mode, auto power-off after 12 / 24 / 48 hours | Sonix Player pull requests 141 and 167 | CookieCaptainD | GPL v3 |
| Glass Now Playing screen and glass control centre (fitted here to the AP80's screen and turned into a skin) | Sonix Player pull requests 159 and 160 | David Charles | GPL v3 |
| Album grid | [jgancedo/sonix-player](https://github.com/jgancedo/sonix-player) (`feature/album-grid`) | Jaime Gancedo | GPL v3 |
| Playlists from the card's Playlists folder | [cbec-dev/sonix-player](https://github.com/cbec-dev/sonix-player) (`sd-playlists`) | cbec-dev | GPL v3 |
| Last.fm QR sign-in, auto sleep timer | [CookieCaptainD/sonix-player](https://github.com/CookieCaptainD/sonix-player) (`feat/lastfm-token-auth`, `feat/issue-41-auto-sleep`) | CookieCaptainD | GPL v3 |
| Lyrics text size and per-track timing (idea, table, offset handling; rewritten here) | [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) | mr-f0xx | GPL v3 |
| YouTube Music: playback starts from a prebuffer while the rest downloads, tracks no longer cut short or skipped, Opus early-stop fix, Start mix and official playlist search | [trianayulianto/sonix-ap80](https://github.com/trianayulianto/sonix-ap80) (fork of this port) | Triana Yulianto | GPL v3 |
| YouTube Music: recovering from requests YouTube turns away (repeat on a new connection, a visitor id per client that is replaced when refused) | [MetrolistGroup/innertubex](https://github.com/MetrolistGroup/innertubex), [MorpheApp/morphe-patches](https://github.com/MorpheApp/morphe-patches) | Metrolist and Morphe contributors | GPL v3 |
| Search inside album and artist lists, natural sort ("Track 2" before "Track 10"), standby time on a slider (1 to 720 minutes) | [CookieCaptainD/sonix-player](https://github.com/CookieCaptainD/sonix-player) (`feat/search-filter-clean`, `feat/natural-sort-keys`, `fix/standby-custom-time-rebased`) | CookieCaptainD | GPL v3 |
| Screensaver spectrum visualizer (Neon and LED), larger volume key step | [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) | mr-f0xx | GPL v3 |
| Listening statistics (time and plays per week, month, year and all time, a chart by day, a calendar of the year, top artists, albums and tracks), fitted here to the AP80's screen | [hkhrithik007/Rage-os](https://github.com/hkhrithik007/Rage-os) (Sonix fork for the HiBy R1) | Hrithik Sharma (hkhrithik007) | GPL v3 |
| Audio quality details under the title, pull to check for new music | Sonix Player pull request 176 and the pull-to-check change | Ruben | GPL v3 |
| Norwegian keyboard | Sonix Player pull request 107 | davralin | GPL v3 |
| More custom tags read from .m4a/.m4b files | Sonix Player | Berlioz Ubiquitus | GPL v3 |
| Last.fm sign-in fixes | Sonix Player | Tartarus6, CookieCaptainD | GPL v3 |
| Series part tag for books, xorshift64* shuffle, shorter Ukrainian power-menu labels (from Sonix 1.3.4) | Sonix Player pull requests 78, 191 and 140 | ShawnTheBeachy, endgame47 (Marc Aarts), CookieCaptainD | GPL v3 |
| Similar artists, artist pictures and fan counts for Discover | [Deezer](https://developers.deezer.com) public API | Deezer | data from the service, no code |
| Album and track data for Find tags online | [MusicBrainz](https://musicbrainz.org) | the MusicBrainz community | CC0 data |
| Downloaded lyrics | [LRCLIB](https://lrclib.net) (already used by Sonix) | the LRCLIB community | data from the service |
| MP3 chapter count fix | Sonix Player pull request 114 | Ed Johnson-Williams | GPL v3 |
| USB-C headphones keep the sound after Bluetooth disconnects | Sonix Player pull request 201 | prasenjit-mitra | GPL v3 |
| USB card sharing for a card inserted after start-up, ES9219 filter names from the datasheet | [Jaegerwood/sonix-ap80](https://github.com/Jaegerwood/sonix-ap80) (fork of this port) | Rob Rogers (Jaegerwood) | GPL v3 |
| SD card check and repair (FAT32 and exFAT lost space), level meter, dials and spectrum on Now Playing | [Ribbon UI](https://github.com/Drane22/Ribbon-UI) (Sonix fork) | Drane22 | GPL v3 |
| Bluetooth: car reconnect, stalled stream recovery | [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) | mr-f0xx | GPL v3 |
| Bluetooth: no skipped or cut-off songs on quick track changes | [edlf/sonix-player](https://github.com/edlf/sonix-player) | edlf | GPL v3 |
| Album covers | [Cover Art Archive](https://coverartarchive.org) | the Internet Archive and MusicBrainz communities | covers from the service |
| More downloaded lyrics | NetEase Cloud Music, YouTube Music | their services | data from the service |
| Playlist import without the 24 entry limit | Sonix Player pull request 214 | Mohamed Junaid Chaudhry | GPL v3 |
| Power menu wakes a dark screen | Sonix Player pull request 220 | Jerome Santini | GPL v3 |
| Clean handoff between sources on a USB DAC | Sonix Player pull request 222 | Ed Johnson-Williams | GPL v3 |
| Volume control of USB DACs | [edlf/sonix-player](https://github.com/edlf/sonix-player) | edlf | GPL v3 |
| Bilingual lyrics light up both lines, status bar clock repaint | Sonix Player fork | Ruben | GPL v3 |
| DLNA start-up fixes, volume stored in `.m4a` files, idea of the power sound | [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) | mr-f0xx | GPL v3 |
| YouTube Music: interrupted downloads are fetched again; turning Developer options off | [trianayulianto/sonix-ap80](https://github.com/trianayulianto/sonix-ap80) (fork of this port) | Triana Yulianto | GPL v3 |
| Folders on the card as playlists | jomarin-tech's Sonix fork | jomarin-tech | GPL v3 |
| `.m4b` files that showed 0:00 | [chrsgrhm/sonix-player](https://github.com/chrsgrhm/sonix-player) | Chris Graham | GPL v3 |
| Target curves for AutoEq (Diamond β, HiFiEndgame, PEQdB Ultra and the others in the list) | [PEQdB](https://peqdb.com/) studio; the curves' own authors are named there (Diamond: S. Chala, *An Optimized Headphone Target Response Curve*) | PEQdB and the authors of each curve | curve values only, as differences from AutoEq's target |
| AutoEq targets the differences are taken from | [AutoEq](https://github.com/jaakkopasanen/AutoEq) `targets/` | Jaakko Pasanen | curve values only |
| Headphone corrections | [AutoEq](https://github.com/jaakkopasanen/AutoEq) (already used by Sonix) | Jaakko Pasanen | MIT |
| Screen wakes when the power key goes down, Now Playing without the back arrow, star ratings with a by-rating order, screenshot keys only with the screen on (ideas; written anew here for Sonix) | [Compas player](https://github.com/Starnished66/compas-player) | Starnished66 and the Compas contributors | GPL v3 |
| Skin file format and 21 skins | [Compas player](https://github.com/Starnished66/compas-player) | Starnished66 and the Compas contributors | GPL v3 (format and `.theme` files, no code taken; see `themes/CREDITS.txt`) |
| Icons | [Lucide](https://lucide.dev), [Phosphor](https://phosphoricons.com), [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons) (Mosaic pack) | their contributors | ISC, MIT, MIT |
| SonixOS start screen (logo mark and word) | [Sonix Player](https://github.com/Tartarus6/sonix-player) boot logo | the Sonix authors | GPL v3 |
| Fonts | Inter, Lexend, Nunito, Noto Sans, Source Sans 3, Atkinson Hyperlegible, Comfortaa, JetBrains Mono, Merriweather, Oswald, Quicksand, Space Grotesk, Doto; Open Sans (Mosaic font) | their designers | SIL OFL 1.1; Open Sans: Apache 2.0 (licence file next to each font) |

The Rockbox effects were rewritten from fixed point to floating point to fit Sonix's
audio path; the original copyright notices are kept in
[`sonix-player/src/system/audio/pbe.c`](sonix-player/src/system/audio/pbe.c).

Not affiliated with Hidizs, HiBy, Rockbox, Google or the Sonix authors.
All product names belong to their owners.

## Support

If this port is useful to you, you can
[buy me a coffee](https://buymeacoffee.com/Fos4). It is entirely optional.

The player itself is the work of the Sonix authors. If you like Sonix, please
support them too: [Ko-fi of the original author](https://ko-fi.com/m4ttia59438),
and see the [upstream project](https://github.com/Tartarus6/sonix-player).

## Licence

GPL v3, the same as Sonix Player, see [LICENSE](LICENSE). The parts taken from
Rockbox are GPL v2 *or later*, which allows using them under v3. The boot menu
patch and `ap80/make_upt.sh` stay GPL v2 or later, like the Rockbox files they change.
