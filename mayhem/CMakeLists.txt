# Fuzz-harness project: pulls the upstream library in via add_subdirectory (sanitized with the flags
# build.sh passes) and links each harness against it. Not part of upstream's CMake tree.
cmake_minimum_required(VERSION 3.15)
project(microreticulum_fuzz LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(RNS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(RNS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(RNS_BUILD_INTEROP OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/.. upstream EXCLUDE_FROM_ALL)

set(HARNESSES fuzz_transport_inbound fuzz_bytes_hex fuzz_resource_advertisement fuzz_compress fuzz_identity_decrypt fuzz_persistence_entries fuzz_packet_json fuzz_provisioning_storage)

# LLVM's run-once driver is C: compile it as C so LLVMFuzzerTestOneInput keeps C linkage.
add_library(standalone_main OBJECT $ENV{STANDALONE_FUZZ_MAIN})
set_source_files_properties($ENV{STANDALONE_FUZZ_MAIN} PROPERTIES LANGUAGE C)
add_library(lsan_off OBJECT lsan_off.cc)

add_executable(gen_seeds EXCLUDE_FROM_ALL harnesses/gen_seeds.cpp)
target_link_libraries(gen_seeds PRIVATE microReticulum)

foreach(h IN LISTS HARNESSES)
  add_executable(${h} harnesses/${h}.cpp $<TARGET_OBJECTS:lsan_off>)
  target_link_libraries(${h} PRIVATE microReticulum)
  target_link_options(${h} PRIVATE $ENV{LIB_FUZZING_ENGINE})
  add_executable(${h}-standalone harnesses/${h}.cpp $<TARGET_OBJECTS:lsan_off> $<TARGET_OBJECTS:standalone_main>)
  target_link_libraries(${h}-standalone PRIVATE microReticulum)
endforeach()
