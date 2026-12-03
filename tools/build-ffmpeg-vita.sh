#!/usr/bin/env bash
set -euo pipefail

: "${VITASDK:?Set VITASDK to the VitaSDK root}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEPS="$ROOT/build/deps"
SRC="$DEPS/ffmpeg-vita"
PREFIX="$ROOT/build/ffmpeg-vita"
REV="3736b0c78da9553b2098dbb0ade0a2e0ddd1753f"

mkdir -p "$DEPS"
if [ ! -d "$SRC/.git" ]; then
    git clone --filter=blob:none --no-checkout https://github.com/fish47/FFmpeg-vita.git "$SRC"
fi
git -C "$SRC" fetch --depth 1 origin "$REV"
git -C "$SRC" checkout --detach "$REV"
python3 "$ROOT/tools/patch-ffmpeg-vita.py" "$SRC/libavutil/opt.c" "$SRC/libavformat/hls.c"

cd "$SRC"
make distclean >/dev/null 2>&1 || true

export PATH="$VITASDK/bin:$PATH"
./configure \
    --prefix="$PREFIX" \
    --target-os=vita \
    --arch=arm \
    --cpu=cortex-a9 \
    --enable-cross-compile \
    --cross-prefix=arm-vita-eabi- \
    --cc=arm-vita-eabi-gcc \
    --ar=arm-vita-eabi-ar \
    --ranlib=arm-vita-eabi-ranlib \
    --strip=arm-vita-eabi-strip \
    --nm=arm-vita-eabi-nm \
    --extra-cflags="-O3 -march=armv7-a -mfpu=neon -mfloat-abi=hard -I$VITASDK/arm-vita-eabi/include" \
    --extra-ldflags="-L$VITASDK/arm-vita-eabi/lib" \
    --enable-vita \
    --enable-static \
    --disable-shared \
    --disable-programs \
    --disable-doc \
    --disable-network \
    --disable-pthreads \
    --disable-w32threads \
    --disable-os2threads \
    --disable-debug \
    --disable-autodetect \
      --disable-everything \
    --enable-avcodec \
    --enable-avformat \
    --enable-avutil \
    --enable-swresample \
    --enable-swscale \
    --enable-demuxer=hls,mpegts,mov,matroska,aac,webvtt \
    --enable-parser=h264,aac,mpeg4video,mpegaudio \
    --enable-decoder=h264_vita,aac_vita,webvtt,movtext,srt \
    --enable-bsf=h264_mp4toannexb,extract_extradata \
    --enable-protocol=file \
    --disable-gpl \
    --disable-version3 \
    --disable-nonfree \
    --disable-postproc \
    --disable-avdevice \
    --disable-avfilter \
    --disable-iconv \
    --disable-bzlib \
    --disable-lzma \
    --disable-zlib

make -j"$(getconf _NPROCESSORS_ONLN)"
make install

printf 'FFmpeg-vita revision: %s\n' "$REV"
printf 'Installed headers: %s/include\n' "$PREFIX"
printf 'Installed libraries:\n'
find "$PREFIX/lib" -maxdepth 1 -type f -name '*.a' -printf '%f\n' | sort
