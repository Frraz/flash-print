# Contributing to Flash Print

Thanks for helping. Bug reports, ideas, translations, documentation and code are all welcome.

## Reporting bugs and requesting features

Use the [issue templates](https://github.com/Frraz/flash-print/issues/new/choose). For bugs, include your OS and version, the desktop and session type on Linux (GNOME/KDE…, Wayland/X11), how you installed Flash Print and the steps to reproduce. Check [Troubleshooting](docs/troubleshooting.md) first.

## Translations

See [docs/translating.md](docs/translating.md). Translations are edited in simple JSON files, no Qt tools required.

## Code

1. Read [How it works](docs/how-it-works.md) for the architecture and [Building from source](docs/building.md) to get a build.
2. Fork, create a branch from `main`, make your change.
3. Keep pull requests focused: one fix or feature per PR.
4. Before opening the PR:
   ```sh
   cmake --build build && ctest --test-dir build --output-on-failure
   python3 scripts/translations/fill_ts.py --check   # if you changed interface text
   ```
5. Describe what changed and why, and how you tested it. Screenshots help for UI changes (`--demo-render` can produce them).

### Guidelines

- **C++**: C++20, Qt idioms, `clang-format` with the repository's `.clang-format`. Prefer putting logic that can be tested without a UI in `src/core/` and covering it in `tests/`.
- **QML**: use the tokens in `qml/Theme.qml` instead of new hard-coded colors and sizes.
- **Interface text**: wrap it in `tr()` / `qsTr()`, write it in plain sentence case, and add translations for every catalog (machine translation is acceptable as a starting point; say so in the PR).
- **Design**: keep the main toolbar calm. New controls belong in a tool's options popover or the contextual bar.
- **Platforms**: Flash Print must keep working on Wayland. Platform-specific code goes behind `#ifdef`s with a sensible fallback.

## License

By contributing you agree that your contributions are licensed under the [MIT license](LICENSE).
