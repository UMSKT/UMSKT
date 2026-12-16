# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2023 UMSKT Contributors (et.al.)
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU Affero General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU Affero General Public License for more details.
#
# You should have received a copy of the GNU Affero General Public License
# along with this program.  If not, see <http://www.gnu.org/licenses/>.
#
# @FileCreated by Andrew on 05/30/2023
# @Maintainer Neo

CMAKE_MINIMUM_REQUIRED(VERSION 3.12)
PROJECT(UMSKT VERSION 0.5.0 LANGUAGES C CXX)

# The freestanding Windows build uses clang-retro (https://clang-retro.github.io/).
# Select it with a toolchain file in cmake/toolchains, for example:
#   -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-win-x86.cmake
# Refer to doc/BUILDING.md.
if (WIN32 AND NOT MSVC)
    if (NOT UMSKT_CLANG_RETRO)
        message(WARNING "[UMSKT] The Windows build without MSVC is supported only with the clang-retro toolchain files")
    endif()

    # Size optimization flags (GCC-compatible drivers)
    set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -Os -fno-exceptions -fno-rtti -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -fno-stack-protector")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Os -fno-exceptions -fno-rtti -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -fno-stack-protector")
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -Wl,--gc-sections -Wl,--strip-all")
    
    # Configure windres for resource compilation
    set(CMAKE_RC_COMPILER_INIT windres)
    enable_language(RC)
    # Keep the flags of the toolchain file (the sysroot include folder).
    set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} --use-temp-file -c65001")
    
    # Match resource architecture with target architecture
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} -F pe-i386 --target=pe-i386")
    else()
        set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} -F pe-x86-64 --target=pe-x86-64")
    endif()
    
    set(CMAKE_RC_COMPILE_OBJECT "<CMAKE_RC_COMPILER> <FLAGS> -O coff -I${CMAKE_CURRENT_SOURCE_DIR}/src/windows <DEFINES> -i <SOURCE> -o <OBJECT>")
    
    # Set the Windows resource file for GCC builds
    set(UMSKT_EXE_WINDOWS_EXTRA src/windows/umskt.rc)
endif()

SET(CMAKE_CXX_STANDARD 20)
SET(CMAKE_OSX_SYSROOT "macosx" CACHE PATH "macOS SDK path")

OPTION(BUILD_SHARED_LIBS "Build internal libraries as dynamic" OFF)
OPTION(UMSKT_STATIC_EXE "Link the umskt program statically (Linux with glibc or musl)" OFF)
OPTION(MUSL_STATIC "Earlier name of UMSKT_STATIC_EXE" OFF)
OPTION(MSVC_MSDOS_STUB "Specify a custom MS-DOS stub for a 32-bit MSVC compilation" OFF)
OPTION(WINDOWS_ARM "Enable compilation for Windows on ARM (requires appropriate toolchain)" OFF)
OPTION(UMSKT_BUILD_TESTS "Build the GoogleTest unit tests (targets with a C++ standard library only)" OFF)
OPTION(UMSKT_BUILD_BENCH "Build umskt_bench, the synthetic workloads of doc/BENCHMARKS.md (hosted targets only, not for CI)" OFF)
OPTION(UMSKT_DOS16_PROFILE "Link the sampling profiler of tools/dosprof into the 16-bit MS-DOS program (not for releases)" OFF)
OPTION(UMSKT_BUILD_LIBRARY "Build libumskt with its C interface: static, or shared if BUILD_SHARED_LIBS is ON (hosted builds only)" OFF)

SET(UMSKT_LINK_LIBS ${UMSKT_LINK_LIBS})
SET(UMSKT_LINK_DIRS ${UMSKT_LINK_DIRS})

