# Xbox-Anpassungsschicht

Das Spiel selbst (`app/src/main/cpp/android_main.cpp` und `core/`) ist für Android geschrieben. Für die Xbox wird derselbe Code
unverändert übersetzt; diese Header stellen dabei die wenigen Android- und POSIX-Schnittstellen bereit, die das Spiel benutzt
(Fenster, Eingabe, Dateien im Paket, Audio, Protokoll, Thread-Priorität). Umgesetzt sind sie in `xbox/src/`:

| Schnittstelle | auf der Xbox |
|---|---|
| `android_native_app_glue`, `ALooper_pollOnce` | `UwpApp.cpp`: CoreApplication/CoreWindow, Fensterbefehle, Aussetzen/Fortsetzen |
| Controller-Ereignisse (`AInputEvent`) | `UwpApp.cpp`: Windows.Gaming.Input, als Tasten- und Achsen-Ereignisse wie auf Android |
| `AAsset*` (Dateien im APK) | `UwpPlatform.cpp`: Dateien im installierten Paket (`Assets/game/`) |
| `internalDataPath` | `UwpPlatform.cpp`: Ordner LocalState der App |
| `AAudio` | `UwpAudio.cpp`: XAudio2 |
| Sockets (`core/NetSys.h`) | `NetWin.cpp`: Winsock |
| Grafik (EGL, OpenGL ES 3.0) | ANGLE, übersetzt auf Direct3D 11 |

Diese Header binden bewusst kein `windows.h` ein, damit dessen Makros den Spielcode nicht berühren.
