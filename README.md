<h1 align="center">DHHGroundControl</h1>

<p align="center">
  <a href="https://github.com/mrhim08/DHHGroundControl/releases">
    <img src="https://img.shields.io/github/v/release/mrhim08/DHHGroundControl" alt="Latest Release">
  </a>
</p>

**DHHGroundControl** is a cross-platform ground control station for MAVLink-enabled drones, supporting PX4 and ArduPilot. It is a fork of [TitanGroundControl](https://github.com/Titan-Dynamics/TitanGroundControl), which is itself a fork of [QGroundControl](https://github.com/mavlink/qgroundcontrol):

> QGroundControl → TitanGroundControl → DHHGroundControl

It keeps everything QGC and Titan offer and changes how the AI assistant, the updater and releases work, as described below.

---

## Download and install

Get the installer from the [Releases page](https://github.com/mrhim08/DHHGroundControl/releases):

- **Windows (x64)**: `DHHGroundControl-installer-AMD64.exe`
- **Android (arm64)**: `DHHGroundControl.apk` (package `io.github.mrhim08.dhhgroundcontrol`)

Notes:

- The Windows installer is **not code-signed yet**, so Windows SmartScreen may warn you when you run it.
- DHHGroundControl installs **alongside** QGroundControl and TitanGroundControl and uses its own data folder; it does not replace them.
- Install the first version by hand. After that, updates come from **Application Settings → Help**, which only accepts downloads from this repository's releases and a valid SHA-256 digest. Do not update while connected to a vehicle.

---

## What DHH changes

- **DHH AI is read-only.** It can explain telemetry, warnings and settings and answer questions, but it cannot send commands to the vehicle. The command path is blocked at runtime by the `DHH_AI_VEHICLE_COMMANDS` CMake option, which is OFF by default and is checked in the release workflow. The command code is still compiled into the binary.
- **Updates come from this repository.** The Help page checks the DHH releases (`DHH_UPDATE_REPOSITORY`), accepts only `https://github.com/<repo>/releases/download/...` links and requires a valid SHA-256 digest (mandatory on Windows).
- **Releases** are built by a manually triggered GitHub workflow (`dhh-release.yml`) for Windows and Android, which creates a draft release for the maintainer to publish. The first DHH version is v2.0.0.
- **Stable build for releases.** Release builds use `QGC_STABLE_BUILD=ON`, which the release workflow checks (v2.0.6 and earlier were Daily builds; v2.1.0, released 2026-12-18, is the first Stable build). Development builds from `dhh-dev.yml` stay Daily builds. The app and organization names are set at configure time (`QGC_APP_NAME`, `QGC_ORG_NAME`), so settings and data are kept apart from QGroundControl and Titan. On its first start the Stable build copies the settings of an earlier DHH Daily build.
- **No usage statistics.** The Titan base sends anonymous usage statistics to PostHog; DHHGroundControl does not compile that sender, so it sends none. See [PRIVACY.md](PRIVACY.md).

The full list of changes is in [CHANGES.md](CHANGES.md).

---

## Features from Titan Ground Control

These features are inherited from [Titan Dynamics'](https://github.com/Titan-Dynamics) fork and are unchanged unless noted above.

### DHH AI

- **Questions and explanations in plain English**, powered by Anthropic's Claude: what a warning means, what a parameter does, why the EKF or battery status is off. It does not arm, take off, change modes, run missions or write parameters.
- **Voice in and out**: optional speech-to-text (Groq Whisper) and spoken replies.
- **Knows the vehicle**: ArduCopter, ArduPlane, QuadPlane/VTOL and PX4.

Set it up under **Application Settings → DHH AI** (Claude API key required; Groq key optional, for voice). On Windows and Android the key is kept in the operating system's key store; on Linux and macOS it stays as plain text in the settings file, so do not share that file there.

### Fly View

- **Settings and configuration pages open split-screen** on desktop, so the map or video stays in sight.
- **Toolbar**: a red **Arm / Disarm** button, buttons for your ArduPilot `FLTMODE1`–`FLTMODE6` modes, a messages icon with an unread badge, and every status indicator.
- **Telemetry panel** of tiles you set up in place: any value as a number or a bar, with caution and warning levels, kept per vehicle type.
- **Guided action confirmations** in a centered popup, mouse-wheel zoom anchored at the cursor, frosted glass under the toolbar, the tool strip and the telemetry panel, and camera controls hidden until you turn them on.
- **Flight summary on disarm** (from v2.2.0): after a flight of at least a minute and 100 m, a dialog shows its times, distances, speeds, battery, modes and alerts. It is computed on the device, not saved or sent. On by default; turn it off with "Show a Flight Summary on Disarm" in Fly View settings.
- **Swarms connect quietly**: no dialog to dismiss for each vehicle after the first.

### Video

- **Picture-in-picture** with rounded corners and a drop shadow that you can drag, resize, swap into the main view or hide.
- **Aspect ratio** setting, and **USB cameras** that join the source list while the app runs.
- **USB cameras and capture cards on Android** through the app's own driver.

### 3D map

- **Mission Planner's 3D map**: satellite terrain with real elevation, the vehicle model with heading lines and trail, the mission, the fence's exclusion zones as red walls, rally points and ADS-B traffic, with chase, FPV or free-look cameras. It reads the 2D map's tile cache, so cached tiles work offline.
- **Full screen or split** beside the 2D map, and every connected vehicle drawn on it. Configure it under **Application Settings → 3D Map**.

### HUD

- **TitanPlanner's Titan HUD look**: flight path marker, pitch ladder, heading, speed and altitude tapes, waypoint, home, battery, and link, EKF and vibration status.
- **Over the video** or **as the instrument panel**, over a synthetic horizon.

### ADS-B traffic

- **Traffic from the internet** without a receiver, from adsb.fi (non-commercial use only) or an ADSBExchange-style server such as adsb.lol. It is off by default; turn it on under **Application Settings → ADSB Server**.
- **Sent to the autopilot for avoidance**, with threats shown in red.

### Analyze tools

- **Link Stats**: bytes and packets each way, lost packets, link quality, the longest gap between packets, and a bandwidth chart.

---

## Staying up to date with upstream

DHHGroundControl takes new work from TitanGroundControl only. QGroundControl is used for reference.

1. Fetch the `titan` remote without tags: `git fetch --no-tags titan`.
2. Merge it on a sync branch, never straight into `master`.
3. Review every DHH hook listed in [DHH_AGENTS.md](DHH_AGENTS.md), including the AI lock and the updater, then build and test.
4. Open a pull request into DHH's `master`.

The full procedure is in the sync section of [DHH_AGENTS.md](DHH_AGENTS.md).

---

## Building

Build instructions, Qt and CMake versions, and the flags DHH builds use are in [DHH_AGENTS.md](DHH_AGENTS.md) and [TITAN_AGENTS.md](TITAN_AGENTS.md#building-locally). General QGC resources:

- [User Manual](https://docs.qgroundcontrol.com/en/)
- [Developer Guide](https://dev.qgroundcontrol.com/en/) and [build instructions](https://dev.qgroundcontrol.com/en/getting_started/)
- [Contributing](.github/CONTRIBUTING.md)

---

## Credits and license

DHHGroundControl builds on the work of [Titan Dynamics](https://github.com/Titan-Dynamics) (TitanGroundControl) and the [QGroundControl](https://github.com/mavlink/qgroundcontrol) project and its contributors.

It is open source under the same license as QGroundControl. See [COPYING.md](.github/COPYING.md) and the `LICENSE-APACHE` and `LICENSE-GPL` files.

Release signing is described in [CODE_SIGNING.md](CODE_SIGNING.md). What the app sends over the network is described in [PRIVACY.md](PRIVACY.md).
