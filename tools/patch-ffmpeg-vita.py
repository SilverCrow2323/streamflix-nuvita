#!/usr/bin/env python3
"""Apply a minimal Vita GCC enum-pointer compatibility patch to FFmpeg 6.0."""
from pathlib import Path
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: patch-ffmpeg-vita.py path/to/libavutil/opt.c")

path = Path(sys.argv[1])
source = path.read_text(encoding="utf-8")
replacements = [
    (
        "AV_PIX_FMT_NB, av_get_pix_fmt,",
        "AV_PIX_FMT_NB, (int (*)(const char *))av_get_pix_fmt,",
    ),
    (
        "AV_SAMPLE_FMT_NB, av_get_sample_fmt,",
        "AV_SAMPLE_FMT_NB, (int (*)(const char *))av_get_sample_fmt,",
    ),
    (
        "get_format(obj, name, search_flags, out_fmt, AV_OPT_TYPE_PIXEL_FMT",
        "get_format(obj, name, search_flags, (int *)out_fmt, AV_OPT_TYPE_PIXEL_FMT",
    ),
    (
        "get_format(obj, name, search_flags, out_fmt, AV_OPT_TYPE_SAMPLE_FMT",
        "get_format(obj, name, search_flags, (int *)out_fmt, AV_OPT_TYPE_SAMPLE_FMT",
    ),
]
for old, new in replacements:
    count = source.count(old)
    if count == 1:
        source = source.replace(old, new, 1)
    elif count == 0 and source.count(new) == 1:
        continue
    else:
        raise SystemExit(f"expected one original or patched occurrence of {old!r}, found {count}")
path.write_text(source, encoding="utf-8")
print("Applied Vita GCC enum-pointer compatibility patch to libavutil/opt.c")
