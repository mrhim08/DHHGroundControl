# Privacy

Effective date: 2026-12-16

This page describes what DHHGroundControl sends over the network and what it stores on your device. It is **based on source review; not a network capture.** Behavior may differ in your build or settings, and the code changes over time. If you find a difference, please open an issue.

## Summary

- The project runs no server and has no account system. It does not collect your data.
- The app has no analytics and no crash-reporting service. The TitanGroundControl base it is built from sends anonymous usage statistics to PostHog; from v2.2.0 (in development, not released) the app does not compile that sender, so it sends no usage statistics, has no PostHog key or install id, and has no switch for it. Builds up to v2.1.0 do not contain the Titan sender either: it came with the Titan changes merged for v2.2.0.
- Data leaves your device only when the app contacts a service listed below, a server you enter yourself, a URL supplied by your vehicle, or a MAVLink link you set up. Those services have their own privacy policies.
- Your NTRIP password and map tokens are saved as plain text in the app's settings file. From v2.0.6 your AI API keys (Anthropic, Groq) are kept in the operating system's key store on Windows and Android, and stay plain text in the settings file on Linux and macOS (see "Stored on your device").

## What the app can send, and to whom

"Default" means the setting as shipped. Check your own settings.

| Feature | Default | Where it goes | What is sent |
| --- | --- | --- | --- |
| AI chat | Off; you must enter your own key | `api.anthropic.com` (Anthropic) | When you send a message: your API key, up to the last 11 chat messages, any points of interest you added, and your custom context text. If "Include vehicle state" is on (default), also firmware and vehicle type, armed/flying state, flight mode, altitude, ground speed, heading, vehicle and Home position at full precision, and distance and bearing to Home. |
| Voice input | Needs a Groq key and a press of the microphone button | `api.groq.com` (Groq) | A WAV recording from the microphone. It is written to a temporary file in the system Temp folder, usually deleted after the reply comes back. |
| Internet ADS-B | Off | `opendata.adsb.fi`, or a server you choose | Vehicle position or map center (5 decimal places, about 1 m) and a search radius, every 1.1 s for adsb.fi and every 3 s for other servers. The request names the app, its version and the project's repository link (no email address); it contains no personal details of yours. |
| Map tiles | On | The map provider you pick (the default is Google, over plain HTTP, not encrypted) | Tile coordinates, your IP address, a browser-like User-Agent, the provider token if you entered one and, for Google and Bing, your system language. The 3D map loads satellite imagery from the satellite provider that matches your 2D map choice (Google Satellite if none matches), and loads elevation data only from `s3.amazonaws.com`, when you open it. |
| Terrain height | On, no off switch found | `terrain-ce.suite.auterion.com` (HTTPS) | Cells of about 0.01 degree around the vehicle or mission, and your IP address. |
| Update check | When you open the Help page | `api.github.com` | A request for the latest release. The installer is downloaded from GitHub only when you press Download. It asks for this project's releases; a build you compile yourself asks the repository set by the CMake option DHH_UPDATE_REPOSITORY, which is this project by default. |
| Firmware version check | On connecting an ArduPilot or PX4 vehicle; no off switch found | `firmware.ardupilot.org` (plain HTTP) for ArduPilot, `api.github.com` for PX4 | The vehicle type (ArduPilot only, in the URL) and your IP address. |
| PX4 log upload | Auto-upload is on, but log recording is off and the email is empty, so nothing is uploaded until you set them | `logs.px4.io` | PX4 vehicles only. The flight log file and these form fields: your email, description, source ("QGroundControl"), app version, type, wind speed, rating, public flag, feedback ("None Given" if empty) and video URL ("None" if empty). Uploads are marked public by default. |
| NTRIP | Off | The server you enter | Your NTRIP user name and password, and your position (GGA message). TLS is off by default. |
| MAVLink forwarding / Remote Support | Off | The server you choose, or `support.ardupilot.org` | All telemetry from the vehicle. |
| Vehicle metadata | When a vehicle connects | URLs given by the vehicle (camera definitions, component metadata such as parameters and events, and the translation for your system language) | Download requests, so your IP address. |
| Firmware download | Lists load when you open Firmware Setup; files download when you flash | `firmware.ardupilot.org` (manifest, ArduPilot firmware, SiK radio files), `api.github.com` (PX4 release list), `px4-travis.s3.amazonaws.com` (PX4 firmware, plain HTTP), or a URL you enter | Download requests, so your IP address. |
| ArduPilot frame parameters | When you load a frame parameter file in Airframe setup | `api.github.com`, then `raw.githubusercontent.com` | A download request, so your IP address. |

Other map providers (for example Bing, Esri, OpenStreetMap, Mapbox) are contacted the same way if you select them; several use plain HTTP. Video streams go to the address you configure or the one your vehicle's camera reports. RTK/GPS and ADS-B TCP connections go to the addresses you configure; UDP GPS input listens on the port you choose on all network interfaces. MAVLink traffic to your vehicle goes over the links you set up. The app also listens on UDP port 14550 on all IPv4 network interfaces (autoconnect, on by default) and sends its MAVLink traffic for that link, including a heartbeat, to every device that sends data to that port. A video address reported by a vehicle is saved and may be opened again the next time the app starts. In Follow Me mode the app sends this device's position to the vehicle; with a Remote ID module it sends the operator position, which the module may broadcast. RTCM corrections can be sent to, or received from, a UDP address or port you set (off by default). The WiFi bridge page requests a status file from the bridge's address. Links open in your browser only when you click them.

