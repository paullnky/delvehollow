# Delvehollow für die Xbox: UWP-App (Entwicklermodus) aus demselben Spielcode wie die Android-Fassung.
# Grafik: OpenGL ES 3.0 über ANGLE (vcpkg, Triplet x64-uwp) auf Direct3D 11. Ton: XAudio2. Netz: Winsock.
#
# Aufruf (siehe .github/workflows/zip-zu-xbox.yml):
#   cmake -S xbox -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_SYSTEM_NAME=WindowsStore -DCMAKE_SYSTEM_VERSION=10.0
#         -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-uwp
#         -DDVH_CERT_PFX=<Zertifikat.pfx>
#   msbuild build/Delvehollow.sln /p:Configuration=Release /p:Platform=x64 ... (Paket .msix)
cmake_minimum_required(VERSION 3.21)
project(Delvehollow LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
  message(FATAL_ERROR "Bitte mit -DCMAKE_SYSTEM_NAME=WindowsStore -DCMAKE_SYSTEM_VERSION=10.0 erzeugen (UWP).")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ROOT_DIR  ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(GAME_DIR  ${ROOT_DIR}/app/src/main/cpp)
set(ASSET_DIR ${ROOT_DIR}/app/src/main/assets)

# ----- Version aus app/build.gradle (versionName "2.17" -> 2.17.0.0) -----
file(READ ${ROOT_DIR}/app/build.gradle GRADLE_TXT)
string(REGEX MATCH "versionName[ \t]+\"([0-9.]+)\"" _m "${GRADLE_TXT}")
set(DVH_VERSION "${CMAKE_MATCH_1}")
if(NOT DVH_VERSION)
  set(DVH_VERSION "0.0")
endif()
string(REPLACE "." ";" _parts "${DVH_VERSION}")
list(LENGTH _parts _n)
while(_n LESS 4)
  list(APPEND _parts 0)
  list(LENGTH _parts _n)
endwhile()
list(GET _parts 0 _a)
list(GET _parts 1 _b)
list(GET _parts 2 _c)
list(GET _parts 3 _d)
set(DVH_VERSION4 "${_a}.${_b}.${_c}.${_d}")
message(STATUS "Delvehollow ${DVH_VERSION} (Paket ${DVH_VERSION4})")

# Herausgeber muss genau dem Zertifikat entsprechen, mit dem das Paket signiert wird
set(DVH_PUBLISHER "CN=Delvehollow" CACHE STRING "Herausgeber im Paket (= Betreff des Zertifikats)")
set(DVH_EXE "Delvehollow.exe")
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/Package.appxmanifest.in ${CMAKE_CURRENT_BINARY_DIR}/Package.appxmanifest @ONLY)

# ----- ANGLE -----
find_package(unofficial-angle CONFIG REQUIRED)

# ----- Quellen -----
set(PLATFORM_SOURCES
  src/UwpApp.cpp
  src/UwpPlatform.cpp
  src/UwpAudio.cpp
  src/NetWin.cpp
)
# Spielcode, ab 2.33 nach Aufgabe aufgeteilt (dieselben Dateien wie in app/src/main/cpp/CMakeLists.txt)
set(GAME_CPP)
foreach(part main world renderer player entities inventory ui audio save multiplayer achievements shots)
  list(APPEND GAME_CPP ${GAME_DIR}/${part}.cpp)
endforeach()
set(GAME_SOURCES
  ${GAME_CPP}
  ${GAME_DIR}/third_party/stb_vorbis.c
)
add_executable(Delvehollow WIN32
  ${PLATFORM_SOURCES}
  ${GAME_SOURCES}
  ${CMAKE_CURRENT_BINARY_DIR}/Package.appxmanifest
)
set_target_properties(Delvehollow PROPERTIES
  OUTPUT_NAME Delvehollow
  VS_WINRT_EXTENSIONS FALSE            # kein C++/CX: die App benutzt die WinRT-ABI-Schnittstellen direkt
  VS_GLOBAL_AppxBundle Never
  VS_GLOBAL_AppxPackageSigningEnabled true
  VS_GLOBAL_GenerateAppInstallerFile false
)
target_include_directories(Delvehollow PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/compat     # Android-/POSIX-Schnittstellen für die Xbox (vor allem anderen)
  ${GAME_DIR}
  ${GAME_DIR}/core
)
target_compile_definitions(Delvehollow PRIVATE
  DVH_UWP
  EGL_NO_PLATFORM_SPECIFIC_TYPES         # EGL ohne windows.h im Spielcode (Fenstertyp void*)
  _USE_MATH_DEFINES
  NOMINMAX
  WIN32_LEAN_AND_MEAN
  _CRT_SECURE_NO_WARNINGS
  _CRT_NONSTDC_NO_WARNINGS
  _WINSOCK_DEPRECATED_NO_WARNINGS
  UNICODE _UNICODE
)
# /fp:precise: keine zusammengefassten Multiplikationen/Additionen (wie -ffp-contract=off auf Android), Gelände bitgleich
target_compile_options(Delvehollow PRIVATE
  $<$<COMPILE_LANGUAGE:CXX>:/permissive->
  $<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>
  $<$<COMPILE_LANGUAGE:CXX>:/EHsc>
  /utf-8 /bigobj /MP /fp:precise /W3 /wd4244 /wd4267 /wd4305 /wd4018 /wd4146 /wd4996
)
# Spielcode: POSIX-Ergänzungen vorweg einbinden (ssize_t, clock_gettime, localtime_r ...)
set_source_files_properties(${GAME_CPP} PROPERTIES
  COMPILE_OPTIONS "/FI${CMAKE_CURRENT_SOURCE_DIR}/compat/dvh_uwp_prefix.h")
