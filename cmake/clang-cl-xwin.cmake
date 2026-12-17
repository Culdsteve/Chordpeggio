# Cross-compile Windows x64 (MSVC ABI) from Linux with clang-cl + lld-link.
# The Windows SDK and MSVC CRT come from `xwin` (https://github.com/Jake-Shadle/xwin):
#   cargo install xwin && xwin --accept-license --arch x86_64 splat --output ~/winsdk
#   cmake -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/clang-cl-xwin.cmake -DXWIN_DIR=$HOME/winsdk -DCMAKE_BUILD_TYPE=Release
set (CMAKE_SYSTEM_NAME Windows)
set (CMAKE_SYSTEM_VERSION 10.0)
set (CMAKE_SYSTEM_PROCESSOR AMD64)

if (NOT XWIN_DIR)
    set (XWIN_DIR "$ENV{XWIN_DIR}")
endif()
set (CMAKE_TRY_COMPILE_PLATFORM_VARIABLES XWIN_DIR)

find_program (CLANG_CL NAMES clang-cl clang-cl-18 clang-cl-19 clang-cl-17 REQUIRED)
set (CMAKE_C_COMPILER   "${CLANG_CL}")
set (CMAKE_CXX_COMPILER "${CLANG_CL}")
set (CMAKE_LINKER lld-link)
set (CMAKE_RC_COMPILER llvm-rc)
set (CMAKE_MT llvm-mt)
set (CMAKE_AR llvm-lib)

set (_inc "/imsvc ${XWIN_DIR}/crt/include /imsvc ${XWIN_DIR}/sdk/include/ucrt /imsvc ${XWIN_DIR}/sdk/include/um /imsvc ${XWIN_DIR}/sdk/include/shared /imsvc ${XWIN_DIR}/sdk/include/winrt")
set (CMAKE_C_FLAGS_INIT   "--target=x86_64-pc-windows-msvc -fms-compatibility-version=19.40 ${_inc}")
set (CMAKE_CXX_FLAGS_INIT "--target=x86_64-pc-windows-msvc -fms-compatibility-version=19.40 /D_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH /D_CRT_SECURE_NO_WARNINGS ${_inc}")
set (CMAKE_RC_FLAGS_INIT  "-I ${XWIN_DIR}/sdk/include/um -I ${XWIN_DIR}/sdk/include/shared -I ${XWIN_DIR}/crt/include -I ${XWIN_DIR}/sdk/include/ucrt")

set (_lib "/libpath:${XWIN_DIR}/crt/lib/x86_64 /libpath:${XWIN_DIR}/sdk/lib/um/x86_64 /libpath:${XWIN_DIR}/sdk/lib/ucrt/x86_64")
set (CMAKE_EXE_LINKER_FLAGS_INIT    "${_lib}")
set (CMAKE_SHARED_LINKER_FLAGS_INIT "${_lib}")
set (CMAKE_MODULE_LINKER_FLAGS_INIT "${_lib}")

set (CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set (CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set (CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

# xwin ships release CRT libraries only: use the static release runtime everywhere
set (CMAKE_TRY_COMPILE_CONFIGURATION Release)
set (CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
