#!/bin/bash
# Build a native, audio-only encoder from the same audited source archives as Windows.
set -euo pipefail
[[ "$(uname -s)" == Darwin && "$(uname -m)" == arm64 ]] || { echo 'Run on Apple Silicon.' >&2; exit 1; }
root="$(cd "$(dirname "$0")/../.." && pwd)"
base="$root/work/macos-codecs"
prefix="$base/prefix"
mkdir -p "$base/src" "$prefix"
export MACOSX_DEPLOYMENT_TARGET=12.0
export CFLAGS='-O2 -std=gnu11 -arch arm64'
export CXXFLAGS='-O2 -arch arm64'
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig"
jobs="${PLUTO_BUILD_JOBS:-2}"
python3 - "$root" "$base/src" <<'PY'
import hashlib,json,pathlib,subprocess,sys
root,dest=map(pathlib.Path,sys.argv[1:]); pins=json.loads((root/'packaging/dependencies.json').read_text())
for name in ['lame-3.100.tar.gz','libogg-1.3.6.tar.xz','libvorbis-1.3.7.tar.xz','opus-1.5.2.tar.gz','ffmpeg-8.1.3.tar.xz']:
    archive=root/'dependency-sources'/name
    if not archive.is_file(): archive=root/'work/packaging'/name
    if not archive.is_file(): raise SystemExit('Missing corresponding source archive: '+name)
    if hashlib.sha256(archive.read_bytes()).hexdigest()!=pins[name]['sha256']:raise SystemExit('Source digest mismatch: '+name)
    subprocess.run(['tar','-xf',str(archive),'-C',str(dest)],check=True)
PY
cd "$base/src/lame-3.100"
./configure --build=arm-apple-darwin --host=arm-apple-darwin --prefix="$prefix" \
  --disable-shared --enable-static --disable-frontend --disable-nasm --disable-dependency-tracking
make -j"$jobs"
make install
for name in libogg-1.3.6 libvorbis-1.3.7 opus-1.5.2; do
  cmake -S "$base/src/$name" -B "$base/$name-build" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_PREFIX_PATH="$prefix" \
    -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTING=OFF \
    -DINSTALL_DOCS=OFF -DOPUS_BUILD_TESTING=OFF -DOPUS_BUILD_PROGRAMS=OFF
  cmake --build "$base/$name-build" --parallel "$jobs"
  cmake --install "$base/$name-build"
done
cd "$base/src/ffmpeg-8.1.3"
./configure --prefix="$prefix" --target-os=darwin --arch=aarch64 --cc=clang --cxx=clang++ \
  --disable-debug --disable-doc --disable-autodetect --disable-network --disable-everything \
  --disable-ffplay --disable-ffprobe --enable-small --enable-static --disable-shared \
  --extra-cflags="-O2 -arch arm64 -mmacosx-version-min=12.0 -I$prefix/include" \
  --extra-ldflags="-arch arm64 -mmacosx-version-min=12.0 -L$prefix/lib" \
  --pkg-config=pkg-config --pkg-config-flags=--static \
  --enable-libmp3lame --enable-libvorbis --enable-libopus \
  --enable-protocol=file,pipe --enable-filter=aresample,aformat,anull \
  --enable-demuxer=wav,mp3,flac,ogg,mov,aiff \
  --enable-muxer=wav,mp3,flac,ogg,opus,ipod,mov,aiff,adts \
  --enable-parser=mpegaudio,flac,vorbis,opus,aac \
  --enable-decoder=pcm_s16le,pcm_s24le,pcm_f32le,pcm_f64le,pcm_s16be,pcm_s24be,mp3,flac,vorbis,opus,aac \
  --enable-encoder=pcm_s16le,pcm_s24le,pcm_f32le,pcm_s16be,pcm_s24be,flac,aac,libmp3lame,libvorbis,libopus
make -j"$jobs"
make install
cp "$prefix/bin/ffmpeg" "$root/packaging/macos/ffmpeg"
"$root/packaging/macos/ffmpeg" -version
python3 - "$base/smoke.wav" <<'PY'
import sys,wave
with wave.open(sys.argv[1],'wb') as out:
    out.setnchannels(2);out.setsampwidth(2);out.setframerate(48000);out.writeframes(bytes(48000*4))
PY
for format in mp3 flac ogg opus m4a aiff; do
  "$root/packaging/macos/ffmpeg" -v error -i "$base/smoke.wav" -t 0.1 "$base/smoke.$format" && rm "$base/smoke.$format"
done
