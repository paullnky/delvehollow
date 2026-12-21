# Delvehollow auf dem Mac

Die Mac-Fassung entsteht aus demselben Projekt wie die APK. Ein weiterer GitHub-Workflow (`zip-zu-mac.yml`) baut aus der
Projekt-ZIP ein Mac-Programm und hängt es als Speicherabbild (`.dmg`) an dasselbe Release. Es läuft auf Macs mit Apple-Chip
und mit Intel-Prozessor, ab macOS 12.

## Einmalig: Workflow ins Repo

Der Workflow `zip-zu-apk.yml` ersetzt beim Update das Repo durch die ZIP, lässt aber den Ordner `.github` unangetastet. Neue
Workflows müssen deshalb einmal von Hand ins Repo:

1. Auf github.com im Repo **Add file → Create new file**.
2. Als Namen `.github/workflows/zip-zu-mac.yml` eingeben.
3. Den Inhalt von `.github/workflows/zip-zu-mac.yml` aus dieser ZIP hineinkopieren und **Commit changes**.

## Jede neue Version

1. Wie bisher: neues Release mit Tag (z. B. `v2.27`) anlegen, die Projekt-ZIP anhängen, veröffentlichen.
2. Die Workflows laufen los. Der Mac-Workflow baut nichts Großes selbst (siehe unten: ANGLE) und sollte nach wenigen Minuten
   fertig sein.
3. Am Release hängt danach zusätzlich `Delvehollow-Mac-v2.27.dmg`.

Das Abbild heißt bewusst nicht `.zip`: Die Workflows für APK und Xbox nehmen die letzte ZIP am Release als Projekt-ZIP.

## Installieren

1. Die `.dmg`-Datei laden und öffnen. Im Fenster **Delvehollow** auf **Programme** ziehen.
2. Delvehollow im Ordner Programme starten.
3. Beim ersten Start meldet macOS, das Programm lasse sich nicht überprüfen: Es ist nicht bei Apple angemeldet (siehe
   unten). Einmalig **Systemeinstellungen → Datenschutz & Sicherheit**, ganz unten bei „Delvehollow“ **Dennoch öffnen**.
   Auf älterem macOS geht auch Rechtsklick auf das Programm → **Öffnen** → **Öffnen**. Im Terminal erledigt das
   `xattr -dr com.apple.quarantine /Applications/Delvehollow.app`.

Ein auf dem eigenen Mac gebautes Programm (siehe „Selbst bauen“) startet ohne diese Meldung.

## Steuerung

| | |
|---|---|
| W A S D, Leertaste | laufen, springen (im Ballon und mit Noclip steigen, Umschalttaste sinken) |
| Maus bewegen | umsehen |
| linke / rechte Maustaste | abbauen und angreifen / setzen und benutzen |
| Mausrad | Platz in der Schnellleiste (auch 1 bis 8) |
| E, M, O | Inventar, Karte, Einstellungen |
| R, X, V, T | essen bzw. gießen, aufstehen bzw. aussteigen, Perspektive, tanzen |
| Esc | gibt die Maus frei; mit freier Maus: einen Schritt zurück (im Spiel ins Menü) |
| Tab | fängt die Maus wieder |
| Ctrl-Cmd-F | Vollbild ein und aus |
| Cmd-Q | beenden (speichert) |

Mit freier Maus ist sie der Finger wie am Handy: Menüs, Inventar und alle Knöpfe lassen sich anklicken, im Spiel heißt ziehen
umsehen, klicken setzen, gedrückt halten abbauen. Im Inventar, auf der Karte und in Menüs ist die Maus von selbst frei. Ein
Controller wird wie am Handy belegt. Liegt das Fenster nicht vorn, hält das Spiel an und speichert.

## Spielstände und Welten

- Die Spielstände liegen in `~/Library/Application Support/Delvehollow` (im Finder: **Gehe zu → Gehe zum Ordner …**). Sie
  bleiben, wenn das Programm gelöscht oder ersetzt wird.
- Welt vom Handy auf den Mac: auf dem Handy exportieren (`.dvw`), die Datei auf den Mac bringen, im Spiel unter
  EINZELSPIELER oben rechts **IMPORTIEREN** und die Datei wählen.
- Welt vom Mac aufs Handy: unter EINZELSPIELER beim Zahnrad der Welt **EXPORTIEREN**, Ort wählen, die Datei aufs Handy
  bringen und dort importieren.

## Selbst bauen (ohne GitHub)

Gebraucht werden nur die Command Line Tools von Xcode (`xcode-select --install`).

    mac/build.sh            # baut build/mac/Delvehollow.app
    mac/build.sh --dmg      # dazu das Abbild zum Weitergeben
    mac/build.sh --dev      # Entwickler-Build mit den Test-Befehlen (eigener Name, eigene Spielstände)

