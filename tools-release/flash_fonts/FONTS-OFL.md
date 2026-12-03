# Fonts embedded in the HV-GTAR flash page (80s rock theme)

Both are subsetted to Basic Latin plus a few punctuation marks and embedded as `data:` WOFF in the page.
Both are licensed under the SIL Open Font License 1.1 (https://openfontlicense.org), which allows
embedding and redistribution with the licence notice kept.

- Bungee, Copyright 2016 The Bungee Project Authors (https://github.com/djrrb/Bungee). `bungee-subset.woff`
- Barlow Condensed, Copyright 2017 The Barlow Project Authors (https://github.com/jpt/barlow).
  `barlow-condensed-bold-subset.woff`, `barlow-condensed-bolditalic-subset.woff`

Subset with: `pyftsubset <font>.ttf --unicodes=U+0020-007E,U+00A0,U+00B7,U+00D7,U+2013,U+2014,U+2018,U+2019,U+201C,U+201D,U+2022,U+2026,U+2192 --flavor=woff`
