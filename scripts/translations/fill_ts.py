#!/usr/bin/env python3
"""Applies the translation catalogs in i18n/catalog/<lang>.json to the Qt
Linguist files i18n/flashprint_<lang>.ts.

Workflow (see docs/translating.md):
  cmake --build build --target update_translations   # refresh .ts from the code
  python3 scripts/translations/fill_ts.py            # apply catalogs, report gaps
  python3 scripts/translations/fill_ts.py --check    # only report (exit 1 if incomplete)
"""
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
I18N = ROOT / "i18n"
PLACEHOLDER = re.compile(r"%\d")


def process(ts_path: Path, catalog: dict, check_only: bool) -> list[str]:
    tree = ET.parse(ts_path)
    problems = []
    for message in tree.iter("message"):
        source = message.findtext("source") or ""
        translation = message.find("translation")
        text = catalog.get(source)
        if text is None:
            problems.append(f"missing: {source!r}")
            continue
        if sorted(PLACEHOLDER.findall(text)) != sorted(PLACEHOLDER.findall(source)):
            problems.append(f"placeholders differ: {source!r}")
            continue
        if not check_only:
            translation.text = text
            translation.attrib.pop("type", None)
    if not check_only:
        body = ET.tostring(tree.getroot(), encoding="unicode")
        ts_path.write_text('<?xml version="1.0" encoding="utf-8"?>\n<!DOCTYPE TS>\n' + body + "\n", encoding="utf-8")
    return problems


def main() -> int:
    check_only = "--check" in sys.argv
    failed = False
    for catalog_path in sorted((I18N / "catalog").glob("*.json")):
        lang = catalog_path.stem
        ts_path = I18N / f"flashprint_{lang}.ts"
        if not ts_path.exists():
            print(f"{lang}: no {ts_path.name} (run the update_translations target first)")
            failed = True
            continue
        catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
        problems = process(ts_path, catalog, check_only)
        total = sum(1 for _ in ET.parse(ts_path).iter("message"))
        done = total - len(problems)
        print(f"{lang:6} {done}/{total} translated")
        for p in problems:
            print(f"        {p}")
        failed |= bool(problems)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
