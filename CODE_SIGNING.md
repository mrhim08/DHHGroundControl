# Code signing and release policy

Effective date: 2026-12-16

This page says how DHHGroundControl releases are built, what is signed, and how to check that a download is the real one. It describes the current state only. It does not promise anything that is not yet true.

## What is signed today

| Artifact | Signed? | Notes |
| --- | --- | --- |
| Windows installer (`DHHGroundControl-installer-AMD64.exe`) | No | There is no digital signature (Authenticode). Windows SmartScreen may warn when you run it. |
| Android APK (`DHHGroundControl.apk`) | Yes | Signed with a private key held by the project. The workflow checks the signature with `apksigner verify` before it uploads the APK. |

The release workflow builds only these two files. No macOS or Linux build is published.

An Android signature shows that updates come from the same key. It does not prove who the key owner is.

## Windows signing

The Windows installer is not signed, and no signing service is in use. The project may look at free signing for open source projects later. This page will be updated if that changes.

## How releases are built

- Releases are built by the GitHub Actions workflow [`.github/workflows/dhh-release.yml`](.github/workflows/dhh-release.yml), from the public source code in this repository.
- The workflow is run by hand. It builds the Windows installer and the Android APK, checks them, and creates a **draft** release.
- A draft is not public. The project owner reviews it and presses Publish. The version tag is created only at that point.
- Every third-party action in the workflow is pinned to a full commit hash, and no build cache is used.

## Roles

The project has one maintainer, GitHub user [@mrhim08](https://github.com/mrhim08). This one person writes changes, reviews them, and approves releases. There is no second reviewer. If this changes, this page will say so.

## How to check a download

1. Download only from the [Releases page](https://github.com/mrhim08/DHHGroundControl/releases) of this repository. Do not use copies from other sites, chat groups or file-sharing links.
2. GitHub shows a SHA-256 for each release file; compare it with the SHA-256 of your file. In PowerShell:

   ```powershell
   Get-FileHash .\DHHGroundControl-installer-AMD64.exe -Algorithm SHA256
   ```

3. In official release builds, the in-app updater (Help page) only offers a download from `https://github.com/mrhim08/DHHGroundControl/releases/download/...`. On Windows it blocks the download if GitHub gives no SHA-256 digest, and it compares the digest with the downloaded file (`src/TitanUpdater/TitanUpdater.cc`). This protects against a damaged or swapped download. It is not a replacement for a digital signature.
4. For the APK, Android itself refuses to install an update signed with a different key than the installed app.

If SmartScreen warns about the Windows installer, that is expected while it is unsigned. Only continue if you downloaded it from the Releases page above and the SHA-256 matches.

## Privacy

What the app sends over the network is described in [PRIVACY.md](PRIVACY.md).

## Reporting a problem

Open an issue at <https://github.com/mrhim08/DHHGroundControl/issues>. Do not post private keys, passwords or API keys in an issue.
