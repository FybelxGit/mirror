# Mirror

Hear why another song sounds better than yours. Mirror plays a reference exactly as loud as your mix and tells you in words what is
different. One button then builds a master chain that brings your mix there. VST3, CLAP and Audio Unit (macOS).

![Mirror](docs/mirror.jpg)
![The chain](docs/chain.jpg)
![Nearly alike](docs/alike.jpg)
![Start](docs/start.jpg)

## How it works
Put Mirror last on the master.

1. **Drop in a song you love** (WAV, AIFF, FLAC, MP3, OGG), anywhere on the window, or choose one at the top. Mirror finds its loudest
   half minute, mostly the chorus. Drag the marked part or its ends to compare another one; double-click takes the whole song.
2. **Play your mix.** The left lens is your mix, the right one the reference. Light grows out of a rim where that side has more: bass at
   the bottom, highs at the top. The rims are frequency scales. The more alike the two are, the closer the lenses stand, until they are one.
3. **Read the sentence.** "Your bass is 3 dB louder." Below it is what comes next, on the right the six bands and how much is alike.
4. **Tap a lens to hear it**, or fade between the two. The reference runs in time with your song and stops with it.
5. **Equally loud** turns the louder side down, so that you judge the sound and not the level. A click switches it off.
6. **Last 10 seconds** follows what you do; **Whole song** adds up everything since *Measure anew*.

## The master chain
Play the loudest part of your finished mix for ten seconds or more and press **Match my mix**. Mirror tries five tools of its own on what
it has heard, listens to the result, corrects them, and does so nine times. That takes a few seconds. The lenses then move together.

| Tool | What it does |
|---|---|
| **EQ** | eleven bands, bends the tonal balance towards the reference |
| **Glue** | slow compressor, only when your mix is livelier than the reference |
| **Warmth** | soft saturation, for density before the limiter |
| **Width** | opens or narrows the sides above 130 Hz; the bass stays as it is |
| **Loudness** | gain into a true-peak limiter with a ceiling of -1 dBTP, up to the loudness of the reference |

- Every tool has an amount from 0 to 150 %. Click a name to switch the tool off, double-click a slider for 100 %, hold Shift to be exact.
  The slider on the left moves the whole chain. All of them can be automated.
- **Turn off** lets you hear the mix without the chain, **Compare** goes back to the big picture, **Build anew** listens again.
- When the limiter would have to take away more than about 6 dB, Mirror stops there and stays quieter than the reference.
- It matches tone, density, width and loudness. It does not repair a mix: a voice that is too quiet stays too quiet.
- The chain uses only what is built in. Other plug-ins are not loaded.

Good to know
- **A bounce is your mix, with the chain when it is on**, whatever you are listening to. The reference and the level match are never in
  it, and with the chain off it is your mix bit for bit. Only when a host renders in real time does it stay as heard; set it to *Mix* and
  *Own loudness* then.
- Loudness follows ITU-R BS.1770 (LUFS); both sides are compared by their loudest ten seconds.
- The bands show the tonal balance: what is left when the overall level is taken away. *Percent alike* is Mirror's own measure of
  balance, width and punch, and no mark for quality.
- References are copied to `Documents/Mirror/References`, so that a project finds them again. The first 15 minutes of a file are used.
- About 2 ms of latency, always the same and reported to the host.
- The picture needs OpenGL 3.2. It is drawn at the full resolution of the screen (up to 2880 pixels) and lowers resolution and fibres by
  itself when the graphics card cannot keep up. Without one, a plain drawing takes its place.

## Install
| System | File |
|---|---|
| Windows 10/11 (64-bit) | `Mirror-x.y.z-Windows-Setup.exe` |
| macOS (Apple and Intel) | `Mirror-x.y.z-macOS.pkg` |
| Linux | `Mirror-x.y.z-Linux.tar.gz`, then `./install.sh` |

The installers come out of the *Actions* tab of this repository (open the latest run, *Artifacts*). They are not signed. Windows shows
"Windows protected your PC": *More info*, then *Run anyway*. macOS: *System Settings, Privacy & Security, Open Anyway*.

FL Studio: *Options, Manage plugins, Find installed plugins*; Mirror is then listed with the effects.

## Build
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Mirror_VST3 Mirror_CLAP
```
| Tool | Use |
|---|---|
| `mirror_sound_test` | checks loudness, bands, loop, level match, the bounce and the chain |
| `mirror_host_test`, `mirror_clap_test` | load the plug-ins like a DAW |
| `mirror_film` | `test`: uses the window like a person; `film`: the preview |
| `installer/windows/build_on_linux.sh` | cross-builds the Windows installer on Linux |

Licence: AGPL-3.0, see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
