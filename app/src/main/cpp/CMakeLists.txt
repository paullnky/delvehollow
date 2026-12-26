cmake_minimum_required(VERSION 3.22.1)
project(delvehollow LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(APP_GLUE_DIR ${ANDROID_NDK}/sources/android/native_app_glue)
add_library(native_app_glue STATIC ${APP_GLUE_DIR}/android_native_app_glue.c)
target_include_directories(native_app_glue PUBLIC ${APP_GLUE_DIR})

# Einstiegspunkt der NativeActivity darf nicht wegoptimiert werden
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -u ANativeActivity_onCreate")

# ab 1.50: Ogg-Vorbis-Decoder für die Musik (stb_vorbis, gemeinfrei/MIT, als C übersetzt)
# ab 2.33 nach Aufgabe aufgeteilt (bis 2.32 alles in android_main.cpp); den Aufbau beschreibt game.h
add_library(delvehollow SHARED
  main.cpp world.cpp renderer.cpp player.cpp entities.cpp inventory.cpp ui.cpp audio.cpp save.cpp multiplayer.cpp achievements.cpp shots.cpp
  third_party/stb_vorbis.c)
set_source_files_properties(third_party/stb_vorbis.c PROPERTIES COMPILE_FLAGS "-w")
target_include_directories(delvehollow PRIVATE . core)
# Gelände-Mathematik soll auf jedem Gerät bitgleich rechnen (keine zusammengefassten Multiplikationen/Additionen, wie in Java)
target_compile_options(delvehollow PRIVATE -ffp-contract=off)
# ab 2.19: immer mit Optimierung übersetzen. Der Workflow und AndroidIDE bauen die Debug-Variante (assembleDebug), und die
# übersetzt der NDK ohne jede Optimierung (-O0): Bis 2.18 lief der gesamte Spielcode deshalb unoptimiert, mehrfach langsamer als
# nötig (Welt erzeugen, Meshen, Licht, Spielablauf). -O2 rechnet weiter streng nach IEEE (kein -ffast-math, keine
# zusammengefassten Rechenschritte, siehe oben): Die Welt aus einem Seed bleibt bitgleich (geprüft, siehe CHANGELOG 2.19).
# -fno-strict-aliasing und -fwrapv halten das Verhalten an den wenigen Stellen fest, an denen der Compiler bei -O2 sonst freier
# wäre als bei -O0 (Umdeuten von Bytes, Überlauf in Zufalls- und Streuwert-Rechnungen).
# Andere Stufe zum Ausprobieren: gradle -PdvhOpt=-O0 oder in local.properties die Zeile dvh.opt=-O0 (kürzere Übersetzung, z. B.
# beim Bauen auf dem Handy; das Spiel läuft dann wieder so langsam wie bis 2.18).
set(DVH_OPT "-O2" CACHE STRING "Optimierungsstufe des Spielcodes")
target_compile_options(delvehollow PRIVATE ${DVH_OPT} -fno-strict-aliasing -fwrapv)
target_link_libraries(delvehollow native_app_glue EGL GLESv3 android log aaudio)
# ab 1.73: 16-KB-Speicherseiten (Pflicht für Google Play ab Android 15; mit NDK 26 noch nicht von selbst)
target_link_options(delvehollow PRIVATE "-Wl,-z,max-page-size=16384")

# Entwickler-Haken (Ordner dev/, Werkzeuge unter tools/ im Projektordner): nur mit gradle -PdvhDev=1,
# im normalen Build nicht enthalten
option(DVH_DEV "Entwickler-Haken einbauen" OFF)
if(DVH_DEV)
  target_compile_definitions(delvehollow PRIVATE DVH_DEV=1)
endif()

# Stumpfhollow (Versuch): die Welt aus abgestumpften Oktaedern statt Würfeln, als eigene App neben dem Spiel. Nur mit
# gradle -PdvhOkta=1 oder der Zeile dvhOkta=1 in gradle.properties; im normalen Build ist nichts davon enthalten (core/Okta.h).
option(DVH_OKTA "Stumpfhollow: abgestumpfte Oktaeder statt Wuerfel" OFF)
if(DVH_OKTA)
  target_compile_definitions(delvehollow PRIVATE DVH_OKTA=1)
endif()
