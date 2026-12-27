# What changed in each version

Sonix for the Hidizs AP80 Pro Max, newest version first. Downloads are on the
[Releases](https://github.com/Fos4ity/sonix-ap80/releases) page. Every update keeps
your sign-ins, keys and settings.

## 2.1.3

| Cards | Large | Dots |
|:---:|:---:|:---:|
| ![Clock screensaver, Cards style](ap80/screenshots/clock-cards.png) | ![Clock screensaver, Large style](ap80/screenshots/clock-large.png) | ![Clock screensaver, Dots style](ap80/screenshots/clock-dots.png) |

- **YouTube Music plays more reliably.** YouTube sometimes turns a request away,
  and the player then showed *YouTube is refusing playback right now*. Sonix now
  asks again at once in a way YouTube accepts, picks up a download that was cut
  off, and starts songs faster. YouTube can still refuse now and then.
- **Fix: seeking in YouTube Music** works while the song is still downloading,
  instead of jumping back to where it was playing.
- **Fix: crossfade** goes on into the next song without the short pause after
  the overlap.
- **Volume at startup.** Start with the last used volume or always with a level
  you set. Tap the gear on the Music page, then *Volume*.
- **Clock screensaver** in three styles: Cards, Large and Dots, with the date
  and the song that is playing. *Settings > Screen > Screensaver.*
- **Single tracks.** A new tile on the Music page lists the songs that have no
  album tag.
- **Folders as playlists.** Each folder you put inside `Playlists` (or
  `Music/Playlists`) on the card shows on the Playlists page, under *Folders on
  your card*.
- **Power sound.** An optional short sound when the player is switched on and
  off: Soft, Bell or Retro. *Settings > Power > Power sound*; off by default.
- **Lists** stay where you were when you open them again, instead of jumping to
  the top, and the A-Z bar in the cover grid can be turned off.
- **USB DACs and USB-C headphones**: the volume acts on the right control of the
  DAC, and switching between music, AirPlay and other sources is cleaner.
- **DLNA**: the player shows up in phone apps more reliably.
- **Smaller fixes:** playlist import is no longer limited to 24 playlists;
  bilingual lyrics light up both lines; the power menu wakes a dark screen;
  Sonix's own game sounds no longer appear among your music; `.m4a` files that
  carry their own volume play at the right level; Developer options can be
  turned off again.

Many of these come from upstream Sonix contributors and other Sonix forks (see
Credits). Your sign-ins, keys and settings are kept by the update.

## 2.1.2

- **SD card check.** *Settings > System > SD card* shows used and free space,
  the file system and whether the card was removed safely. *Check card* finds
  space lost after a power cut or a hard reset and frees it (music stops for
  about a minute; the repair needs 20 % battery or the charger). Errors the
  player cannot fix are left alone, with a hint to check the card on a computer.
- **Level meter** on Now Playing: bars, two dials or a 10-band spectrum under
  the cover. *Settings > Music > Player style > Level meter.*
- **Bluetooth fixes.** A paired car system is reconnected by itself, a stalled
  Bluetooth stream is restarted, and quick track changes over Bluetooth no
  longer skip or cut off the start of the song.
- **Fix: plugging in a USB cable could crash the player and damage the card.**
  The player now asks *Share the card?* each time and never hands the card to
  the computer while Sonix still uses it.
- **Album covers online.** *Find tags online* also shows the cover from the
  Cover Art Archive: *Apply* takes tags and cover, *Cover only* just the cover.
  It is saved as `cover.jpg` in the album folder (an old one is kept as
  `cover.old.jpg`).
- **More lyrics.** The lyrics search also asks NetEase Cloud Music and YouTube
  Music, shows where each result comes from, and lets you edit the title and
  artist and search again.
- **Power-off timer.** *Settings > Power > Power-off timer* switches the player
  off after 15 minutes to 3 hours, even while music plays. Auto power-off when
  idle has its own control-centre button.
- **Top genres** in Listening statistics.

The card check, level meter and spectrum come from Ribbon UI, and the
Bluetooth fixes from the edlf and mr-f0xx Sonix forks (see Credits). Your
sign-ins, keys and settings are kept by the update.

## 2.1.1

- **Fix: music no longer jumps back on its own with a wired headset remote.**
  Holding a remote button now seeks until you let go, and a hold that never
  ends (for example when the plug is pulled mid-press) is dropped instead of
  moving the music back by 20 seconds.
- **Fix: MP3 audiobooks with several chapters** get the right chapter start
  times (from upstream Sonix).
- **Fix: USB-C headphones keep the sound** when Bluetooth headphones disconnect,
  instead of the sound moving to the empty 3.5 mm jack (from upstream Sonix).
- **USB card sharing** is offered to a computer also when the card was put in
  after the player was switched on.
- **DAC filter names** now match the ES9219 datasheet: *Linear phase, fast
  roll-off* (factory) and *Hybrid, fast roll-off*. Your saved choice stays.

The USB card sharing and filter name fixes come from the Jaegerwood fork of
this port (see Credits). Your sign-ins, keys and settings are kept by the update.

## 2.1

- **Listening statistics.** A *Statistics* tile on the Music page: listening time
  and plays for the week, month, year and all time, a chart by day, a calendar
  of the year, and your top artists, albums and tracks. Everything is counted on
  the player; nothing is sent anywhere.
- **Discover.** A *Discover* tile under *Streaming* suggests artists you do not
  have yet, picked from what you listen to most, or artists like the one playing.
  Tap one to play it on YouTube Music. No account is needed, only Wi-Fi. To find
  similar artists, Sonix sends the names of your most played artists to Deezer's
  public catalogue (see [Online services](README.md#online-services-and-your-privacy)).
- **Star ratings.** Rate a track from 1 to 5 stars from its menu (*Rate*). A new
  *Top rated* playlist lists tracks with 4 or 5 stars, *All tracks* can be
  sorted by rating, and stars can be shown in the lists (*Music > Library >
  Show ratings*, off by default). Favourites are now a heart.
- **Cover layout.** A new Now Playing layout where the album cover fills the
  screen. Double tap plays or pauses; swipe up for a small control bar with
  shuffle, repeat, lyrics and, for books, chapters. *Settings > Music > Player style.*
- **Every player in one list.** *Player style* now lists all players, grouped:
  the Sonix layouts, the turntable and cassette from Not a Thing, Mosaic, Glass
  and the Cover layout. They can be used with any theme. With *Whole skin* on,
  choosing Not a Thing, Mosaic or Glass also brings that skin's own player; with
  it off, the layout you picked yourself comes back.
- **Audiobooks.**
  - The `Audiobooks` folder is created on the card if it is missing, and an
    empty list says where books go.
  - Any album folder can be turned into a book: select albums and tap the book
    button, or use *Album as audiobook* in a track's menu. Books are then hidden
    from Albums, All tracks and shuffle (switch: *Hide books from Music*).
  - A chapter line in the player ("Chapter 3/12", tap for the list) with
    previous and next chapter buttons; hold the on-screen arrows or use the
    player's side buttons to change chapter.
  - Long book and chapter names scroll.
  - Fix: MP3 books with extra space after the tags now resume where you left
    them instead of at 0:00.
- **Check for new music** without a full rescan: the small button beside the
  magnifier on the Music page, or pull down on that page (switch on in *Music >
  Scan options*). New folders on the card are now scanned by default.
- **Audio quality under the title**, off by default: a quality icon, the format,
  and 24/96 or 320 kbps. *Music > Library > Audio quality.*
- **Tags online**: if MusicBrainz finds the wrong album, *Search differently*
  lets you type the album and artist yourself.
- **Smoother playback on the built-in DAC.** The start of a track is no longer
  cut off, the DAC keeps running between tracks, and gapless playback is on by
  default.
- **More reliable with a difficult card.** If the card comes up read-only at
  power-on, Sonix waits for it and keeps your library and statistics in view
  instead of showing an empty library; a message tells you when changes cannot
  be saved. Sharing the card with a computer over USB no longer crashes Sonix.
- **Smaller things**: the power key wakes the screen as soon as it is pressed;
  an option to hide the back arrow in Now Playing; *Restore defaults* on the
  Appearance and Player style pages; only the two DAC filters the AP80's ES9219
  really has; the Game Boy list is kept between visits; date and time wheels fit
  the screen; a Norwegian keyboard; an FPS counter in Developer options; lyrics
  search skips empty junk results.
- **From upstream Sonix**: audio quality details, pull to check for new music,
  Last.fm sign-in fixes, the Norwegian keyboard, more custom tags read from .m4a/.m4b files, and
  from Sonix 1.3.4 the series part tag for books, better shuffle and shorter
  Ukrainian power-menu labels.

The statistics come from the Rage-os fork, and the power key, back arrow and
star rating ideas from Compas player (see Credits). Your sign-ins, keys and
settings are kept by the update.

## 2.0.8

- **Original player layouts are back.** *Settings > Music > Player style*
  offers Waveform and Alternative again, next to Standard, Square, Carousel
  and Glass.
- **Multi-disc albums are one album.** Albums named like "Album (CD1)" and
  "Album (CD2)", or kept in CD01 / CD02 folders, now show as one album with a
  heading for each disc. Your library is re-sorted once by itself, no rescan.
- **Find tags online.** On an album page tap the magnifier in the corner, or
  choose *Find tags online* in a track's menu. Sonix searches MusicBrainz,
  shows the albums it found and the new titles, and *Apply* fixes them. The
  fixes are kept in Sonix's library (`sonix/tag_fixes.txt`), so your music
  files are never changed; *Original tags* at the top of the results undoes
  them. Needs Wi-Fi.
- **Filter field in the lists.** Albums, artists and the other library lists
  have a field at the top: type a few letters to keep only the matching rows.
- **Natural sort**: "Track 2" now comes before "Track 10".
- **Standby time on a slider**, from 1 minute to 12 hours, plus a *Custom*
  field. *Settings > Power.*
- **YouTube Music plays sooner and more reliably.** A track starts while the
  rest is still downloading, tracks are no longer cut short or skipped, and
  Opus tracks no longer stop early. New: *Start mix* on a song (a radio of
  similar songs), and search finds official playlists.
- **Screensaver visualizer.** With the album cover as the screensaver you can
  add a moving spectrum, Neon or LED. *Settings > Screen > Screensaver >
  Visualizer.*
- **Bigger volume steps**: one press of a volume key can now change the
  volume by up to 10 percent (*Volume steps*).
- **Fix**: on the Music tiles page, swiping on the bottom strip scrolls the
  page first and opens Cover Flow only at the end of the page.
- **Screenshots only with the screen on**, so keys pressed together in a
  pocket no longer save black pictures to the card.

The YouTube Music, list filter, natural sort, standby slider and visualizer
work comes from other Sonix forks, by Triana Yulianto, CookieCaptainD and
mr-f0xx (see Credits). Your sign-ins, keys and settings are kept by the update.

## 2.0.7

- **36 ready-made accent colours.** *Settings > Appearance > Accent colour*
  now has a **More colours** button under the six circles. It opens 30 more
  colours (pinks, purples, blues, greens, yellows, oranges, earth tones and
  neutrals), so you can pick one with a single tap. The hue and saturation
  sliders are still there for any other colour.
- The Glass, Mosaic and Not a Thing skins have their own accent colour. While
  one of them is on, the accent colour card is faded and a short note says why.

## 2.0.6

- **Fix**: on the glass player and the glass control centre, a radio station
  that sends no track title showed the text "radio_title". It now reads
  "Radio", in your language.

## 2.0.5

- **Fix: USB DAC mode stayed silent with a Windows computer.** The player
  showed up as a sound output, but its page kept waiting for the computer and
  nothing played. It plays now.
- **Fix: every track listed twice, and "next" stopping the music.** This could
  happen after the SD card was taken away from Sonix and given back while it
  was running (for example around USB DAC mode). It no longer happens, and a
  library that already has the doubles repairs itself the first time the
  update starts. Favourites, play counts and the queue are kept.
- **Fix: audiobooks and podcasts** no longer crossfade like music, and the
  "Local book: not linked" label no longer sits over the cover.
- **Equaliser in USB DAC mode.** A switch on the USB DAC page applies the
  equaliser, PEQ and MSEB to what the computer plays, with buttons that open
  the equaliser and the PEQ. Not for DSD.
- **Auto power-off after 12, 24 or 48 hours**, next to the shorter times.
  *Settings > Power.*
- **Glass and Glass Light, two new skins.** Worn as a whole skin they bring a
  frosted glass Now Playing screen, a glass menu with thin line icons on a
  soft colour backdrop, and a glass control centre that shows all 16 buttons
  at once. Each of the three can be switched off in *Settings > Appearance >
  Whole skin options.*
- **Glass player with any skin.** *Settings > Music > Player style* has a
  fourth layout, Glass, that works with every theme.

## 2.0.4

- **Fix**: the previous and next buttons were the wrong way round. The
  button by the LED is now next (hold to fast-forward) and the one under the
  volume wheel is previous (hold to rewind). If you had already swapped them
  yourself in *Settings > Buttons*, your setting is kept as it is.
- **Easier screenshots**: hold previous + next together. Volume up + power
  still works too. Screenshots must be turned on in *Settings > Buttons*.

## 2.0.3

- **Fix**: the time bar on the playing screen could get stuck at 0:00, or
  keep jumping back towards 0:00 while the music played on, until Sonix was
  restarted. It happened when the player missed the moment a seek button on
  a headphone cable remote was let go.

## 2.0.2

- **Fix**: the control centre showed an extra button for an unfinished
  feature, which pushed the other buttons out of their places.

## 2.0.1

- **Game Boy Color games** no longer have gaps in the sound.
- **Game Boy grid filter** is thin and even on the 360-pixel screen.
- **Cover grid for artists too.** *Settings > Music > Library > Cover grid*
  is now one choice: Off, Albums, Artists or Both, with the number of covers
  per line below it.
- **Rockbox DSP: Restore default settings** at the bottom of the page puts
  every slider back where it started.

## 2.0

| Mosaic, text look | Mosaic, tiles | Not a Thing turntable | Dotted control centre |
|:---:|:---:|:---:|:---:|
| ![Mosaic skin, text look: the menu as large words](ap80/screenshots/mosaic-text-look.png) | ![Mosaic skin with flat square tiles](ap80/screenshots/mosaic-tiles.png) | ![Not a Thing skin, turntable player](ap80/screenshots/turntable.png) | ![Not a Thing skin, dotted control centre](ap80/screenshots/dotted-control-centre.png) |

- **Mosaic, a new skin of our own.** Black (or white in Mosaic Light), flat
  square colour tiles, its own icon pack and font. Worn as a whole skin it also
  offers a **text look**: the menus become large thin words with the page's
  items in a line under each, rows lose their cards, albums show as a grid with
  a letter tile before each letter, and the player gets a layer of controls you
  pull up from the bottom. *Settings > Appearance > Whole skin options.*
- **Not a Thing: three players and a dotted control centre.** The skin's Now
  Playing page can be the usual one, a **turntable** whose record turns with the
  music, or a **cassette** with turning reels. The control centre can be drawn
  in dots to match the skin's dot font. *Settings > Appearance > Whole skin
  options.*
- **Whole skin options** on a page of their own, and putting a whole skin on is
  quicker: one repaint instead of several.
- **Smooth animations.** Pages glide in and out, and the cover comes forward when
  you pause. Drawing on the AP80 is faster in general: the screen is now sent to
  the panel on its own thread, so motion and touch no longer wait for it.
  *Settings > Appearance > Smooth animations* (on by default).
- **Lyrics work the same on every Now Playing page**: the usual player, the text
  look and the turntable and cassette. Every line follows the *Aa* text size,
  tapping a synced line jumps there, other lyrics can be searched for, and a
  track without lyrics offers to download them.
- **Energy Saver.** Turns Wi-Fi and Bluetooth off while nothing uses them; sound
  is unchanged. *Settings > Power*, or a button you can add to the control centre.
- **Game Boy emulator (Gearboy)** fills the AP80's 360-pixel screen, finds games
  and boot ROMs anywhere on the card, and plays zipped ROMs.
- **SonixOS start screen**, a new start screen style with the Sonix logo, and the
  start screen no longer flickers.
- **Shorter notes** under the settings in all 14 languages, and no settings that
  appeared on two pages.
- **Fixes**: *Boot straight into Sonix* no longer gets stuck greyed out, and it
  waits while the computer has the card over USB; the text look's long names
  scroll instead of being cut off.

## 1.9

- **Last.fm, with a guide on the player.** A Last.fm tile on the *Streaming*
  page. Without keys it opens a step-by-step guide made for the 360x640 screen:
  a QR code to Last.fm's API page, what to fill in, and a screen to type the
  API key and shared secret on the player. Last.fm starts at once and asks you
  to sign in. The keys are your own and stay on your card. If you would rather
  type them on a computer, copy `streaming-keys.ini.example` in
  `sonix/resource/components` to `streaming-keys.ini` and fill it in.
- **From upstream Sonix 1.3.3**: the length of every track in the library lists
  (shown after the next full scan), Norwegian and Ukrainian (with a Ukrainian
  keyboard), and a Hebrew font.
- **Boot menu**: Sonix and Rockbox no longer go missing from the menu after a
  cold power-on with a slow SD card. The menu shows at once and adds them as
  soon as the card is ready.

Also in 1.9, more from other Sonix forks (see Credits):

- **Album grid.** Albums, artists and playlists as a grid of covers, two, three
  or four to a line. *Settings > Music > Library > Cover grid* (since 2.0.1).

  | Two to a line | Three to a line |
  |:---:|:---:|
  | ![Album grid, two covers to a line](ap80/screenshots/album-grid-2.png) | ![Album grid, three covers to a line](ap80/screenshots/album-grid-3.png) |

- **Playlists from the card.** Use the `.m3u` files in the `Playlists` folder on
  the card as your playlists, read only. *Music > gear icon > Library.*
- **Last.fm sign-in with a QR code.** No password typed on the player: scan the
  code with your phone, allow access on Last.fm and press Done.
- **Lyrics: text size and timing.** The *Aa* button on the lyrics page makes the
  words larger or smaller, and moves synced lyrics 0.1 or 0.5 s sooner or later
  for the track playing; the correction is remembered for that track.
- **Auto sleep timer.** Between two times of your choice (at night, say) the
  sleep timer starts by itself. *Settings > Auto sleep timer.*
- **Whole skin.** A switch under the theme row in *Settings > Appearance*. On, a
  theme changes the whole look: colours, font and icons. Not a Thing gets its own
  font and icons, the Sonix themes bring back the original Sonix look. Off, a
  theme only changes the colours. On a theme that has colours only (the colour
  themes and most skins) the switch is greyed out. It replaces the old
  preset switch for that skin.
- **Fix**: `.m4b` audiobooks from some programs showed 0:00 and did not play.

## 1.8

- **Straight into Sonix.** *Settings > System > Boot straight into Sonix* skips
  the boot menu; hold any button other than Power at start to get the menu back.
  Needs the boot menu from this release.
- **Qobuz and Tidal without a keys file.** Sonix reads the application keys from
  the stock player on your own device each time it starts; nothing is shipped
  and nothing is written to the card. Playback needs a subscription with the
  service, as everywhere.
- **Eighteen more AutoEQ targets** from PEQdB, picked from a list, and a
  **bit-perfect button** for the control centre.
- **Faster start.** An icon pack is decoded once and kept on the card, and the
  on-screen keyboards are built when first opened instead of all at startup.
- **Boot menu**: HiBy OS no longer hangs on a frozen picture when it is chosen
  after a long wait in the menu; the menu restarts the player into it instead.

## 1.7

- **Rearrange the tiles.** Hold a tile for half a second and carry it to a new
  place, on the main menu, More, Wireless, Streaming, Audiobooks and Music. The
  order is remembered.
- **Appearance, tidied up.** Four groups: theme and colours, font and icons,
  interface, wallpaper and start screen. Colour themes and skins are one list
  now, stepped through with the arrows on the theme card or picked from
  *Theme selector*. Settings that used to be on two pages are on one.
- **Rockbox DSP in the control centre.** An optional button: tap switches the
  effects on and off, hold opens their page. *Settings > Control centre* is
  where buttons are added and removed, with a double tap on a row.
- **Icon packs filled in.** Every pack now covers every icon it should (the
  metronome in Not a Thing, the Navidrome tile everywhere), and *Monochrome menu
  icons* draws properly with every pack.
- **Fixes**: the Streaming page scrolls, so its seventh tile (Navidrome) can be
  reached, and the clock no longer shows twice after its position is changed.

## 1.6

Taken from other Sonix forks (see [Credits](README.md#credits-what-we-borrowed-and-from-whom)).

- **ListenBrainz scrobbling** (from upstream Sonix). Last.fm stays available here
  for anyone with their own keys (see 1.9 for the guide on the player).
- **True crossfade** between tracks, up to 12 seconds. *Music > Crossfade and gapless.*
- **Colour themes, any accent colour and wallpapers** from SonixOS HUE: ready-made
  palettes, hue and saturation sliders, a wallpaper from the card, and pages for how
  the player and the menus are drawn (layouts, cover double-tap, card style).
  *Appearance.* The skins, fonts and icon packs above are all still there.
- **Audiobookshelf**: browse your server, download books to the card, progress
  synced back. **Navidrome / Subsonic**: browse, stream, playlists and an offline
  cache. Both under *Streaming*; both keep their sign-in on the card.
- **Smaller things**: A-Z index in long lists, hold a button to seek, stop after the
  current track, hidden Wi-Fi networks, the browser remembers its folder, the date
  on the lock screen, a question before adding a track to a playlist twice, and a
  fix for clipping in MSEB's extended bass.