Das Skript sucht die ANGLE-Bibliotheken (`libEGL.dylib`, `libGLESv2.dylib`) in dieser Reihenfolge: im Ordner, den
`--angle ORDNER` nennt, im Ordner `build/angle` (neben oder im Projektordner), sonst in Programmen auf dem Mac, die sie
mitbringen (Electron-Programme wie Visual Studio Code, der Android-Emulator). Enthalten sie nur einen Prozessortyp, entsteht
das Programm nur für diesen.

Für genau das Programm, das der Workflow baut, gehören in `build/angle` die Bibliotheken aus dem Electron-Release (siehe
„ANGLE“): aus `electron-<Version>-darwin-arm64.zip` und `electron-<Version>-darwin-x64.zip` jeweils die beiden Dateien aus
`Electron.app/Contents/Frameworks/Electron Framework.framework/Versions/A/Libraries/` holen und je Bibliothek mit
`lipo -create` zu einer Datei für beide Prozessortypen zusammenfügen. Der Schritt „ANGLE holen“ in `zip-zu-mac.yml` macht
genau das und zeigt die Befehle. Bibliotheken aus einem anderen Programm sind dieselbe Software, aber anders gebaut; mit
denen aus Visual Studio Code (gleiche Electron-Version) lief das Spiel im Test genauso.

## ANGLE

Das Spiel zeichnet mit OpenGL ES 3.0. macOS bringt das nicht mit; die quelloffene Bibliothek ANGLE von Google übersetzt es
auf Metal, die Grafikschnittstelle von macOS (auf der Xbox übersetzt dieselbe Bibliothek auf Direct3D 11). Der Workflow baut
ANGLE nicht selbst, sondern nimmt die fertigen Bibliotheken aus einem Release von Electron, für beide Prozessortypen. Version
und Prüfsummen stehen oben in `zip-zu-mac.yml`:

    ELECTRON_VERSION: v43.8.9
    ELECTRON_SHA256_ARM64: …
    ELECTRON_SHA256_X64: …

Für eine neuere Fassung die Version eintragen und die beiden Prüfsummen aus der Datei `SHASUMS256.txt` desselben Releases
(Zeilen `electron-<Version>-darwin-arm64.zip` und `-darwin-x64.zip`). Die Lizenzen von ANGLE liegen dem Programm bei
(`mac/LIZENZEN.txt`). Welche Fassung von ANGLE im Programm steckt, schreibt das Spiel beim Start ins Protokoll (bei Electron
v43.8.9: `ANGLE 2.1.28051`).

## Signieren

Ohne Entwicklerkonto bei Apple ist das Programm nur „ad hoc“ signiert. Das genügt zum Starten, führt auf fremden Macs aber
zu der Meldung beim ersten Start (siehe oben). Mit einem Konto (Developer ID) ließe sich das Programm signieren
(`mac/build.sh --sign "Developer ID Application: …"`) und bei Apple prüfen lassen; im Workflow ist das nicht eingerichtet.

## Wenn etwas nicht klappt

- Das Spiel schreibt bei jedem Start ein Protokoll `delvehollow.log` in den Ordner der Spielstände (Grafik, Ton, Fehler).
- Start aus dem Terminal zeigt dieselben Meldungen direkt: `/Applications/Delvehollow.app/Contents/MacOS/Delvehollow`
- Angaben beim Start: `--free-mouse` (Maus zu Beginn nicht fangen), `--size 1280x720` (Größe des Fensters), `--data ORDNER`
  (anderer Ordner für die Spielstände).
- Der Workflow scheitert beim Erzeugen des Abbilds (`hdiutil … Resource busy`): Das kommt auf den Mac-Rechnern von GitHub
  gelegentlich vor. `mac/build.sh` versucht es deshalb bis zu fünfmal; reicht das nicht, den Lauf auf GitHub noch einmal
  starten (**Re-run jobs**).
- Der Workflow meldet eine falsche Prüfsumme: Die geladene Electron-Datei passt nicht zu den Werten in `zip-zu-mac.yml`.
  Version und beide Prüfsummen dort müssen zum selben Release gehören (siehe „ANGLE“).

## Technik in Kürze

| Teil | Android | Mac |
|---|---|---|
| Grafik | OpenGL ES 3.0 | OpenGL ES 3.0 über ANGLE auf Metal |
| Ton | AAudio | Core Audio |
| Eingabe | Touch, Tastatur, Controller | Maus, Tastatur, Controller (GameController) |
| Dateien | APK-Assets, interner Speicher | Programmpaket (`Contents/Resources/assets`), Application Support |
| Mehrspieler | Sockets | dieselben Sockets, gleiches Protokoll |

Der Spielcode ist für alle gleich; die Mac-Anpassung steckt in `mac/` (siehe `mac/compat/README.md`).
