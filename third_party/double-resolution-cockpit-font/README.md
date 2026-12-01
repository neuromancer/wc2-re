# Wing Commander I-II Double Resolution Cockpit Font

Font by Trov, distributed under CC BY 4.0
([LICENSE.txt](LICENSE.txt), https://creativecommons.org/licenses/by/4.0/).
Contributed to wc1-re in
[issue #29](https://github.com/neuromancer/wc1-re/issues/29) on 2026-11-25 as
`wc_2x_cockpit_font.zip`, last revised the same day with reworked h, i and j
(SHA-256 `e4e2bd07bfcada72bf83006800dbe36c467bb5a5d381f5d88af13db42097ae7e`).
Its English font is kept unmodified here:

| File | From the archive | SHA-256 |
| --- | --- | --- |
| `cockpit-font-2x.bin` | `02_2x` | `481aa87d358cbf493648993fbd27573fdfbe2e2763c104ffc4d2d45074c3443f` |

It redraws FONTS.FNT's section 2, the 6-row cockpit font, at twice its size,
in the layout the game's decompressed fonts use: a 12-row height, ink colour
0xC6 and background 0, then each character's width and offset. Most letters
are twice the original's width; 8 is one column narrower, and X takes
Wing Commander II's shape. Characters 0xF2-0xFF keep the original's symbols,
doubled, which are Wing Commander II's own.

The hi-res HUD fonts option shows cockpit text in it while the game's cockpit
font, as loaded, is the original English one; the Spanish and Polish
catalogs add their letters to that font, so they keep the conversation font.
The archive's German, Spanish and French variants follow the first game's
translations and are not used here. Builds embed the font as C data with
`bin/compileHiResFont.py`; game installations need nothing extra.
