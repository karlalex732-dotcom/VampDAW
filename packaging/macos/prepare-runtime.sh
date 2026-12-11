#!/bin/bash
# Relocatable, native ARM Python. It lives inside the app, never in system Python.
set -euo pipefail
[[ "$(uname -s)" == Darwin && "$(uname -m)" == arm64 ]] || exit 1
root="$(cd "$(dirname "$0")/../.." && pwd)"
stage="$root/packaging/macos/runtime/tools"
archive="$root/work/cpython-3.12.16-20261211-macos-arm64.tar.gz"
url='https://github.com/astral-sh/python-build-standalone/releases/download/20261211/cpython-3.12.16%2B20261211-aarch64-apple-darwin-install_only_stripped.tar.gz'
digest='3bd0bed8be496ce15ab7cd4e6d0426a43d72c238c3e101a618f078b8204ce937'
mkdir -p "$root/work" "$stage/stems" "$stage/project-import"
if [[ ! -f "$archive" ]]; then curl --fail --location --retry 3 "$url" -o "$archive"; fi
[[ "$(shasum -a 256 "$archive" | cut -d ' ' -f1)" == "$digest" ]] || { echo 'Python source digest mismatch.' >&2; exit 1; }
tar -xzf "$archive" -C "$stage/stems"
python="$stage/stems/python/bin/python3"
[[ "$(lipo -archs "$python")" == arm64 ]] || exit 1
cp "$root/tools/project-import/import_project.py" "$stage/project-import/"
for file in separate.py wind_model.py wind-models.json; do cp "$root/tools/stems/$file" "$stage/stems/"; done
cp -R "$root/tools/stems/configs" "$root/tools/stems/vendor" "$stage/stems/"
if [[ "${PLUTO_WITH_STEMS:-1}" == 1 ]]; then
  "$python" -I -m pip install --no-cache-dir -r "$root/packaging/macos/requirements-stems.txt"
  "$python" -I -c 'import numpy,soundfile,torch,torchaudio,demucs; assert not torch.version.cuda; print("Native Apple Silicon stem dependencies ready",torch.__version__)'
fi
"$python" -I -B "$stage/project-import/import_project.py" --help >/dev/null
cp "$root/packaging/macos/requirements-stems.txt" "$stage/stems/requirements-macos.txt"
printf '%s\n%s\n' "$url" "$digest" > "$stage/stems/python-provenance.txt"
