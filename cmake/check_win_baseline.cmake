# This file is a part of the UMSKT Project
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# Check that a freestanding Windows build of umskt keeps its baseline:
#   - The PE format agrees with the architecture.
#   - x86: OS and subsystem version 4.0 (Windows 95, 98, ME and NT 4.0).
#     x64: OS and subsystem version 5.2 (Windows XP x64 and Server 2003 x64).
#   - The only imported DLL is kernel32.dll.
#   - No import is a function that Windows 98, NT 4.0 or XP x64 does not have.
#   - No AVX-512 or FMA instruction is in the program.
#
# The script works with GNU objdump and with llvm-objdump, on all hosts.
#
#   cmake -DEXE=umskt.exe -DOBJDUMP=llvm-objdump -DARCH=x86 -P check_win_baseline.cmake

cmake_minimum_required(VERSION 3.12)

foreach (UMSKT_ARG EXE OBJDUMP ARCH)
    if (NOT DEFINED ${UMSKT_ARG})
        message(FATAL_ERROR "Windows baseline check: set -D${UMSKT_ARG}")
    endif()
endforeach()
if (NOT ARCH STREQUAL "x86" AND NOT ARCH STREQUAL "x64")
    message(FATAL_ERROR "Windows baseline check: ARCH must be x86 or x64")
endif()
if (NOT EXISTS "${EXE}")
    message(FATAL_ERROR "Windows baseline check failed: missing binary: ${EXE}")
endif()

# Run objdump with the given arguments and put its output in OUT_VAR.
function(umskt_objdump OUT_VAR)
    execute_process(COMMAND "${OBJDUMP}" ${ARGN} "${EXE}"
        OUTPUT_VARIABLE UMSKT_OUT ERROR_VARIABLE UMSKT_ERR RESULT_VARIABLE UMSKT_RC)
    if (NOT UMSKT_RC EQUAL 0)
        message(FATAL_ERROR "Windows baseline check failed: ${OBJDUMP} ${ARGN}: ${UMSKT_ERR}")
    endif()
    set(${OUT_VAR} "${UMSKT_OUT}" PARENT_SCOPE)
endfunction()

