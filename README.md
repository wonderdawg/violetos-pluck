# Pluck • You Are My Sunshine

Native C AArch64 VioletOS app. Tap play on the opening screen or choose C, F or G to zoom in. The dots show which finger to use (1 index, 2 middle, 3 ring). The eye toggles the hand. Strum across the strings or tap just one. The waveform plays the current chord. The arrow moves to the next chord, then to the song after G. In the song, swipe down once per beat to advance at your pace. Play starts the automatic accompaniment, pause stops on the current chord, and the arrow skips to the next bar. Tap a chord letter to study that chord again. The lesson teaches accompaniment without vocals or melody.

The default pose lets the instrument hover. Drag the uke to move, drag outside it to orbit, pinch and twist to zoom and turn, and double-tap the background to reset. Option-drag in the Mac emulator simulates a pinch.

## Building and testing

Run `sh build.sh` on a Mac with Violet Agent installed. VIOLET_RESOURCES can point to an alternate Contents/Resources. The output pluck is a standalone, static PIE with the VMF1 trailer for audio output. It needs no network or microphone access. The prebuilt mesh and glyphs are included.

Run `clang -O2 -std=gnu11 -fsanitize=address,undefined lesson_test.c -o lesson_test && ./lesson_test` for the lesson flow, finger positions and strum logic. Repeat with checks.c for gestures. Run sh testaudio.sh to check all 12 string pitches and create Pluck-chords.wav from the same note synthesizer. This needs Python 3, NumPy and Clang. The chord audio sample is an offline mix, not a recording of the speaker.

## References and assets

- Beginner arrangement in C based on [My First Ukulele](https://myfirstukulele.com/you-are-my-sunshine-ukulele-chords/) and [Live Ukulele](https://liveukulele.com/tabs/you-are-my-sunshine-ukulele-tab/). We use G major for the dominant. Two slow beats per teaching bar.
- Fingering references at [UkuTabs C](https://ukutabs.com/ukulele-chords-diagrams/c/), [F](https://ukutabs.com/ukulele-chords-diagrams/f/), [G](https://ukutabs.com/ukulele-chords-diagrams/g/).
- Original ukulele mesh from the Pluck design study. Poly Haven CC0 Rosewood Veneer1 and Wood Table 001.
- The left hand mesh comes from [WebXR Input Profiles assets 1.0.20](https://cdn.jsdelivr.net/npm/@webxr-input-profiles/assets@1.0.20/dist/profiles/generic-hand/left.glb) under the included MIT license (WebXR-LICENSE).
- DM Sans and Fraunces glyphs under the included OFL licenses.

## Installation

Find Pluck in the VioletOS app store or get the AArch64 ELF from [Releases](https://github.com/wonderdawg/violetos-pluck/releases). This repository contains the native app. The web gallery uses a browser adaptation.
