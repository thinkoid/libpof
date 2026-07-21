#!/bin/sh
#
# Differential check against the FreeSpace 2 retail loader.
#
# pof-dump emits the model dump (pofer doc/model-dump-spec.md); the sha256
# pinned next to this script is the retail loader's own output over the 176
# retail models, produced by the FS2 port's `pof_dump --model` and verified
# byte-identical from pofer as well. Retail is the only authoritative reading
# of the format. What is pinned here is the three-way agreement, so it cannot
# quietly lapse.
#
# libpof reads loose files, so this needs an unpacked install. Set
# POF_MODELS_DIR, or keep a ../rundir next to the repository. Without either
# the check skips (77) rather than failing.
#
#   pof_oracle.sh <pof-dump-binary> <tests-dir>

set -eu

dump=$1
here=$2

models=${POF_MODELS_DIR:-$here/../../rundir/data/models}

if [ ! -d "$models" ]; then
    echo "check: no model directory ($models); set POF_MODELS_DIR" >&2
    exit 77
fi

tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT

#
# The oracle orders models by lowercased name, compared bytewise. Match it, or
# the whole-corpus dump comes out in a different order and its checksum says
# nothing. (Two retail models are mixed-case: EMPulse and Platform2T-01.)
#
for f in "$models"/*.pof; do
    printf '%s\t%s\n' "$(basename "$f" | tr 'A-Z' 'a-z')" "$f"
done | LC_ALL=C sort | cut -f2 > "$tmp/files"

n=$(wc -l < "$tmp/files" | tr -d ' ')

if [ "$n" -eq 0 ]; then
    echo "check: no models under $models" >&2
    exit 77
fi

while read -r f; do
    "$dump" "$f" 2>/dev/null || exit 1
done < "$tmp/files" > "$tmp/all"

want=$(cat "$here/pof-model.sha256")
have=$(sha256sum < "$tmp/all" | cut -d' ' -f1)

if [ "$want" = "$have" ]; then
    echo "check: corpus ok ($n models)"
else
    echo "check: CORPUS CHECKSUM DIFFERS ($n models)" >&2
    echo "  want $want" >&2
    echo "  have $have" >&2
    echo "  (diff against the FS2 port's 'pof_dump --model <game-root>' or" >&2
    echo "   pofer's 'pof --model' to see which model moved)" >&2
    exit 1
fi
