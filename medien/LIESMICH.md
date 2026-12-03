# Delvehollow – Medien

Alle Texturen und Geräusche des Spiels als einzelne Dateien zum Anschauen und Anhören (Stand 1.72).

Das Spiel selbst liest diese Dateien nicht: Die Texturen stecken im Programmcode (`app/src/main/cpp/core/*Textures*.h`, einige
berechnet das Spiel beim Start), die Geräusche in `SoundData.h`, in `app/src/main/assets/sounds` oder werden im Spiel erzeugt.
Änderungen an diesen Dateien wirken sich deshalb nicht auf das Spiel aus.

## texturen
- Jede Datei ist eine Kachel mit 16 x 16 Pixeln (PNG mit Transparenz), so wie sie im Spiel verwendet wird.
- `bloecke`, `gegenstaende`, `tiere`, `spieler`, `heissluftballon`, `himmel_und_effekte`: nach Art sortiert.
- Tierteile und Spielerteile nutzen nur den Ausschnitt oben links, der zur Größe des Körperteils passt (16 Pixel je Block).
- `atlas_gesamt.png`: alle Kacheln zusammen (512 x 512), wie sie auf die Grafikkarte geladen werden.
- `liste.txt`: Nummer jeder Kachel im Atlas und die zugehörige Datei.

## geraeusche
- WAV, 16 Bit, mono. Aufnahmen aus `SoundData.h` mit 22050 Hz, alle anderen mit 44100 Hz.
- `schritte`, `abbauen`, `schwimmen`, `tiere`, `zauber`: Aufnahmen.
- `erzeugt`: im Spiel berechnete Geräusche je Material und Art (Schlag, Zerbrechen, Setzen, Landen), je vier Varianten.
- `wetter`: die nahtlosen Schleifen für Regen und Sandsturm.
- `oberflaeche`: Klick und Einsammeln.

Die Musik liegt bereits als einzelne Dateien in `app/src/main/assets/music` (Ogg Vorbis); ab 1.85 gehören `sudnebel`, `basaltgrund`, `schwefelglut`, `tiefes_echo`, `dunstmeer`, `sudstrom`, `schluchtwind`, `nebelgrotte`, `kraterschlaf` und `aschenhall` zur Schwefeltiefe.
