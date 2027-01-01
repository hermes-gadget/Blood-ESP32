# Third-party notices

Blood-ESP32 is an independent development distribution of the Blood compiler. The notices below
cover the upstream work it is derived from and the toolchains it builds on.

## Blood

Source: <https://github.com/anomalyco/blood> · baseline `f7d9eb3e638c7ec3cf9be08106c6a36b1f4e230d`

```
MIT License

Copyright (c) 2026 Anomaly

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## LLVM / Clang (Espressif fork: `espressif/llvm-project`)

The LLVM project is distributed under the Apache License v2.0 with LLVM Exceptions
(<https://llvm.org/LICENSE.txt>). The Espressif fork adds Xtensa targets under the same licence.
The licence text is linked here, not reproduced in this repository.

## ESP-IDF (`espressif/esp-idf`)

Apache License 2.0 — <https://github.com/espressif/esp-idf/blob/master/LICENSE>. Linked, not
reproduced in this repository.

## Other Espressif tools

`esptool`, `idf-python` and the ESP-IDF tools installer carry their own upstream licences; their
versions and notices are recorded when a version is pinned.

## Fonts, libraries and data shipped by upstream Blood

Upstream Blood carries its own `THIRD-PARTY-NOTICES.md` (fonts, Unicode data and other bundled
material). It is retained unmodified in the pinned source and applies to Blood-ESP32 as well.
