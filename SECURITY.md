# Security policy

## Supported versions

Security fixes go into the latest release. Please update before reporting.

## Reporting a vulnerability

Please **don't open a public issue** for security problems. Report them privately through GitHub: **[Report a vulnerability](https://github.com/Frraz/flash-print/security/advisories/new)**.

Include the affected version and platform, what an attacker could do, and steps to reproduce. You'll get an answer as soon as possible, and credit in the release notes if you'd like.

## What Flash Print accesses

- **The screen**, only when you start a capture (through the system's Screenshot portal on Wayland).
- **The clipboard**, only to place a capture you copied.
- **Files**, only where you save them, plus its own settings file.
- **Your desktop's keyboard shortcut settings** (GNOME), only when you turn on global shortcuts.

It makes no network connections.
