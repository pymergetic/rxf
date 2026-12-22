"""The band viewer: an off-band, reader-only window onto a band file.

The viewer lives in ``tools/viewer/`` and never hangs inside
``src/`` — one face, many readers. The tool consumes the python
seat binding (``pymergetic.rxf.intrinsic.band`` open/walk, the
core doors find/measure/word_get/len_get/bytes_get) — the same
faces ``tests/test_rxf_band_reader.py`` drives.

A packed ``[seat][band]`` image opens via the bootstrap scan
(``unpack``) — the law of ``tests/test_rxf_pack_seated.py``.
"""
