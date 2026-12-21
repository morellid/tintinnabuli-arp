---
layout: doc
lang: en
ref: install
title: Install
lead: Tintinnabuli Arp is free and its packages are not signed by Apple or Microsoft. Installing takes a few minutes, plus one step so that your system lets it run.
---

## Download

Open the [latest release]({{ site.releases }}) and download the zip for your system:

| System | File | Contents |
| --- | --- | --- |
| macOS 11 or later, Apple Silicon and Intel | `tintinnabuli-arp-macos-<version>.zip` | `Tintinnabuli Arp.vst3`, `tinti-render` |
| Windows 10 and 11, 64-bit | `tintinnabuli-arp-windows-<version>.zip` | `Tintinnabuli Arp.vst3` |
| Linux x86-64 | `tintinnabuli-arp-linux-<version>.zip` | `Tintinnabuli Arp.vst3`, `tinti-render` |

Each zip also holds an `INSTALL.txt` with the same steps as this page. `SHA256SUMS.txt` in the release lets you check the download: `shasum -a 256 -c SHA256SUMS.txt --ignore-missing`.

Tintinnabuli Arp makes no sound: it sends notes to an instrument. Any instrument works. [Resonant Synth](https://morellid.github.io/resonant-synth/), its free sibling, is the one used in the examples.

## macOS

1. Double-click the zip to extract it.
2. Copy `Tintinnabuli Arp.vst3` to `~/Library/Audio/Plug-Ins/VST3/`. In Finder, use **Go › Go to Folder…** (<kbd>⇧</kbd><kbd>⌘</kbd><kbd>G</kbd>) and paste the path; create the folder if it does not exist.
3. Remove the quarantine flag. Open **Terminal** (in *Applications › Utilities*) and paste:

   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Tintinnabuli Arp.vst3"
   ```

   It prints nothing when it works. **Do not skip this:** macOS marks every downloaded file as quarantined, and DAWs skip quarantined plug-ins that are not notarized, often without saying why. Notarizing needs a paid Apple developer account; the packages are built by the project's public CI from the public source.
4. Restart your DAW and rescan plug-ins.

If you keep `tinti-render`, unblock it too: `xattr -d com.apple.quarantine /path/to/tinti-render`.

## Windows

1. **Before extracting**, right-click the zip, choose **Properties**, tick **Unblock** and click **OK**. Then extract it.
2. Copy the whole `Tintinnabuli Arp.vst3` folder to `C:\Program Files\Common Files\VST3\` and accept the administrator prompt.
3. Restart your DAW and rescan plug-ins.

## Linux

1. Copy `Tintinnabuli Arp.vst3` to `~/.vst3/`.
2. Put `tinti-render` anywhere on your path if you want it, for example `~/.local/bin/`.
3. Restart your DAW and rescan plug-ins.

## Find it in your DAW

The plug-in's maker is **Controtempo**. VST3 has no category for MIDI effects, so it shows up as an **instrument** that outputs silence and MIDI. Hosts that route MIDI between tracks (Ableton Live, Bitwig, Reaper) can use it; the [guide]({{ '/guide.html' | relative_url }}#ableton-live) explains the setup in Live.

> Tested so far in Ableton Live on macOS, and with pluginval on Linux. Logic Pro needs an Audio Unit MIDI effect, which is not built yet.
