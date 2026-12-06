# MiniDean: minimalist mono/poly VST3 synth

2 oscillators (saw/square/tri) + sub, Moog-style 4-pole ladder filter with drive,
one filter envelope, amp envelope, glide, Mono/Poly switch, 6 presets.
Builds as a universal binary (Apple Silicon + Intel), macOS 11+.

## Option A: build on your Mac (about 15 min)
1. Terminal: `xcode-select --install`
2. Install CMake: `brew install cmake` (or download from cmake.org)
3. In this folder:
       cmake -B build -DCMAKE_BUILD_TYPE=Release
       cmake --build build --target MiniDean_VST3 --config Release -j8
   The first run downloads JUCE (needs internet).
4. The plugin is copied automatically to ~/Library/Audio/Plug-Ins/VST3/MiniDean.vst3
5. FL Studio: Options > Manage plugins > Find installed plugins, then add MiniDean from the list.

## Option B: build on GitHub, nothing to install
1. Create a new repository on github.com and upload this whole folder (including the .github folder).
2. Open the Actions tab, wait for the "build-mac" run to finish (about 10 min).
3. Download the artifact MiniDean-mac-vst3, unzip it, and put MiniDean.vst3 in
   ~/Library/Audio/Plug-Ins/VST3/
4. Remove the download quarantine flag, then rescan in FL Studio:
       xattr -cr ~/Library/Audio/Plug-Ins/VST3/MiniDean.vst3

If macOS or FL Studio refuses to load it:
       codesign --force --deep -s - ~/Library/Audio/Plug-Ins/VST3/MiniDean.vst3
