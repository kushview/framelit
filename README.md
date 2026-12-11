# Framelit

A fast, always-on-top screen-region recorder for macOS and Linux. Frame a region, hit record, and get a clean GIF or MP4 — with inline preview and edit. Built in C++/Qt6 to feel like a utility, not an editor.

## Features

- **Region capture** — draggable, resizable, always-on-top capture window.
- **GIF / MP4 output** — palette-quantized GIF (giflib) or CRF-quality MP4 (Qt Multimedia).
- **Inline preview & edit** — trim in/out points and review takes without leaving the app.
- **Follow-mouse pan** — the capture region can track the cursor while recording.
- **Global hotkeys** — grow/shrink and follow-mouse toggle without focusing the app.
- **HiDPI, letterbox, and optional mic audio** for MP4.

## Install

Download the latest `Framelit.dmg` from Releases, drag **Framelit** to Applications, and launch.

On first launch macOS will prompt for **Screen Recording** and **Accessibility** permissions
(System Settings → Privacy & Security). Both are required — screen recording for capture,
accessibility for global hotkeys.

## Build from source

```sh
cmake -B build && cmake --build build
```

Requirements:
- Qt ≥ 6.5 (the repo pins convenience paths for 6.11.0 in `CMakeLists.txt`)
- CMake ≥ 3.22, a C++20 compiler
- **giflib** — auto-detected from Homebrew (`brew install giflib`) or fetched/built via CMake `FetchContent`
- **Linux only:** `libgif-dev`, plus `libxext-dev`/`libx11-dev` (real click-through via XShape)

Run: `open build/Framelit.app` (macOS) · `./build/framelit` (Linux)

Run tests: `ctest --test-dir build --output-on-failure`

### macOS code signing

The signing identity defaults to ad-hoc (`-`) and is overridable at configure time:

```sh
# Ad-hoc (the default; local only, no notarization):
cmake -B build -DFRAMELIT_CODESIGN_IDENTITY=-

# Your Developer ID (or set FRAMELIT_CODESIGN_IDENTITY in the environment):
cmake -B build -DFRAMELIT_CODESIGN_IDENTITY="Developer ID Application: …"
```

### Development: keep permissions across rebuilds

**The problem:** macOS ties Screen Recording and Accessibility grants to the app's code signature. An ad-hoc signature is just a hash of that exact build, so **every rebuild invalidates your grants**. The Permissions dialog then shows *Not granted* even though Framelit is switched on in System Settings.

**The fix:** sign your dev builds with a free self-signed certificate. macOS then ties grants to "this bundle ID, signed by this certificate", which stays the same across rebuilds, so you grant each permission once. No Apple account is needed.

**1. Create the certificate (once per machine):**

1. Open **Keychain Access** → menu **Keychain Access › Certificate Assistant › Create a Certificate…**
2. **Name:** `Framelit Dev` · **Identity Type:** Self-Signed Root · **Certificate Type:** Code Signing
3. Click **Create**, then **Done**. It goes into your *login* keychain.
4. **Trust it for code signing** (required, because `codesign` refuses an untrusted certificate with "no identity found"): in Keychain Access, open the *login* keychain, double-click **Framelit Dev**, expand **Trust**, set **Code Signing** to **Always Trust**, close the window, and enter your password.

Check that it's usable:

```sh
security find-identity -v -p codesigning   # must list "Framelit Dev"
```

If it's missing from that list, or listed with `CSSMERR_TP_NOT_TRUSTED` when you drop the `-v`, step 4 didn't take.

**2. Build with it:**

```sh
cmake -B build -DFRAMELIT_CODESIGN_IDENTITY="Framelit Dev"
cmake --build build
```

The setting is cached in `build/`, so you only pass it once per build directory.

**3. Reset old grants and grant once:**

```sh
scripts/reset-permissions.sh   # clears grants left over from ad-hoc builds
open build/Framelit.app        # then Permissions… → Grant each one
```

From now on, rebuilds keep their permissions.

Notes:
- **Signing prompt:** the first build may ask for keychain access to the certificate. Choose **Always Allow**.
- **Network needed:** any identity other than `-` is signed with `--timestamp` and the hardened runtime, the same as release builds, so building needs a network connection for Apple's timestamp server.
- **Local only:** a self-signed build can't be notarized or distributed. Releases are signed with a Developer ID certificate in CI.
- **Still "Not granted" after a rebuild?** Run `codesign -dv build/Framelit.app 2>&1 | grep Authority`. It should print `Authority=Framelit Dev`. If it prints nothing, the build is still ad-hoc: re-run the `cmake -B build …` line above.

## Output size and 2×

Pick an **output size** in Preferences (separately for GIF and for MP4/WebM). The **2×** button on the control bar (**Hi-Res** in the menus) decides what that size means:

| 2× | File size | Use it when |
|---|---|---|
| **Off** | Exactly the output size you picked. Framelit scales the capture down for you. | You want a ready-to-use file at a known size. |
| **On** | The output size × your display's scale (2× on Retina). An 800×450 setting gives a 1600×900 file. | You'll edit later and want room to zoom in or crop without losing sharpness. |

Framelit always captures at your display's full resolution, so both modes start from the sharpest source. 2× only changes how big the file is.

With a fixed GIF size, the capture region keeps that size's shape (resizing it keeps the proportions), so a GIF is never letterboxed or stretched. For GIF, **Use frame size** ignores the preset and uses the capture region's size instead: the region in points with 2× off, or every device pixel with 2× on.

## Global Hotkeys (macOS)

Requires Accessibility permission (System Settings → Privacy & Security → Accessibility).

| Shortcut | Action |
|---|---|
| `Cmd+Shift+=` | Grow capture region |
| `Cmd+Shift+-` | Shrink capture region |
| `Cmd+Shift+F` | Toggle follow-mouse |

## Reset saved settings

Framelit stores preferences (capture rect, output dir, format) via `QSettings` under the
`io.github.mfisher31.Framelit` domain (the same as the bundle ID):

```sh
# macOS
defaults delete io.github.mfisher31.Framelit
```

## Roadmap

Framelit's arc is **capture → render → record → sync**. Capture, render, and record ship
today. **Sync** — cloud upload and shareable links — is planned and not yet implemented.

## License

Copyright © 2026 Michael Fisher. See repository for license details.
