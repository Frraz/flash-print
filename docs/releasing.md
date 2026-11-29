# Releasing

Installers for every platform are built by GitHub Actions (`.github/workflows/release.yml`) and **published as the latest release** when a `v*` tag is pushed. The release notes are the version's section of `CHANGELOG.md`, with download links on top.

## Steps

1. **Version.** Update `VERSION` in the `project()` call in `CMakeLists.txt` and the `FILEVERSION`/`PRODUCTVERSION` lines in `packaging/windows/flashprint.rc`.
2. **Changelog.** Move the *Unreleased* entries in `CHANGELOG.md` under the new version and date.
3. **Translations.** `python3 scripts/translations/fill_ts.py --check` must report every language complete.
4. **Commit and push** to `main`, and wait for CI to pass.
5. **Tag** the release:
   ```sh
   git tag v0.4.0
   git push origin v0.4.0
   ```
6. The *Release* workflow builds, in parallel:

   | File | Built on |
   | --- | --- |
   | `FlashPrint-x86_64.AppImage` | Ubuntu 22.04 with Qt from aqtinstall, bundled by linuxdeploy |
   | `FlashPrint-amd64.deb` | Ubuntu 26.04 container with the distribution's Qt |
   | `FlashPrint-Windows-x64-Setup.exe` | Windows with MSVC, `windeployqt` and Inno Setup |
   | `FlashPrint-macOS.dmg` | macOS, universal (Apple Silicon + Intel), `macdeployqt`, ad-hoc signed |
   | `SHA256SUMS.txt` | Checksums of all of the above |

7. When all jobs are green (about 15 minutes), the release is public. Open **Releases** on GitHub to check it.

The README's download buttons point to `releases/latest/download/<file>`, so they switch to the new version as soon as it's published. Keep the file names unchanged.

To test packaging without releasing, run the workflow by hand from the **Actions** tab (*Release → Run workflow*): it creates a **draft** that only you can see; delete it afterwards.

If a tagged build fails, fix it, then move the tag (`git tag -f v0.4.0 && git push -f origin v0.4.0`) to run it again.

## Signing (future)

The Windows installer and macOS app aren't signed with paid certificates yet, which is why users see SmartScreen and Gatekeeper prompts ([installation guide](installation.md)). When certificates are available:

- **Windows**: sign `flashprint.exe` and the setup with `signtool` (or Azure Trusted Signing) in the *windows* job.
- **macOS**: replace the ad-hoc `codesign` with a Developer ID identity, then `xcrun notarytool submit --wait` and `xcrun stapler staple` the `.dmg`.

Store certificates and passwords as repository secrets, never in the repository.