set_source_files_properties(${GAME_DIR}/third_party/stb_vorbis.c PROPERTIES COMPILE_OPTIONS "/W0")

target_link_libraries(Delvehollow PRIVATE
  unofficial::angle::libEGL
  unofficial::angle::libGLESv2
  WindowsApp.lib
  xaudio2.lib
  ws2_32.lib
)

# ----- Inhalt des Pakets -----
# Kachel- und Startbilder
file(GLOB LOGO_FILES ${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.png)
target_sources(Delvehollow PRIVATE ${LOGO_FILES})
set_source_files_properties(${LOGO_FILES} PROPERTIES VS_DEPLOYMENT_CONTENT 1 VS_DEPLOYMENT_LOCATION "Assets")

# Spieldateien (wie assets/ im APK): Assets/game/<Unterordner>
file(GLOB_RECURSE GAME_ASSETS RELATIVE ${ASSET_DIR} ${ASSET_DIR}/*)
foreach(rel IN LISTS GAME_ASSETS)
  get_filename_component(sub "${rel}" DIRECTORY)
  set(full ${ASSET_DIR}/${rel})
  target_sources(Delvehollow PRIVATE ${full})
  if(sub STREQUAL "")
    set(loc "Assets/game")
  else()
    set(loc "Assets/game/${sub}")
  endif()
  set_source_files_properties(${full} PROPERTIES VS_DEPLOYMENT_CONTENT 1 VS_DEPLOYMENT_LOCATION "${loc}" VS_TOOL_OVERRIDE "None")
endforeach()

# ANGLE-Bibliotheken (und was sie brauchen) aus vcpkg ins Paket
set(DVH_DLL_DIR "" CACHE PATH "Ordner mit den DLLs aus vcpkg (installed/x64-uwp/bin)")
if(NOT DVH_DLL_DIR)
  if(DEFINED VCPKG_INSTALLED_DIR)
    set(DVH_DLL_DIR "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin")
  elseif(DEFINED _VCPKG_INSTALLED_DIR)
    set(DVH_DLL_DIR "${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin")
  endif()
endif()
file(GLOB VCPKG_DLLS ${DVH_DLL_DIR}/*.dll)
if(NOT VCPKG_DLLS)
  message(FATAL_ERROR "Keine DLLs von ANGLE gefunden (DVH_DLL_DIR=${DVH_DLL_DIR})")
endif()
target_sources(Delvehollow PRIVATE ${VCPKG_DLLS})
set_source_files_properties(${VCPKG_DLLS} PROPERTIES VS_DEPLOYMENT_CONTENT 1 VS_DEPLOYMENT_LOCATION ".")
message(STATUS "DLLs aus vcpkg: ${VCPKG_DLLS}")

# Header von EGL und OpenGL ES (egl-registry, opengl-registry, ANGLE) liegen neben bin/ in include/. Die ANGLE-Ziele aus vcpkg
# geben diesen Ordner nicht immer weiter, deshalb hier ausdrücklich (nach compat/, das keine EGL-Header enthält).
get_filename_component(DVH_VCPKG_PREFIX "${DVH_DLL_DIR}/.." ABSOLUTE)
if(NOT EXISTS "${DVH_VCPKG_PREFIX}/include/EGL/egl.h" OR NOT EXISTS "${DVH_VCPKG_PREFIX}/include/GLES3/gl3.h")
  message(FATAL_ERROR "EGL/GLES-Header nicht gefunden unter ${DVH_VCPKG_PREFIX}/include")
endif()
target_include_directories(Delvehollow PRIVATE "${DVH_VCPKG_PREFIX}/include")
message(STATUS "EGL/GLES-Header: ${DVH_VCPKG_PREFIX}/include")

# HLSL-Compiler für ANGLE (Teil des Windows SDK, darf mitgeliefert werden)
set(DVH_D3DCOMPILER "" CACHE FILEPATH "Pfad zu d3dcompiler_47.dll (x64)")
if(NOT DVH_D3DCOMPILER)
  set(_pf86 "ProgramFiles(x86)")
  file(GLOB _d3dc "$ENV{${_pf86}}/Windows Kits/10/Redist/D3D/x64/d3dcompiler_47.dll")
  if(_d3dc)
    list(GET _d3dc 0 DVH_D3DCOMPILER)
  endif()
endif()
if(DVH_D3DCOMPILER AND EXISTS "${DVH_D3DCOMPILER}")
  target_sources(Delvehollow PRIVATE ${DVH_D3DCOMPILER})
  set_source_files_properties(${DVH_D3DCOMPILER} PROPERTIES VS_DEPLOYMENT_CONTENT 1 VS_DEPLOYMENT_LOCATION ".")
  message(STATUS "d3dcompiler_47.dll: ${DVH_D3DCOMPILER}")
else()
  message(WARNING "d3dcompiler_47.dll nicht gefunden: ANGLE nutzt dann die Fassung des Systems")
endif()

# Zertifikat zum Signieren (vom Workflow erzeugt); ohne eigenes erzeugt CMake ein vorläufiges
set(DVH_CERT_PFX "" CACHE FILEPATH "Zertifikat (.pfx) zum Signieren des Pakets")
if(DVH_CERT_PFX AND EXISTS "${DVH_CERT_PFX}")
  target_sources(Delvehollow PRIVATE ${DVH_CERT_PFX})
  set_target_properties(Delvehollow PROPERTIES VS_GLOBAL_PackageCertificateKeyFile "${DVH_CERT_PFX}")
endif()
