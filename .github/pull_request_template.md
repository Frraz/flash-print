## What does this change?

<!-- One or two sentences. Link the issue it closes, if any: "Closes #123". -->

## How was it tested?

<!-- Platforms and desktops you tried (e.g. "Ubuntu 26.04 GNOME Wayland"), plus screenshots for UI changes. -->

## Checklist

- [ ] `ctest --test-dir build` passes
- [ ] New interface text is wrapped in `tr()`/`qsTr()` and translated in every catalog (`scripts/translations/fill_ts.py --check`)
- [ ] Docs and `CHANGELOG.md` (*Unreleased*) updated if behavior changed
