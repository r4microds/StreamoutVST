# StreamOutVST

A small 64-bit VST3 effect for Windows that lets you stream your **ASIO LOW LATENCY** Ableton Live setup **to Discord** without any extra software, virtual cables or loopback routing.
Put it on your master track. Your audio passes through for you while producing untouched, while a copy is played to a normal Windows audio device. Discord's screen share can then capture that audio from the Ableton window.

## Why this exists

Ableton talks to an audio interface through ASIO for low latency, which bypasses the Windows audio mixer. Discord can only capture audio that goes through Windows, so it hears nothing from Live.

The usual setup (virtual audio cables, ReaStream's plugin into OBS, lots of configuring, trouble shooting, interface loopback) mean extra software and a lot of annoyances configuring and testing. Interface loopback also tends to capture your friends' voices from the chat and repeat them back at them.

StreamOutVST skips all that and makes it simple:

```
Ableton master ──► (untouched) ──► your ASIO interface   (low latency, as normal)
        │
        └── copy ──► StreamOutVST ──► Windows audio device  ──► Discord screen share
```

The copy goes to a Windows (WASAPI shared mode) output device. Your computer monitor works well because you hear nothing extra, but Windows still sees the audio as coming from Ableton.

## Features

- Pure pass-through: the audio in Live is never modified
- Output device picker (all Windows playback devices) with a refresh button
- Stream on/off toggle (silences only the copy, never your monitoring)
- Gain control for the stream copy (-60 to +12 dB)
- Adjustable delay (50-500 ms, default 150 ms)
- Level meter for the stream copy (turns red if it clips)
- Automatic sample rate conversion, plus compensation for clock drift between your interface and the Windows device
- Remembers your device and settings per project

## Requirements

- Windows 10 or 11, 64-bit
- A host/DAW that supports VST3 (built and aimed at Ableton Live 12 but likely works in FL, Cubase, etc...)
- Any Windows playback device to send the copy to such as a monitor, or your motherboards soundcard (not your Audio Interface).

## Install

1. Go to the **Actions** tab of this repo and open the latest successful **Build VST3** run or the Releases section.
2. Download the **StreamOut-VST3** file and unzip it.
3. Copy the `Stream Out.vst3` folder to `C:\Program Files\Common Files\VST3`.
4. In Live: **Settings → Plug-ins**, make sure "Use VST3 Plug-In System Folders" is on, then rescan.
5. Add **Stream Out** to your master track, **last in the chain**.
6. Pick your output device in the plugin like your monitor or your mobo's soundcard (something you aren't using). The LED turns green when it is streaming.
7. In Discord, share Abelton's Window (or your entire desktop. I tested, both work)

*Note: If you plan on singing, free-styling, etc.. there is a 150ms delay (by design), so mute your Mic on discord, and just use your Mic in Abelton with monitoring on to avoid this delay / desync while producing or live looping.

## Building it yourself

There should be a built release you can download right away, but if you wish to build it yourself, the easiest way is right here on GitHub:

1. Fork or upload this repo to your own GitHub account.
2. Open the **Actions** tab, choose **Build VST3**, and click **Run workflow**. Every push also triggers a build.
3. When it finishes (about 5-10 minutes), download the artifact.

To build locally instead you need Visual Studio 2022 (the "Desktop development with C++" workload), CMake and Git:

```
cmake -B build -A x64
cmake --build build --config Release
```

The plugin appears in `build/StreamOut_artefacts/Release/VST3/`.


## About the 150 ms delay (and why you should probably leave it alone)

The copy sent to Discord is deliberately delayed by **150 ms** by default. This is a safety buffer, not a flaw, and it has **no effect on your own latency**. Your monitoring still runs through your low latency ASIO interface exactly as before.
The buffer exists because the stream copy has to cross between two independent systems that are not designed to stay in lockstep:

- **Two different clocks.** Your interface's ASIO clock and the Windows audio device's clock run at very slightly different real speeds, even when both say 48 kHz. Over minutes this drifts, and without a cushion the audio would eventually run dry (crackles and gaps) or pile up. The buffer gives the drift compensation room to work.
- **Different block sizes.** Live delivers audio in the blocks your ASIO buffer size dictates, while Windows pulls audio in its own, typically around 10 ms, chunks. The buffer smooths the mismatch.
- **Timing jitter.** Windows shared-mode audio, Discord and Live all compete for CPU time. An occasional late wake-up on any thread would otherwise cause a click.

150 ms is a conservative starting point I chose to be comfortably above all of these, so it should be clean on most systems, not a value measured on every machine. Because Discord screen share already adds a noticeable delay between what you play and what your friends hear, an extra 150 ms is very hard to notice in practice.
Only change this if your friends say your audio is crackling. Perhaps try adding more to give your PC a chance to catch up.

## Limitations

- Windows only, VST3 only, stereo only.
- Output uses WASAPI shared mode, so the device format follows your Windows settings.
- The stream copy always runs behind your live audio by the delay amount (this is intended).

## Technical notes

Built with [JUCE](https://juce.com) 8 and CMake. The audio thread only writes into a lock-free ring buffer. A separate Windows audio callback reads from it, resamples with Lagrange interpolation, nudges the playback ratio slightly to hold the buffer level steady against clock drift, applies gain and sends the result to the device.

JUCE is used under its AGPLv3 option, so this project's source is public. If you redistribute built copies, the same terms apply.

## Credits

Vibe Coded by r4microds using Claude Sonnet 5.5. I'm not a programmer, sorry lads. It works, and it is safe from my understanding, but please feel free to audit the code and built it yourself for peace of mind.
Hope this helps someone out there who has wanted the easiest solution to just stream music production to friends without latency while working in the DAW. This actually makes it possible to live loop with your interface and share your talent with your mates. Have fun!
