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
PROJECT(UMSKT)

# Use TDM-GCC on a Windows host if it is installed and MSVC is not in use.
# Set UMSKT_TDM_GCC_ROOT to use a different TDM-GCC folder.
# Do not change the compiler when you cross-compile from a different host.
set(UMSKT_TDM_GCC_ROOT "C:/TDM-GCC-64" CACHE PATH "TDM-GCC root folder")
if (WIN32 AND NOT MSVC)
    if (CMAKE_HOST_WIN32 AND EXISTS "${UMSKT_TDM_GCC_ROOT}/bin/g++.exe")
        set(CMAKE_C_COMPILER "${UMSKT_TDM_GCC_ROOT}/bin/gcc.exe" CACHE FILEPATH "C Compiler" FORCE)
        set(CMAKE_CXX_COMPILER "${UMSKT_TDM_GCC_ROOT}/bin/g++.exe" CACHE FILEPATH "C++ Compiler" FORCE)
        set(CMAKE_RC_COMPILER "${UMSKT_TDM_GCC_ROOT}/bin/windres.exe")
        message(STATUS "[UMSKT] Using TDM-GCC in ${UMSKT_TDM_GCC_ROOT}")
    else()
        message(STATUS "[UMSKT] TDM-GCC not found, using the toolchain compiler")
    endif()
    
    # Add size optimization flags for GCC
    set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -Os -s -fno-exceptions -fno-rtti -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -fno-stack-protector")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Os -s -fno-exceptions -fno-rtti -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -fno-stack-protector")
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -Wl,--gc-sections -Wl,--strip-all")
    
    # Configure windres for resource compilation
    set(CMAKE_RC_COMPILER_INIT windres)
    enable_language(RC)
    set(CMAKE_RC_FLAGS "--use-temp-file -c65001")
    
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

SET(CMAKE_CXX_STANDARD 17)
SET(CMAKE_OSX_SYSROOT "macosx" CACHE PATH "macOS SDK path")

OPTION(BUILD_SHARED_LIBS "Build internal libraries as dynamic" OFF)
OPTION(MUSL_STATIC "Enable fully static builds in a muslc environment (i.e. Alpine Linux)" OFF)
OPTION(DJGPP "Build the MS-DOS executable with DJGPP" OFF)
OPTION(MSVC_MSDOS_STUB "Specify a custom MS-DOS stub for a 32-bit MSVC compilation" OFF)
OPTION(WINDOWS_ARM "Enable compilation for Windows on ARM (requires appropriate toolchain)" OFF)
OPTION(UMSKT_BUILD_TESTS "Build the libumskt known-vector tests (hosted builds only)" OFF)
OPTION(UMSKT_BUILD_LIBRARY "Build libumskt as a static library (hosted builds only)" OFF)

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

