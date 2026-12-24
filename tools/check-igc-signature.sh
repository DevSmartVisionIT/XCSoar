#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright The XCSoar Project
#
# Guard the IGC signature (the G record).
#
# The flight log is only worth something as long as scoring services
# accept it, and they accept it by checking the G record with the keys
# of the released XCSoar.  This script fails as soon as a change makes
# this build sign or verify differently:
#
#  1. logs signed by released XCSoar versions must still verify
#  2. a log written and signed by this build must verify, and must
#     still carry the "XCS" manufacturer code
#  3. the same log must stop verifying after a single edit
#
# Usage: check-igc-signature.sh BIN_DIR

set -eu

BIN=${1:?usage: check-igc-signature.sh BIN_DIR}
DATA=test/data

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "IGC SIGNATURE CHECK FAILED: $*" >&2
  exit 1
}

# succeeds only if vali-xcs accepts the file
verifies() {
  "$BIN/vali-xcs" "$1" >"$tmp/vali.out" 2>&1 &&
    grep -q "Validation check passed" "$tmp/vali.out"
}

echo "1. logs signed by released XCSoar versions"
for f in grecord64a grecord64b grecord65a grecord65b; do
  verifies "$DATA/$f.igc" ||
    fail "$f.igc, signed by a released XCSoar, no longer verifies"
  echo "   ok $f.igc"
done

echo "2. a log written and signed by this build"
"$BIN/RunIGCWriter" "$DATA/01lz1hq1.igc" "$tmp/own.igc" ||
  fail "could not write a log"

[ "$(head -c 4 "$tmp/own.igc")" = "AXCS" ] ||
  fail "the log does not start with the XCS manufacturer code"

points=$(grep -c '^B' "$tmp/own.igc" || true)
[ "$points" -gt 100 ] || fail "the log has only $points fixes"

if grep -q '^G' "$tmp/own.igc"; then
  fail "the unsigned log already has a G record"
fi

if verifies "$tmp/own.igc"; then
  fail "a log without G record verifies"
fi

"$BIN/AppendGRecord" "$tmp/own.igc" || fail "could not sign the log"
grep -q '^G' "$tmp/own.igc" || fail "signing added no G record"
verifies "$tmp/own.igc" || fail "the log signed by this build does not verify"
echo "   ok, $points fixes, signed and verified"

echo "3. the signed log after an edit"
# flip one digit of the time of the first fix
awk '/^B/ && !done {
       c = substr($0, 7, 1)
       $0 = substr($0, 1, 6) (c == "0" ? "1" : "0") substr($0, 8)
       done = 1
     }
     { print }' "$tmp/own.igc" >"$tmp/fix.igc"
cmp -s "$tmp/own.igc" "$tmp/fix.igc" && fail "the fix was not edited"
if verifies "$tmp/fix.igc"; then
  fail "a log with an edited fix still verifies"
fi
echo "   ok, an edited fix is rejected"

# change the name of the pilot
sed 's/Manfred/Manfrad/' "$tmp/own.igc" >"$tmp/pilot.igc"
cmp -s "$tmp/own.igc" "$tmp/pilot.igc" && fail "the pilot was not edited"
if verifies "$tmp/pilot.igc"; then
  fail "a log with an edited header still verifies"
fi
echo "   ok, an edited header is rejected"

echo "IGC signature check passed"
