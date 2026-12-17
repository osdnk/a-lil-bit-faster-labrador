#!/bin/sh
set -e
REPO=$(realpath "${1:?repo dir}")
MODE=${2:-full}
KIT=$(cd "$(dirname "$0")" && pwd)
BIN=$(mktemp -p "${TMPDIR:-/tmp}" fp.XXXXXX)
BASE="$KIT/baseline_fp.txt"
if [ -n "$LOGQ" ]; then EXTRA_CFLAGS="$EXTRA_CFLAGS -DLOGQ=$LOGQ"; export EXTRA_CFLAGS; BASE="$KIT/baseline_fp_q$LOGQ.txt"; MODE=altq; fi
"$KIT/build.sh" "$REPO" "$BIN"
"$BIN" "$MODE" 1 2>/dev/null | grep -E "^(r=|LDR)" > "$BIN.out"
rm -f "$BIN"
cat "$BIN.out"
fail=0
while read -r line; do
  key=$(echo "$line" | awk '{print $1,$2,$3,$4}')
  fp=$(echo "$line" | grep -o 'fp=[0-9a-f]*')
  ok=$(echo "$line" | grep -o 'ok=[01]')
  ref=$(grep -F "$key " "$BASE" | grep -o 'fp=[0-9a-f]*' || true)
  if [ "$ok" != "ok=1" ] || [ "$fp" != "$ref" ]; then echo "MISMATCH: $key got $fp $ok expected $ref"; fail=1; fi
done < "$BIN.out"
rm -f "$BIN.out"
[ $fail = 0 ] && echo "ALL FINGERPRINTS MATCH BASELINE" || { echo "FINGERPRINT CHECK FAILED"; exit 1; }