Third-party policies: [Anthropic](https://www.anthropic.com/legal/privacy), [Groq](https://groq.com/privacy-policy), [Google](https://policies.google.com/privacy), [GitHub](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement). For adsb.fi, PX4 (`logs.px4.io`), ArduPilot (`firmware.ardupilot.org`, `support.ardupilot.org`), Auterion (`terrain-ce.suite.auterion.com`) and Amazon S3 (`s3.amazonaws.com`, `px4-travis.s3.amazonaws.com`), see the policy on the site of each service.

## Stored on your device

- The NTRIP password and map provider tokens are saved as plain text in the app's settings file. Anyone with access to your account or device files can read them.
- AI API keys (Anthropic, Groq), from v2.0.6. Earlier versions saved them as plain text in the settings file. Where they are kept now depends on the platform:
  - Windows: in Windows Credential Manager, as generic credentials named `DHHGroundControl/AI/claudeApiKey` and `DHHGroundControl/AI/groqApiKey`, under your Windows user account. The name does not include the build's application name, so a Daily build and a regular build on the same PC share the stored keys, and clearing settings in one removes the keys for the other. Uninstalling the app does not remove them.
  - Android: encrypted with AES-256-GCM under a key held in the Android Keystore; the encrypted file is in the app's no-backup directory.
  - Linux and macOS: no key store is used. The key stays plain text in the settings file, and the settings page says so.
- On the first start after upgrading to v2.0.6, a key found in the settings file is written to the key store, read back and compared, and only then removed from the settings file. If any step fails, the key stays in the settings file and the settings page shows that the move is pending.
- From v2.1.0 (released 2026-12-18), release builds are Stable builds and use their own settings file. On the first start the Stable build copies the settings file of an earlier Daily build (`DHHGroundControl Daily.ini`) and moves any AI key found in it to the key store first. If the key store cannot take a key, the copy is still made and carries that key; the key is then removed from the Daily file (moved, not duplicated), and the Stable build tries again to move it into the key store at later starts. If the key cannot be removed from the Daily file (for example it is read-only), or the app is closed after the copy is recorded but before the removal, the copy still stands and the key stays in both files until you delete it. The Daily file is otherwise not deleted, so its other contents, including any NTRIP password or map token, stay in two files. The Stable build also uses the Daily build's map tile cache folder in place if one exists, so offline map sets are kept and not copied. If a Stable settings file already existed before that copy, it is kept next to the new one as `.pre-migration` (then `.pre-migration.2`, and so on). Delete these files yourself if you do not want them.
- To remove an AI key, press Remove next to it on the DHH AI settings page. On Windows you can also delete the two credentials above in Windows Credential Manager. "Clear settings" (command line, clear on next boot, or a settings version upgrade) also removes both keys from the key store. Revoke the key at the provider as well (see the advice below).
- A telemetry log is saved when a connection closes, if the vehicle was armed during it (on by default).
- Map tiles are cached.
- AI chat history is kept in memory only.
- From v2.2.0 (in development): after you disarm, Fly View can show a flight summary (times, distances, speeds, battery, modes and alerts) for a flight of at least a minute and 100 m. It is computed on the device from the vehicle's telemetry while the app runs, is kept in memory only, is not written to a file and is not sent anywhere. It is on by default; the switch is "Show a Flight Summary on Disarm" in Fly View settings.

Advice: use API keys with a spending limit and the narrowest scope the provider offers. Remove a key from the app, and revoke it at the provider, when you stop using it.

## Android

- From v2.0.6 the app has `allowBackup` turned off (`android/AndroidManifest.xml`), so Android no longer backs up the app's data. As a result, app settings are not restored when you set up a new device. Turning backup off does not delete cloud backups that an earlier version may already have made. Those backups can contain the settings file, including API keys you entered in the app. If you used an earlier version on Android, revoke those keys at the provider and create new ones. Earlier versions had `allowBackup` turned on with backup rules that excluded logs, telemetry, databases and shared preferences; whether the settings file was included was not tested on a real device.
- From v2.0.6 the backup and device-transfer rules (`android/res/xml/data_extraction_rules.xml` and `android/res/xml/backup_rules.xml`) also exclude the whole `file` and `root` domains from cloud backup, device transfer and full backup. No app file, settings file included, is meant to go to another device, so on a new device you enter your keys and settings again. This is based on reading the rules; it has not been tested on a real device. If the Android Keystore key that protects the AI keys is permanently invalidated, the stored AI key can no longer be read and you enter it again.
- The app declares these permissions (`cmake/platform/Android.cmake`): internet and network state, precise and approximate location, Bluetooth scan and connect, multicast state, vibrate, wake lock, and storage access (including all-files access on Android 11 and later). The app asks for camera permission when you use a UVC or USB camera (`QCameraPermission` in the source), and Android asks for access to each USB camera device you plug in. Location permission is requested for the device position. Qt libraries may add further permissions (for example microphone for voice input); the APK manifest is the full list.

## Differences from the QGroundControl policy

The upstream [QGroundControl privacy policy](docs/en/qgc-user-guide/reference/privacy_policy.md) says data is not used outside the app and mentions Google Play Services. This app is different: it sends data to the third-party services above, and this build does not include Google Play Services.

## Contact

Open an issue at <https://github.com/mrhim08/DHHGroundControl/issues>. Do not post keys, passwords or private flight data there. See also [CODE_SIGNING.md](CODE_SIGNING.md).
