# Translating

Flash Print uses Qt Linguist files (`i18n/flashprint_<lang>.ts`), filled from simple JSON catalogs (`i18n/catalog/<lang>.json`) that map each English text to its translation. You only need to edit JSON.

## Improve an existing translation

1. Open `i18n/catalog/<lang>.json` and change the text on the right.
2. Keep placeholders such as `%1` and HTML tags such as `<b>…</b>` exactly as they are.
3. Run `python3 scripts/translations/fill_ts.py` (it reports anything missing), build, and check the result:
   ```sh
   QT_QPA_PLATFORM=offscreen ./build/flashprint --demo-render check.png --settings 0 --lang <lang>
   ```
4. Open a pull request.

## Add a language

1. Add the code to `FLASHPRINT_LANGUAGES` in `CMakeLists.txt` (Qt locale names: `nl`, `pl`, `tr`, `zh_TW`, `pt_PT`…).
2. Add it with its native name to `kLanguages` in `src/app/Settings.cpp`.
3. Create the `.ts` file and a catalog:
   ```sh
   cmake -S . -B build
   cmake --build build --target update_translations
   cp i18n/catalog/es.json i18n/catalog/<lang>.json   # then translate every value
   python3 scripts/translations/fill_ts.py
   ```
4. Build and test as above, then open a pull request.

## When the code changes

Developers adding or changing interface text run:

```sh
cmake --build build --target update_translations   # refresh the .ts files from the code
python3 scripts/translations/fill_ts.py            # apply catalogs and list missing texts
```

and add the new texts to every catalog. CI runs `fill_ts.py --check` and fails if anything is untranslated.

## Style

- Use the platform's usual terms for things like *clipboard*, *tray*, *Settings*.
- Address the user the way their OS does (for example *você* in Brazilian Portuguese, *du* in German).
- Keep it short: toolbar tooltips and buttons have little room.
