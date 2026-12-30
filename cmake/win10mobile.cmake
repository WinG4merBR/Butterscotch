# CMake toolchain file for the Windows 10 Mobile (UWP) target.
#
# Targets the Universal Windows Platform with a minimum OS version of
# 10.0.14393.0 (Windows 10 Anniversary Update). The ARM target is the primary
# Windows 10 Mobile architecture; pass -DCMAKE_SYSTEM_PROCESSOR=x86/x64/ARM64
# to build for the other UWP processor architectures.
#
# Example:
#   cmake -B build-win10mobile -G "Visual Studio 14 2015 ARM" ^
#         -DPLATFORM=win10mobile -DANGLE_DIR=C:/angle

set(CMAKE_SYSTEM_NAME WindowsStore)

if(NOT WIN10MOBILE_SDK_VERSION)
    set(WIN10MOBILE_SDK_VERSION "10.0.14393.0")
endif()
set(CMAKE_SYSTEM_VERSION ${WIN10MOBILE_SDK_VERSION})

if(NOT CMAKE_SYSTEM_PROCESSOR)
    set(CMAKE_SYSTEM_PROCESSOR ARM)
endif()

if(NOT WIN10MOBILE_MIN_VERSION)
    set(WIN10MOBILE_MIN_VERSION "10.0.14393.0")
endif()

set(CMAKE_SHARED_LINKER_FLAGS_INIT "/APPCONTAINER")
