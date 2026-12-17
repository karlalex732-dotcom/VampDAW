#!/bin/bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
app="${1:-$root/build/macos-arm64/Pluto.app}"
[[ -f "$app/Contents/MacOS/Pluto" ]] || { echo 'Native app was not built.' >&2; exit 1; }
[[ "$(lipo -archs "$app/Contents/MacOS/Pluto")" == arm64 ]] || { echo 'Expected a native arm64 executable.' >&2; exit 1; }
resources="$app/Contents/Resources"
mkdir -p "$resources/licenses" "$root/dist/macos-arm64"
cp "$root/assets/pluto-realistic.icns" "$resources/pluto-realistic.icns"
cp "$root/assets/pluto-realistic.png" "$resources/pluto-realistic.png"
cp "$root/third_party/link/LICENSE.md" "$resources/licenses/Link-GPL.txt"
cp "$root/third_party/link/LICENSE_1_0.txt" "$resources/licenses/Asio-BSL.txt"
cp "$root/LICENSE.txt" "$resources/licenses/Pluto-GPLv3.txt"
cp "$root/THIRD_PARTY_NOTICES.txt" "$resources/licenses/THIRD_PARTY_NOTICES.txt"
if [[ -f "$root/packaging/macos/ffmpeg" ]]; then
  [[ "$(lipo -archs "$root/packaging/macos/ffmpeg")" == arm64 ]] || { echo 'Encoder must be native arm64.' >&2; exit 1; }
  mkdir -p "$app/Contents/MacOS/tools/ffmpeg/bin"
  cp "$root/packaging/macos/ffmpeg" "$app/Contents/MacOS/tools/ffmpeg/bin/ffmpeg"
  chmod 755 "$app/Contents/MacOS/tools/ffmpeg/bin/ffmpeg"
fi
if [[ -d "$root/packaging/macos/runtime/tools" ]]; then
  cp -R "$root/packaging/macos/runtime/tools" "$resources/"
fi
identity="${PLUTO_SIGN_IDENTITY:--}"
# Sign actual Mach-O leaves explicitly. Python headers/data are resources, not code bundles.
while IFS= read -r -d '' binary; do
  if file -b "$binary" | grep -q 'Mach-O'; then
    codesign --force --sign "$identity" "$binary"
    codesign --verify --strict "$binary"
  fi
done < <(find "$app/Contents" -type f -print0)
if [[ -n "${PLUTO_SIGN_IDENTITY:-}" ]]; then
  codesign --force --options runtime --entitlements "$root/packaging/macos/entitlements.plist" --sign "$PLUTO_SIGN_IDENTITY" "$app"
else
  codesign --force --sign - "$app"
fi
codesign --verify --strict "$app"
out="$root/dist/macos-arm64"
pkg="$out/Pluto-0.6.0-alpha-macos-arm64-build612.pkg"
xcrun vtool -show-build "$app/Contents/MacOS/Pluto" > "$out/deployment.txt"
if [[ "${GITHUB_ACTIONS:-}" == true ]]; then
  "$app/Contents/MacOS/tools/ffmpeg/bin/ffmpeg" -version > "$out/codec.txt"
  test -x "$resources/tools/stems/python/bin/python3"
  test -r "$resources/tools/project-import/import_project.py"
fi
pkgbuild --component "$app" --install-location /Applications --version 0.6.0.612 --identifier com.karsei.pluto.pkg "$pkg"
pkgutil --payload-files "$pkg" > "$out/contents.txt"
grep -q 'Pluto.app/Contents/MacOS/Pluto$' "$out/contents.txt"
grep -q 'Pluto.app/Contents/Resources/pluto-realistic.icns$' "$out/contents.txt"
(cd "$out" && shasum -a 256 "$(basename "$pkg")" > SHA256SUMS.txt && shasum -a 256 -c SHA256SUMS.txt)
echo "$pkg"
