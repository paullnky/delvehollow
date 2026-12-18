# Delvehollow auf der Xbox (Entwicklermodus), ohne PC

Die Xbox-Fassung entsteht aus demselben Projekt wie die APK. Ein zweiter GitHub-Workflow (`zip-zu-xbox.yml`) baut aus der
Projekt-ZIP ein Xbox-Paket und hängt es an dasselbe Release. Installiert wird es über das Device Portal der Xbox, das sich in
jedem Browser im Heimnetz öffnen lässt, auch auf dem Handy.

## Einmalig: Xbox in den Entwicklermodus

1. Auf der Xbox im Microsoft Store die App **Xbox Dev Mode** installieren und starten. Sie zeigt einen Code an.
2. Auf dem Handy ein **Entwicklerkonto im Microsoft Partner Center** anlegen (Einzelperson, mit demselben Microsoft-Konto wie
   später). Danach `aka.ms/activatexbox` öffnen und den Code der Xbox eingeben.
3. Zurück auf der Xbox: in der Dev-Mode-App **Switch and restart**. Die Xbox startet im Entwicklermodus mit **Dev Home**.
4. In Dev Home unter **Remote Access Settings** das **Xbox Device Portal** einschalten und einen Benutzernamen und ein
   Kennwort festlegen. Dev Home zeigt die Adresse, etwa `https://192.168.178.40:11443`.

Zurück in den normalen Modus geht es jederzeit über Dev Home (Leave developer mode) bzw. die Dev-Mode-App.

## Einmalig: Workflow ins Repo

Der Workflow `zip-zu-apk.yml` ersetzt beim Update das Repo durch die ZIP, lässt aber den Ordner `.github` unangetastet. Neue
Workflows müssen deshalb einmal von Hand ins Repo:

1. Auf github.com im Repo **Add file → Create new file**.
2. Als Namen `.github/workflows/zip-zu-xbox.yml` eingeben.
3. Den Inhalt von `.github/workflows/zip-zu-xbox.yml` aus dieser ZIP hineinkopieren und **Commit changes**.

Optional, damit das Paket immer mit demselben Zertifikat signiert ist (dann muss es auf der Xbox nur einmal mitinstalliert
werden): zwei Repo-Secrets `XBOX_CERT_PFX_BASE64` (die .pfx-Datei als Base64) und `XBOX_CERT_PASSWORD`. Ohne diese Secrets
erzeugt jeder Lauf ein neues Zertifikat; das ist ebenfalls in Ordnung, es wird dann bei jeder Installation mit hochgeladen.

## Jede neue Version

1. Wie bisher: neues Release mit Tag (z. B. `v2.17`) anlegen, die Projekt-ZIP anhängen, veröffentlichen.
2. Beide Workflows laufen los. Der Xbox-Workflow braucht beim ersten Mal etwa 45 bis 90 Minuten (er baut ANGLE, die
   Übersetzung von OpenGL ES auf Direct3D 11), danach deutlich weniger.
3. Am Release hängen danach zusätzlich:
   - `Delvehollow-Xbox-v2.17.msix` – das Spiel
   - `Delvehollow-Xbox-Zertifikat.cer` – das Zertifikat, mit dem es signiert ist
   - `Microsoft.VCLibs.x64.14.00.appx` – C++-Laufzeit (auf vielen Konsolen schon vorhanden)
4. Die drei Dateien aufs Handy laden.

## Installieren über das Device Portal (Handy-Browser)

1. Handy und Xbox im selben WLAN. Im Browser die Adresse aus Dev Home öffnen (`https://…:11443`).
2. Die Warnung zum Zertifikat der Seite bestätigen (die Xbox nutzt ein eigenes) und mit Benutzername und Kennwort anmelden.
3. Auf der Startseite **Add** (Hinzufügen) wählen.
4. Als Paket `Delvehollow-Xbox-v….msix` auswählen, **Next**.
5. Bei den Abhängigkeiten `Microsoft.VCLibs.x64.14.00.appx` hinzufügen, beim Zertifikat `Delvehollow-Xbox-Zertifikat.cer`.
6. **Start** bzw. **Install**. Nach kurzer Zeit erscheint Delvehollow in Dev Home unter den Apps.

**Wichtig: als Spiel einstufen.** In Dev Home Delvehollow markieren, mit der Ansicht-Taste **View details** öffnen und als
**App type** `Game` wählen. Nur dann bekommt das Spiel die volle Leistung der Konsole (als App nur einen Teil der Grafik
und höchstens 1 GB Speicher).

## Spielstände und Welten

- Die Spielstände liegen im Datenordner der App auf der Xbox. Im Device Portal unter **File explorer → LocalAppData →
  Delvehollow.Game_… → LocalState**.
- Welt vom Handy auf die Xbox: auf dem Handy die Welt exportieren (.dvw), im Device Portal in den Ordner LocalState
  hochladen, im Spiel unter EINZELSPIELER oben rechts **IMPORTIEREN**.
- Welt von der Xbox aufs Handy: im Spiel EXPORTIEREN, die .dvw-Datei liegt dann in LocalState und lässt sich im Device
  Portal herunterladen.
- **Vor dem Deinstallieren** Welten exportieren und herunterladen: Beim Deinstallieren löscht die Xbox den Datenordner.

## Wenn etwas nicht klappt

- Das Spiel schreibt bei jedem Start ein Protokoll `delvehollow.log` in LocalState (Grafik, Ton, Fehler). Im Device Portal
  herunterladen und ansehen bzw. weitergeben.
- Lässt sich ein Update nicht installieren, die alte Fassung in Dev Home deinstallieren (vorher Welten sichern, siehe oben)
  und neu installieren.

## Technik in Kürze

| Teil | Android | Xbox |
|---|---|---|
| Grafik | OpenGL ES 3.0 | OpenGL ES 3.0 über ANGLE auf Direct3D 11 |
| Ton | AAudio | XAudio2 |
| Eingabe | Touch und Controller | Controller (Windows.Gaming.Input), gleiche Belegung |
| Dateien | APK-Assets, interner Speicher | Paket (Assets/game), LocalState |
| Mehrspieler | Sockets | Winsock, gleiches Protokoll |

Der Spielcode ist für beide gleich; die Xbox-Anpassung steckt in `xbox/` (siehe `xbox/compat/README.md`).
