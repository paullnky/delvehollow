# Delvehollow

Ein Voxel-Abenteuer für Android im Querformat: erkunden, abbauen, herstellen und bauen in einer unendlichen, aus einem Seed erzeugten
Welt. Geschrieben in C++ mit OpenGL ES 3 (NativeActivity), ohne Engine. Texturen und viele Geräusche entstehen beim Start im Programm.
Das Spiel ist auf Deutsch und Englisch spielbar.

Alle Änderungen je Version stehen in [CHANGELOG.md](CHANGELOG.md). Die aktuelle Versionsnummer steht unten im Startmenü.

## Spielinhalt
- **Welt:** Wald, Sonnenheide, Wüste, Rubinwald, Azurwald, Rosthain, Winterwald, Ozean und fliegende Inseln; Berge, Flüsse und Meere;
  Höhlen mit unterirdischen Seen, Erdöl, Lavaseen in der Tiefe und versteckten Räumen; Pilzhöhlen und Spinnenhöhlen.
- **Schwefelbruch:** eine zweite Welt aus Basalt mit Sudflüssen und -seen, Tafelbergen in Terrassen, Brücken, Höhlen und Kristallen, erreichbar durch ein seltenes Schwefelloch tief unter der Erde.
- **Tag und Nacht, Wetter:** Abendrot, Polarlichter, Regen, Schnee und Sandsturm; Schmetterlinge, Glühwürmchen und Vogelschwärme.
- **Abbauen und Herstellen:** Werkzeuge, Waffen und Rüstung aus vielen Erzen, Amboss, Ofen, Zerkleinerer, Recycler, Sägetisch, Polymerisator;
  hergestellt wird über eine Rezeptliste mit Rubriken und Lieblingsrezepten.
- **Bauen:** Gesteine, Ziegel, Treppen, Stufen, Glas und Buntglas, Türen, Zäune, Möbel aus Holz und Kunststoff, farbige Lampen.
- **Garten:** Brokkoli, Bohnen, Blumenkohl, Karotten und Tomaten aus Samen ziehen, mit der Gießkanne oder vom Regen schneller wachsen lassen, Gemüsesuppe für Kraft und Tempo.
- **Tiere und Gegner:** von Wildschwein und Pinguin bis Troll, Yeti, Mumie, Spinnen, der Spinnenkönigin, dem Orca im Ozean sowie Basaltkoloss, Glimmauge und Basaltkönig im Schwefelbruch.
- **Unterwegs:** Heißluftballon, Floß, Karte mit Wegpunkten, Zauberstäbe, Ketten mit besonderen Fähigkeiten.
- **Eigene Skins:** ein Skin-Editor im Hauptmenü.
- **Mehrspieler im WLAN:** bis zu acht Spieler in einer gemeinsamen Welt; ein Gerät ist Gastgeber und speichert die Welt, offene Spiele werden im Netz automatisch gefunden.
- **Handbuch im Spiel:** erklärt alle Blöcke, Gegenstände, Tiere und Abläufe.

## Steuerung
- **Bewegen:** linker Daumen (der Joystick erscheint dort, wo man tippt).
- **Umsehen:** mit dem rechten Daumen ziehen.
- **Abbauen:** rechte Bildschirmhälfte gedrückt halten, bis der anvisierte Block zerbricht.
- **Setzen und Benutzen:** rechte Bildschirmhälfte kurz antippen. Werkbank, Ofen, Truhen und ähnliche Blöcke öffnen sich so.
- **Springen und Schwimmen:** grauer Pfeil-Knopf unten rechts.
- **Essen:** Mit etwas Essbarem in der Hand erscheint über dem Sprung-Knopf der Knopf ESSEN.
- **Hotbar:** Platz antippen zum Auswählen. Oben rechts öffnet der Rucksack-Knopf das Inventar.
- **Zurück:** schließt Fenster; im Spiel öffnet es das Weltmenü (WEITERSPIELEN, Optionen, Statistiken, Erfolge, Handbuch, VERLASSEN).
- Ein Controller wird ebenfalls unterstützt.

## Welten und Speichern
Unter EINZELSPIELER im Startmenü liegen die Weltplätze. Eine neue Welt bekommt einen zufälligen Seed und eigene Einstellungen (zum Beispiel alle Rohstoffe,
unsterblich, friedlich, Start-Biom). Gespeichert wird automatisch beim Verlassen, beim Wechsel ins Menü und regelmäßig nach Änderungen,
je Welt in einer eigenen Datei im internen App-Speicher. Unveränderte Teile der Welt entstehen beim Laden aus dem Seed neu.

## Aufbau des Projekts
- `app/src/main/cpp/`: der Spielcode, nach Aufgabe aufgeteilt. Die `.h` sagt, was es gibt, die `.cpp` enthält den Code.
  - `main.cpp`: Start und Spielschleife; `game.h`: die Klasse `Game`, die alle Teile zusammenhält
  - `world`: Chunks laden, Blöcke, Pflanzen, Wetter (das Gelände selbst erzeugt `core/WorldGen.h`)
  - `renderer`: Grafik, Shader, Texturen, Raytracing, LOD
  - `player`: Bewegung, Kamera, Kollision, Leben
  - `entities`: Tiere und ihre KI, Kampf, Teilchen, Fahrzeuge
  - `inventory`: Gegenstände, Truhen, Rezepte, Handwerk
  - `ui`: Menüs, Anzeige, Karte, Handbuch, Touch, Controller und Tastatur
  - `audio`: Ton und Musik; `save`: Spielstände und Einstellungen; `multiplayer`: Mehrspieler im WLAN
  - `achievements`: Erfolge (Auslöser, Einblendung, Seite ERFOLGE); die Liste steht in `core/AchievementList.h`
- `app/src/main/cpp/core/`: Welt und Erzeugung (`BlockWorld.h`, `WorldGen.h`, `CaveFeatures.h`), Blöcke und Gegenstände (`Chunk.h`, `Items.h`,
  `ItemStore.h`), Meshes und Licht (`Mesher.h`), Texturen (`Atlas.h` und die `*Textures*.h`), Tiere (`Mobs.h`), Geräusche (`Sound.h`),
  Texte und Übersetzungen (`Handbook.h`, `Lang.h`).
- `app/src/main/cpp/core/Net.h` und `multiplayer`: Mehrspieler (Verbindungen, Suche im WLAN, Abgleich zwischen Gastgeber und Mitspielern).
- `app/src/main/java/com/example/delvehollow/HostService.java`: Vordergrunddienst, damit die Welt des Gastgebers im Hintergrund weiterläuft.
- `app/src/main/assets/`: Musik, aufgenommene Geräusche, Blockdaten.
- `medien/`: alle Texturen als PNG und Geräusche als WAV zum Ansehen; das Spiel liest diesen Ordner nicht (siehe `medien/LIESMICH.md`).
- `CHANGELOG.md`: Änderungen je Version.

## Neue Inhalte
Zu jedem Update mit neuen Inhalten (Tiere, Blöcke, Gegenstände, Orte, Biome) gehören passende neue Erfolge. Wie man einen ergänzt, steht
oben in `core/AchievementList.h`: eine Kennung, eine Zeile mit Namen und Bedingung auf Deutsch und Englisch, ein Auslöser. „Artenkenner“ und
„Gut behängt“ richten sich von selbst nach der Zahl der Tierarten und Accessoires.
