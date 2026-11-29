# Releasing

Installers for every platform are built by GitHub Actions (`.github/workflows/release.yml`) and attached to a **draft** release. Nothing is published until you review it.

## Steps

1. **Version.** Update `VERSION` in the `project()` call in `CMakeLists.txt` and the `FILEVERSION`/`PRODUCTVERSION` lines in `packaging/windows/flashprint.rc`.
2. **Changelog.** Move the *Unreleased* entries in `CHANGELOG.md` under the new version and date.
3. **Translations.** `python3 scripts/translations/fill_ts.py --check` must report every language complete.
4. **Commit and push** to `main`, and wait for CI to pass.
5. **Tag** the release:
   ```sh
   git tag v0.3.0
   git push origin v0.3.0
   ```
6. The *Release* workflow builds, in parallel:

   | File | Built on |
   | --- | --- |
   | `FlashPrint-x86_64.AppImage` | Ubuntu 22.04 with Qt from aqtinstall, bundled by linuxdeploy |
   | `FlashPrint-amd64.deb` | Ubuntu 26.04 container with the distribution's Qt |
   | `FlashPrint-Windows-x64-Setup.exe` | Windows with MSVC, `windeployqt` and Inno Setup |
   | `FlashPrint-macOS.dmg` | macOS, universal (Apple Silicon + Intel), `macdeployqt`, ad-hoc signed |
   | `SHA256SUMS.txt` | Checksums of all of the above |

7. Open **Releases** on GitHub, review the draft (notes are generated from merged pull requests; add highlights from the changelog) and click **Publish release**.

The README's download links point to `releases/latest/download/<file>`, so they switch to the new version as soon as it's published. Keep the file names unchanged.

You can also run the workflow by hand from the **Actions** tab (*Release → Run workflow*) to test packaging without a tag.

## Signing (future)

The Windows installer and macOS app aren't signed with paid certificates yet, which is why users see SmartScreen and Gatekeeper prompts ([installation guide](installation.md)). When certificates are available:

- **Windows**: sign `flashprint.exe` and the setup with `signtool` (or Azure Trusted Signing) in the *windows* job.
- **macOS**: replace the ad-hoc `codesign` with a Developer ID identity, then `xcrun notarytool submit --wait` and `xcrun stapler staple` the `.dmg`.

Store certificates and passwords as repository secrets, never in the repository.