IF(DJGPP)
    SET(CMAKE_SYSTEM_NAME MSDOS)
    SET(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
    SET(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
    SET(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
    SET(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
    # The DOS workflow has no CMAKE_BUILD_TYPE, so without an explicit -O the
    # i386 binary is unoptimized and DOSBox 0.74 cannot finish key generation
    # inside its 30 second timeout.
    SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -march=i386 -mtune=i386 -mno-sse -mno-sse2 -mno-mmx -mno-3dnow -mno-ssse3 -mno-sse3 -mno-sse4 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-fma -mno-fma4")
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -march=i386 -mtune=i386 -mno-sse -mno-sse2 -mno-mmx -mno-3dnow -mno-ssse3 -mno-sse3 -mno-sse4 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-fma -mno-fma4")
    
    MESSAGE(STATUS "[UMSKT] Using i386 target for DOS DGJPP with stub: ${CWSDSTUB_LOCATION}")
ENDIF()

##if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
##  SET(BUILD_SHARED_LIBS ON)
##  MESSAGE(STATUS "[UMSKT] macOS has no static library - Shared library forced on")
##endif()

# if we're compiling with MSVC, respect the DEBUG compile option
IF(MSVC)
    SET(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    IF(NOT BUILD_SHARED_LIBS)
        SET(CMAKE_CXX_FLAGS_RELEASE "/MT /Os /GL /GS- /Gy")
        SET(CMAKE_CXX_FLAGS_DEBUG "/MTd")
    ELSE()
        SET(CMAKE_CXX_FLAGS_RELEASE "/MD /Os /GL /GS- /Gy")
        SET(CMAKE_CXX_FLAGS_DEBUG "/MDd")
    ENDIF()
    SET(CMAKE_EXE_LINKER_FLAGS "/INCREMENTAL:NO /NODEFAULTLIB:MSVCRT /OPT:REF /OPT:ICF")
    SET(CMAKE_ENABLE_EXPORTS ON)
ENDIF()

IF(MUSL_STATIC)
    MESSAGE(STATUS "[UMSKT] Performing a fully static build using muslc")
    SET(BUILD_SHARED_LIBS OFF)

    SET(CMAKE_EXE_LINKER_FLAGS "-static -static-libgcc -static-libstdc++")
    SET(CMAKE_SHARED_LINKER_FLAGS "-static -static-libgcc -static-libstdc++")
    SET(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
    SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -static-libgcc -static-libstdc++")
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static-libgcc -static-libstdc++")
ENDIF()

# MinGW on Windows is one freestanding pipeline, compiled -m32 and -m64.
# x86 is the Windows 98 / NT 4.0 PE. x64 uses the same kernel32-only link.
# Every other target uses the same sources with the platform C library.
if (WIN32 AND NOT MSVC AND NOT DJGPP)
    SET(UMSKT_FREESTANDING ON)
endif()

set(UMSKT_KEYS_EMBED "${CMAKE_BINARY_DIR}/keys_embed.cpp")
add_custom_command(
    OUTPUT "${UMSKT_KEYS_EMBED}"
    COMMAND ${CMAKE_COMMAND} -DINPUT=${CMAKE_SOURCE_DIR}/keys.json -DOUTPUT=${UMSKT_KEYS_EMBED} -P ${CMAKE_SOURCE_DIR}/cmake/embed_keys.cmake
    DEPENDS "${CMAKE_SOURCE_DIR}/keys.json" "${CMAKE_SOURCE_DIR}/cmake/embed_keys.cmake"
    VERBATIM
)

# libumskt sources. The CLI and the unit tests both use this list.
set(UMSKT_LIB_SOURCES
    src/crypto/cpu_features.cpp
    src/crypto/bn_kernels_scalar.cpp
    src/crypto/mini_bn.cpp
    src/crypto/mini_ec.cpp
    src/crypto/mini_rand.cpp
    src/libumskt/libumskt.cpp
    src/libumskt/pidgen3/BINK1998.cpp
    src/libumskt/pidgen3/BINK2002.cpp
    src/libumskt/pidgen3/key.cpp
    src/libumskt/pidgen3/util.cpp
    src/libumskt/confid/confid.cpp
    src/libumskt/pidgen2/PIDGEN2.cpp
    src/libumskt/debugoutput.cpp
)

# CLI sources. The CLI uses libumskt through the umskt_core object library.
set(UMSKT_SOURCES
    src/cli/main.cpp
    src/cli/options.cpp
    src/cli/help.cpp
    src/cli/output.cpp
    src/cli/progress.cpp
    src/cli/util.cpp
    src/cli/keysfile.cpp
    src/cli/pidgen.cpp
    src/cli/confirmationid.cpp
    src/windows/json.cpp
    ${UMSKT_KEYS_EMBED}
)

if (UMSKT_FREESTANDING)
    list(APPEND UMSKT_SOURCES src/windows/crt_win32.cpp src/windows/umskt.rc)
elseif (WIN32)
    list(APPEND UMSKT_SOURCES src/windows/umskt.rc)
endif()

# libumskt is compiled one time as an object library. The CLI, the optional
# static library and the tests use the same objects. Every compile option and
# definition below is applied to both UMSKT_COMPILE_TARGETS.
add_library(umskt_core OBJECT ${UMSKT_LIB_SOURCES})
add_executable(umskt ${UMSKT_SOURCES})
target_link_libraries(umskt PRIVATE umskt_core)
set(UMSKT_COMPILE_TARGETS umskt umskt_core)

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
        -fno-tree-loop-distribute-patterns
    )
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
            -Wl,--defsym,__init_array_start=0
            -Wl,--defsym,__init_array_end=0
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

    get_filename_component(UMSKT_GCC_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    find_program(UMSKT_OBJDUMP NAMES objdump HINTS "${UMSKT_GCC_BIN}")
    # The import-table check needs PowerShell, so run it on a Windows host only.
    if (UMSKT_OBJDUMP AND CMAKE_HOST_WIN32)
        add_custom_command(TARGET umskt POST_BUILD
            COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_SOURCE_DIR}/tools/check-win-baseline.ps1" -Exe "$<TARGET_FILE:umskt>" -Objdump "${UMSKT_OBJDUMP}" -Arch "${UMSKT_WIN_ARCH}"
            COMMENT "Checking umskt for a kernel32-only import table"
            VERBATIM
        )
    endif()
    message(STATUS "[UMSKT] Freestanding Windows ${UMSKT_WIN_ARCH} (kernel32 only)")
else()
    if (DJGPP)
        message(STATUS "[UMSKT] Configuring DJGPP post-build commands")
        set_target_properties(umskt PROPERTIES SUFFIX ".exe")
        add_custom_command(TARGET umskt POST_BUILD
            COMMAND ${DJGPP_BIN_LOCATION}/exe2coff $<TARGET_FILE:umskt>
            COMMAND ${CMAKE_COMMAND} -E cat ${CWSDSTUB_LOCATION} $<TARGET_FILE_DIR:umskt>/umskt > $<TARGET_FILE:umskt>
            COMMAND ${CMAKE_COMMAND} -E rm $<TARGET_FILE_DIR:umskt>/umskt
        )
        message(STATUS "[UMSKT] CWSDSTUB_LOCATION set to: ${CWSDSTUB_LOCATION}")
        message(STATUS "[UMSKT] DJGPP_BIN_LOCATION set to: ${DJGPP_BIN_LOCATION}")
    endif()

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

# Optional static library for other programs. It holds the same objects as
# the CLI. The freestanding, DJGPP and Emscripten builds do not support it.
if (UMSKT_BUILD_LIBRARY)
    if (UMSKT_FREESTANDING OR DJGPP OR EMSCRIPTEN)
        message(WARNING "[UMSKT] UMSKT_BUILD_LIBRARY is ignored for this target")
    else()
        add_library(libumskt STATIC $<TARGET_OBJECTS:umskt_core>)
        set_target_properties(libumskt PROPERTIES OUTPUT_NAME umskt)
        if (${CMAKE_SYSTEM_NAME} MATCHES "Linux")
            install(TARGETS libumskt DESTINATION lib)
        endif()
    endif()
endif()

# Known-vector tests. They need a hosted C library, so they are not
# available for the freestanding Windows, DJGPP or Emscripten builds.
if (UMSKT_BUILD_TESTS)
    if (UMSKT_FREESTANDING OR DJGPP OR EMSCRIPTEN)
        message(WARNING "[UMSKT] UMSKT_BUILD_TESTS is ignored for this target")
    else()
        enable_testing()
        add_subdirectory(tests)
    endif()
endif()