# Get the decimal value of a field in the "objdump -p" output.
function(umskt_pe_field TEXT NAME OUT_VAR)
    if ("${TEXT}" MATCHES "\n[ \t]*${NAME}[ \t]+([0-9]+)")
        set(${OUT_VAR} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    else()
        set(${OUT_VAR} "" PARENT_SCOPE)
    endif()
endfunction()

# 1. Format. GNU objdump says pei-*, llvm-objdump says coff-*.
umskt_objdump(UMSKT_FORMAT -f)
if (ARCH STREQUAL "x86")
    set(UMSKT_FORMAT_RE "(pei|coff)-i386")
else()
    set(UMSKT_FORMAT_RE "(pei|coff)-x86-64")
endif()
if (NOT UMSKT_FORMAT MATCHES "${UMSKT_FORMAT_RE}")
    message(FATAL_ERROR "Windows baseline check failed: expected a ${ARCH} PE file")
endif()

# 2. Versions.
umskt_objdump(UMSKT_PE -p)
umskt_pe_field("${UMSKT_PE}" "MajorOSystemVersion" UMSKT_OS_MAJOR)
umskt_pe_field("${UMSKT_PE}" "MinorOSystemVersion" UMSKT_OS_MINOR)
umskt_pe_field("${UMSKT_PE}" "MajorSubsystemVersion" UMSKT_SUB_MAJOR)
umskt_pe_field("${UMSKT_PE}" "MinorSubsystemVersion" UMSKT_SUB_MINOR)
set(UMSKT_VERSIONS "${UMSKT_OS_MAJOR}.${UMSKT_OS_MINOR}/${UMSKT_SUB_MAJOR}.${UMSKT_SUB_MINOR}")
if (ARCH STREQUAL "x86")
    set(UMSKT_WANT_VERSIONS "4.0/4.0")
else()
    set(UMSKT_WANT_VERSIONS "5.2/5.2")
endif()
if (NOT UMSKT_VERSIONS STREQUAL UMSKT_WANT_VERSIONS)
    message(FATAL_ERROR "Windows baseline check failed: expected OS/subsystem version ${UMSKT_WANT_VERSIONS}, got ${UMSKT_VERSIONS}")
endif()

# 3 and 4. Imports.
set(UMSKT_BAD_IMPORTS
    encodepointer decodepointer encodesystempointer decodesystempointer
    gettickcount64 initializecriticalsectionex
    flsalloc flsfree flsgetvalue flssetvalue
    comparestringex lcmapstringex getlocaleinfoex lcidtolocalename localenametolcid
    initializeconditionvariable sleepconditionvariablecs sleepconditionvariablesrw
    wakeconditionvariable wakeallconditionvariable
    initializesrwlock acquiresrwlockexclusive releasesrwlockexclusive tryacquiresrwlockexclusive
    getfileinformationbyhandleex setfileinformationbyhandle
    getfinalpathnamebyhandlea getfinalpathnamebyhandlew
    createsymboliclinka createsymboliclinkw getmodulehandleexa getmodulehandleexw
    iswow64process interlockedcompareexchange64 heapsetinformation
    __getmainargs __wgetmainargs __set_app_type _amsg_exit __p__fmode __p__commode __p__environ
    getnativesysteminfo createtoolhelp32snapshot
    process32first process32firsta process32firstw process32next process32nexta process32nextw
    loadlibraryw
)
set(UMSKT_HITS "")
set(UMSKT_IN_IMPORTS OFF)
string(REPLACE ";" "\;" UMSKT_PE_ESCAPED "${UMSKT_PE}")
string(REPLACE "\n" ";" UMSKT_PE_LINES "${UMSKT_PE_ESCAPED}")
foreach (UMSKT_LINE IN LISTS UMSKT_PE_LINES)
    if (UMSKT_LINE MATCHES "DLL Name:[ \t]*([^ \t]+)")
        set(UMSKT_IN_IMPORTS ON)
        string(TOLOWER "${CMAKE_MATCH_1}" UMSKT_DLL)
        if (NOT UMSKT_DLL STREQUAL "kernel32.dll")
            list(APPEND UMSKT_HITS "DLL ${CMAKE_MATCH_1}")
        endif()
    elseif (UMSKT_IN_IMPORTS AND UMSKT_LINE MATCHES "^[ \t]+[0-9A-Fa-f]+[ \t]+([0-9A-Fa-f]+[ \t]+)?([A-Za-z_][A-Za-z0-9_@]*)[ \t]*$")
        string(REGEX REPLACE "@[0-9]+$" "" UMSKT_NAME "${CMAKE_MATCH_2}")
        string(TOLOWER "${UMSKT_NAME}" UMSKT_NAME_LOWER)
        if (UMSKT_NAME_LOWER IN_LIST UMSKT_BAD_IMPORTS)
            list(APPEND UMSKT_HITS "${UMSKT_NAME}")
        endif()
    endif()
endforeach()
if (UMSKT_HITS)
    string(REPLACE ";" ", " UMSKT_HITS_TEXT "${UMSKT_HITS}")
    message(FATAL_ERROR "Windows baseline check failed: imports outside kernel32, or functions that the baseline Windows does not have: ${UMSKT_HITS_TEXT}")
endif()

# 5. Instructions. The mnemonic is the field after the first tab.
umskt_objdump(UMSKT_DISASM -d)
set(UMSKT_BAD_MNEMONIC "^(vfmadd132pd|vfmadd213pd|vfmadd231pd|v4fmadd|v4fnmadd|vp4dpw|vpopcntd|vpopcntq|vbroadcasti32x|vbroadcasti64x|vbroadcastf32x|vbroadcastf64x|vinserti32x|vinserti64x|vextracti32x|vextracti64x|vpermi2|vpermt2|vpcompress|vpexpand|vpgather[dq][dq]|vpscatter|vgatherpf|vscatterpf)")
string(TOLOWER "${UMSKT_DISASM}" UMSKT_DISASM)
if (UMSKT_DISASM MATCHES "%zmm[0-9]")
    message(FATAL_ERROR "Windows baseline check failed: the program uses AVX-512 registers")
endif()
string(REGEX MATCHALL "\t[a-z0-9]+" UMSKT_MNEMONICS "${UMSKT_DISASM}")
list(REMOVE_DUPLICATES UMSKT_MNEMONICS)
foreach (UMSKT_M IN LISTS UMSKT_MNEMONICS)
    string(STRIP "${UMSKT_M}" UMSKT_M)
    if (UMSKT_M MATCHES "${UMSKT_BAD_MNEMONIC}")
        message(FATAL_ERROR "Windows baseline check failed: forbidden instruction ${UMSKT_M}")
    endif()
endforeach()

message(STATUS "Windows baseline check passed (${ARCH}, kernel32 only): ${EXE}")
