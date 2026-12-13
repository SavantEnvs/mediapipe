#!/usr/bin/env bash
# mayhem/build.sh — builds MediaPipe's fuzz harnesses (mayhem/fuzz) and the
# upstream unit tests test.sh runs, with Bazel. Runs as `mayhem` in /mayhem.
#
# Bazel's whole state (install base, fetched external repositories, action
# outputs) lives in /opt/toolchains/bazel, a fixed $HOME-independent path baked
# into the image by the first (online) build. A re-run resolves everything from
# there and needs no network (Bazel only fetches a repository once).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${BAZEL:=/opt/toolchains/bazel/bin/bazel}"
: "${BAZEL_ROOT:=/opt/toolchains/bazel}"
export CC CXX

cd "$SRC"
# mayhem/fuzz/BUILD links mayhem/fuzz/lsan_off.cc (LeakSanitizer off) into every
# fuzzer and -standalone binary, and the standalone driver copied here into
# every -standalone one.
cp "$STANDALONE_FUZZ_MAIN" mayhem/fuzz/standalone_main.c

# Sanitizers go on every target-configuration compile: abseil's headers change
# container layout/behaviour under ASan, so mixing sanitized and unsanitized
# objects breaks (abseil asserts "Try enabling sanitizers"). SanCov coverage is
# limited to MediaPipe's own sources and the harnesses (commas escaped for
# --per_file_copt), so the fuzzer explores MediaPipe, not protobuf/abseil.
per_file=""
[ -n "$SANITIZER_FLAGS" ] && per_file=",-fsanitize=fuzzer-no-link"
link_opts=()
for f in $SANITIZER_FLAGS; do link_opts+=("--copt=$f" "--linkopt=$f"); done
# Bazel links with the C driver; pull in the C++ parts of the UBSan runtime (vptr).
[ -n "$SANITIZER_FLAGS" ] && link_opts+=("--linkopt=-fsanitize-link-c++-runtime")
engine="$LIB_FUZZING_ENGINE"
[ -n "$engine" ] || engine="-Wl,--as-needed"

bazel_flags=(
  --config=linux
  --jobs="$MAYHEM_JOBS"
  --symlink_prefix=/
  --repo_env=CC="$CC"
  --repo_env=CXX="$CXX"
  --define=MEDIAPIPE_DISABLE_GPU=1
  --check_visibility=false
  --compilation_mode=fastbuild
  --strip=never
  --copt=-O1
  --copt=-g
  --copt=-gdwarf-3
  --host_copt=-O1
  --define=FUZZ_ENGINE="$engine"
  "${link_opts[@]}"
  # last, so it wins over the -g in SANITIZER_FLAGS (DWARF <= 3 for Mayhem)
  --copt=-gdwarf-3
)
[ -n "$per_file" ] && bazel_flags+=("--per_file_copt=^mediapipe/.*,^mayhem/.*@${per_file#,}")

bz() { "$BAZEL" --output_user_root="$BAZEL_ROOT/root" --output_base="$BAZEL_ROOT/base" "$@"; }

targets=(
  //mayhem/fuzz:all
  //mediapipe/tasks/cc/text/language_detector/custom_ops/utils:ngram_hash_ops_utils_test
  //mediapipe/tasks/cc/text/tokenizers:regex_tokenizer_test
)
bz build "${bazel_flags[@]}" "${targets[@]}"
bin="$(bz info "${bazel_flags[@]}" bazel-bin)"

out="$SRC/mayhem/out"
rm -rf "$out"
mkdir -p "$out"
for f in template_parser_fuzzer template_expander_fuzzer zip_utils_fuzzer \
         ngram_tokenize_fuzzer regex_tokenizer_fuzzer validated_graph_config_fuzzer \
         profile_reporter_fuzzer sentencepiece_fuzzer metadata_extractor_fuzzer; do
  install -m 0755 "$bin/mayhem/fuzz/$f" "$out/$f"
  install -m 0755 "$bin/mayhem/fuzz/$f-standalone" "$out/$f-standalone"
done
# Unit tests with their runfiles (test data), run by mayhem/test.sh.
for t in language_detector/custom_ops/utils/ngram_hash_ops_utils_test \
         tokenizers/regex_tokenizer_test; do
  name="$(basename "$t")"
  cp -L "$bin/mediapipe/tasks/cc/text/$t" "$out/$name"
  cp -rL "$bin/mediapipe/tasks/cc/text/$t.runfiles" "$out/$name.runfiles"
done
chmod -R u+w "$out"
echo "built: $(ls "$out")"
