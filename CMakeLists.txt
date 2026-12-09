cmake_minimum_required(VERSION 3.20)
project(ps5_udpvoice LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(CAVES_OUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/caves")
set(CAVES_HEADER "${CAVES_OUT_DIR}/caves_embed.hpp")
file(MAKE_DIRECTORY "${CAVES_OUT_DIR}")

if(DEFINED ENV{PS5_PAYLOAD_SDK})
    set(PS5_SDK_DIR "$ENV{PS5_PAYLOAD_SDK}")
elseif(DEFINED PS5_PAYLOAD_SDK)
    set(PS5_SDK_DIR "${PS5_PAYLOAD_SDK}")
else()
    set(PS5_SDK_DIR "/opt/ps5-payload-sdk")
endif()

add_custom_command(
    OUTPUT "${CAVES_HEADER}"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/gen_caves.py"
        --sdk "${PS5_SDK_DIR}"
        --caves-dir "${CMAKE_CURRENT_SOURCE_DIR}/caves"
        --out-dir "${CAVES_OUT_DIR}"
        --header "${CAVES_HEADER}"
    DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/gen_caves.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/caves/cave.ld"
        "${CMAKE_CURRENT_SOURCE_DIR}/caves/party_cave.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/caves/shellui_cave.c"
    COMMENT "Generating embedded PS5 hook caves (caves_embed.hpp)"
    VERBATIM
)

add_custom_target(gen_caves DEPENDS "${CAVES_HEADER}")

add_executable(ps5_udpvoice
    src/main.cpp
    src/config.cpp
    src/log.cpp
    src/audio_dsp.cpp
    src/udpvoice_proto.cpp
    src/udp_client.cpp
    src/ps5_audio.cpp
    src/party_unlock.cpp
    src/kmem_lock.c
)

set_target_properties(ps5_udpvoice PROPERTIES SUFFIX ".elf")

add_dependencies(ps5_udpvoice gen_caves)

target_include_directories(ps5_udpvoice PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CAVES_OUT_DIR}"
)

target_compile_definitions(ps5_udpvoice PRIVATE UV_PS5=1)

target_compile_options(ps5_udpvoice PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wno-unused-parameter>
    $<$<COMPILE_LANGUAGE:C>:-Wall -Wextra -Wno-unused-parameter>
)

target_link_libraries(ps5_udpvoice PRIVATE
    SceNet
    SceAudioOut
    kernel
    pthread
)

target_link_options(ps5_udpvoice PRIVATE
    -Wl,--wrap=mdbg_copyout
    -Wl,--wrap=mdbg_copyin
    -Wl,--wrap=kernel_proc_copyin
    -Wl,--wrap=kernel_get_vmem_protection
    -Wl,--wrap=kernel_set_vmem_protection
    -Wl,--wrap=kernel_mprotect
    -Wl,--wrap=kernel_dynlib_handle
    -Wl,--wrap=kernel_dynlib_resolve
    -Wl,--wrap=kernel_dynlib_mapbase_addr
    -Wl,--wrap=kernel_get_fw_version
    -Wl,--wrap=kernel_get_ucred_authid
    -Wl,--wrap=kernel_set_ucred_authid
    -Wl,--wrap=kernel_get_ucred_caps
    -Wl,--wrap=kernel_set_ucred_caps
)

# ---------------------------------------------------------------------------
# Read-only offset probe (handoff 3).
#
# Same firmware tables as the real payload, compiled with
# -DPS5TONET_PROBE_ONLY=1 so every mprotect/write/cave path is compiled out.
# It resolves module bases, dumps the candidate bytes, prints a PASS/MISMATCH
# table, and exits. It does not embed the cave images, so it needs no gen_caves
# dependency and cannot link a cave-write call site.
# ---------------------------------------------------------------------------
add_executable(ps5_udpvoice_probe
    src/probe_main.cpp
    src/log.cpp
    src/party_unlock.cpp
    src/kmem_lock.c
)

set_target_properties(ps5_udpvoice_probe PROPERTIES SUFFIX ".elf")

target_include_directories(ps5_udpvoice_probe PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_compile_definitions(ps5_udpvoice_probe PRIVATE UV_PS5=1 PS5TONET_PROBE_ONLY=1)

target_compile_options(ps5_udpvoice_probe PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wno-unused-parameter>
    $<$<COMPILE_LANGUAGE:C>:-Wall -Wextra -Wno-unused-parameter>
)

target_link_libraries(ps5_udpvoice_probe PRIVATE
    kernel
    pthread
)

target_link_options(ps5_udpvoice_probe PRIVATE
    -Wl,--wrap=mdbg_copyout
    -Wl,--wrap=mdbg_copyin
    -Wl,--wrap=kernel_proc_copyin
    -Wl,--wrap=kernel_get_vmem_protection
    -Wl,--wrap=kernel_set_vmem_protection
    -Wl,--wrap=kernel_mprotect
    -Wl,--wrap=kernel_dynlib_handle
    -Wl,--wrap=kernel_dynlib_resolve
    -Wl,--wrap=kernel_dynlib_mapbase_addr
    -Wl,--wrap=kernel_get_fw_version
    -Wl,--wrap=kernel_get_ucred_authid
    -Wl,--wrap=kernel_set_ucred_authid
    -Wl,--wrap=kernel_get_ucred_caps
    -Wl,--wrap=kernel_set_ucred_caps
)
