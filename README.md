# DPlay

A fast, modern, and native music player for [Termux.](https://github.com/termux/termux-app)

## Overview
DPlay is a terminal-based music player designed specifically to run on Termux (Android). This project combines OpenSL ES as the audio playback backend and FTXUI as the user interface (TUI), resulting in a lightweight, responsive, and interactive music player that runs entirely within the terminal.

DPlay's primary goal is to provide a minimalist yet functional music listening experience, independent of the Android GUI. All interaction is done through the keyboard, with an informative TUI display that includes a progress bar, song metadata, and playback controls.

### Brief Architecture
- [OpenSLES](https://www.khronos.org/opensles/): Used as a low-level audio engine for audio decoding and playback. This approach was chosen to maintain stable performance on Android/Termux and avoid reliance on heavy audio libraries.
- [FTXUI](https://github.com/ArthurSonzogni/FTXUI): Responsible for the entire terminal interface (UI), including layout, progress bar, playback status, and keybindings. FTXUI allows the UI to remain responsive even when audio is played asynchronously.

## Installation
1. Open your Termux and install some required packages:
```bash
pkg install clang git libftxui cmake make
```

2. Clone this repository by running the command:
```bash
git clone https://github.com/OhMyDitzzy/DPlay

# Enter to directory 
cd DPlay
```

3. Build DPlay:
```bash
mkdir build
# enter to build directory
cd build
# then build using cmake
cmake .. 
# After configuration, Build using make
make
```
That's it, You just need to run `./build/dplay --help` for more information.

## Features
- [x] Multi music file detection based on folder (playlists)
- [x] Lyrics (only .lrc with the same file name as the music file)
- [x] Audio controls
- [ ] Shuffle
- [ ] Repeat Mode

## License & Contributions

DPlay is distributed under the [MIT license.](LICENSE) Feel free to use, modify, or redistribute it. I would be greatly appreciated if you could help me!