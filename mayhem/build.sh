#!/usr/bin/env bash
# Builds the sanitized fuzz harnesses (+ -standalone reproducers) and the project's Unity suites.
# Dependencies come from the in-image cache /opt/toolchains/deps (no network).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS STANDALONE_FUZZ_MAIN
SRC="${SRC:-/mayhem}"
cd "$SRC"

D=/opt/toolchains/deps
DEPS=(
  -DRNS_ARDUINOJSON_SOURCE_DIR=$D/ArduinoJson-7.4.2/src
  -DRNS_MSGPACK_SOURCE_DIR=$D/MsgPack-0.4.2/src
  -DRNS_ARXCONTAINER_SOURCE_DIR=$D/ArxContainer-0.7.0/src
  -DRNS_ARXTYPETRAITS_SOURCE_DIR=$D/ArxTypeTraits-0.3.2/src
  -DRNS_DEBUGLOG_SOURCE_DIR=$D/DebugLog-0.8.4/src
  -DRNS_CRYPTO_SOURCE_DIR=$D/Crypto-984dc89/src
  -DRNS_MICROSTORE_SOURCE_DIR=$D/microStore-d5282e6/src
  -DRNS_UNITY_SOURCE_DIR=$D/Unity-2.6.0/src
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON
)

# 1) Test suites with the project's NORMAL flags (independent of the sanitized build).
cmake -S . -B build/tests -G Ninja "${DEPS[@]}" -DRNS_BUILD_EXAMPLES=OFF -DRNS_BUILD_INTEROP=OFF \
  -DRNS_BUILD_TESTS=ON -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build build/tests -j"$MAYHEM_JOBS"

# 2) Sanitized project + harnesses. -fsanitize=fuzzer-no-link puts SanCov on the library (and the header-only deps), not just the harness TU.
#    Fuzzer and -standalone variants.
#    mayhem/lsan_off.cc (leak detection off, build time) with these $SANITIZER_FLAGS and links it into
#    every fuzz and -standalone binary.
cmake -S mayhem -B build/fuzz -G Ninja "${DEPS[@]}" \
  -DCMAKE_BUILD_TYPE=None \
  -DCMAKE_C_FLAGS="-O1 $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS" \
  -DCMAKE_CXX_FLAGS="-O1 $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
cmake --build build/fuzz -j"$MAYHEM_JOBS"
for h in fuzz_transport_inbound fuzz_bytes_hex fuzz_resource_advertisement fuzz_compress fuzz_identity_decrypt fuzz_persistence_entries fuzz_packet_json fuzz_provisioning_storage; do
  cp -f "build/fuzz/$h" "build/fuzz/$h-standalone" "$SRC/"
done
