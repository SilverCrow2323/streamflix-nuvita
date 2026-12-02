#!/usr/bin/env python3
"""Apply a minimal Vita GCC enum-pointer compatibility patch to FFmpeg 6.0."""
from pathlib import Path
import sys

if len(sys.argv) != 3:
    raise SystemExit("usage: patch-ffmpeg-vita.py path/to/libavutil/opt.c path/to/libavformat/hls.c")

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

hls_path = Path(sys.argv[2])
hls_source = hls_path.read_text(encoding="utf-8")
hls_replacements = [
    (
        """    if (!proto_name)
        proto_name = avio_find_protocol_name(url);

    if (!proto_name)
        return AVERROR_INVALIDDATA;""",
        """    if (!proto_name)
        proto_name = avio_find_protocol_name(url);

    /* NuVita custom AVIO handles verified HTTPS URLs without FFmpeg network I/O. */
    if (!proto_name && s->opaque && av_strstart(url, "https://", NULL))
        proto_name = "https";

    if (!proto_name)
        return AVERROR_INVALIDDATA;""",
    ),
    (
        """    if (seg->key_type == KEY_AES_128 || seg->key_type == KEY_SAMPLE_AES) {
        if (strcmp(seg->key, pls->key_url)) {""",
        """    if (seg->key_type != KEY_NONE) {
        av_log(pls->parent, AV_LOG_ERROR,
               "Encrypted HLS streams are not supported by NuVita\\n");
        ret = AVERROR(ENOSYS);
        goto cleanup;
    }

    if (seg->key_type == KEY_AES_128 || seg->key_type == KEY_SAMPLE_AES) {
        if (strcmp(seg->key, pls->key_url)) {""",
    ),
]
for old, new in hls_replacements:
    count = hls_source.count(old)
    if count == 1:
        hls_source = hls_source.replace(old, new, 1)
    elif count == 0 and hls_source.count(new) == 1:
        continue
    else:
        raise SystemExit(f"expected one original or patched HLS block, found {count}: {old[:80]!r}")
hls_path.write_text(hls_source, encoding="utf-8")
print("Applied HTTPS custom-AVIO and encrypted-HLS rejection patches to libavformat/hls.c")
