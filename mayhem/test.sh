#!/usr/bin/env bash
# mayhem/test.sh — runs MediaPipe's upstream gtest suites that build.sh built
# (ngram_hash_ops_utils_test: language-detector tokenizer known answers;
# regex_tokenizer_test: tokenization/vocab known answers) and reports CTRF.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

out="$SRC/mayhem/out"
passed=0; failed=0
for t in ngram_hash_ops_utils_test regex_tokenizer_test; do
  if [ ! -x "$out/$t" ]; then
    echo "missing $out/$t — run mayhem/build.sh first" >&2
    failed=$((failed + 1)); continue
  fi
  log="$(cd "$out/$t.runfiles/_main" && TEST_SRCDIR="$out/$t.runfiles" \
         TEST_WORKSPACE=_main RUNFILES_DIR="$out/$t.runfiles" "$out/$t" 2>&1)"
  rc=$?
  echo "$log"
  ran="$(sed -n 's/^\[==========\] \([0-9]*\) tests\? from .* ran\..*/\1/p' <<<"$log" | tail -1)"
  p="$(sed -n 's/^\[  PASSED  \] \([0-9]*\) tests\?\..*/\1/p' <<<"$log" | tail -1)"
  ran="${ran:-0}"; p="${p:-0}"
  # A suite that ran nothing or exited non-zero counts as one failure.
  if [ "$ran" -eq 0 ] || [ "$rc" -ne 0 ]; then
    f=$(( ran - p )); [ "$f" -gt 0 ] || f=1
  else
    f=$(( ran - p ))
  fi
  passed=$((passed + p)); failed=$((failed + f))
done
emit_ctrf "gtest" "$passed" "$failed" 0