if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
    SET(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
    SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-dead_strip")
endif()

# Configure ARM-specific settings if enabled
if (WINDOWS_ARM)
    if (MSVC)
        # MSVC ARM64 settings
        set(CMAKE_SYSTEM_PROCESSOR ARM64)
        set(CMAKE_VS_PLATFORM_TOOLSET_HOST_ARCHITECTURE ARM64)
    else()
        # MinGW/GCC ARM settings
        set(CMAKE_SYSTEM_PROCESSOR arm)
        if (CMAKE_CROSSCOMPILING)
            set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -march=armv8-a")
            set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv8-a")
        endif()
    endif()
    message(STATUS "[UMSKT] Configuring for Windows on ARM")
endif()

# The MS-DOS build uses clang-retro with cmake/toolchains/clang-retro-dos32.cmake.
# The program is a 32-bit LE executable with the DOS/32A extender as its stub.
if (UMSKT_CLANG_RETRO_DOS)
    # Without an explicit -O the i386 program is unoptimized, and DOSBox cannot
    # finish key generation in the CI time limit. Use -O2 for every build type.
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2")
    # UMSKT does not use exceptions or RTTI. Without these flags the RAII
    # crypto classes get SjLj unwind tables, which make the program larger.
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -fno-exceptions -fno-rtti")
    set(CMAKE_C_FLAGS_RELEASE "-O2 -DNDEBUG")
    set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")
    if (UMSKT_CLANG_RETRO_DOS16)
        # The default real-mode stack is 4 KiB. The BN fast paths keep their
        # scratch numbers on the stack, so give the program 16 KiB.
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,option,stack=16384")
        message(STATUS "[UMSKT] MS-DOS 16-bit real-mode build with clang-retro (${UMSKT_DOS16_MODEL} model)")
    else()
        message(STATUS "[UMSKT] MS-DOS i386 build with clang-retro (DOS/32A stub)")
    endif()
endif()

##if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
##  SET(BUILD_SHARED_LIBS ON)
##  MESSAGE(STATUS "[UMSKT] macOS has no static library - Shared library forced on")
##endif()

# if we're compiling with MSVC, respect the DEBUG compile option
IF(MSVC)
    SET(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    # /GL (whole program optimization) is for cl.exe only. clang-cl (the
    # ClangCL toolset) does not support it.
    IF(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        SET(UMSKT_MSVC_GL "")
    ELSE()
        SET(UMSKT_MSVC_GL "/GL")
    ENDIF()
    IF(NOT BUILD_SHARED_LIBS)
        SET(CMAKE_CXX_FLAGS_RELEASE "/MT /Os ${UMSKT_MSVC_GL} /GS- /Gy")
        SET(CMAKE_CXX_FLAGS_DEBUG "/MTd")
    ELSE()
        SET(CMAKE_CXX_FLAGS_RELEASE "/MD /Os ${UMSKT_MSVC_GL} /GS- /Gy")
        SET(CMAKE_CXX_FLAGS_DEBUG "/MDd")
    ENDIF()
    SET(CMAKE_EXE_LINKER_FLAGS "/INCREMENTAL:NO /NODEFAULTLIB:MSVCRT /OPT:REF /OPT:ICF")
    SET(CMAKE_ENABLE_EXPORTS ON)
ENDIF()

IF(MUSL_STATIC)
    SET(UMSKT_STATIC_EXE ON)
ENDIF()
IF(UMSKT_STATIC_EXE)
    MESSAGE(STATUS "[UMSKT] Performing a fully static build")
    SET(BUILD_SHARED_LIBS OFF)

    # The umskt target gets -static below. Only the program is static: the
    # unit test programs stay dynamic, because GoogleTest uses getaddrinfo.
    SET(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
ENDIF()

# MinGW on Windows is one freestanding pipeline, compiled -m32 and -m64.
# x86 is the Windows 98 / NT 4.0 PE. x64 uses the same kernel32-only link.
# Every other target uses the same sources with the platform C library.
if (WIN32 AND NOT MSVC)
    SET(UMSKT_FREESTANDING ON)
endif()

# Pack the long numbers of the embedded keys.json (about 55 KB instead of
# 84 KB). The 16-bit MS-DOS build needs it: the text must be smaller than
# 64 KiB. The MS-DOS builds use it by default.
if (UMSKT_CLANG_RETRO_DOS)
    set(UMSKT_PACK_KEYS_DEFAULT ON)
else()
    set(UMSKT_PACK_KEYS_DEFAULT OFF)
endif()
option(UMSKT_PACK_EMBEDDED_KEYS "Pack the decimal numbers of the embedded keys.json" ${UMSKT_PACK_KEYS_DEFAULT})
if (UMSKT_CLANG_RETRO_DOS16 AND NOT UMSKT_DOS16_MODEL MATCHES "^huge" AND NOT UMSKT_PACK_EMBEDDED_KEYS)
    message(WARNING "[UMSKT] The ${UMSKT_DOS16_MODEL} model has a 16-bit size_t. Without "
                    "UMSKT_PACK_EMBEDDED_KEYS the embedded keys.json (more than 64 KiB) cannot load.")
endif()

set(UMSKT_KEYS_EMBED "${CMAKE_BINARY_DIR}/keys_embed.cpp")
add_custom_command(
    OUTPUT "${UMSKT_KEYS_EMBED}"
    COMMAND ${CMAKE_COMMAND} -DINPUT=${CMAKE_SOURCE_DIR}/keys.json -DOUTPUT=${UMSKT_KEYS_EMBED} -DPACK=${UMSKT_PACK_EMBEDDED_KEYS} -P ${CMAKE_SOURCE_DIR}/cmake/embed_keys.cmake
    DEPENDS "${CMAKE_SOURCE_DIR}/keys.json" "${CMAKE_SOURCE_DIR}/cmake/embed_keys.cmake"
    VERBATIM
)

# libumskt sources. The CLI and the unit tests both use this list.
set(UMSKT_LIB_SOURCES
    src/crypto/cpu_features.cpp
    src/crypto/bn_kernels_scalar.cpp
    src/crypto/bn_kernels_mul64.cpp
    src/crypto/bn_kernels_mul16.cpp
    src/crypto/mini_bn.cpp
    src/crypto/mini_ec.cpp
    src/crypto/mini_rand.cpp
    src/crypto/crypto.cpp
    src/libumskt/libumskt.cpp
    src/libumskt/pidgen3/BINK1998.cpp
    src/libumskt/pidgen3/BINK2002.cpp
    src/libumskt/pidgen3/key.cpp
    src/libumskt/pidgen3/util.cpp
    src/libumskt/confid/confid.cpp
    src/libumskt/confid/confid_math.cpp
    src/libumskt/pidgen2/PIDGEN2.cpp
    src/libumskt/debugoutput.cpp
)

# CLI sources, without main.cpp. They are compiled one time as the object
# library umskt_cli_core, which the program and the CLI unit tests use. The
# CLI uses libumskt through the umskt_core object library.
set(UMSKT_CLI_SOURCES
    src/cli/options.cpp
    src/cli/help.cpp
    src/cli/output.cpp
    src/cli/progress.cpp
    src/cli/util.cpp
    src/cli/keysfile.cpp
    src/cli/pidgen.cpp
    src/cli/pidgen2.cpp
    src/cli/confirmationid.cpp
    src/cli/commands.cpp
    src/windows/json.cpp
    ${UMSKT_KEYS_EMBED}
)

# Sources of the program only.
set(UMSKT_SOURCES src/cli/main.cpp)
if (UMSKT_FREESTANDING)
    list(APPEND UMSKT_SOURCES src/windows/crt_win32.cpp src/windows/umskt.rc)
elseif (WIN32)
    list(APPEND UMSKT_SOURCES src/windows/umskt.rc)
endif()

# Version of UMSKT. Release builds give a suffix (for example "-beta" or
# "-nightly.20261215+abc1234") with -DUMSKT_VERSION_SUFFIX=...
set(UMSKT_VERSION_SUFFIX "" CACHE STRING "Suffix of the version string, for example -beta")
set(UMSKT_VERSION_STRING "${PROJECT_VERSION}${UMSKT_VERSION_SUFFIX}")
configure_file(cmake/version.h.in "${CMAKE_BINARY_DIR}/include/umskt/version.h" @ONLY)
message(STATUS "[UMSKT] Version ${UMSKT_VERSION_STRING}")

# libumskt is compiled one time as an object library. The CLI, the optional
# static library and the tests use the same objects. Every compile option and
# definition below is applied to all UMSKT_COMPILE_TARGETS.
add_library(umskt_core OBJECT ${UMSKT_LIB_SOURCES})
target_include_directories(umskt_core PUBLIC "${CMAKE_SOURCE_DIR}/include" "${CMAKE_BINARY_DIR}/include")
# Only the C interface of include/umskt/umskt.h (UMSKT_API) is visible
# outside the shared library. The C++ classes stay internal.
set_target_properties(umskt_core PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)
add_library(umskt_cli_core OBJECT ${UMSKT_CLI_SOURCES})
target_link_libraries(umskt_cli_core PUBLIC umskt_core)
add_executable(umskt ${UMSKT_SOURCES})
if (UMSKT_DOS16_PROFILE)
    if (UMSKT_CLANG_RETRO_DOS16)
        # The profiler writes PROF.BIN; tools/dosprof/dosprof.py reads it with the map.
        target_sources(umskt PRIVATE tools/dosprof/dosprof.cpp)
        set_property(TARGET umskt APPEND_STRING PROPERTY LINK_FLAGS " -Wl,option,map=${CMAKE_BINARY_DIR}/umskt.map")
    else()
        message(WARNING "[UMSKT] UMSKT_DOS16_PROFILE is only for the 16-bit MS-DOS target")
    endif()
endif()
target_link_libraries(umskt PRIVATE umskt_cli_core umskt_core)
if (UMSKT_STATIC_EXE)
    # -static links the C library, the C++ runtime and the compiler runtime
    # statically, with GCC and with clang. It is a link flag, not a compile flag.
    set_property(TARGET umskt APPEND_STRING PROPERTY LINK_FLAGS " -static")
endif()
set(UMSKT_COMPILE_TARGETS umskt umskt_cli_core umskt_core)

if (UMSKT_FREESTANDING)
    set(CMAKE_C_STANDARD_LIBRARIES "")
    set(CMAKE_CXX_STANDARD_LIBRARIES "")

    set(UMSKT_WIN_X86 OFF)
    if (CMAKE_SIZEOF_VOID_P EQUAL 4 OR CMAKE_C_FLAGS MATCHES "(^| )-m32( |$)" OR CMAKE_CXX_FLAGS MATCHES "(^| )-m32( |$)")
        set(UMSKT_WIN_X86 ON)
    endif()

    set(UMSKT_FREE_FLAGS
        -ffreestanding
        -fno-exceptions
        -fno-rtti
        -fno-threadsafe-statics
        -fno-use-cxa-atexit
        -fno-stack-protector
        -fno-unwind-tables
        -fno-asynchronous-unwind-tables
        -fno-tree-vectorize
    )
    # GCC turns some loops into memset/memcpy calls; this flag stops that.
    # clang has no such flag. crt_win32.cpp supplies memset and memcpy.
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        list(APPEND UMSKT_FREE_FLAGS -fno-tree-loop-distribute-patterns)
    endif()
    if (UMSKT_WIN_X86)
        list(APPEND UMSKT_FREE_FLAGS
            -m32
            -march=pentium
            -mtune=pentium
            -mfpmath=387
            -mno-mmx
            -mno-sse
            -mno-sse2
            -mno-3dnow
        )
        set(UMSKT_WIN_ARCH x86)
    else()
        list(APPEND UMSKT_FREE_FLAGS -m64)
        set(UMSKT_WIN_ARCH x64)
    endif()

    foreach (UMSKT_TARGET ${UMSKT_COMPILE_TARGETS})
        target_compile_options(${UMSKT_TARGET} PRIVATE ${UMSKT_FREE_FLAGS})
        target_compile_definitions(${UMSKT_TARGET} PRIVATE
            UMSKT_FREESTANDING
            WINVER=0x0400
            _WIN32_WINNT=0x0400
            NTDDI_VERSION=0x04000000
            NDEBUG
        )
    endforeach()
    if (UMSKT_WIN_X86)
        target_link_options(umskt PRIVATE
            -m32
            -nostdlib
            -nostartfiles
            -nodefaultlibs
            -Wl,--disable-auto-import
            -Wl,--gc-sections
            -Wl,--subsystem,console:4.0
            -Wl,--major-os-version,4
            -Wl,--minor-os-version,0
            -Wl,--major-subsystem-version,4
            -Wl,--minor-subsystem-version,0
            "SHELL:-Xlinker --stack -Xlinker 1048576,4096"
            -Wl,-e,_mainCRTStartup
        )
    else()
        target_link_options(umskt PRIVATE
            -m64
            -nostdlib
            -nostartfiles
            -nodefaultlibs
            -Wl,--disable-auto-import
            -Wl,--gc-sections
            -Wl,--subsystem,console:5.2
            -Wl,--major-os-version,5
            -Wl,--minor-os-version,2
            -Wl,--major-subsystem-version,5
            -Wl,--minor-subsystem-version,2
            "SHELL:-Xlinker --stack -Xlinker 1048576,4096"
            -Wl,-e,mainCRTStartup
        )
    endif()
    # crt_win32.cpp declares __init_array_start and __init_array_end as weak.
    # GNU ld needs them defined; lld resolves a weak undefined symbol to 0.
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_link_options(umskt PRIVATE
            -Wl,--defsym,__init_array_start=0
            -Wl,--defsym,__init_array_end=0
        )
    endif()
    target_link_libraries(umskt PRIVATE kernel32)

    if (UMSKT_WIN_X86)
        add_library(umskt_bn_kernels_sse2 OBJECT src/crypto/bn_kernels_sse2.cpp)
        target_include_directories(umskt_bn_kernels_sse2 PRIVATE "${CMAKE_SOURCE_DIR}/src/crypto")
        target_compile_definitions(umskt_bn_kernels_sse2 PRIVATE
            UMSKT_FREESTANDING
            UMSKT_HAVE_SSE2_KERNELS
            NDEBUG
        )
        target_compile_options(umskt_bn_kernels_sse2 PRIVATE
            -m32
            -O2
            -ffreestanding
            -fno-exceptions
            -fno-rtti
            -fno-threadsafe-statics
            -fno-use-cxa-atexit
            -fno-stack-protector
            -fno-unwind-tables
            -fno-asynchronous-unwind-tables
            -msse2
            -mfpmath=sse
        )
        foreach (UMSKT_TARGET ${UMSKT_COMPILE_TARGETS})
            target_compile_definitions(${UMSKT_TARGET} PRIVATE UMSKT_HAVE_SSE2_KERNELS)
        endforeach()
        target_link_libraries(umskt PRIVATE umskt_bn_kernels_sse2)
        message(STATUS "[UMSKT] SSE2 BN kernels enabled with runtime CPU/OS dispatch")
    endif()

    add_library(umskt_bn_kernels_avx2 OBJECT src/crypto/bn_kernels_avx2.cpp)
    target_include_directories(umskt_bn_kernels_avx2 PRIVATE "${CMAKE_SOURCE_DIR}/src/crypto")
    target_compile_definitions(umskt_bn_kernels_avx2 PRIVATE
        UMSKT_FREESTANDING
        UMSKT_HAVE_AVX2_KERNELS
        NDEBUG
    )
    set(UMSKT_AVX2_FLAGS
        -O2
        -ffreestanding
        -fno-exceptions
        -fno-rtti
        -fno-threadsafe-statics
        -fno-use-cxa-atexit
        -fno-stack-protector
        -fno-unwind-tables
        -fno-asynchronous-unwind-tables
        -mavx2
    )
    if (UMSKT_WIN_X86)
        list(APPEND UMSKT_AVX2_FLAGS -m32)
    else()
        list(APPEND UMSKT_AVX2_FLAGS -m64)
    endif()
    target_compile_options(umskt_bn_kernels_avx2 PRIVATE ${UMSKT_AVX2_FLAGS})
    foreach (UMSKT_TARGET ${UMSKT_COMPILE_TARGETS})
        target_compile_definitions(${UMSKT_TARGET} PRIVATE UMSKT_HAVE_AVX2_KERNELS)
    endforeach()
    target_link_libraries(umskt PRIVATE umskt_bn_kernels_avx2)
    message(STATUS "[UMSKT] AVX2 BN kernels enabled with runtime CPU/OS dispatch")

    # Check the import table, the PE versions and the instructions after
    # each build. The check is a CMake script, so it runs on all hosts.
    if (CMAKE_OBJDUMP)
        set(UMSKT_OBJDUMP "${CMAKE_OBJDUMP}")
    else()
        get_filename_component(UMSKT_COMPILER_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
        find_program(UMSKT_OBJDUMP NAMES llvm-objdump objdump HINTS "${UMSKT_COMPILER_BIN}")
    endif()
    if (UMSKT_OBJDUMP)
        add_custom_command(TARGET umskt POST_BUILD
            COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:umskt> -DOBJDUMP=${UMSKT_OBJDUMP} -DARCH=${UMSKT_WIN_ARCH} -P "${CMAKE_SOURCE_DIR}/cmake/check_win_baseline.cmake"
            COMMENT "Checking umskt for a kernel32-only import table"
            VERBATIM
        )
    else()
        message(WARNING "[UMSKT] objdump not found: the Windows baseline check is off")
    endif()
    message(STATUS "[UMSKT] Freestanding Windows ${UMSKT_WIN_ARCH} (kernel32 only)")
else()
    if (MSVC AND MSVC_MSDOS_STUB)
        set_property(TARGET umskt APPEND PROPERTY LINK_FLAGS /STUB:${MSVC_MSDOS_STUB})
    endif()

    if (${CMAKE_SYSTEM_NAME} MATCHES "Linux")
        install(TARGETS umskt DESTINATION bin)
    endif()

    if (EMSCRIPTEN)
        set(CMAKE_EXECUTABLE_SUFFIX ".html")
        set_target_properties(umskt umskt_core PROPERTIES COMPILE_FLAGS "-Os")
        set_target_properties(umskt PROPERTIES LINK_FLAGS "-Os -sWASM=1")
    endif()

    message(STATUS "[UMSKT] Hosted build using the bundled curve code")
endif()

# Optional library with the C interface of include/umskt/umskt.h, for other
# programs. It holds the same objects as the CLI. It is static, or shared if
# BUILD_SHARED_LIBS is ON. The freestanding Windows, MS-DOS and Emscripten
# builds do not support it. Refer to doc/LIBRARY.md.
set(UMSKT_HAVE_LIBRARY OFF)
if (UMSKT_BUILD_LIBRARY)
    if (UMSKT_FREESTANDING OR UMSKT_CLANG_RETRO_DOS OR EMSCRIPTEN)
        message(WARNING "[UMSKT] UMSKT_BUILD_LIBRARY is ignored for this target")
    else()
        set(UMSKT_HAVE_LIBRARY ON)
        include(GNUInstallDirs)
        add_library(libumskt $<TARGET_OBJECTS:umskt_core>)
        add_library(umskt::libumskt ALIAS libumskt)
        # The objects are C++. Link with the C++ driver, so that programs in
        # C get the C++ runtime that the objects need.
        set_target_properties(libumskt PROPERTIES
            OUTPUT_NAME umskt
            LINKER_LANGUAGE CXX
            PUBLIC_HEADER "include/umskt/umskt.h;${CMAKE_BINARY_DIR}/include/umskt/version.h")
        target_include_directories(libumskt PUBLIC
            $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
            $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
        if (BUILD_SHARED_LIBS)
            # Position-independent objects, and UMSKT_API as dllexport on Windows.
            set_target_properties(umskt_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
            target_compile_definitions(umskt_core PRIVATE UMSKT_BUILDING_LIBRARY)
            set(UMSKT_PC_CFLAGS "")
        else()
            # Programs that link the static library must not use dllimport.
            target_compile_definitions(umskt_core PUBLIC UMSKT_STATIC)
            target_compile_definitions(libumskt INTERFACE UMSKT_STATIC)
            set(UMSKT_PC_CFLAGS "-DUMSKT_STATIC")
        endif()
        # pkg-config: the version of the C interface, and the C++ runtime
        # that a program in C needs with the static library.
        file(STRINGS include/umskt/umskt.h UMSKT_API_VERSION_LINE REGEX "^#define UMSKT_API_VERSION ")
        string(REGEX REPLACE ".* ([0-9]+)$" "\\1" UMSKT_API_VERSION_STRING "${UMSKT_API_VERSION_LINE}")
        # The shared library name carries the version of the C interface.
        set_target_properties(libumskt PROPERTIES
            VERSION ${UMSKT_API_VERSION_STRING}
            SOVERSION ${UMSKT_API_VERSION_STRING})
        if (UMSKT_CLANG_RETRO_FREEBSD)
            # The clang-retro FreeBSD sysroot has no C++ runtime. The library does not need one.
            set(UMSKT_CXX_RUNTIME "")
        elseif (APPLE OR CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_SYSTEM_NAME MATCHES "FreeBSD")
            set(UMSKT_CXX_RUNTIME "c++")
        elseif (MSVC)
            set(UMSKT_CXX_RUNTIME "")
        else()
            set(UMSKT_CXX_RUNTIME "stdc++")
        endif()
        if (UMSKT_CXX_RUNTIME)
            set(UMSKT_PC_LIBS_PRIVATE "-l${UMSKT_CXX_RUNTIME}")
        else()
            set(UMSKT_PC_LIBS_PRIVATE "")
        endif()
        # LINKER_LANGUAGE does not go to the programs that import the static
        # library. Give them the C++ runtime as a link dependency.
        if (NOT BUILD_SHARED_LIBS AND UMSKT_CXX_RUNTIME)
            target_link_libraries(libumskt INTERFACE ${UMSKT_CXX_RUNTIME})
        endif()
        if (BUILD_SHARED_LIBS)
            message(STATUS "[UMSKT] libumskt: shared library with the C interface")
        else()
            message(STATUS "[UMSKT] libumskt: static library with the C interface")
        endif()

        # Install the library, the header, a CMake package and a pkg-config file.
        install(TARGETS libumskt EXPORT umsktTargets
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
            PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/umskt)
        install(EXPORT umsktTargets NAMESPACE umskt::
            FILE umsktConfig.cmake
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/umskt)
        configure_file(cmake/umskt.pc.in "${CMAKE_BINARY_DIR}/umskt.pc" @ONLY)
        install(FILES "${CMAKE_BINARY_DIR}/umskt.pc" DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
    endif()
endif()
if (NOT UMSKT_HAVE_LIBRARY)
    # No library: the C interface is linked into the CLI only. Do not use
    # dllimport or dllexport for it.
    target_compile_definitions(umskt_core PUBLIC UMSKT_STATIC)
endif()

# Synthetic workloads (see doc/BENCHMARKS.md). They need a C++ standard library.
if (UMSKT_BUILD_BENCH)
    if (UMSKT_FREESTANDING OR UMSKT_CLANG_RETRO_DOS OR UMSKT_CLANG_RETRO_FREEBSD OR EMSCRIPTEN)
        message(WARNING "[UMSKT] UMSKT_BUILD_BENCH is ignored for this target")
    else()
        add_executable(umskt_bench bench/bench.cpp)
        target_link_libraries(umskt_bench PRIVATE umskt_core)
        target_include_directories(umskt_bench PRIVATE "${CMAKE_SOURCE_DIR}/src")
        foreach(kernel sse2 avx2)
            if (TARGET umskt_bn_kernels_${kernel})
                target_link_libraries(umskt_bench PRIVATE umskt_bn_kernels_${kernel})
            endif()
        endforeach()
    endif()
endif()

# GoogleTest unit tests (see doc/TESTING.md).
if (UMSKT_BUILD_TESTS)
    # GoogleTest needs a C++ standard library. The freestanding Windows, DOS,
    # FreeBSD (clang-retro) and Emscripten builds do not have one.
    if (UMSKT_FREESTANDING OR UMSKT_CLANG_RETRO_DOS OR UMSKT_CLANG_RETRO_FREEBSD OR EMSCRIPTEN)
        message(WARNING "[UMSKT] UMSKT_BUILD_TESTS is ignored for this target")
    else()
        enable_testing()
        add_subdirectory(tests)
    endif()
endif()
