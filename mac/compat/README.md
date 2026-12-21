# Mac-Anpassungsschicht

Das Spiel selbst (`app/src/main/cpp/android_main.cpp` und `core/`) ist für Android geschrieben. Für den Mac wird derselbe Code
übersetzt; diese Header stellen dabei die Android-Schnittstellen bereit, die das Spiel benutzt (Fenster, Eingabe, Dateien im
Paket, Audio, Protokoll). Umgesetzt sind sie in `mac/src/`:

| Schnittstelle | auf dem Mac |
|---|---|
| `android_native_app_glue`, `ALooper_pollOnce` | `MacApp.mm`: Programm, Fenster und Menüleiste (Cocoa); Fokus und Pause als `APP_CMD_*` |
| Finger (`AMotionEvent`) | `MacApp.mm`: die freie Maus ist ein Finger |
| Tasten (`AKeyEvent`, `AKEYCODE_*`) | `MacApp.mm`: Tastatur; die gefangene Maus meldet ihre Tasten als Q und F, das Mausrad als Bild auf / Bild ab |
| Controller-Ereignisse | `MacApp.mm`: GameController.framework, als Tasten- und Achsen-Ereignisse wie auf Android |
| `AAsset*` (Dateien im APK) | `MacPlatform.cpp`: Dateien im Programmpaket (`Contents/Resources/assets/`) |
| `internalDataPath` | `MacApp.mm`: `~/Library/Application Support/Delvehollow` |
| `AAudio` | `MacAudio.cpp`: Core Audio (Ausgabe-Einheit auf dem Standardgerät) |
| Sockets (`core/NetSys.h`) | unverändert `core/NetSysPosix.h` (macOS ist ein POSIX-System) |
| Grafik (EGL, OpenGL ES 3.0) | ANGLE, übersetzt auf Metal; Header von Khronos in `mac/khronos/` |
| Java-Aufrufe (`JNIEnv`) | `android/jni_mac.h`: es gibt keine Java-Seite, die Aufrufe laufen nie |

Anders als auf der Xbox braucht es keinen Ersatz für POSIX. Die eine Ausnahme steht in `dvh_mac_prefix.h`, das vor dem
Spielcode eingebunden wird: die Priorität einzelner Threads (`setpriority` mit `SYS_gettid`).

Im Spielcode selbst gibt es wenige Stellen mit `#if defined(DVH_MAC)`: die EGL-Anzeige (Metal), die Bildwiederholrate, die
Dialoge zum Exportieren und Importieren einer Welt, das Schreiben nach der Tastaturbelegung, das Umsehen mit der gefangenen
Maus (`macFrame`, `touchHud`) und die Speicheranzeige. Die Gegenstücke dazu heißen `dvhMac...` und stehen in `mac/src/`.
