# D.A PRODUCTION SURFACE — ICEBREAK

Creative mono/stereo effect for an underwater-to-open transition. Rise is the
automatable sweep position, so its timing is drawn or performed in the DAW.

## Controls

| Control | Function |
| --- | --- |
| Rise | A dark two-pole filter opens from around 160 Hz, blends into the direct signal near the top, and progressively restores the stereo sides. |
| Clarity | Adds upper-frequency definition that follows Rise. Allows a brighter surface finish. |
| Width | Sets the stereo side level. At full Rise, 0% collapses to mono, 75% preserves the original width, and 100% gently enhances the sides. Mono tracks are unaffected by Width. |
| Active | Toggles smoothed bypass. |
| Preset name | Opens the five-category menu with 50 factory presets. Manual edits show Custom when the values differ from the factory bank. |

Click-drag the ice knob or sliders, enter a percentage directly, or double-click
a control to return it to its default. The project saves automation parameters
and bypass. Factory presets leave bypass as set. To audition a neutral endpoint,
choose Still Surface. To build a transition, start with Below the Line and
automate Rise to 100%. Leave some headroom when using high Clarity or Width.

## Build with GitHub Actions

Copy this project to the root of your GitHub repository. Include
`.github/workflows/build.yml` and every file in `Assets`. A push triggers
**Build SURFACE**. You can also use **Run workflow** under **Actions** once
the workflow is on the default branch.

The workflow builds and runs a dependency-free C++ DSP check on both runners,
then packages Windows x64 VST3 and macOS universal (Intel and Apple Silicon)
VST3/AU. Download the relevant artifact and extract the platform ZIP inside it.

## Build locally

JUCE 8.0.12 is fetched when configuring. Use CMake 3.22+ and Git. On Windows,
use Visual Studio 2022 with Desktop development with C++.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

On macOS, use Xcode and its command line tools.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Plugin bundles are under `build/Surface_artefacts/Release`. Install the entire
VST3 bundle. On macOS, the AU bundle can be copied to
`~/Library/Audio/Plug-Ins/Components`. Rescan in the DAW.

For the DSP check without JUCE, configure a separate build directory with
`-DSURFACE_DSP_ONLY=ON`, build it, then run CTest.

## Release handoff

The artwork includes the approved ICEBREAK concept, its rendered atlas and the
six separated embedded textures. Before distribution, run the workflow, test
plugin scanning, GUI scaling, preset switching, saved-session recall, automation,
bypass and offline rendering in the target DAWs. Audition the 50 factory
presets at matched playback levels. Release signing and macOS notarization use
your distribution credentials. Confirm JUCE licensing for your distribution
at https://juce.com/legal/juce-8-licence/.
