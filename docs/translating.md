# Translating

The window speaks 49 languages. Fifteen are complete: English, Dutch, French, German, Italian, Japanese, Korean, Polish, Portuguese (Portugal and
Brazil), Russian, Simplified Chinese, Spanish (Spain and Latin America) and Turkish. The other 34 have 238 of the 344 texts, those that come from
rustyfiles; the rest shows in English.

The texts that rustyfiles does not have are in `tools/words/LANGUAGE.tsv`, one a line: the English text, a tab, the translation.

```text
1 item selected	1 elemento seleccionado
```

## Adding a language's missing texts

1. Get rustyfiles beside Opah, for its translations: `git clone --depth 1 https://github.com/gelenmedya/rustyfiles ../rustyfiles`
2. List what is missing, here for Swedish:

   ```sh
   L=../rustyfiles/crates/rf-app/locales
   python3 tools/gen_words.py $L --missing sv-SE > missing.txt
   ```

3. Write `tools/words/sv-SE.tsv`. `{}`, `{name}` and `{n:03}` stay as they are; `…` stays at the end when it is there. The two texts that are
   only `,` and `.` are the marks inside numbers.
4. Make the table and look at it: `python3 tools/gen_words.py $L > app/word_tables.blood`, then build.

No Python or build at hand? Send the `.tsv` alone. A line there wins over rustyfiles, so it is also the place to correct a text.

The code of a language is the name of its file in rustyfiles' `locales` folder. The name it has in the settings is in `tools/words/names.json`.

## Checking

Texts should fit on buttons and menus; the settings page and the context menu of a file are the tightest places. Arabic, Hebrew and Persian are
written from right to left, but the window itself is not mirrored yet.
