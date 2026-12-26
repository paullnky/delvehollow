# Delvehollow – Changelog

Alle Änderungen an Delvehollow, die neueste Version zuerst. Die Versionsnummer steht unten im Startmenü.

## 2.36 – 26.12.2026

### Screenshots und Galerie
- **Neuer Knopf SCREENSHOT im Weltmenü:** Er macht ein isometrisches Bild der Welt, 208 × 208 Blöcke groß, mit der Position
  des Spielers in der Mitte. Der Ausschnitt ist ringsum glatt geschnitten und zeigt auch Bodenschichten, Höhlen und Erze.
  Spieler und Wolken sind nicht darauf. Das Bild entsteht im Hintergrund, das Spiel läuft weiter.
- **Neue Seite GALERIE im Hauptmenü** mit allen Bildern: groß ansehen, vergrößern, verschieben, löschen.
- Auf Android liegen die Bilder zusätzlich in den Bildern des Geräts (Album „Delvehollow“), auf dem Mac im Ordner Bilder.

### Versunkene Ruinen
- **Im Ozean neuer Welten liegen ab und zu Ruinen auf dem Grund:** Tempel mit Säulen und Treppe, Bögen, Hausmauern und
  Pflaster aus Sandstein und Stein, ihren Treppen und Stufen. Jede sieht anders aus.
- Neuer Erfolg: **Versunkene Pracht.**
- Treppen und Stufen unter Wasser stehen nicht mehr in einem sichtbaren Kasten aus Wasserflächen.

### Mehrspieler
- **Namensfilter für Spielernamen:** Beleidigende, anstößige und irreführende Namen, auch in abgewandelter Schreibweise, und
  Telefonnummern werden nicht mehr angenommen. Der Gastgeber prüft zusätzlich jeden Namen beim Beitreten und Umbenennen und
  ersetzt nicht erlaubte durch SPIELER. Ist ein schon gespeicherter Name nicht erlaubt, fragt das Spiel nach einem neuen.

### Gelände (neue Welten)
- **Sanftere Flusstäler in den Bergen.** Das Land steigt vom Wasser aus erst flach und dann allmählich an. Bisher standen dort
  oft glatte, fast senkrechte Wände direkt am Fluss. Vorhandene Welten behalten ihr Gelände.

### Texturen und Licht
- **Keine Linien mehr auf großen Flächen aus Erde, Stein, Sand und Gras.** Ihre Bilder laufen jetzt über acht Blöcke durch
  statt an jeder Blockkante denselben Rand zu zeigen.
- **Hellere Baumstämme:** Rubin-, Azur-, Nadel- und Goldholz haben jetzt etwa so helle Rinden wie Eiche, Rostholz und Palme.
  Unter der Krone bekommen alle Stämme mehr Licht und wirken im Schatten nicht mehr fast schwarz.

## 2.35 – 25.12.2026

### Musik
- **20 neue Stücke für die Oberwelt** ersetzen die zehn bisherigen. Sie laufen in zufälliger Reihenfolge, unabhängig von Tag
  und Nacht. Jedes Stück kommt einmal an die Reihe, bevor neu gemischt wird. Die Musik des Schwefelbruchs ist unverändert.

### Himmel
- **Sonne und Mond haben neue Texturen und sind jetzt quadratisch.** Mit GLUEHEN leuchtet die ganze Fläche; die runde Scheibe,
  die dort bisher anstelle der Sonne stand, entfällt.

### Weltmenü
- **Hinter dem Weltmenü ist jetzt die aktuelle Sicht des Spielers zu sehen** statt der Steinwand, leicht abgedunkelt. Das gilt
  auch für Optionen, Statistiken, Erfolge und Handbuch, wenn sie im Spiel geöffnet werden.

### Vibration
- Auf Handy und Tablet ist jetzt auch jeder angetippte Knopf kurz zu spüren, in den Menüs und im Spiel. Der Schalter VIBRATION
  gilt für beides.

### Wolken
- **Realistische Wolken scheinen nicht mehr durch Berge.** Sie verschwinden jetzt hinter allem Gelände, das noch zu sehen ist.
- WOLKEN steht ab Werk auf NORMAL. Die realistischen Wolken lassen sich unter GRAFIK einschalten. Die neue Vorgabe gilt einmalig
  auch dort, wo sie bisher eingeschaltet waren.

### Behobene Fehler
- **Keine Chunks aus einer anderen Welt mehr.** Nach dem Wechsel von einer Welt in eine andere oder in den Schwefelbruch
  konnten einzelne Chunks noch aus der vorigen stammen: gerade Kanten im Gelände, abgeschnittene Flüsse, Stämme ohne Laub.
  Unveränderte Chunks entstehen beim nächsten Laden richtig neu.
- **Berge in der Ferne haben keine Löcher mehr.** Lag eine Klippe genau am Rand einer Kachel der fernen Landschaft (LOD), war
  nur ihre oberste Schicht zu sehen und darunter der Himmel.
- Ein Tanz endet beim Verlassen der Welt. Bisher tanzte die Figur in der nächsten Welt weiter.

## 2.34 – 25.12.2026

### Neue Oberfläche
- **Alle Menüs haben ein neues, eigenes Aussehen:** flache Flächen in dunklem Violett mit eingekerbten Ecken, Orange für
  Gewähltes und den Hauptknopf, cremefarbene Schrift und Bildzeichen. Das gilt für Hauptmenü, Weltliste, Welteinstellungen,
  Optionen mit allen Reglern und Schaltern, Handbuch, Erfolge, Statistiken, Mehrspieler, Skins und Ladebildschirm ebenso wie
  für Schnellleiste, Inventar, Rezeptbuch, Karte und die Knöpfe im Spiel.
- **Hauptmenü** mit zwei großen Kacheln für EINZELSPIELER und MEHRSPIELER und einer Leiste für alles Weitere. In der Weltliste
  ist die zuletzt gespielte Welt orange markiert.
- **Neues Weltmenü:** MENU im Inventar, die Zurück-Taste und die Menü-Taste am Controller halten das Spiel an und zeigen Namen,
  Tag und Spielzeit der Welt, dazu WEITERSPIELEN, OPTIONEN, STATISTIKEN, ERFOLGE, HANDBUCH und VERLASSEN. Der Tag wird ab
  dieser Version gezählt, in vorhandenen Welten beginnt er mit einem Schätzwert aus der Spielzeit.
- In den Statistiken überlappen sich die Zeilen nicht mehr: Sie stehen jetzt in drei Spalten.

### Neue Texturen
- **Stein, Erde, Gras und Sand** haben neue Bilder, je vier Varianten mit gleichem Rand. Große Flächen wirken dadurch ruhiger
  und ohne Kanten zwischen den Blöcken, mit und ohne TEXTURDREHUNG. Die Grasarten der anderen Wälder, Erze, nasse Erde und
  Steinziegel richten sich danach. Sandstein ist unverändert.

### Vibration beim Abbauen
- **Handy und Tablet vibrieren beim Abbauen mit dem Finger:** leicht bei jedem Schlag, deutlicher, wenn der Block zerbricht.
  Das gilt auch für den Heißluftballon. Mit Controller oder Tastatur bleibt das Gerät still.
- Neuer Schalter **VIBRATION** in den Optionen unter ALLGEMEIN, ab Werk an. Auf Xbox und Mac gibt es ihn nicht.

### Tiere und Gegner im Schatten
- **Unter Bäumen und Dächern sind Tiere und Gegner nicht mehr fast schwarz.** Sie bekommen jetzt dasselbe Himmelslicht wie die
  Blöcke an ihrer Stelle und bleiben am Tag im Schatten mindestens halb so hell wie in der Sonne, ihre Texturen also sichtbar.
  Vorher waren sie unter hohen Bäumen so dunkel wie in einer Höhle, mit RAYTRACING: ULTRA noch dunkler.
- Der Wechsel zwischen Schatten und Sonne geht weich über. Höhlen und Nächte bleiben dunkel. Das gilt auch für die eigene
  Figur, Mitspieler, Ballons und den Gegenstand in der Hand.

### Rhodochrosit
- **Keine Linien mehr zwischen den Blöcken.** Die Maserung des rohen Gesteins ist jetzt ein zusammenhängendes Bild über
  4 x 4 Blöcke und läuft über die Blockgrenzen weiter, mit und ohne TEXTURDREHUNG. Das gilt auch für Treppen und Stufen aus
  dem Gestein. Muster und Farben sind geblieben, die Ziegel sind unverändert.

## 2.33.1 – 24.12.2026

### Xbox und Mac
- **Der Bau der Pakete für Xbox und Mac funktioniert wieder.** Seit der Aufteilung des Codes in 2.33 gab es Dateien, deren
  Namen sich nur in der Groß- und Kleinschreibung unterschieden (zum Beispiel `inventory.h` und `core/Inventory.h`). Windows
  und macOS halten solche Namen für gleich und banden die falsche Datei ein. In `core/` heißen sie jetzt `BlockWorld.h`,
  `ItemStore.h`, `PlayerModel.h` und `AchievementList.h`.
- `xbox/zeichenketten-pruefen.py` meldet verwechselbare Dateinamen ab jetzt vor dem Bauen.

## 2.33 – 23.12.2026

### Erfolge
- **59 Erfolge** in sieben Rubriken: Einstieg, Bergbau, Erkundung, Kampf, Schwefelbruch, Bauen und Versteckt. Der Knopf
  ERFOLGE steht im Hauptmenü über HANDBUCH. Die Seite zeigt den Stand insgesamt und je Rubrik, bei mehrstufigen Erfolgen
  einen Balken und bei geschafften das Datum. Versteckte Erfolge zeigen bis dahin nur `???`.
- Beim Freischalten erscheint der Erfolg einige Sekunden oben im Bild. Am Controller wechseln LB und RB die Rubrik.
- Erfolge und ihr Fortschritt gelten für alle Welten gemeinsam und stehen in `erfolge.dat` neben `stats.dat`. Gezählt wird
  nur in Welten ohne ALLE ROHSTOFFE, UNENDLICH LEBEN UND MANA, NOCLIP und X-RAY; der Fortschritt beginnt daher bei null.
- Gespeichert wird nach Schlüssel statt nach Nummer: Neue Erfolge lassen sich später an jeder Stelle ergänzen.

### Neues Gestein: Rhodochrosit
- **Rhodochrosit** liegt in Blasen im Stein der Oberwelt, nach demselben Muster und so oft wie die anderen besonderen
  Gesteine. Er nimmt den Platz ein, der in ihrer Verteilung seit 1.82 leer war: Die übrigen Gesteine bleiben, wo sie sind.
- Dazu Rhodochrositziegel, Treppen und Stufen aus Gestein und aus Ziegeln, mit denselben Rezepten, Härten und Werkzeugen wie
  bei den anderen. In vorhandenen Welten steht er in allen Teilen, an denen noch nichts verändert wurde.

### Leistung
- **Ferne Schatten** werden nicht mehr in jedem Bild neu gerechnet: ab 20 Blöcken in jedem zweiten, ab 52 Blöcken in jedem
  vierten Bild. Dazwischen gilt der Wert, den dieselbe Stelle der Welt im letzten Bild hatte; passt er nicht, wird gerechnet.
- **Laub in der Ferne** ist ab 56 Blöcken (Xbox 80) ganz deckend. Der Grafikchip kann Verdecktes sofort verwerfen, und die
  Flächen zwischen zwei Laubblöcken fallen dort weg.
- **Wolken** (REALISTISCH), die hinter Gelände, Bäumen oder Höhlenwänden liegen, werden nicht mehr gerechnet. Ihre Auflösung
  beträgt schon seit 2.29 ein Viertel je Richtung und bleibt so.
- **Einstieg in die Welt:** Der Ladebildschirm bleibt, bis die Umgebung in größerem Umkreis, die Daten für RAYTRACING und die
  ferne Landschaft fertig sind, und zeichnet dahinter schon die ersten Bilder. Nach dem inneren Kreis wartet er höchstens
  zehn Sekunden länger.
- **Shader werden aufgehoben:** Fertig übersetzte Shader liegen in `shader.cache` und werden beim nächsten Start und beim
  Umschalten von RAYTRACING wiederverwendet. Nach einem Update des Spiels oder des Grafiktreibers entstehen sie einmal neu.

### Aufbau des Codes
- `android_main.cpp` ist aufgeteilt: `main.cpp` (Start und Spielschleife), `world`, `renderer`, `player`, `entities`,
  `inventory`, `ui`, `audio`, `save`, `multiplayer` und `achievements`, je eine `.h` und eine `.cpp`. `game.h` hält die Teile
  zusammen. Gelände, Menüs und Bild sind vor und nach der Aufteilung gleich.

## 2.32 – 21.12.2026

### Wasser
- **Die Welt-Einstellung WASSER: REALISTISCH ist entfernt** (samt der Rechnung für Wasser mit Menge in `core/World.h`).
  Wasser fließt wieder in allen Welten wie mit NORMAL. Die schräge, stufenlose Oberfläche von fließendem Wasser aus 2.21
  bleibt. Welten, die mit REALISTISCH gespielt wurden, laden normal; `realwater=1` in der Weltkonfiguration wird nicht mehr
  gelesen, im Mehrspieler bleibt das Bit frei. Die Seite NEUE WELT bzw. EINSTELLUNGEN hat wieder fünf Zeilen.
- **WELLEN unter GRAFIK, Vorgabe jetzt AUS.** Damit die neue Vorgabe auch für gespeicherte Einstellungen gilt, steht der
  Schalter unter einem neuen Namen in `options.cfg` (`waves2`).
- **Kein Streifenmuster mehr auf fernem Wasser.** Das feine Rauschen der Wasseroberfläche (1/16 Block) und die Wellen
  (1/2 Block) wurden auch dort gezeichnet, wo ein Bildpunkt viel mehr Fläche abdeckt: In der Ferne und bei flachem Blick
  entstanden Streifen und Ringe (Moiré), am deutlichsten in den Spiegelungen, deren Richtung das Rauschen leicht dreht.
  Beide blenden jetzt nach der Fläche je Bildpunkt aus (`fwidth` der Weltlage, einmal am Anfang des Welt-Shaders).

### Optionen
- **Der Reiter EFFEKTE ist entfernt.** GLÜHEN, FILMLOOK, LICHTFARBEN, NEBEL und WIND stehen nicht mehr in den Optionen und
  bleiben aus (auch wenn sie in einer älteren `options.cfg` an waren). **WOLKEN** steht jetzt unter GRAFIK, Vorgabe
  REALISTISCH (gespeichert als `clouds2`); mit NORMAL gibt es die einfachen flachen Wolken.
- **SCHATTEN ist entfernt:** Schatten kommen von RAYTRACING (AN und ULTRA). Ohne RAYTRACING gibt es keine geworfenen
  Schatten mehr.
- **AUTO-AUFLÖSUNG ist entfernt** und immer aus, auch auf der Xbox: Die Welt wird stets in der eingestellten Renderqualität
  gezeichnet. Die dynamische Auflösung machte das Bild auf dem Fernseher weicher.
- **SPIEL VERLASSEN:** Sind die Einstellungen aus dem Spiel geöffnet (Zahnrad im Inventar, Menü-Taste am Controller), steht
  unten in der Mitte der Knopf SPIEL VERLASSEN. Er speichert und führt ins Hauptmenü. Der Inhalt der Reiter endet dafür
  etwas höher.
- GRAFIK hat damit sieben Schalter: LEISTUNGSMODUS, TEXTURDREHUNG, LOD, KONTRAST, RAYTRACING, WOLKEN, WELLEN.

### Controller und Xbox
- **LB und RB wechseln die Reiter** in den Einstellungen und im Handbuch.
- **Navigation zu den Reglern:** Von einem Schalter am Rand führte „hoch“ auf einen Reiter statt auf den Regler darüber.
  Die Auswahl misst den seitlichen Abstand jetzt bis zum Rand eines Ziels statt bis zu seiner Mitte; ein Regler über die
  ganze Breite liegt damit über jedem Schalter.
- **Deutlich sichtbare Auswahl:** Der gewählte Knopf wird klar heller, bekommt einen breiten weißen Rand mit dunkler Kante
  und vier leicht pulsierende Eckwinkel. Gilt für Menüs, Inventar und Handbuch auf allen Geräten.
- **Kleinere Spielanzeige auf der Xbox:** GRÖSSE DER ANZEIGE ist dort jetzt 70 (gespeichert als `hudx`, damit eine
  gespeicherte 100 nicht weiter gilt).
- **Einstieg in eine Welt:** Beim Aufholen der Raytracing-Daten werden je Bild höchstens 14 statt 28 Chunks geschrieben;
  die ersten Sekunden ruckeln weniger, die Spiegelungen erscheinen dafür einen Moment später.
- **LOD:** Echte Chunks reichen auf der Xbox bis 12 Chunks (sonst weiter 8). Ein Chunk am Rand bleibt echt, bis er einen
  ganzen Chunk weiter draußen liegt: Bis 2.31 wechselte Gelände am Rand bei jedem Schritt vor und zurück zwischen echt und
  LOD, etwa ein Berg mit Höhle, der im LOD als glatte Wand erscheint.

### Grabstein
- **Ein Grabstein fasst alles, was man tragen kann:** 96 Plätze (16 x 6) statt 48. Inventar, Rucksack samt Inhalt, Rüstung,
  Ketten, Zweithand und der Stapel in der Hand sind zusammen höchstens 87 Stapel; bis 2.31 kam der Rest in einen zweiten
  Grabstein darüber. Im Spielstand steht vor den Grabsteinen jetzt eine Kennung mit der Zahl der Plätze; Grabsteine aus
  älteren Spielständen (48 Plätze) werden gelesen wie bisher.
- Der Bildschirm des Grabsteins zeigt die 16 Plätze je Reihe mittig über dem Inventar, mit etwas kleineren Feldern und frei
  von den Knöpfen oben rechts.

### Handbuch
- **BLÖCKE zeigt jetzt alle Blöcke** (132 statt 41 Seiten): Nach den Blöcken mit eigener Seite folgen Gras, Erde, Stein,
  Sand, Kies, die Stämme, Laub, Bretter und Setzlinge aller Holzarten, alle Gesteine, Ziegel, Treppen und Stufen und das
  Zauntor, je mit einem Text nach ihrer Art, ihren Werten (Stapelgröße, Brennstoff, Ofen) und dem Rezept, falls es eins
  gibt.
- Angepasst: GRAFIK UND LEISTUNG (ohne EFFEKTE, SCHATTEN und AUTO-AUFLÖSUNG; WOLKEN und WELLEN mit den neuen Vorgaben),
  WELT-EINSTELLUNGEN ZUM TESTEN (ohne WASSER), LOD, Controller (LB/RB, SPIEL VERLASSEN), Tod und Grabstein.
- Fünf Stellen mit Zeichen, die die Pixelschrift nicht hat (Semikolon, Klammern, Apostroph), umformuliert.

## 2.31 – 21.12.2026

### RAYTRACING: Spiegelungen der fernen Landschaft
- **Ferne Spiegelungen tauchen nicht mehr schlagartig auf.** Bisher kannten die Strahlen der Spiegelungen nur die Blöcke
  bis 94 Blöcke um den Spieler (die Blockdaten). Was dahinter lag, etwa ein Gebirge hinter einem großen See, fehlte im
  Wasser: dort spiegelte nur der Himmel. Kam man näher, erschien die Spiegelung mit harter Kante, sobald das Gelände in
  die Blockdaten geriet, bei einer Bergwand quer zur Laufrichtung auf einen Schlag.
- **Jetzt spiegelt das Wasser die Landschaft bis etwa 240 Blöcke weit**, mit beiden Stufen (AN und ULTRA). Ein Strahl,
  der die Blockdaten ohne Treffer verlässt, geht über die neue Fernkarte weiter (`FAR_LIB`, `farTrace`): je Spalte die
  Höhen von Boden, Baumkrone und schwebender Insel samt Farben, 512 x 512 Spalten in vier Lagen einer Textur. Drei gröbere
  Stufen (je 4, 16 und 64 Blöcke) sagen, wie hoch der Boden dort aufragt und von wo bis wo etwas darüber schwebt: Leere
  Luft überspringt der Strahl damit in großen Schritten, auch unter einer schwebenden Insel hindurch.
  - Die Karte entsteht aus den Zusammenfassungen, die das LOD ohnehin führt (`core/Lod.h`, `farUpdate`). Geladene Chunks,
    die verändert wurden, fasst das Spiel aus ihrem echten Inhalt zusammen: Ein selbst gebauter Turm am anderen Ufer
    spiegelt sich auch jenseits der Blockdaten. Mit LOD: AUS kommen alle Spalten aus den geladenen Chunks.
  - Der Nebel der Strecke liegt über der fernen Spiegelung wie über der nahen, zum Rand der Karte hin (ab etwa 200 Blöcken)
    blendet sie weich aus. Bei Sichtweite 6 verdeckt der Nebel alles jenseits der Blockdaten: Dort bleibt die Karte aus.
  - Glänzende Flächen der Stufe ULTRA (glänzende Blöcke, nasser Boden) suchen mit derselben Funktion weiter.
- **Kosten.** Für die Wasserfläche sucht nicht jeder Bildpunkt selbst (das kostete bei einem See, der das halbe Bild füllt,
  17 Prozent der Bildzeit). Stattdessen entsteht die ferne Spiegelung einmal je Bild in einem Viertel der Auflösung, für
  die Höhe des Wasserspiegels in der Nähe (`FARBUF_MAIN`, `farBufPass`, `farPlaneUpdate`). Das Wasser liest das Bild dort,
  wohin seine Spiegelrichtung zeigt (`farWater`): Die Spiegelung schwankt mit den Wellen wie bisher. Wasser auf anderer
  Höhe (ein Teich am Berg) sucht je Bildpunkt selbst und stimmt damit ebenfalls.
  - Gemessen auf dem Mac (M4 Max, ULTRA, 9600 x 4320 Bildpunkte, ein See füllt das halbe Bild): 26,6 ms ohne und 27,3 ms
    mit ferner Spiegelung (2 bis 3 Prozent mehr). Im Android-Emulator bei 2264 x 1080 kein messbarer Unterschied.
  - Ohne offenes Wasser in der Nähe entfällt der Durchgang.
- Lässt sich das Programm für das Wasser auf einem Gerät damit nicht bauen, spiegelt das Wasser wie bis 2.30.
- HANDBUCH: der Abschnitt RAYTRACING nennt die ferne Spiegelung.
- Geprüft auf dem Mac und im Android-Emulator, mit AN und ULTRA: Gang auf ein fernes Ufer zu (nichts taucht mehr auf),
  Übergang von den Blockdaten zur Fernkarte (dieselben Bäume und Hänge einmal nah, einmal fern gerechnet), Sonnenuntergang
  und Nacht, Blick von oben, Kamera hinter dem Spieler, ein Teich über dem Meeresspiegel, ein gebauter Turm in
  110 Blöcken Entfernung, Sprung über 3000 Blöcke und zurück (keine fremden Einträge in der Karte), LOD: AUS,
  Sichtweite 6, 8, 16 und 24, App verlassen und zurück. Nicht geprüft: ein Handy, die Xbox, und im Bild die ferne
  Spiegelung auf glänzenden Blöcken (dort nur, dass das Programm damit läuft).

### Xbox
- Die neuen Shader-Texte bleiben unter der Grenze des Microsoft-Compilers (`xbox/zeichenketten-pruefen.py` meldet 0). Das
  mittlere Stück von `WORLD_FS` war auf 15 KB gewachsen und ist an anderer Stelle geteilt (Inhalt unverändert).

### Entwickler
- `set far 0/1` (ferne Spiegelung), `set farbuf 0/1` (aus: jeder Bildpunkt sucht selbst), `set rtclip N` (die Blockdaten
  der Strahlen enden früher: Vergleich nah und fern); `stat` gibt dazu die Zeile `FARSTAT` aus.

## 2.30 – 21.12.2026

### WOLKEN: REALISTISCH
- **Das feine Raster in den Wolken ist weg.** In 2.29 lag auf den Wolken ein regelmäßiges, kreuzweise schraffiertes Muster,
  am deutlichsten an ihren Rändern und auf großen Bildschirmen (auf dem Mac in voller Auflösung gut zu sehen; in den
  verkleinerten Vergleichsbildern von 2.29 fiel es nicht auf, in voller Größe waren sie nicht geprüft).
  - Ursache: Die Wolken werden in einem Viertel der Auflösung gerechnet, je Bildpunkt 14 Schritte durch die Schicht. Damit
    keine Stufen entstehen, setzt jeder Bildpunkt seine Schritte nach einem festen Muster etwas anders. An dünnen Stellen
    entscheidet dieser Versatz, ob ein Schritt die Wolke trifft: Dort war das Muster selbst zu sehen, vergrößert auf
    4 x 4 Bildpunkte.
  - Jetzt wird das Wolkenbild vor dem Auflegen über je 3 x 3 Nachbarn gemittelt (`ATMO_CLOUDBLUR_FS`, ein weiterer kleiner
    Durchgang in `atmoCloudPass`). Das Muster ist so gebaut, dass 3 x 3 Nachbarn zusammen alle Versätze gleichmäßig
    abdecken: Gemittelt bleibt davon nichts, und jeder Bildpunkt hat die Güte von neunmal so vielen Schritten. Die Ränder
    der Wolken sind dadurch eine Spur weicher.
  - Geprüft in voller Auflösung (Ausschnitte 1:1 und zehnfach verstärkt) auf dem Mac und im Android-Emulator: mittags,
    morgens, bei Sonnenuntergang und nachts.

## 2.29 – 21.12.2026

### Grafik: realistische Wolken, Wind und ein eigener Reiter EFFEKTE
- **Neuer Reiter EFFEKTE in den Optionen** (zwischen GRAFIK und SOUND) mit sechs Schaltern, jeder für sich: GLUEHEN, FILMLOOK,
  LICHTFARBEN und NEBEL aus 2.28 (dort standen sie als dritte Reihe unter GRAFIK) und neu WOLKEN und WIND. GRAFIK hat
  wieder zwei Reihen Schalter, und die Regler dort sind wieder so groß wie bis 2.27. Fünf Schalter je Reihe wären auf einem
  Handy zu klein beschriftet gewesen. Im LEISTUNGSMODUS bleiben alle sechs ohne Wirkung. Sind alle aus bzw. auf NORMAL,
  zeichnet das Spiel dieselben Bildpunkte wie 2.27.
- **WOLKEN: NORMAL oder REALISTISCH** (Vorgabe NORMAL; in `options.cfg`: `clouds=1`). Mit REALISTISCH ziehen statt der
  flachen Kästen weiche, bauschige Wolken über den Himmel.
  - Eine 14 Blöcke dicke Schicht über der Baugrenze (y 128 bis 142), unten flach, oben rund. Wo Wolken stehen, sagt
    dieselbe Karte aus Wolkenzellen, aus der die Kästen gebaut werden und aus der mit RAYTRACING: ULTRA die Wolkenschatten
    kommen: Die Schatten ziehen also weiter unter den Wolken her. Die Karte wird dafür geglättet (einzelne Zellen ergeben
    keine Wolke mehr) und leicht verschoben gelesen, ein Rauschen gibt Buckel und ausgefranste Ränder; die Wolken
    verändern sich langsam im Ziehen.
  - Licht: von Sonne bzw. Mond mit Schatten in der Wolke selbst (zwei Proben Richtung Licht), heller Rand gegen das Licht,
    dünne Stellen heller; von oben das Licht des Himmels, unten grauer. Steht die Sonne tief, trifft ihr Licht die
    Unterseiten: Morgens und abends färben sich die Wolken. Bei Regen, Schneefall und Sandsturm zieht es zu, und die
    Wolken werden dunkler.
  - Sie reichen gut 500 Blöcke weit (die Kästen nur bis zum Rand der Sichtweite, bei SICHTWEITE 6 also 90 Blöcke) und
    verlieren sich zum Horizont hin im Dunst. Gelände am Rand der Sichtweite, das in der Himmelsfarbe aufgeht, lässt die
    Wolken dahinter in demselben Maß durchscheinen. Über der Schicht (wer so hoch fliegt) liegen die Wolken unter einem.
  - Gerechnet in einem Viertel der Auflösung: je Bildpunkt 14 Schritte durch die Schicht. Mit GLUEHEN strahlt die Sonne
    hinter Wolken entsprechend schwächer.
  - Grenzen: Die Spiegelungen im Wasser und die Wolkenschatten der Stufe ULTRA rechnen weiter mit den Zellen (in der
    Spiegelung also eckige Wolken). Ohne ULTRA werfen Wolken wie bisher keine Schatten. Unter Wasser und im Schwefelbruch
    bleibt es bei den bisherigen Wolken bzw. keinen.
- **WIND** (Vorgabe AUS; `wind=1`). Wildgras, Setzlinge, Baumwolle und Gemüse wiegen sich, die Spitze am meisten (knapp ein
  Zehntel Block, die obere Hälfte der Baumwolle weiter), der Fuß steht fest. Baumkronen wiegen sich leicht mit, jede Ecke
  zittert dazu ein wenig. Der Wind weht wie die Wolken nach +X und kommt in Böen, die über das Land ziehen; bei Regen,
  Schneefall und im Sandsturm ist er bis gut doppelt so kräftig. In Höhlen bewegt sich nichts (dort fehlt das
  Himmelslicht). Pilze, Ranken, Spinnweben und Kristalle bleiben still.
  - Grenzen: Die Schatten der Pflanzen und die Markierung des angezielten Blocks bewegen sich nicht mit. Die ferne
    Landschaft (LOD) bewegt sich nicht.
- **GLUEHEN: die Sonne ist jetzt eine runde, helle Scheibe.** In 2.28 blieb um das Glühen der gelbe Rand der gezeichneten
  Sonnenkachel als Ring stehen (deutlich bei tiefer Sonne und hinter dünnen Wolken). Mit GLUEHEN wird die Kachel nicht mehr
  gezeichnet, sondern eine weich berandete Scheibe, zum Horizont hin orange; der Mond behält seine Kachel. Ohne GLUEHEN ist
  die Sonne unverändert.
- Kosten im Android-Emulator (2264 x 1080, RAYTRACING: ULTRA, Blick mit viel Himmel; Grafikzeit je Bild): ohne 9,9 bis 10,0
  ms; WOLKEN REALISTISCH +0,0 bis +0,5 ms (die Kästen entfallen dafür), WIND +0,0 bis +0,1 ms, alle sechs Schalter zusammen
  +0,15 bis +0,25 ms. Auf dem Mac (M4 Max) blieb derselbe Blick mit allen sechs bei der Grenze von 120 Bildern je Sekunde
  (4800 x 2160 Bildpunkte). **Auf einem Handy ist nichts davon gemessen.**
- Technik:
  - WOLKEN: `ATMO_CLOUD_FS` (`atmoCloudPass`, Zwischenbild in einem Viertel der Auflösung; Rauschen 128 x 128 aus
    `atmoEnsureCloudTarget`), geglättete Zellen in `rtxCloudUpdate` (läuft jetzt auch ohne ULTRA), Auflegen in
    `ATMO_FOG_FS` (derselbe Durchgang wie der NEBEL; ohne NEBEL läuft er nur für die Wolken), `drawClouds` entfällt dann.
  - WIND: Der Mesher merkt je Ecke, ob sie sich bewegen darf (`core/Mesher.h`: Pflanzen beim Bauen, Laub nach der Kachel,
    `tileIsLeaf`), in Bit 6 und 7 der Lichtfarbe; Bit 5 heißt weiter „kann leuchten“ (`WORLD_VS` liest dafür jetzt nur
    dieses Bit). Bewegt wird im Vertex-Shader (`u_wind`), nur nach der Lage in der Welt: Ecken, die aufeinanderliegen,
    bewegen sich gleich. Die Markierungen stehen immer im Mesh; beim Umschalten wird nichts neu gebaut.
  - Sonne: `ATMO_SUN_FS` in zwei Durchgängen (Scheibe zeichnen, dann markieren; hinter Wolken trägt die Markierung, wie
    viel durchkommt). Selbst leuchtende Blöcke stehen jetzt mit 0,7 bis 0,4 in der Deckkraft des Bildes, 0 bis 0,3 gehört
    der Sonne.
  - Optionen: vierter Reiter (`OPT_TABS`, `optTabName`, `tabSliders`, `tabToggles`; die Breite der Reiter rechnet mit
    ihrer Zahl).
- Geprüft auf dem Mac (ANGLE auf Metal, unsichtbarer Testlauf) und im Android-Emulator (ANGLE auf Vulkan): Wolken mittags,
  morgens, bei Sonnenuntergang und nachts, von unten, aus der Schicht und von oben; Wind an Pflanzen und Kronen (auch
  dreifach verstärkt: keine Risse im Laub); alle sechs Schalter zusammen und WOLKEN und WIND allein; RAYTRACING AUS, AN und
  ULTRA; RENDERQUALITAET 60; LEISTUNGSMODUS (keine Wolken, kein Wind, wie vorgesehen); Regen (der Himmel zieht zu, die
  Wolken werden dunkelgrau); der neue Reiter samt Speichern und Laden; im Emulator HOME und zurück. Keine Fehlermeldungen.
  Mit allem aus sind die Landflächen im Vergleich mit 2.27 Bildpunkt für Bildpunkt gleich.
- **Nicht geprüft:** ein Handy, die Xbox (siehe 2.28: ob sie baut, zeigt erst der Workflow), Schneefall und Sandsturm mit
  den neuen Wolken, der Schwefelbruch, zwei Geräte im Mehrspieler.

### Handbuch
- GRAFIK UND LEISTUNG: GLUEHEN, FILMLOOK, LICHTFARBEN und NEBEL stehen jetzt „unter EFFEKTE“, neue Absätze WOLKEN und WIND
  (deutsch und englisch).

### Entwicklung
- Entwickler-Haken: `set clouds 0/1`, `set wind 0/1`, `set fxall 0/1` (alle sechs Schalter), `set windk N` und
  `set cloudden N` (Stärke des Windes, Dichte der Wolken; in Hundertsteln).

## 2.28 – 21.12.2026

### Grafik: vier neue Einstellungen für ein natürlicheres Bild
- **Unter GRAFIK gibt es vier neue Schalter, jeder für sich: GLUEHEN, FILMLOOK, LICHTFARBEN und NEBEL** (Vorgabe je AUS; in
  `options.cfg`: `glow`, `filmlook`, `lightcolors`, `fog`). Sie wirken mit jeder Stufe von RAYTRACING und SCHATTEN und
  ergänzen sich; am meisten zeigen sie zusammen mit RAYTRACING: ULTRA. Im LEISTUNGSMODUS bleiben alle vier ohne Wirkung.
  Die Seite GRAFIK hat damit eine dritte Reihe Schalter, die Regler darüber rücken etwas zusammen. Sind alle vier aus,
  zeichnet das Spiel dieselben Bildpunkte wie 2.27.
- **GLUEHEN.** Was sehr hell ist oder selbst leuchtet, strahlt in seine Umgebung aus.
  - Hell heißt: ab gut drei Vierteln der vollen Helligkeit auf dem Bildschirm, wobei Rot voll zählt, Grün und Blau weniger
    (Glut, Feuer, Lampen und Glanzlichter auf dem Wasser glühen, der blaue Himmel und Wiesen nicht).
  - Selbst leuchtend heißt: Lava und alles aus der Leuchtmaske (Erzadern, Leuchtpilze, die Punkte der Großpilze). Diese
    Stellen glühen auch, wenn sie im Bild gar nicht hell sind. Lava ist nachts im Bild nur dunkelrot (40 % Helligkeit); mit
    GLUEHEN wird sie zur Mitte hin gelb und wirft einen Schein auf den Stein daneben.
  - Sonne und Mond bekommen eine runde, sehr helle Scheibe mit Hof (die Sonne bis zum Achtfachen von Weiß, tief am Horizont
    schwächer und orange; der Mond bläulich). Sie strahlt nur, wo sie zu sehen ist: nicht durch Berge, Bäume, Wolken oder
    die eigene Hand.
  - Im Dunkeln (nachts, in Höhlen) glüht schon weniger Helles, und der Schein ist bis zu dreimal so kräftig, wie wenn sich
    das Auge an die Dunkelheit gewöhnt hat.
- **FILMLOOK.** Sehr helle Stellen laufen weich aus, statt hart weiß zu werden: Bis 60 % der Lichtmenge von Weiß (auf dem
  Bildschirm gut drei Viertel der vollen Helligkeit) bleibt das Bild, wie es ist; darüber nähert sich jede Farbe dem vollen
  Wert, ohne ihn zu erreichen. Reines Weiß erscheint dadurch etwas gedämpfter (92 % statt 100 %), dafür haben helle Stellen
  und das Glühen Luft nach oben: Glut geht von Rot über Orange nach Gelbweiß, und der Hof der Sonne hat keinen harten Rand.
  Ohne FILMLOOK wird das Glühen einfach dazugezählt und bei Weiß abgeschnitten.
- **LICHTFARBEN.**
  - Himmel: oben ein tieferes Blau, am Horizont etwas heller; um die Sonne liegt auch am Tag ein heller Hof. In der
    Dämmerung färbt sich vor allem die Seite der Sonne (gelb-orange statt tiefrot), der übrige Horizont nur zart, und der
    Himmel darüber bleibt bläulich-violett. Der große Fleck mit hartem Rand um die tief stehende Sonne ist weg (der Hof
    erreichte seinen Höchstwert schon weit vor der Mitte). Nebel und Spiegelungen nehmen die neuen Farben mit.
  - Licht (nur mit SCHATTEN oder RAYTRACING, weil nur dort für jeden Bildpunkt feststeht, ob die Sonne ihn trifft): Wo die
    Sonne hinkommt, ist das Licht leicht warm (Rot 107 %, Blau 90 %), in der Dämmerung golden (Rot 116 %, Blau 78 %), im
    Mondlicht bläulich; Schatten sind deutlich kühler als bisher. Ohne ULTRA kann das Programm, das die Schatten auflegt,
    nur abdunkeln: Dort bleibt Rot, wie es ist, und Grün und Blau werden entsprechend dunkler.
- **NEBEL.** Am Boden liegt Nebel, der nach oben dünner wird, dazu überall ein Hauch Dunst.
  - Wann: am dichtesten um den Sonnenaufgang (etwa zwei Spielstunden davor und danach), mittags fast keiner, um den
    Sonnenuntergang und nachts etwas, bei Regen und Schneefall mehr. In Höhlen keiner, unter Wasser und im Schwefelbruch
    bleibt es beim bisherigen Nebel.
  - Wo: Die Dichte gilt auf Höhe des Meeresspiegels (y 62) und halbiert sich alle knapp 8 Blöcke nach oben. Über Seen und
    in Tälern steht der Nebel am dichtesten, von einem Berg schaut man auf ihn hinab. Auf Höhe des Meeresspiegels bleibt
    morgens nach 30 Blöcken gut ein Drittel des Bildes übrig, mittags nach 100 Blöcken noch gut zwei Drittel. Der bisherige
    Nebel am Rand der Sichtweite bleibt, wie er ist.
  - Licht: Der Nebel nimmt die Farbe des Himmels in Blickrichtung an und streut das Licht von Sonne bzw. Mond, gegen das
    Licht gesehen am stärksten. Tief stehende Sonne im Morgennebel gibt das helle, warme Gegenlicht.
  - Mit RAYTRACING: ULTRA wirft alles Schatten in den Nebel: Zehn Proben je Blickstrahl (ein Viertel der Auflösung, über
    die Bilder gemittelt) messen auf den ersten 64 Blöcken, welcher Teil des Nebels im Licht liegt. Zwischen Bäumen, unter
    Dächern und in Höhleneingängen stehen Lichtstrahlen im Nebel. Die Lichtstrahlen der Stufe ULTRA aus 2.24 bleiben
    dabei, wie sie waren. Ohne ULTRA gilt der Nebel überall als beschienen.
  - Der Nebel endet an der Wasserfläche: Dafür werden die Wasserflächen ein zweites Mal gezeichnet, nur in die Tiefe.
- Kosten, alle Messungen mit ULTRA, Blick übers Ufer am Mittag:
  - Mac (M4 Max) bei 4800 x 2160 Bildpunkten ohne Bildratengrenze, Zeit je Bild: ohne 10,6 bis 11,2 ms; GLUEHEN +0,2 bis
    0,3 ms, FILMLOOK +0,1 ms, NEBEL +0,4 ms, LICHTFARBEN nicht messbar, alle vier zusammen +0,5 bis 0,8 ms (5 bis 7 %).
  - Android-Emulator bei 2264 x 1080 (Grafikzeit je Bild): ohne 10,6 bis 10,8 ms; GLUEHEN +0,3 bis 0,5 ms, FILMLOOK +0,1 ms,
    NEBEL +0,3 bis 0,4 ms, LICHTFARBEN nicht messbar, alle vier zusammen +0,5 bis 1,2 ms.
  - **Auf einem Handy ist nichts davon gemessen.** GLUEHEN braucht sieben kleine Zwischenbilder je Bild, NEBEL einen
    Durchgang über das ganze Bild und das Wasser ein zweites Mal; mit GLUEHEN, FILMLOOK oder NEBEL geht die Welt immer in
    ein Zwischenbild (wie schon mit SCHATTEN und RAYTRACING).
- Unruhe von Bild zu Bild (stehende Kamera im Wald, mittlerer Unterschied zweier Bilder nacheinander in Stufen von 255):
  alle vier aus 0,25 bis 0,29, alle vier an 0,32 bis 0,43, mit erzwungenem dichtem Nebel 0,31 bis 0,37; nachts an einer Wand
  0,06 gegen 0,07 bis 0,08. In den verstärkten Unterschiedsbildern liegt die Bewegung wie bisher im Wasser, bei Tieren und
  an Laubkanten, nicht flächig im Nebel oder im Schein.
- Grenzen: Der Nebel kennt nur Sonne und Mond; Fackeln, Lampen und Lava beleuchten ihn nicht (ihr Schein kommt von
  GLUEHEN). Schatten im Nebel reichen 64 Blöcke weit. Die Wolken sind weiter die flachen Kästen. Die Augen der Gegner
  glühen nur, soweit sie im Bild hell sind. Die Sonne bleibt die eckige Scheibe, nur ihr Schein ist rund.
- Technik (`android_main.cpp`):
  - GLUEHEN: Die Blöcke schreiben in die Deckkraft des Weltbilds, wie stark sie selbst leuchten (`WORLD_FS`, `u_emitA`,
    `u_lavaCell`; 1 = gar nicht, 0,7 bis 0,1 = leuchtet). Alles, was danach deckend gezeichnet wird, schreibt wieder 1,
    halb Durchsichtiges lässt den Wert über 0,75. `ATMO_SUN_FS` markiert vor der Hand die sichtbare Scheibe von Sonne
    bzw. Mond mit 0 (`atmoSunMark`; die Hand löscht die Tiefe). `ATMO_PRE_FS` sucht die glühenden Stellen heraus (ein
    Viertel der Auflösung), `ATMO_DOWN_FS` halbiert dreimal, `ATMO_UP_FS` legt die Stufen zusammen (`atmoBloom`; gespeichert
    wird die Wurzel aus Lichtmenge / 16). Das Auflegen der Schatten, der Spiegelungen und der Lichtstrahlen
    (`RTX_APPLY_FS`, `RTX_SHAFT_FS`, `rtxCompose`) lässt die Deckkraft des Bildes jetzt unberührt.
  - FILMLOOK und das Zusammenzählen: `ATMO_FINAL_FS` statt `BLIT_FS` in `endWorldTarget`, mit einem feinen festen Raster
    gegen Stufen in dunklen Verläufen.
  - LICHTFARBEN: `atmoSky` (Himmelsfarben statt der Werte aus `core/DayNight.h`, vor dem Wetter), `u_atmo` in
    `SHD_APPLY_FS` und `RTX_APPLY_FS` (`atmoLightUniform`).
  - NEBEL: `ATMO_FOG_FS` (`atmoFog`; geschlossene Formel für die Nebelmenge je Blickstrahl, Mischen als Bild mal Durchlass
    plus gestreutes Licht), `u_fog` in `RTX_GI_MAIN` (beschienener Anteil statt der Lichtstrahlen im selben Kanal), Dichte
    und Farben je Bild in `atmoFrame`.
  - Gemeinsam: `atmoPrepare`, `atmoResolve`, `atmoBuildPrograms`, `atmoEnsureTargets`, `atmoLoseGL`; das Zwischenbild der
    Welt bekommt dafür immer lesbare Tiefe (`beginWorldTarget`). Kann ein Gerät die Programme oder Zwischenbilder nicht,
    bleiben GLUEHEN, FILMLOOK und NEBEL ohne Wirkung (Meldung im Protokoll).
- Geprüft auf dem Mac (ANGLE auf Metal, unsichtbarer Testlauf) und im Android-Emulator (ANGLE auf Vulkan): jede
  Einstellung allein und alle zusammen; RAYTRACING AUS, AN und ULTRA; SCHATTEN an; RENDERQUALITAET 60; LEISTUNGSMODUS (ohne
  Wirkung, wie vorgesehen); Tag, Dämmerung, Nacht, Morgennebel, unter Wasser, in der Hütte, im Schnee, Fackel und
  Geleeblock in der Hand; Schalter im Menü, Speichern und Laden der Einstellungen; im Emulator HOME und zurück. Keine
  Fehlermeldungen. Mit allen vier aus sind die Landflächen im Vergleich mit 2.27 Bildpunkt für Bildpunkt gleich (mit
  RAYTRACING AN, mit SCHATTEN und ohne beides; Unterschiede nur, wo sich etwas bewegt: Wasser, ein Insekt, eine Lampe).
- **Nicht geprüft:** ein Handy (Aussehen und Bildrate), die Xbox, der Schwefelbruch, zwei Geräte im Mehrspieler.

### Xbox
- **Die Xbox-Fassung ließ sich seit 2.19 nach allem, was die Beschreibung des Compilers sagt, nicht mehr übersetzen.** Der
  Compiler von Visual Studio nimmt eine Zeichenkette nur bis 16380 Bytes am Stück (Fehler C2026). Der Welt-Shader
  `WORLD_FS` ist mit RAYTRACING, dem Schattenbild und ULTRA von 11,8 KB (2.18, die letzte Fassung, die für die Xbox gebaut
  wurde) auf 33,6 KB gewachsen, und mit 2.24 kam `RTX_LIB` mit 23 KB dazu. Die Compiler für Android und den Mac kennen die
  Grenze nicht, und die Xbox-Fassung wurde seit 2.18 nicht mehr gebaut: Deshalb fiel es nicht auf. Beide Shader stehen
  jetzt in Stücken unter 14 KB, die der Compiler wieder zu einer Zeichenkette zusammenfügt (`)" R"(` am Zeilenanfang trennt
  zwei Stücke). Der Text der Shader ist Byte für Byte derselbe, auf Android und dem Mac ändert sich nichts.
- Neu: `xbox/zeichenketten-pruefen.py` prüft alle Zeichenketten des Spielcodes gegen diese Grenze und gegen die für
  zusammengesetzte Zeichenketten (65535 Bytes, Fehler C1091). Aufruf ohne Angaben im Projektordner; es meldet auch, was
  der Grenze nahe kommt.
- Die vier neuen Einstellungen stecken im gemeinsamen Code und sind damit auch in der Xbox-Fassung. Der seit 2.18
  dazugekommene Code ist auf Schreibweisen durchgesehen, die der Microsoft-Compiler nicht kennt (nichts gefunden); das
  ersetzt keinen Bau.
- **Nicht geprüft: ob die Xbox-Fassung jetzt tatsächlich baut und läuft.** Auf dem Mac gibt es keinen Compiler für die Xbox;
  das zeigt erst der Workflow `zip-zu-xbox.yml` auf GitHub. Ebenso offen ist, ob die Shader von RAYTRACING, ULTRA und der
  neuen Einstellungen auf Direct3D laufen (gehen sie nicht, schaltet sich die jeweilige Einstellung von selbst ab).

### Handbuch
- GRAFIK UND LEISTUNG: neue Absätze GLUEHEN, FILMLOOK, LICHTFARBEN und NEBEL (deutsch und englisch).

### Entwicklung
- Entwickler-Haken: `set glow / film / lightcol / fog 0/1` schalten die vier Einstellungen, `set atmo 0/1` alle zusammen.
  Stellwerte in Hundertsteln: `set atmothr`, `atmothrw`, `atmobloom`, `atmoknee`, `atmosat`, `atmosun`, `atmoemit`,
  `atmolight`, `atmofogk`; `set atmomist N` erzwingt den Nebel (0 bis 100, -1 = nach Tageszeit und Wetter).

## 2.27 – 21.12.2026

### Delvehollow für den Mac
- **Delvehollow gibt es jetzt als Programm für den Mac** (macOS 12 oder neuer, Apple-Chip und Intel-Prozessor), gebaut aus
  demselben Spielcode wie die Android- und die Xbox-Fassung. Die Anpassung steckt im neuen Ordner `mac/`, aufgebaut wie
  `xbox/`: `mac/compat/` stellt die Android-Schnittstellen bereit, die das Spiel benutzt, `mac/src/` setzt sie um:
  `MacApp.mm` (Programm, Fenster, Menüleiste und Eingabe mit Cocoa; es spielt die Rolle von `android_native_app_glue`),
  `MacAudio.cpp` (AAudio mit Core Audio), `MacPlatform.cpp` (Dateien im Programmpaket, Protokoll, Thread-Priorität,
  Speicherangaben). Die Grafik läuft wie auf der Xbox über ANGLE, hier auf Metal: Das Spiel zeichnet mit denselben Shadern
  wie auf dem Handy, auch RAYTRACING AN und ULTRA.
- **Steuerung wie am Rechner üblich.** Im Spiel gehört die Maus dem Blick (gefangen, ohne Zeiger): bewegen sieht sich um,
  die linke Taste baut ab und greift an, die rechte setzt und benutzt, das Mausrad wählt den Platz in der Schnellleiste.
  Dazu die Tasten aus 2.25 (W A S D, Leertaste, E, M, O ...). Esc gibt die Maus frei, Tab fängt sie wieder. Mit freier Maus
  ist sie der Finger wie am Handy (Menüs, Inventar, alle Knöpfe; im Spiel ziehen, klicken, halten), die rechte Taste setzt
  auch dann, und Esc geht einen Schritt zurück. Im Inventar, auf der Karte, in Menüs und auf dem Todesbildschirm ist die
  Maus von selbst frei. Solange sie gefangen ist, fehlen die Knöpfe, die nur zum Antippen da sind (Springen, Höhe,
  Inventar). Ein kurzer Hinweis zeigt den Wechsel an.
  - Technisch: Die gefangene Maus meldet ihre Tasten als Q und F und das Mausrad als Bild auf bzw. Bild ab, also über die
    Tastatur aus 2.25; ihre Bewegung holt `keyPlay` je Schritt ab (`dvhMacMouseLook`, 0,003 rad je Punkt mal
    Blickempfindlichkeit). `macFrame` meldet der Mac-Schicht je Bild, ob gerade gespielt wird. `touchHud()` ersetzt
    `kTouchUi` an den vier Stellen der Knöpfe zum Antippen; auf Android und der Xbox ergibt es denselben festen Wert wie
    bisher.
- **Schreiben mit der eigenen Tastaturbelegung:** Wo die Bildschirmtastatur offen ist, zählt auf dem Mac das Zeichen, das
  die Taste erzeugt (`dvhMacTextKey`), nicht ihre Lage: Y und Z einer deutschen Tastatur kommen richtig an. Die Tasten zum
  Spielen zählen nach ihrer Lage.
- **Fenster:** frei in der Größe (das Spiel passt sich an, auch an sehr breite Bildschirme), in voller Auflösung auf
  Retina-Bildschirmen, Vollbild mit Ctrl-Cmd-F. Liegt das Fenster nicht vorn, hält das Spiel an und speichert (wie die App
  im Hintergrund auf dem Handy). Beenden über Cmd-Q, das Schließen des Fensters oder SPIEL VERLASSEN speichert vorher.
- **Spielstände** liegen in `~/Library/Application Support/Delvehollow`, dort auch das Protokoll `delvehollow.log`.
  **Welten exportieren und importieren** geht mit den Dialogen von macOS (Sichern unter, Öffnen); die `.dvw`-Dateien sind
  dieselben wie auf dem Handy.
- Die Welt aus einem Seed entsteht auf dem Mac bitgleich wie unter Android, für beide Prozessortypen (GENHASH für den Seed
  20261219, 144 Chunks je Welt: `d2609f4d6fae89e8` und `8d8fae8de79a81ba`, dieselben Werte wie im Android-Emulator).
  Übersetzt wird wie dort mit -O2 und ohne zusammengefasste Rechenschritte.
- Die Leistungsanzeige nennt den Mac statt des Handys und zeigt dessen Arbeitsspeicher. Die Bildwiederholrate für die
  automatische Auflösung kommt vom Bildschirm (`dvhMacRefreshHz`).
- Ein Controller wird über GameController.framework gelesen und wie unter Android belegt.
- Im Spielcode gibt es dafür wenige Stellen mit `#if defined(DVH_MAC)`: EGL-Anzeige, Bildwiederholrate, Dateidialoge,
  Schreiben, Maus (`macFrame`, `touchHud`, `keyPlay`), Speicheranzeige. Die Priorität der Welt- und LOD-Threads
  (`setpriority` mit `SYS_gettid`) lenkt `mac/compat/dvh_mac_prefix.h` auf die Dienstgüteklassen von macOS um. Unter
  Android und auf der Xbox ändert sich am Spiel gegenüber 2.26 nichts.

### Bauen
- `mac/build.sh` baut `Delvehollow.app` (beide Prozessortypen in einem Programm), signiert sie ohne Entwicklerkonto und
  erzeugt mit `--dmg` das Speicherabbild zum Weitergeben. Gebraucht werden nur die Command Line Tools von Xcode und die
  beiden ANGLE-Bibliotheken; das Skript nimmt sie aus dem Ordner hinter `--angle`, sonst aus `build/angle` (dorthin gehören
  dieselben wie im Workflow, siehe `mac/ANLEITUNG-MAC.md`), sonst aus Programmen auf dem Mac, die sie mitbringen. Auf einem
  M4 Max dauert das etwa 40 Sekunden. Das Abbild erzeugt es mit bis zu fünf Versuchen: `hdiutil` scheitert auf den
  Mac-Rechnern von GitHub gelegentlich mit „Resource busy“, und ein neuer Versuch gelingt dann in der Regel.
- Neuer Workflow `.github/workflows/zip-zu-mac.yml` (muss wie der Xbox-Workflow einmal von Hand ins Repo, siehe
  `mac/ANLEITUNG-MAC.md`): baut bei jedem Release aus der Projekt-ZIP `Delvehollow-Mac-v<Version>.dmg` und hängt es an das
  Release. ANGLE baut er nicht selbst, sondern nimmt die fertigen Bibliotheken aus dem Electron-Release v43.8.9, für beide
  Prozessortypen und geprüft gegen feste Prüfsummen. Das Abbild heißt bewusst nicht `.zip`, weil die Workflows für APK und
  Xbox die letzte ZIP am Release als Projekt-ZIP nehmen.
- Programmsymbol (`mac/Delvehollow.icns`, aus dem Symbol der Android-App, erzeugt mit `mac/mkicon.swift`), Lizenzen von
  ANGLE (`mac/LIZENZEN.txt`, liegt im Programm), Kurzanleitung im Abbild (`mac/LIESMICH.txt`).

### Handbuch
- Neuer Eintrag DELVEHOLLOW AUF DEM MAC (auf dem Mac ganz vorn, auf der Xbox ausgeblendet).

### Entwicklung
- Entwickler-Haken: `shot DATEI` schreibt das nächste fertige Bild als BMP in eine Datei (auf allen Plattformen).
- Mac-Entwickler-Build (`mac/build.sh --dev`): eigener Name und eigene Spielstände; `--headless` (kein sichtbares Fenster)
  und `--focus` für Tests, Eingaben über die Datei `mac.cmd` (Mausklicks, Mausbewegung, Tasten, Fokus, Fenstergröße),
  beschrieben in `MacApp.mm`.

### Geprüft und nicht geprüft
- **Mac, geprüft** auf einem MacBook mit M4 Max (macOS 26), die Fassung für Intel über Rosetta. Überwiegend mit dem
  Entwickler-Build ohne sichtbares Fenster: Bilder über `shot`, Eingaben über `mac.cmd` durch die Eingabefunktionen der
  Ansicht.
  - Start, Hauptmenü, SKINS, Handbuch, Welt anlegen (Name und Seed mit Tasten geschrieben, auch Y und Z der deutschen
    Belegung), laden und spielen, Todesbildschirm (Maus frei, Leertaste belebt wieder), SPIEL VERLASSEN.
  - RAYTRACING AUS, AN und ULTRA, auf der Testbühne aus 2.24 (Schatten, Spiegelungen, durchsichtiges Wasser, Glanz,
    Lavalicht), bei Nacht und unter Wasser; kein GL-Fehler. Mit ULTRA bei 2400 × 1080 gleichmäßig 60 Bilder je Sekunde,
    4 bis 6 ms Grafikzeit je Bild.
  - Die Korrektur aus 2.26 wirkt auf dem Mac genauso (die neuen Shader laufen über Metal): mittlerer Unterschied zweier
    Bilder nacheinander, stehend, in Stufen von 255, ohne → mit Korrektur: Hüttenwand 1,44 → 0,22, Lavanische
    1,30 → 0,26, Kunststoffwand 1,00 → 0,28, in der Hütte 0,55 → 0,19; ohne das zurückgeworfene Licht 0,000. Die
    Helligkeit ist gleich (Hüttenwand ohne Wolkenschatten 95,3 und 95,1).
  - Maus und Tasten: umsehen mit gefangener Maus, linke und rechte Taste, Mausrad, Esc und Tab, E (Inventar auf, Maus
    frei; Esc schließt es, Maus wieder gefangen), W A S D, Leertaste, Umschalttaste, Pfeiltasten; freie Maus als Finger
    (ziehen sieht sich um, Menüs und Knöpfe).
  - Fenster nicht vorn: speichert und hält an (Prozessorlast unter 1 %), läuft danach weiter. Beenden speichert; nach dem
    Neustart stehen Ort und Blick wie zuvor.
  - Welt exportieren und wieder importieren (ohne die Dialoge selbst, siehe unten).
  - Fenster von 4:3 bis 21:9; auf dem Retina-Bildschirm 1280 × 720 Bildpunkte für 640 × 360 Punkte.
  - Ton: Core Audio holt die Abtastwerte im richtigen Takt ab, und das Spiel liefert welche (stumm geschaltet gemessen).
  - 200 Sekunden Flug mit ULTRA über 2000 Blöcke (vor der Korrektur aus 2.26 gemessen): Der Speicher bleibt bei rund
    0,5 GB, keine Fehler.
  - GENHASH wie oben, außerdem für die Seeds 4711 und 99.
- **Mac, nicht ausprobiert.** Dafür hätte das Programm Bildschirm, Maus oder Lautsprecher des Rechners übernehmen müssen,
  oder das Gerät fehlte:
  - ob das Spiel nach dem Start aus dem Finder gleich losläuft. Bei einem Start des fertigen Programms aus dem Terminal kam
    das Fenster nach vorn und das Programm wurde das aktive; was das Spiel dann zeigte, ist nicht festgehalten. Bei einem
    früheren Start über `open` ließ macOS das Programm nicht nach vorn; ohne Fokus wartet das Spiel wie vorgesehen
    (schwarzes Fenster, bis man es anklickt).
  - eine echte Maus und eine echte Tastatur (die Eingaben kamen aus dem Testprogramm), das Verstecken und Festhalten des
    Mauszeigers, Vollbild, ob Größe und Lage des Fensters für den nächsten Start bleiben.
  - hörbarer Ton, die Dialoge Sichern unter und Öffnen, ein Controller, Mehrspieler (nur übersetzt).
  - ein Mac mit Intel-Prozessor, macOS 12 bis 15.
  - R (essen, gießen) und X (aussteigen) auf dem Mac.
- **Workflow: auf dem Mac durchgelaufen, auf GitHub noch nicht.** Die Schritte von `zip-zu-mac.yml` vom Entpacken der ZIP
  bis zum fertigen Abbild liefen auf dem Mac so, wie sie im Workflow stehen (mit bash 3.2 und nur den Programmen des
  Systems): Electron v43.8.9 für beide Prozessortypen geladen (124 und 128 MB), beide Prüfsummen stimmen, die Bibliotheken
  herausgeholt und zusammengefügt, Programm und Abbild gebaut. Nicht gelaufen sind die beiden Schritte, die das Release auf
  GitHub brauchen (ZIP holen, Abbild anhängen), und der Rechner von GitHub selbst: Übersetzt und gebunden wurde hier mit den
  Command Line Tools 26 und zusätzlich gegen die SDKs von macOS 13.3, 14.4 und 15.4, jeweils ohne Warnung; der Compiler auf
  GitHub kann ein anderer sein. Die Wiederholung beim Erzeugen des Abbilds ist mit einem Stellvertreter für `hdiutil`
  geprüft, der zweimal bzw. immer scheitert.
- **Bibliotheken aus dem Electron-Paket** (ANGLE 2.1.28051): Mit ihnen lief das Spiel wie mit denen aus Visual Studio Code
  (gleiche Electron-Version, von Microsoft gebaut), mit denen die Prüfungen oben liefen: Hauptmenü, Testbühne mit
  RAYTRACING AUS, AN und ULTRA bei 60 Bildern je Sekunde, kein GL-Fehler. Die Bilder sind gleich: Helligkeit auf die
  Nachkommastelle gleich, Unterschied zwischen beiden Fassungen so groß wie der zwischen zwei Bildern nacheinander (0,2 bis
  0,35 von 255; ohne das zurückgeworfene Licht 0,003), gleiches Maß an Unruhe (0,21 bis 0,29). Die Fassung für Intel lief
  über Rosetta, GENHASH ist gleich. Der Spielcode im Programm ist bei beiden Fassungen Byte für Byte derselbe.
- **Android, geprüft** im Emulator (frisch angelegtes Gerät): Entwickler-Build und Release-APK 2.27, also mit der
  Korrektur aus 2.26. Die vier GENHASH-Zeilen von `tools/dev/bench.sh` und die für den Seed 20261219 stimmen mit den
  früheren Versionen überein. Welt anlegen und laden, RAYTRACING ULTRA aktiv bei 60 Bildern je Sekunde, die Knöpfe zum
  Antippen sind da, E öffnet das Inventar, HOME und zurück, keine Fehlermeldungen. Nicht auf einem Handy.
- **Xbox:** nicht gebaut. Am gemeinsamen Code betrifft sie nur `touchHud()` (dort weiter der feste Wert `kTouchUi`) und die
  ausgeblendete Handbuch-Seite.

## 2.26 – 21.12.2026

### RAYTRACING: ULTRA
- **Die Seiten der Blöcke flimmern nicht mehr.** Mit ULTRA änderte sich das Licht, das von beschienenen Flächen
  zurückfällt, von Bild zu Bild um ein paar Prozent. Auf den Oberseiten in der Sonne fiel das nicht auf; an den schattigen
  Seiten von Blöcken und an Wänden, wo dieses Licht einen großen Teil der Helligkeit ausmacht, lag ein feines, unruhiges
  Rauschen auf den Flächen (auch im Standbild als Körnung zu sehen). Mit AN und AUS gab es das nicht.
  - Gemessen im Emulator bei stehender Kamera (mittlerer Unterschied zweier Bilder nacheinander, in Stufen von 255;
    2.25 → 2.26): Hüttenwand nachmittags 1,53 → 0,17, dieselbe mittags 1,82 → 0,21, in der Hütte 1,02 → 0,19,
    Kunststoffwand 1,32 → 0,28, Seite eines Marmorblocks aus der Nähe 2,32 → 0,41, Turm 0,70 → 0,14, Lavanische
    1,08 → 0,31 (die Lava selbst bewegt sich), Wald 0,72 → 0,35 (darin bewegtes Wasser), Hüttenwand nachts
    0,56 → 0,06. Ohne das zurückgeworfene Licht, mit AN und mit AUS liegt der Wert bei 0,001 bis 0,002. Helligkeit und
    Aussehen der Bilder sind gleich geblieben (mittlere Helligkeit der Ansichten auf 0,1 bis 0,5 % gleich; im Wald 1,6 %
    heller, weil die Schatten der Pflanzen in der Ferne weicher sind, siehe unten).
  - Ursache: je Bildpunkt (ein Viertel der Auflösung) ein Strahl in eine rein zufällige Richtung, gemittelt über rund zehn
    Bilder und 5 × 5 Nachbarn. Das reichte nicht.
  - Jetzt: Die Richtungen sind geschichtet (16 Felder; jeder Bildpunkt durchläuft sie in 16 Bildern, und 4 × 4 Nachbarn
    haben in jedem Bild alle 16). Gemittelt wird über bis zu 20 Bilder zu gleichen Teilen (die Zahl steht je Bildpunkt
    dabei: eine neu sichtbare Stelle wird schnell ruhig; nach einem Lichtwechsel ist das Bild nach einer Drittelsekunde
    wieder ruhig). Geglättet wird breiter (15 × 15 statt 5 × 5, in zwei Durchgängen: nebeneinander, dann übereinander),
    aber nur innerhalb derselben Fläche: gleiche Richtung und gleiche Ebene. Beim Auflegen aufs Bild nimmt jeder Bildpunkt
    nur Werte seiner eigenen Fläche, das Licht einer Fläche läuft an den Kanten nicht mehr auf die Nachbarfläche über. Das
    Ergebnis des letzten Bildes wird genau an der alten Stelle gelesen (vorher um einen halben Bildpunkt versetzt: bei
    stehender Kamera wanderte das Licht langsam) und nur von derselben Fläche übernommen.
- **Laubschatten auf Wänden**: Wo die Sonne eine Fläche nur streift (Wände und Seiten von Blöcken, morgens und abends auch
  der Boden), zog sie jede Lücke im Laub zu langen, harten Streifen, die wie Bildfehler aussahen. Dort wird die Laubkachel
  jetzt gemittelt gelesen: ein weicher Halbschatten. Steil beschienener Boden behält seine einzelnen Lichtflecken. Die
  Schatten von Gras und anderen Pflanzen werden in der Ferne und bei streifendem Licht ebenfalls weicher (vorher immer
  hart).
- Kosten im Emulator (Grafikzeit je Bild mit ULTRA, 2.25 → 2.26; die Tiere dabei aus den Strahlen genommen, weil ihre
  Zahl die Messung sonst verschiebt): Bühne 9,60 → 9,84 ms, Ufer 10,10 → 10,50 ms, Wald 8,40 → 8,58 ms, von oben
  8,68 → 8,89 ms. Das zurückgeworfene Licht allein (an gegen aus im selben Lauf, Bühne): 0,20 → 0,37 ms. Zwischen zwei
  Starts derselben Fassung schwankt die Messung an der Bühne um bis zu 0,6 ms; die Zahlen sind also nur ein Anhalt.
- Technik (`android_main.cpp`): `RTX_GI_MAIN` (Schichten `rxOrder`, Mittel mit Bildzahl in `o_aux.a`, Richtung der Fläche
  in `o_aux.b`, altes Ergebnis aus vier Viertel-Bildpunkten derselben Fläche, zufälliges Runden auf 8 Bit), `RTX_BLUR_FS`
  (zwei Durchgänge mit `u_dir`, Ebene aus Entfernung und Blickstrahl `u_ray0/X/Y`), `RTX_APPLY_FS` (Auflegen je Fläche;
  im Inneren einer Fläche ein einziger gemittelter Zugriff, nur an Kanten jeder der vier einzeln), `rtxCompose`
  (Blickstrahlen, zweites Zwischenbild `rtxBlur2Tex`), `rtxGrazeLod` und `rtxShapeOcc` (Laub und Pflanzen). Die Stufe AN
  und das Spiel ohne Raytracing sind unverändert.
- Geprüft im Emulator: stehend und im Flug an einer Wand entlang, nachmittags, mittags und nachts, in der Hütte (Licht
  durch Tür, Fenster und Dachloch), an der Lava, im Wald; Wechsel der Stufen AUS, AN, ULTRA, Renderqualität 60,
  AUTO-AUFLOESUNG, LEISTUNGSMODUS, HOME und zurück: keine Fehler. Nicht geprüft: ein Handy (dort ist ULTRA weiterhin nicht
  gemessen), die Xbox, zwei Geräte im Mehrspieler.

### Entwicklung
- Entwickler-Haken: `set rtxgin N` (über so viele Bilder wird das zurückgeworfene Licht gemittelt, Vorgabe 20).

## 2.25 – 21.12.2026

### Tastatur und Maus
- **Delvehollow lässt sich mit einer Tastatur spielen** (angeschlossene oder Bluetooth-Tastatur am Handy oder Tablet,
  Chromebook, Android-Emulator am Rechner). Bisher kannte das Spiel nur Finger und Controller; mit einer Maus allein konnte
  man entweder laufen oder sich umsehen.
  - Im Spiel: W A S D laufen, Pfeiltasten umsehen (kurz angetippt langsam, gehalten schneller), Leertaste springen (im Ballon
    und mit Noclip steigen, Umschalttaste sinken), Q halten abbauen bzw. Tiere im Visier angreifen, F setzen und benutzen
    (gehalten wiederholt es sich), E Inventar auf und zu, 1 bis 8 Platz in der Schnellleiste (Komma und Punkt bzw. Bild auf
    und ab: einen Platz zurück oder weiter), R essen, verbinden oder gießen, X aufstehen bzw. aus Ballon oder Floß
    aussteigen, V Perspektive, T tanzen (jedes Mal der nächste Tanz, noch einmal: aufhören), M Karte, O Einstellungen (das
    Spiel hält solange an). Auf dem Todesbildschirm belebt Leertaste oder Eingabetaste wieder.
  - Die Maus bleibt der Finger: ziehen sieht sich um, ein Klick setzt oder benutzt, gedrückt halten baut ab. Menüs,
    Inventar und Knöpfe bedient sie wie bisher. Mit Tasten und Maus zusammen kann man jetzt gleichzeitig laufen und sich
    umsehen.
  - Wo die Bildschirmtastatur offen ist (Name einer Welt, Wegpunkt, Spielername, Adresse, Rezeptsuche), schreiben die
    Tasten direkt hinein (Buchstaben, Ziffern, Leerzeichen, Minus, Punkt, Löschen, Eingabe = OK); im Ziffernblock für den
    Seed ebenso die Ziffern.
- Technik: `Game::keyEvent` und `Game::keyPlay` in `android_main.cpp`, aufgerufen aus `onInput` für Tasten, die nicht von
  einem Controller kommen (nicht zusammen mit Strg, Alt oder der Befehlstaste). Einzelne Aktionen laufen beim Tastendruck,
  gehaltene Tasten (laufen, umsehen, springen, abbauen, setzen) je Schritt des Spielers nach Finger und Controller. Die
  Bildschirmtastatur und der Ziffernblock haben dafür je eine Funktion für ein Zeichen bekommen (`kbChar`, `seedDigit`),
  die auch ihre eigenen Tasten benutzen. Verlorener Fokus und jeder Wechsel des Bildschirms lassen alle Tasten los. Auf der
  Xbox ist der Teil nicht enthalten (`#if !defined(DVH_UWP)`: dort gibt es nur den Controller, und die dortige
  Anpassungsschicht kennt die Tastencodes nicht).
- Geprüft im Emulator mit echten Tastenereignissen (über das Tastaturgerät des Emulators bzw. `adb shell input keyevent`):
  laufen, umsehen, springen, mit Noclip steigen und sinken, abbauen, setzen, Inventar, Karte, Einstellungen, Schnellleiste,
  Perspektive, Tanz, Schreiben in die Bildschirmtastatur. Nicht ausprobiert: R (essen, gießen), X (aussteigen), die
  Ziffern im Seed-Block, Wiederbeleben per Taste, eine echte Tastatur an einem Handy.

### Handbuch
- Neuer Eintrag TASTATUR UND MAUS (vor CONTROLLER UND XBOX; auf der Xbox ausgeblendet).

### Entwicklung
- Entwickler-Haken: `key CODE 0/1` lässt eine Taste los bzw. drückt sie (Zeile `KEY` im Protokoll).
- `tools/emulator.sh play` im Projektordner: Emulator mit Fenster und Ton, quer gedreht, startet das Spiel.

## 2.24 – 21.12.2026

### RAYTRACING: ULTRA
- **Die Einstellung RAYTRACING hat eine dritte Stufe: AUS, AN, ULTRA** (GRAFIK; der Schalter geht reihum, in `options.cfg`
  steht `raytracing=2`). AUS und AN sind unverändert. Mit ULTRA sehen die Strahlen alles, was in der Welt steht, und es
  kommen Licht- und Wassereffekte dazu, die es bisher nicht gab. Shader: `RTX_LIB`, `RTX_DIRECT_MAIN`, `RTX_GI_MAIN`,
  `RTX_BLUR_FS`, `RTX_APPLY_FS`, `RTX_REFL_FS`, `RTX_SHAFT_FS` in `android_main.cpp` und die Teile hinter `#ifdef DVH_RTX`
  im Welt-Shader; Daten: `core/RayTrace.h`.
- **Alles wirft Schatten und erscheint in den Spiegelungen:**
  - Blöcke, die kein ganzer Würfel sind. Jeder Block hat jetzt zwei Bytes (Code, Form): Form 0 ist der ganze Würfel, sonst
    die Nummer einer Form aus bis zu sechs Quadern (Treppen samt Ecken und umgedrehten, Stufen, Türen, Zäune und Tore mit
    ihren Verbindungen, Scheiben, Gitter, Leitern, Fackeln, Möbel, Amboss, Grabstein, Respawnkern) oder aus zwei gekreuzten
    Flächen (Wildgras, Setzlinge, Baumwolle, Gemüse, Pilze, Ranken, Spinnweben, Kristalle), durchsichtig, wo ihre Kachel es
    ist (`rt::fillChunkX`, `rt::shapeOf`, `rt::Shapes`; im Shader `rtxShapeOcc`, `rtxShapeHit`). Bis 2.23 waren Treppen und
    Stufen für die Strahlen ganze Würfel und alles andere davon Luft.
  - Tiere, Mitspieler, Ballons, Flöße und die eigene Figur, auch in der Ich-Sicht: Du siehst deinen Schatten und dein
    Spiegelbild, beim Tanzen tanzt der Schatten mit. `mobAddPart` schreibt dafür auf Wunsch jeden Quader mit (`RtBox` in
    `core/Mobs.h`); die 16 nächsten Figuren gehen je Bild als kleine Textur an den Shader (`rtxCollectObjects`; je Strahl
    erst die Kugel um eine Figur, dann ihre Quader, in den Spiegelungen mit ihren Kacheln). Die runden Schatten unter
    diesen Tieren entfallen. Geister werfen keinen Schatten.
  - Wolken: Sie ziehen als Schatten über das Land und stehen in den Spiegelungen (`rtxCloudUpdate`).
  - Laub hält das Licht nur ab, wo seine Kachel deckt: Unter Bäumen liegen Lichtflecken statt eines gleichmäßigen
    Halbschattens (aus der Nähe einzelne Lücken, in der Ferne gemittelt). In Spiegelungen sieht man durch Laub und Glas
    hindurch, was dahinter liegt.
- **Licht, das zurückfällt.** Von jedem Bildpunkt geht ein Strahl in eine zufällige Richtung über seiner Fläche. Trifft er
  einen Block, zählt dessen Farbe mal dem Licht, das dort ankommt (Sonne oder Mond mit eigenem Schattenstrahl, ein Rest
  Himmelslicht) oder sein eigenes Leuchten (Lava, Lampen): Beschienener Boden hellt die Wand daneben auf, farbige Wände
  färben ab, Lava leuchtet an die Decke. Gerechnet in einem Viertel der Auflösung und über die Bilder gemittelt (die
  Stelle im letzten Bild wird nachgerechnet und verworfen, wo dort etwas anderes zu sehen war), danach geglättet.
- **Lichtstrahlen in der Luft**, wo Licht und Schatten sich abwechseln (Wald, Höhleneingang, Loch im Dach), ganz im Freien
  nur ein leichter Schein um die Sonne. Unter Wasser fallen Strahlen von der Oberfläche herab.
- **Wasser ist durchsichtig:** Hinter stehendem Wasser steht das Bild der Welt ohne Wasser, leicht versetzt (Brechung, die
  Wellen verschieben es); je länger der Weg des Blicks durch das Wasser, desto dunkler und blauer. Am Grund flacher
  Gewässer wandern Lichtmuster, in denen sich auch die Wellen aus 2.21 zeigen.
- **Spiegelnde Blöcke:** Kunststoff (auch Kunststoffmöbel und -lampen) und Marmor, bei Regen in Pfützen auch der Boden.
- Die Schatten sind mit ULTRA kräftiger (1,35-fach, das zurückgeworfene Licht hellt sie wieder auf), und Tiere und Figuren
  werden im Schatten dunkler (ein Strahl je Figur auf dem Prozessor, `rtxSunAt`). Die Schatten der Lichtquellen laufen
  zum Rand ihrer Reichweite hin aus.
- Ablauf je Bild (`rtxCompose`): Schatten und Spiegelungen in halber Auflösung (zwei Ziele), zurückgeworfenes Licht und
  Lichtstrahlen in einem Viertel, glätten, auf das Bild legen (jetzt als Bild mal zwei mal Ausgabe, damit es auch heller
  werden kann); vor dem Wasser eine Kopie des Bildes in halber Auflösung, am Ende die Lichtstrahlen. Die Maske der Welt hat
  dafür vier statt zwei Werte (dazu Helligkeit der Fläche und ihr Anteil am Bildpunkt).
- Kann ein Gerät die Programme oder Zwischenbilder der Stufe nicht, bleibt es von selbst bei AN (Meldung im Protokoll).
  Solange die Blockdaten noch geladen werden, zeichnet ULTRA wie AN ohne Strahlen bzw. mit den Schatten der Höhenkarte.
- Kosten, gemessen im Android-Emulator (Grafikeinheit eines Mac, je Bild, AUS / AN / ULTRA): am Ufer 6,9 / 9,1 / 10,1 ms,
  im Wald 6,1 / 6,7 / 8,1 ms, aus der Höhe 5,7 / 7,1 / 8,4 ms. Die Strahlen kosten mit ULTRA also etwa das Anderthalb- bis
  Dreieinhalbfache von AN. **Auf einem Handy ist ULTRA noch nicht gemessen**; dort hat AN in 2.20 am Ufer schon rund 11 ms
  je Bild gekostet. Für schwächere Geräte gilt wie bei AN: RENDERQUALITAET senken oder AUTO-AUFLOESUNG einschalten.
- Grenzen: Die Strahlen reichen wie bisher etwa 90 Blöcke; die ferne Landschaft spiegelt sich nicht. Gegenstände am
  Boden, Teilchen und der Gegenstand in der Hand sind für die Strahlen nicht da. Getönte Scheiben färben das Licht nicht.
  Mit zwei Geräten (Mitspieler) und auf der Xbox nicht ausprobiert.
- Geprüft im Emulator: AUS und AN zeichnen dieselben Bildpunkte wie 2.23 (stehende Zeit, Landflächen im Vergleich) und
  die Welt entsteht gleich (Prüfsummen); mit ULTRA Umschalten der Stufen im Spiel, andere RENDERQUALITAET,
  AUTO-AUFLOESUNG, LEISTUNGSMODUS, App verlassen und zurück, Nacht, Regen, unter Wasser: keine Fehlermeldungen.

### Handbuch
- GRAFIK UND LEISTUNG: RAYTRACING nennt die beiden Stufen, neuer Absatz RAYTRACING: ULTRA.

### Entwicklung
- Entwickler-Haken: `set rt 2` (ULTRA), `set rtxgi / rtxshaft / rtxrefl / rtxcaust / rtxobj / rtxcloud / rtxrefr 0/1` schalten
  die Teile einzeln (Messungen), `set rtxgik / rtxshadowk / rtxshaftk N` stellen die Stärken (in Hundertsteln), neue Zeile
  `RTXSTAT` bei `stat`, `mob ART X Y Z` stellt ein Tier hin.

## 2.23 – 20.12.2026

### Tänze
- **Acht alberne Tänze für die Spielfigur** (neu: `core/Dance.h`): HAMPELMANN, SCHEIBENWISCHER, ROBOTER, FLATTERHUHN, PROPELLER,
  WURM, DISCOFINGER und ZAPPELPHILIPP. Im Inventar steht oben rechts ein neuer Knopf (Figur mit hochgeworfenen Armen, links
  neben dem Zahnrad); er öffnet die Auswahl. Mit dem Controller startet das Steuerkreuz nach unten den nächsten Tanz der
  Reihe, noch einmal drücken beendet ihn; in der Auswahl wählt Steuerkreuz oder Stick, A tanzt, B schließt.
- **Die Kamera fährt dabei heraus:** Sie springt hinter den Kopf der Figur, fährt von dort bis gut 3 Blöcke zurück und nach
  oben und wandert langsam im Kreis um die Figur (nie in einen Block hinein). Mit dem Finger dreht man die Figur und damit
  die Kamera. Getanzt wird, bis man läuft, springt, tippt, abbaut, das Inventar öffnet oder getroffen wird; dann schwenkt
  die Kamera zurück hinter die Figur und wieder hinein. Die eingestellte Sicht (Ich-Sicht, von hinten, von vorn) bleibt.
- Technik: Die Figur konnte bisher je Körperteil nur um eine Achse schwingen (Laufen, Schlag, Kopfnicken). Für die Tänze
  gibt es eine Haltung der ganzen Figur (`PlayerPose` in `core/Player.h`: Hüpfen, Drehen, Kippen, Oberkörper beugen, neigen
  und verdrehen, Kopf, Arme und Beine je in zwei Richtungen); `playerMesh` und `playerArmorMesh` nehmen sie wahlweise an,
  die Rüstung tanzt mit. `mobAddPart` (`core/Mobs.h`) kann dafür ein Teil mit fertiger Lage (3x4-Matrix) zeichnen. Die Tänze
  selbst sind einfache Schwingungen aus der Zeit, keine gespeicherten Abläufe; ein neuer Tanz ist ein weiterer Fall in
  `dance::pose`.
- Mehrspieler: Die Nummer des Tanzes reist in vier freien Bits des Zustands mit, den jeder Spieler ohnehin meldet (das
  Paket bleibt gleich lang); Mitspieler sehen den Tanz. Noch nicht mit zwei Geräten ausprobiert.
- Geprüft im Emulator: alle acht Tänze, Kamera hinaus und zurück, Knopf und Auswahl, keine Fehlermeldungen.

### Handbuch
- Neuer Eintrag TAENZE (vor EIGENE SKINS).

### Entwicklung
- **Versuch "Stumpfhollow"** (neu: `core/Okta.h`, nur mit `gradle -PdvhOkta=1` oder der Zeile `dvhOkta=1` in
  `gradle.properties`): eine eigene App neben dem Spiel, in der feste Blöcke und Laub nicht als Würfel, sondern als
  abgestumpfte Oktaeder gezeichnet werden; dazwischen sitzen Füllkörper um jede Würfelecke, an der alle acht Blöcke fest
  sind, und kleine Blenden schließen die Löcher in dünnen Wänden. Gerechnet wird weiter mit Würfeln (Kollision, Licht,
  Wasser, Schatten). Nahe Chunks werden so gebaut (4 Chunks weit, mit LEISTUNGSMODUS 3 oder 2), ferne aus Würfeln.
  Der Versuch ruht. Im normalen Build ist nichts davon enthalten: geprüft gegen 2.22 mit gleichen Prüfsummen der Welt und
  gleicher Zahl gezeichneter Dreiecke in drei Ansichten.
- Der Wellen-Versuch aus 2.22 liegt weiter unter `tools/dev/double-slit.cpp` im Projektordner.

## 2.22 – 20.12.2026

### Wasser
- **Wellen laufen in alle Richtungen gleich schnell** (`core/Ripples.h`, `step`). Bis 2.21 wurde jede Zelle der
  Wellenrechnung nur zu ihren vier direkten Nachbarn hingezogen. Auf so einem Raster laufen Wellen schräg zu den Achsen etwas
  schneller als entlang der Achsen (bei 4 Blöcken Wellenlänge 1,3 %, bei 2 Blöcken rund 6 %): Ringe waren nicht ganz rund.
  Jetzt zählen auch die vier Nachbarn über Eck (Kanten mit 4/6, Ecken mit 1/6). Entlang der Achsen rechnen beide Formen
  gleich: Tempo und Abklingen der Ringe bleiben, wie sie waren. Ein Nachbar über Eck zählt nur, wenn mindestens eine der
  beiden Zellen dazwischen Wasser ist: durch eine Wand aus Blöcken, die sich nur an den Ecken berühren, läuft keine Welle
  (nachgerechnet: hinter so einer Wand bleibt die Fläche bei genau 0).
- **Gefunden und nachgemessen mit einem Doppelspalt-Versuch.** Das Programm dazu liegt im Projektordner
  (`tools/dev/double-slit.cpp`, nicht im Zip) und rechnet mit `Ripples.h`, wie es im Spiel ist: Eine ebene Welle mit 4 Blöcken
  Wellenlänge trifft auf eine Wand mit zwei Spalten (2 Blöcke breit, 12 Blöcke auseinander). 40 Blöcke dahinter wird
  gemessen, wie stark die Fläche im Mittel schwingt, und mit der Wellentheorie verglichen. Helle und dunkle Streifen
  entstanden schon in 2.21 (die dunklen bei 0,3 % und 1 % der Helligkeit der Mitte), lagen aber 5 bis 10 % zu weit
  auseinander. Abstand von der Mitte in Blöcken, Theorie / 2.21 / 2.22: erster dunkler Streifen 6,9 / 7,6 / 6,9; erster heller
  Streifen 13,9 / 15,2 / 13,9; zweiter dunkler Streifen 23,5 / 25,0 / 23,5; zweiter heller Streifen 33,6 / 35,2 / 33,4.
  Übereinstimmung der ganzen Kurve mit der Theorie (Korrelation): 0,944 in 2.21, 0,999 in 2.22. Wellenlänge und Abklingen
  treffen den Wert, den die Rechenregel vorhersagt (8,085 gegen 8,084 Zellen; 0,0150 gegen 0,0149 je Zelle).
- Kosten: Ein Rechenschritt dauert auf dem Galaxy A55 0,19 ms statt 0,10 ms (auf dem Entwicklungsrechner 0,09 statt
  0,05 ms), bei 30 Schritten je Sekunde und nur, solange sich etwas bewegt: je Bild rund 0,05 ms mehr. Im Spiel auf dem A55
  (Sichtweite 8, ohne Schatten, gleiche Ansicht): 88 Bilder je Sekunde mit WELLEN AUS, 86 mit laufenden Ringen.
- Geprüft im Emulator: Ringe auf dem See von der Seite und von oben, nach 16 Sekunden ist die Fläche wieder glatt, keine
  Fehlermeldungen. Die erzeugte Welt ist bitgleich mit 2.21 (vier Prüfsummen). Auf dem Galaxy A55: Ringe am Ufer, keine
  Fehlermeldungen.

## 2.21 – 20.12.2026

### Wasser
- **Oberfläche ohne Stufen.** Die Höhe der Wasseroberfläche wird je Ecke einer Zelle aus den bis zu vier Zellen gemittelt, die
  sich die Ecke teilen (Mesher, `waterCorner`): dieselbe Flüssigkeit zählt mit ihrer Höhe, freie Zellen zählen 0, feste Blöcke
  zählen nicht mit. Zwischen Wasser verschiedener Höhe verläuft die Fläche damit schräg statt in Stufen, an Wänden bleibt sie
  eben, und zum freien Rand hin läuft sie flach aus. Die senkrechten Flächen zwischen Wasser verschiedener Höhe entfallen.
  Gilt für fließendes Wasser mit WASSER: NORMAL ebenso wie für WASSER: REALISTISCH.
- **Dünnes Wasser läuft am Rand durchsichtig aus.** Je Ecke der Oberfläche steht, wie durchsichtig sie dort ist (in den Werten
  der Ecken-Schatten; im Wasser-Durchgang liest der Shader sie so). Der Rand einer Pfütze folgt nicht mehr den Blockkanten,
  und ihre Ecken sind rund.
- **Neue Einstellung WELLEN unter GRAFIK (Vorgabe AN)**, neu: `core/Ripples.h`. Um den Spieler liegt ein Raster über der
  Wasseroberfläche (256 x 256 Zellen, 2 je Block, also 128 x 128 Blöcke), auf dem die Wellengleichung gerechnet wird: Ein Stoß
  läuft als Ring nach außen, Ringe überlagern sich, Ufer und Pfeiler werfen sie zurück, und nach einigen Sekunden sind sie
  abgeklungen. Stöße kommen vom Eintauchen und Bewegen des Spielers, von Tieren im Wasser, von Spritzern (Eimer), vom Regen und
  von auftreffendem Wasser (WASSER: REALISTISCH). Der Welt-Shader bekommt die Steigung der Oberfläche als Textur: eine Flanke
  der Welle wird heller, die andere dunkler, auf den steilsten Stellen sitzen Lichtfunken, und mit RAYTRACING schwankt die
  Spiegelung mit. Die Blöcke bleiben, wo sie sind: die Wellen sind gezeichnet, nicht gebaut.
  Gerechnet wird nur, solange sich etwas bewegt: ein Schritt (30 je Sekunde) dauert auf dem Entwicklungsrechner 0,13 ms, dazu
  kommt die Textur (256 KB). Auf dem Handy noch nicht gemessen.

### Bedienung
- **Fadenkreuz:** ein kleiner quadratischer Punkt in der Gegenfarbe des Bildes dahinter (vorher ein weißes Kreuz). Vor hellem
  Hintergrund ist er dunkel, vor dunklem hell.
- **Mehrspieler zum ersten Mal:** Der Pfeil oben links geht jetzt auch bei offener Tastatur zurück. Vorher bekam die Tastatur
  jede Berührung, und wer noch keinen Namen festlegen wollte, kam nur mit der Zurück-Geste des Geräts heraus. Ein Name bleibt
  Bedingung für den Mehrspieler; ohne ihn führt der Pfeil ins Hauptmenü. Ebenso bei der Eingabe der Adresse.
- Die LEISTUNGSANZEIGE steht jetzt unter ALLGEMEIN (neben der FPS-ANZEIGE); GRAFIK hat dafür den Schalter WELLEN.

### Geprüft, ohne Änderung
- Truhen: Eine abgebaute Truhe lässt ihren ganzen Inhalt fallen, und eine verschlossene Truhe der unterirdischen Räume lässt
  sich nicht abbauen, bis der Silberschlüssel sie geöffnet hat; danach ist sie eine normale Truhe. Beides war schon so
  (seit 2.06 bzw. 2.09) und ist im Emulator nachgeprüft: Truhe mit 6 Stapeln abgebaut = 7 Gegenstände am Boden; verschlossene
  Truhe bleibt stehen; nach dem Öffnen normale Truhe mit Beute, abgebaut = Beute und Truhe am Boden.

### Handbuch
- GRAFIK UND LEISTUNG: neuer Absatz WELLEN; die LEISTUNGSANZEIGE steht unter ALLGEMEIN.

## 2.20 – 20.12.2026

### Leistung
- **Geworfene Schatten einmal je Bildpunkt (Schattenbild).** Bis 2.19 rechnete der Welt-Shader den Schatten der Einstellungen
  SCHATTEN und RAYTRACING für jedes Pixel jeder gezeichneten Dreiecksfläche. Auf einem echten Handy (Galaxy A55, Xclipse 530)
  zeigte sich, was das kostet: Bei den vielen kleinen Flächen in der Ferne wird je Bildpunkt mehrfach gerechnet (die
  Grafikeinheit rechnet immer in Vierergruppen von Pixeln), dazu für Flächen, die danach verdeckt werden. SCHATTEN kostete dort
  am Ufer 23 ms je Bild, RAYTRACING 42 ms. Jetzt:
  1. Mit Schatten zeichnet die Welt in ein Zwischenbild und schreibt eine Maske mit (Richtung der Fläche, und wie stark ein
     Schatten den Bildpunkt abdunkeln darf).
  2. Ein Durchgang in halber Auflösung rechnet aus der Tiefe jedes Bildpunkts seine Lage und daraus den Schatten, mit denselben
     Funktionen wie bisher (Höhenkarte bzw. Strahlen): genau einmal je Bildpunkt.
  3. Ein zweiter Durchgang legt das Ergebnis in voller Auflösung aufs Bild. Zwischen den Stützstellen mittelt er nur über solche
     in ähnlicher Entfernung, Kanten vor einem fernen Hintergrund bleiben scharf.
  Das Bild ist dasselbe (im Emulator Stelle für Stelle verglichen: nahe Flächen gleich bis auf 1 bis 3 von 255 Helligkeitsstufen).
  Gemessen auf dem Galaxy A55 (2251 x 1041, Sichtweite 8, ohne FPS-Limit, dieselbe Welt und dieselben Stellen), 2.19 gegen 2.20:
  am Ufer mit SCHATTEN 24,6 → 44,8 Bilder pro Sekunde (Grafikchip 39,1 → 22,8 ms), am Ufer mit RAYTRACING 16,6 → 35,0
  (58,9 → 27,3 ms), aus der Höhe mit RAYTRACING 32,5 → 63,2 (32,7 → 15,6 ms). Ohne Schatten bleibt es bei 59 bis 89.
  Kann ein Gerät das Zwischenbild mit Maske nicht anlegen, rechnet der Welt-Shader wie bis 2.19.
- **RAYTRACING: Programme aufgeteilt.** Die Spiegelungen stehen nur noch in einem eigenen Programm für das Wasser (ohne discard:
  verdecktes Wasser fällt vor der Rechnung weg). Die Schatten im Licht der Lichtquellen entstehen ebenfalls im Schattenbild
  (die Welt schreibt dafür den Anteil dieses Lichts an der Helligkeit in die Maske). Mit Schattenbild enthalten die Programme
  für Gelände, Laub, Tiere und Hand keinen Strahlen-Code mehr.
- **RAYTRACING: dritte Stufe im Blockgitter.** Zu den Blöcken und den Zellen aus 4 x 4 x 4 Blöcken kommen Zellen aus
  16 x 16 x 16: Über offenem Wasser und über dem Gelände überspringt ein Strahl leere Luft in Schritten von 16 statt 4 Blöcken.
  Die Spiegelungen einer Meeresfläche, die fast das ganze Bild füllt, kosten auf dem A55 damit 3,7 statt 8,6 ms.
- Spiegelungen: Steil von oben gesehen spiegelt Wasser unter einem Zehntel; dort läuft kein Strahl mehr (weicher Übergang).
- Die Farbkurve rechnet mit Zwischenbild jetzt genau wie ohne (dort begrenzt der Bildschirm schon nach dem ersten Schritt auf
  volle Helligkeit): Vorher war der helle Himmel mit kleinerer RENDERQUALITAET eine Spur anders gefärbt als bei 100.

### Welt
- **Neue Einstellung der Welt: WASSER, NORMAL oder REALISTISCH** (Vorgabe NORMAL; auf dem Bildschirm NEUE WELT bzw. EINSTELLUNGEN,
  jederzeit änderbar). Mit REALISTISCH hat Wasser eine Menge (ebenso Erdöl und Schwefelsud): Jede Zelle hält 1 bis 8 Achtel
  eines Blocks, und beim Fließen geht nichts verloren (core/World.h, fwTick):
  - Wasser fällt, solange darunter Platz ist, und sammelt sich von unten nach oben.
  - Auf festem Grund oder vollem Wasser gleicht es sich mit den Nachbarn aus, läuft über Kanten ab, und der letzte Rest eines
    Rinnsals findet eine Kante in der Nähe. Ein letzter dünner Film trocknet nach einiger Zeit weg.
  - Becken: Die Oberfläche eines zusammenhängenden Gewässers wird nach jeder Bewegung eingeebnet. Öffnet man die Wand eines
    Teichs, läuft er aus, sein Spiegel sinkt vom Abfluss her, und unten füllt sich, was tiefer liegt.
  - Unter dem Spiegel drückt das Wasser von oben nach: Ein Durchbruch unter Wasser läuft mit vollem Strahl, und es fehlt oben
    an der Oberfläche.
  - Gewässer mit mehr als 4096 Zellen Oberfläche (Meer, große Seen) sind unerschöpflich: ihr Spiegel füllt sich nach, und was
    auf ihre Oberfläche fällt, geht in ihnen auf.
  - Ein Eimer nimmt eine volle Zelle auf und gießt eine volle Zelle aus; ohne Becken verteilt sie sich und trocknet weg.
  - Wasser aus der Weltentstehung, das schon an Luft grenzt (eine Höhle schneidet einen See an), bleibt stehen, bis sich daneben
    etwas ändert: sonst liefen beim Laden einer Welt überall Seen in die Höhlen.
  - Seichtes Wasser, das nicht bis zur Körpermitte reicht, trägt nicht (man watet), und unter Wasser ist man erst, wenn der
    Spiegel über den Augen liegt.
  Der Blockzustand ist dabei die fehlende Menge in Achteln (0 = voll, wie alles vorhandene Wasser); der Mesher zeichnet die
  Höhe entsprechend. Im Mehrspieler rechnet wie bisher der Gastgeber; die Einstellung geht beim Beitreten mit.
  Grenzen: Wasser steigt nicht von selbst in einem Schacht auf, der unter dem Spiegel abzweigt (kein Druck nach oben).
  Geprüft im Emulator (Teich auf einer Plattform geöffnet; trockene Grube im See geöffnet; speichern und neu laden), noch nicht
  über längere Zeit in einer bebauten Welt.

### Handbuch
- WELT-EINSTELLUNGEN ZUM TESTEN: neuer Absatz WASSER: REALISTISCH. GRAFIK UND LEISTUNG, RAYTRACING: Schatten der Lichtquellen ergänzt.

### Entwicklung
- Der Entwickler-Build (`gradle -PdvhDev=1`) ist jetzt eine eigene App "Delvehollow Test" (Paket `com.example.delvehollow.dev`)
  neben dem Spiel, mit eigenen Daten: Messungen und Tests berühren die Welten des Spiels nicht. Er hält den Bildschirm an und
  misst die Zeit des Grafikchips während jeder Messung.
- Nicht geprüft: Xbox-Build (Zwischenbild mit zwei Zielen und Tiefe als Textur laufen dort über ANGLE/Direct3D 11).

## 2.19 – 19.12.2026

### Leistung
- **Das Spiel wird jetzt optimiert übersetzt.** Der Workflow (und AndroidIDE) bauen die Debug-Variante, und die übersetzt
  der NDK ohne jede Optimierung (-O0): Bis 2.18 lief der gesamte Spielcode unoptimiert. `CMakeLists.txt` setzt jetzt immer
  -O2 (dazu -fno-strict-aliasing und -fwrapv; weiterhin kein -ffast-math und keine zusammengefassten Rechenschritte).
  Gemessen im Android-Emulator, dieselbe Welt und derselbe Flug, 2.18 gegen 2.19 (vor dem Raytracing-Teil): einen Chunk
  erzeugen 48 → 3,4 ms, einen Chunk meshen 14,5 → 1,9 ms, neue Welt spielbereit 7,6 → 0,8 s, ganze Sichtweite geladen
  9,5 → 1,3 s, Rechenzeit des Haupt-Threads je Bild beim Flug in neues Gelände 5,3 → 1,2 ms, längstes 1 % der Bilder dabei
  25 → 11 ms. Die erzeugte Welt ist bitgleich: Prüfsummen über 416 Chunks (zwei Seeds, Oberwelt und Schwefelbruch) stimmen
  mit 2.18 überein. Auf einem echten Handy ist das noch nicht gemessen; die Bildrate dort hängt auch vom Grafikchip ab.
  Die Programmbibliothek ist 3,9 statt 7,1 MB groß. Das Übersetzen dauert länger (etwa dreimal so lang); wer auf dem Handy
  baut und es kürzer will, schreibt `dvh.opt=-O0` in `local.properties` (dann läuft das Spiel wieder wie bis 2.18).
- **Höhlengänge beim Erzeugen.** Für jede Zelle im Höhenbereich einer nahen Spinnen- oder Pilzhöhle wurden alle 44
  Gangstücke durchgerechnet; das war gut ein Drittel der Rechenzeit der Welterzeugung. Jetzt wird je Spalte vorab
  ausgewählt, welche Gangstücke dort überhaupt liegen können (`cavefeat::tunnelMask`, meist keins). Das Ergebnis ist
  dasselbe (in den Prüfsummen oben enthalten).
- **Uniform-Speicher** (neu: `core/GlUniforms.h`). Das Spiel merkt sich je Shader-Programm die zuletzt geschickten Werte.
  Die Programme ohne discard und für die ferne Landschaft bekommen ihre Werte daraus statt mit glGetUniform aus dem
  Welt-Programm gelesen (vorher rund 200 Lesezugriffe auf die Grafikeinheit je Bild, jetzt keiner), und gleiche Werte
  gehen nicht noch einmal hinaus (im Testgelände 255 statt 734 Uniform-Aufrufe je Bild).
- **Strompuffer.** Ecken für Tiere, Teilchen, Hand und Wetter werden mit glMapBufferRange ohne Abgleich in den noch
  unbenutzten Teil des Puffers geschrieben statt mit glBufferSubData in einen Puffer, der im selben Bild schon in Gebrauch
  ist. Geht das Einblenden auf einem Gerät nicht, gilt der alte Weg.
- **Welt-Vertex-Shader.** Die acht Geisterlichter werden nur noch gerechnet, soweit sie belegt sind (meist keins; vorher je
  Ecke acht Abstände und Potenzen), das Licht in der Hand nur, wenn eins an ist, und bei HELLIGKEIT 50 entfällt die Potenz.
  Der Abstand zur Kamera wird einmal statt zweimal berechnet.
- **Himmel.** Der Farbverlauf des Himmels wird je Ecke eines Gitters (48 x 27 Felder) berechnet statt für jedes Pixel des
  Bildschirms; das Bild ist dasselbe.
- `fullCube` und die Frage, was Schatten wirft, lesen jetzt Tabellen (die Schatten-Höhenkarte wird bei jedem neuen Mesh im
  Haupt-Thread gefüllt und fiel beim Nachladen auf).

### Grafik
- **Neue Option RAYTRACING unter GRAFIK** (Vorgabe AUS). Die Blöcke um den Spieler liegen als 3D-Textur auf der
  Grafikeinheit (neu: `core/RayTrace.h`, 256 x 256 Spalten, dazu ein grobes Gitter aus 4 x 4 x 4 Blöcken); der
  Welt-Shader schickt Strahlen hindurch:
  - **Schatten von Sonne und Mond** durch die echten Blöcke statt über die Höhenkarte: Fenster, Torbögen, Überhänge,
    Stämme unter Kronen und Laub mit Lücken werfen und bekommen genaue Schatten, mit weichen Rändern. Gilt auch ohne die
    Einstellung SCHATTEN, bis etwa 90 Blöcke um den Spieler.
  - **Spiegelungen** auf stehendem Wasser: die Blöcke der Umgebung mit ihren Texturen, der Himmel, Sonne und Mond. Flach
    gesehen spiegelt das Wasser stark, von oben kaum; nachts schwächer. Tiere, Gegenstände und Mitspieler erscheinen nicht.
  - **Schatten im Licht von Lichtquellen:** Fackeln, Kunststofflampen, Leuchtpilze, Schwefelkristalle, Schwefellöcher,
    brennende Öfen und das Licht in der Hand werfen Schatten: Säulen, Wände und Stämme stehen dunkel gegen das Licht.
    Gerechnet wird mit den 16 nächsten Quellen (bis 30 Blöcke weit): Je Bildpunkt geht ein Strahl zu der Quelle, die
    dort am meisten beiträgt, und im Schatten fällt ihr Anteil am Licht bis auf ein Fünftel weg. Das Licht selbst
    bleibt das gespeicherte Blocklicht; Licht von Lava bekommt keinen eigenen Schatten.
  Im Schwefelbruch und in Welten, in denen man nur Erze sieht (xray), bleibt die Option ohne Wirkung.
  Der Strahlen-Code steht hinter `#ifdef DVH_RT` und ist nur in den Shader-Programmen, wenn die Option an ist; aus kostet
  sie nichts. An kostet sie im Emulator in voller Auflösung etwa 8 bis 11 ms Grafikchip-Zeit je Bild (72 → 46 bzw.
  71 → 39 Bilder pro Sekunde an zwei Teststellen; die Option SCHATTEN allein: 54 bzw. 47) und rund 8,5 MB
  Grafikspeicher. Auf einem echten Handy noch nicht gemessen; dort hilft notfalls eine kleinere RENDERQUALITAET.
  Kann ein Gerät den Shader nicht übersetzen, schaltet sich die Option von selbst aus.
- Die FPS-ANZEIGE steht jetzt unter ALLGEMEIN (bei Uhr und Koordinaten); GRAFIK bleibt so bei zwei vollen Reihen Schalter.

### Handbuch
- GRAFIK UND LEISTUNG: neuer Absatz RAYTRACING.

### Entwicklung
- Neuer Ordner `app/src/main/cpp/dev/`: ein Entwickler-Haken (Befehle aus einer Datei, Messungen ins Protokoll), nur mit
  `gradle -PdvhDev=1` im Programm, im normalen Build nicht enthalten.
- Nicht geprüft: echtes Handy, Xbox-Build (der Code dort ist derselbe, gebaut wurde er mit dieser Fassung noch nicht).

## 2.18 – 18.12.2026

### Xbox: Bild und Bildrate
- Volle Auflösung: Auf der Xbox Series X (und One X) zeichnet das Spiel in 3840 x 2160, auf der Series S in 2560 x 1440,
  auf Xbox One und One S wie bisher in 1920 x 1080. Bis 2.17 war die Zeichenfläche auf jeder Konsole 1920 x 1080 groß
  und wurde auf einem 4K-Fernseher hochskaliert. Die Größe kommt über `EGLRenderSurfaceSizeProperty` an ANGLE; klappt
  die Fläche damit nicht, nimmt das Spiel wie bisher die Größe des Fensters. Bildwiederholrate und Auflösung des
  Fernsehers stehen im Protokoll.
- Stabile Bildrate: Die FPS-Grenze wird auf der Xbox über den Takt des Fernsehers eingehalten (jedes Bild bzw. jedes
  zweite Bild ausgeben) statt durch Warten. Das Warten mit dem groben Zeitgeber von Windows und das Warten auf den
  Bildwechsel ließen das Spiel oft ein Bild verpassen; es lief mit 40 bis 45 statt 60 Bildern pro Sekunde. Kurze
  Wartezeiten (`usleep`) nutzen jetzt einen hochauflösenden Zeitgeber.
- Neue Option AUTO-AUFLÖSUNG unter GRAFIK (auf der Xbox standardmäßig an, auf Android aus): Kommt das Spiel mit der
  Bildrate nicht hinterher, wird die Welt vorübergehend gröber gezeichnet (bis 50 %), danach schrittweise wieder
  feiner. Die Renderqualität ist die Obergrenze, die Bedienelemente bleiben in voller Auflösung. Bringt eine Senkung
  nichts, weil gerade der Prozessor bremst, wird sie zurückgenommen.
- Neuer Startbildschirm: Schriftzug in der Pixelschrift des Spiels mit warmem Schein auf dunklem Grund, der nahtlos
  in die Hintergrundfarbe übergeht, in drei Größen bis 2480 x 1200 (vorher ein kleines Steinbild auf grauer Fläche).
- Hinweis zur Einrichtung: In Dev Home den App-Typ von Delvehollow auf „Spiel“ stellen. Apps bekommen auf der Xbox
  nur einen Teil von Prozessor und Grafikchip.

### Xbox: Bedienung
- Die Menü-Taste öffnet im Spiel die Einstellungen (das Spiel hält solange an) und führt mit einem zweiten Druck
  zurück. Bis 2.17 ging es sofort ins Hauptmenü; dorthin geht es jetzt über MENU im Inventar.
- Steuerkreuz oben wechselt die Perspektive, die Ansicht-Taste öffnet die Karte. X isst, verbindet oder gießt, B steht
  auf bzw. steigt aus Ballon und Floß aus. Die Knöpfe auf dem Bildschirm zeigen die Taste (X ESSEN, B).
- Die Schnellleiste springt mit LB/RB und dem Steuerkreuz immer genau einen Platz weiter. Unter 60 Bildern pro Sekunde
  rechnet das Spiel in Teilschritten, und ein Tastendruck zählte in jedem davon.
- Ohne Touchscreen fehlen auf der Xbox die Knöpfe zum Antippen (Springen, Höhensteuerung, Inventar-Knopf im Spiel).
  Das Handbuch zeigt dort die Controller-Seite zuerst und lässt die Seiten zur Touch-Steuerung und zum Export weg.
- Welten importieren und exportieren gibt es auf der Xbox nicht mehr (es gibt dort keine Dateiauswahl); in den
  Einstellungen einer Welt stehen nur LÖSCHEN und SPEICHERN.

### Bedienung mit dem Controller (alle Geräte)
- Neue Hervorhebung des gewählten Knopfs: Der Knopf wird heller, mit schmalem weißem Rand und weichem, langsam
  pulsierendem Schein, statt des dicken gelben Rahmens. Gilt auch im Inventar.
- Die Auswahl bleibt, solange der Controller benutzt wird. Bis 2.17 verschwand sie nach 20 Sekunden ohne Eingabe oder
  sprang danach auf den ersten Knopf.
- Regler in den Optionen: Die ganze Zeile ist ein Ziel, links und rechts verstellen den Wert (gehalten läuft er
  weiter), kleine Pfeile zeigen das an. Vorher waren [-] und [+] einzelne, schwer zu treffende Ziele.
- Ein gehaltenes Steuerkreuz wiederholt in Menüs wie der Stick.
- Im Inventar sind MENU, KARTE und die Knöpfe oben rechts (Einstellungen, Handbuch, Perspektive, Inventar)
  mit dem Stick erreichbar.
- Weltenliste: A startet die Welt, X öffnet ihre Einstellungen, Y kopiert sie; ein Hinweis unten zeigt die Tasten.

### Welten
- Zehn Weltplätze statt drei, als Liste in zwei Spalten (links 1 bis 5, rechts 6 bis 10). Jede Welt ist ein flacher
  Knopf mit Nummer, Name, zuletzt gespielt und Spielzeit, rechts Kopieren und Zahnrad; ohne Vorschaubild. Umbenannt
  wird in den Einstellungen der Welt. Die Auswahl der Einzelspielerwelt im Mehrspieler-Menü nutzt dieselbe Liste.

### Optionen
- Neuer Regler GAMMA unter GRAFIK (50 bis 200, Vorgabe 100): Kurve über das fertige Weltbild, wirkt auf die
  Mitteltöne; anders als HELLIGKEIT, die nur das Licht in der Welt anhebt.
- GRÖSSE DER ANZEIGE und TRANSPARENZ DER OBERFLÄCHE stehen jetzt unter ALLGEMEIN; der Reiter GRAFIK war zu voll.
- Die Beschriftung eines Reglers steht immer mit Abstand über dem Schieber (bei 1920 x 1080 ragte sie hinein).

### Wetter
- Unter Wasser (und in Lava, Erdöl, Sud) sind Regen, Schnee und Sand weder zu sehen noch zu hören. Die Tropfen enden
  an der Wasseroberfläche statt am Grund. Beim Auftauchen ist das Wetter sofort wieder da.

### Grafik
- Geworfene Schatten im Shader abgesichert: Ein ungültiger Zwischenwert kann auf Direct3D ganze Flächen schwarz
  färben; der Schatten wird jetzt geprüft und nie ganz schwarz. Die Richtung zum Licht teilt nicht mehr durch null.

## 2.17.4 – 18.12.2026

### Xbox
- Das Spiel läuft auf der Konsole mit Bild, Ton und Controller.
- B schließt das Spiel nicht mehr. Die B-Taste löst auf der Xbox zusätzlich das „Zurück“ des Systems aus; blieb es
  unbeantwortet, schickte die Xbox die App zurück zum Startbildschirm. `UwpApp.cpp` meldet „Zurück“ jetzt immer als
  erledigt (SystemNavigationManager.BackRequested), B wirkt nur noch im Spiel: Inventar schließen, in Menüs zurück.

## 2.17.3 – 18.12.2026

### Xbox
- Erste Installation auf der Konsole: Das Spiel startet, Direct3D 11 über ANGLE läuft, Controller und Ton funktionieren,
  das Bild erscheint aber noch nicht (der Startbildschirm bleibt stehen). Für die Fehlersuche schreibt das Spiel jetzt
  mehr ins Protokoll `delvehollow.log`: Aktivierung und Zustand des Fensters (sichtbar, Vordergrund, Größe), die
  Befehle an das Spiel, Größe der Zeichenfläche, Renderer und GL-Version, sowie für die ersten drei Bilder und danach
  alle 10 Sekunden das Ergebnis der Bildausgabe, die Bildgröße, den Modus und die Farbe in der Bildmitte.

## 2.17.2 – 18.12.2026

### Xbox-Build
- Das Spiel wird für die Xbox vollständig übersetzt und gelinkt. Die Paketerstellung von Visual Studio verlangt im
  Manifest das Element `mp:PhoneIdentity` (APPX1673); es steht jetzt in `xbox/Package.appxmanifest.in`.

## 2.17.1 – 18.12.2026

### Xbox-Build
- Workflow `zip-zu-xbox.yml`: alle CMake- und MSBuild-Angaben in Anführungszeichen (PowerShell zerlegte
  `-DCMAKE_SYSTEM_VERSION=10.0` am Punkt). ANGLE wird direkt nach dem Bauen im Cache gesichert, nicht erst am Ende des
  Laufs.
- `xbox/CMakeLists.txt`: Der Include-Ordner von vcpkg (EGL, OpenGL ES, KHR) wird ausdrücklich eingetragen; die
  ANGLE-Ziele gaben ihn nicht weiter. Fehlen die Header, bricht CMake mit einer klaren Meldung ab.
- `xbox/src/UwpPlatform.cpp`: Warten mit `std::this_thread::yield()`.

## 2.17 – 18.12.2026

### Xbox
- **Neue Plattform: Xbox im Entwicklermodus (UWP, x64).** Der Spielcode ist derselbe wie auf Android; die Anpassung liegt
  im neuen Ordner `xbox/`:
  - `xbox/compat/`: die Android- und POSIX-Schnittstellen, die das Spiel benutzt (android_native_app_glue, Eingabe-
    Ereignisse, Assets, AAudio, Protokoll, unistd/dlfcn/sys-Header), ohne `windows.h` im Spielcode.
  - `xbox/src/UwpApp.cpp`: CoreApplication/CoreWindow über die WinRT-ABI-Schnittstellen. Ruft das unveränderte
    `android_main()` auf und liefert Fenster, Fokus, Aussetzen (mit Speichern vor dem Einfrieren) und Fortsetzen als
    APP_CMD_*. Der Controller (Windows.Gaming.Input) wird in dieselben Tasten- und Achsen-Ereignisse übersetzt wie ein
    Android-Controller; Belegung und Menüführung sind damit identisch.
  - Grafik: OpenGL ES 3.0 über ANGLE auf Direct3D 11 (Plattform-Anzeige mit automatischem Freigeben beim Aussetzen,
    WARP als Rückfall), Vollbild ohne TV-Rand.
  - Ton: `xbox/src/UwpAudio.cpp`, AAudio-Teilmenge mit XAudio2 (Quellstimme, vier Puffer à 10 ms, Daten-Callback des
    Spiels im Audio-Thread, Neuöffnen bei Gerätewechsel).
  - Dateien: Spieldateien im Paket unter `Assets/game/`, Spielstände und Protokoll (`delvehollow.log`) in LocalState.
  - Welten exportieren/importieren ohne Dateiauswahl: Export legt `<Name>.dvw` in LocalState, Import nimmt die neueste
    .dvw-Datei von dort (Austausch über das Device Portal).
  - Build: `xbox/CMakeLists.txt` (CMake, WindowsStore, vcpkg `angle:x64-uwp`), Paketbeschreibung
    `xbox/Package.appxmanifest.in` (Version aus `app/build.gradle`), Kachel- und Startbilder in `xbox/Assets/`.
  - Neuer Workflow `.github/workflows/zip-zu-xbox.yml`: baut aus der Release-ZIP das signierte Paket und hängt
    `.msix`, Zertifikat und VCLibs-Abhängigkeit an dasselbe Release. Anleitung: `xbox/ANLEITUNG-XBOX.md`.

### Code (Android unverändert im Verhalten)
- Netzwerk: Betriebssystem-Aufrufe hinter `core/NetSys.h` (`NetSysPosix.h` für Android, `xbox/src/NetWin.cpp` mit
  Winsock). Socket-Typ `netsys::sock`; Rückgabewerte WOULD_BLOCK/INTERRUPTED statt errno.
- `core/FileReplace.h`: Ersetzen einer fertig geschriebenen Datei; unter Windows wird das alte Ziel vorher entfernt
  (dort überschreibt `rename` nicht). Genutzt von SaveWriter, Stats und Mehrspieler-Spielerdaten.
- C-Verbundliterale (`(const int[2]){…}`) in `CaveTextures.h` und `WorldGen.h` durch `std::array` ersetzt (MSVC kennt
  sie nicht). Atlas und Gelände sind bitgleich zu 2.16.
- Handbuch: neuer Eintrag CONTROLLER UND XBOX (Belegung), Welten-Austausch auf der Xbox.

## 2.16 – 16.12.2026

### Fehlerbehebungen Schatten
- **Falsche Schattenflecken weit draußen.** Die Flächenrichtung für die Schatten wurde aus den Ableitungen der Weltlage
  berechnet. Bei großen Koordinaten (mehrere tausend Blöcke vom Ursprung) reicht die Genauigkeit dafür nicht: Die Richtung
  schwankte von Pixel zu Pixel, Startpunkt und Seitenprüfung lagen falsch, und es entstanden blockige Schattenflecken und
  gezackte Kanten. Die Richtung kommt jetzt aus der Lage relativ zum Zeichen-Ursprung (neues v_rp, kleine Zahlen) und wird
  auf die nächste Achse gerundet.
- **Diagonale Muster auf Blockflächen.** Die Schattenstärke hing direkt am Himmelslicht-Anteil je Ecke; über die zwei
  Dreiecke einer Fläche gemittelt ergab das helle und dunkle Dreiecke. Der Anteil geht jetzt nur noch grob ein
  (weicher Übergang zwischen 0,1 und 0,5).
- **Harte Kanten bei tiefer Sonne.** Der weiche Rand hing nur am waagerechten Weg durch eine Spalte. Jetzt zählt auch, wie
  tief der Strahl unter die Oberkante bzw. über die Unterkante kommt; die Ränder sind auch bei tiefer Sonne weich.
- Schatten insgesamt etwas heller (Tag 0,40 statt 0,46, Mond 0,22 statt 0,26, höchstens volle statt 1,3-facher Stärke,
  Kronendach schwächer): Stämme und Wände im Schatten werden nicht mehr fast schwarz.

### Grafik
- **Stehendes Wasser lebendiger**, ohne Wellen und ohne Bewegung der Fläche: Zwei Rauschschichten je Texel der Oberfläche
  (16 je Block) ziehen langsam in verschiedene Richtungen; ihr Produkt hellt und dunkelt die Textur leicht ab und setzt auf
  den hellsten Stellen kleine Lichtfunken, die der Beleuchtung folgen (nachts kaum). Bei flachem Blick spiegelt sich mehr
  Himmelsfarbe und das Wasser wird dichter, von oben klarer. Die Farbe ist etwas weniger satt. Fließendes Wasser und
  Wasserfälle bleiben wie bisher.

## 2.15 – 16.12.2026

### Grafik
- **Schatten Spalte für Spalte.** Der Schattenstrahl ging bisher in wachsenden Schritten Richtung Licht und übersprang dabei
  schmale Säulen und Stämme; zusammen mit der weich gefilterten Höhenkarte entstanden unterbrochene, wellige Schattenbänder.
  Jetzt durchläuft der Strahl jede Spalte, die er waagerecht überquert (bis zu 30 Spalten), und misst die Länge seines Wegs
  durch lichtundurchlässige Stücke. Die Höhenkarte wird dafür wieder genau gelesen: Schatten haben die eckige Form der
  Blöcke und sind durchgehend.
- Weiche Ränder entstehen aus der Weglänge: Ein Strahl, der eine Kante nur streift, verdeckt nur teilweise. Der Halbschatten
  wächst mit der Entfernung zum Schattenwerfer (0,3 Blöcke plus 0,05 je Block). Laub zählt zur Hälfte. Schatten, deren
  Werfer mehr als 16 Blöcke entfernt ist, blenden bis 22 Blöcke aus.
- Neuer Wert u_shMaxH: höchste Spalte im Umkreis von 130 Blöcken (neu berechnet bei Änderungen der Karte oder alle 8 Blöcke
  Bewegung). Steigt der Strahl darüber, endet er sofort; bei hoher Sonne sind es meist nur wenige Spalten.
- Das gedämpfte Licht unter Baumkronen aus 2.14 bleibt.

## 2.14 – 16.12.2026

### Grafik
- **Weiche Schatten.** Die Höhenkarte der Schatten wird jetzt bilinear gefiltert gelesen. Statt eines harten Treffers pro
  Schritt trägt jeder Schritt nach seinem Abstand zum verdeckenden Stück bei; der Halbschatten wird mit der Entfernung zum
  Schattenwerfer breiter (0,35 Blöcke plus 0,09 je Block Abstand). Die Schattenränder folgen damit nicht mehr dem
  Blockraster. 14 Schritte statt 16, gleiche Reichweite.
- **Laub lässt Licht durch.** Die Höhenkarte merkt sich, ob der oberste Block einer Spalte Laub ist; Laub deckt nur 70
  Prozent ab, unter Baumkronen entstehen weiche Lichtflecken.
- **Licht unter Baumkronen.** Fünf Proben der Höhenkarte um jedes Pixel messen, wie viel Kronendach oder Überhang darüber
  schwebt (Hänge und Felswände daneben zählen nicht). Darunter wird das Himmelslicht zusätzlich gedämpft, auch dort, wo die
  Sonne durch eine Lücke fällt: Wälder wirken geschlossen und schattig.
- Seiten, die vom Licht weg zeigen, gehen weich in den Schatten über statt hart umzuschalten. Schattige Stellen sind leicht
  kühler getönt. Unter Wasser bleiben Schatten schwächer.

## 2.13 – 15.12.2026

### Leistung
- **Flächen nach Richtung.** Beim Packen eines Chunks werden die Dreiecke jedes Höhenabschnitts nach ihrer Richtung
  geordnet: oben, unten und schräg (Gruppe 0) sowie Wände nach +x, -x, +z und -z. Steht die Kamera ganz auf einer Seite
  eines Chunks (3 Blöcke Vorlauf), kann keine Wand der Gegenrichtung zu ihr zeigen; der Indexpuffer enthält diese Gruppen
  dann nicht. Fehlt eine nötige Gruppe, wird der Indexpuffer noch vor dem Zeichnen neu geschrieben, überflüssige Gruppen
  werden nach und nach entfernt (höchstens 4 Chunks je Bild). Wasser bleibt unverändert. An drei Teststellen 19 bis 27
  Prozent weniger Dreiecke bei pixelgleichem Bild.
- **Verdecktes wird nicht gebaut.** Die Sichtbarkeitsprüfung der Höhenabschnitte gilt jetzt für alle beweglichen Dinge:
  Mitspieler, liegende Gegenstände, Ballons und Flöße, umkippende Tiere und die runden Schatten von Tieren und
  Gegenständen. Liegt jeder Abschnitt, den ein Ding berührt, hinter Gelände, wird es weder gebaut noch gezeichnet. Die
  Prüfung berücksichtigt jetzt auch Dinge, die über eine Chunkgrenze ragen.

### Grafik
- **Neue Option SCHATTEN unter GRAFIK** (Vorgabe AUS): geworfene Schatten nach Sonnenstand, nachts schwächer nach dem
  Mond. Grundlage ist eine Höhenkarte von 512 mal 512 Spalten um den Spieler mit oberem und unterem Ende des obersten
  lichtundurchlässigen Stücks und der Höhe der obersten Flüssigkeit; sie wird mit jedem neuen Mesh aktualisiert und beim
  Entladen geleert. Der Welt-Shader geht für jedes Pixel bis 120 Blöcke um den Spieler in 16 wachsenden Schritten
  Richtung Licht (gut 35 Blöcke weit). Licht fällt unter schwebenden Inseln und Überhängen hindurch, Wände, die vom Licht
  weg zeigen, liegen im Schatten, unter Wasser sind Schatten schwächer. Gedämpft wird nur der Anteil des Himmelslichts;
  Fackeln und Lampen bleiben unverändert. Ab 96 Blöcken blenden die Schatten aus, am Horizont ebenso. Im Schwefelbruch
  und bei X-Ray aus.
- Bei mehr als sechs Schaltern stehen sie in Reihen zu vier, eine kürzere letzte Reihe mittig (GRAFIK: vier und drei).

## 2.12 – 10.12.2026

### Ferne Landschaft (LOD)
- **LOD auch im Schwefelbruch.** Bisher war die ferne Landschaft dort grundsätzlich aus, und die ganze Sichtweite bestand
  aus echten Chunks. Jetzt gilt wie in der Oberwelt: echte Chunks bis 8 Chunks, dahinter die Stufen des LOD. Die Ferne wird
  mit dem Generator des Schwefelbruchs erzeugt (Weltart der Welt, auch bei älteren Welten mit Schwefelzone).
- Schwefelsud zählt in der Zusammenfassung wie Wasser (Oberfläche 0,1 unter der Blockkante, Wände in Sudfarbe, Seite
  darunter aus dem Grund) und leuchtet wie im echten Gelände schwach in Lampenfarbe 15. Anders als Wasser rastet sein
  Spiegel nicht auf Meereshöhe ein.
- Im Testgelände bei Sichtweite 32: 225 statt 2629 echte Chunks, etwa 0,64 statt 5,5 Millionen Dreiecke und 364 statt
  3260 Zeichenaufrufe je Bild.

## 2.11 – 10.12.2026

### Behoben
- **Riesige verzerrte, bunte Dreiecke über dem ganzen Bild** nach dem Zurückkehren in die App (etwa nach einem Wechsel in
  eine andere App oder bei ausgeschaltetem Bildschirm). Der Grafik-Kontext wird dabei neu angelegt; der Name des
  Strompuffers (seit 2.07) blieb aber stehen. Bekam danach ein Chunk- oder LOD-Puffer denselben Namen, schrieben Tiere,
  Hand und Teilchen jedes Bild ihre Ecken in diesen Puffer. Strompuffer und die Zeitabfragen der Leistungsanzeige werden
  jetzt mit dem Kontext verworfen und neu angelegt.
- Wurde das LOD aktiv, bevor die Kachelfarben bereitstanden (etwa beim Gastgeber ohne geladene Texturen), stürzte das
  Zusammenfassen veränderter Chunks ab. Es wartet jetzt auf die Farben; ohne Atlas gilt Grau.

### Weltenauswahl
- Das Löschen-Kreuz auf der Weltkarte ist entfernt; das Zahnrad sitzt jetzt oben rechts in der Ecke.
- In den Einstellungen einer Welt stehen unten drei Knöpfe: links EXPORTIEREN, in der Mitte LOESCHEN (rot), rechts
  SPEICHERN. LOESCHEN öffnet eine kleine Rückfrage mit dem Namen der Welt (ABBRECHEN / LOESCHEN); Zurück schließt sie.

### Optionen
- **LOD ist jetzt standardmäßig an**, **KONTRAST standardmäßig HOCH**. Ältere Einstellungen werden einmalig umgestellt
  (Kennung der Einstellungsdatei 211); wer danach wieder ausschaltet, behält das.
- Der Schalter LEISTUNGSANZEIGE steht jetzt unter GRAFIK; dort sind es damit sechs Schalter in zwei vollen Reihen.

## 2.10 – 10.12.2026

### Leistung
- **Zusammenfassen gleicher Flächen wieder entfernt.** Die in 2.09 eingeführte Kachelrechnung im Welt-Shader (Block,
  Zufallsdrehung und Texturzugriff mit eigenen Ableitungen je Pixel) kostete auf Handy-Grafikchips mehr, als die
  eingesparten Ecken brachten; besonders auf großen Gras- und Sandflächen sank die Bildrate. Mesher, Packen und
  Welt-Shader entsprechen wieder 2.08. Die Korrektur des Zeichenursprungs aus 2.09 bleibt.
- **Eigener, schlanker Shader für die ferne Landschaft.** LOD-Kacheln werden mit eigenen Programmen (ohne und mit
  Überblendung) gezeichnet: Palettenfarbe, Licht und Nebel wie im Welt-Shader, aber ohne Fließwasser, Ecken-Schatten und
  Leuchtmaske. Die Uniform-Werte werden vor dem Zeichnen aus dem Welt-Programm übernommen.

### Ferne Landschaft (LOD)
- **Schichten je Spalte.** Die Zusammenfassung einer Spalte kennt jetzt die Wandbänder (oberster Block, das Material
  darunter samt Dicke, das tiefere Material), eine Baumkrone über der obersten Schicht mit Stamm und Stammfuß sowie bei
  schwebenden Inseln Oberseite, Rand und Unterseite getrennt. Wände zeigen dadurch Gras, Erde und Stein in der richtigen
  Höhe statt der Grasseite über die ganze Höhe.
- **Bäume statt Säulen.** Kronen zählen nicht mehr zum Boden (bisher entstand aus jeder Krone eine Laubsäule bis zum
  Boden). Sie schweben als eigene Körper über dem Gelände; in den beiden feinsten Stufen steht darunter ein 1 Block breiter
  Stamm an der Stelle des echten Stamms. Als Krone gilt der oberste zusammenhängende Laubteil; ein Stamm gehört nur dazu,
  wenn er direkt darunter steht und auf dem gezeichneten Gelände fußt.
- **Schwebende Inseln** zeigen Wiese, Grasrand und Steinunterseite sowie ihre Bäume statt einer grauen Masse.
- **Feinere Stufen.** Voxel sind 1, 2, 4 und 8 Blöcke groß (bisher 2, 4, 8, 16). Nach den echten Chunks bis 8 Chunks folgen
  einfarbige Blöcke voller Größe bis 12 Chunks, 2 × 2 bis 20 Chunks und 4 × 4 bis 32 Chunks; jeder Wechsel wird wie bisher
  überblendet. Ab der 4 × 4-Stufe entfällt das dünne oberste Wandband.
- **Hell-Dunkel je Block** im LOD-Shader (aus der Weltlage und der Flächenrichtung), damit die Ferne nicht glatt wirkt.
- Gelände unter Baumkronen ist etwas dunkler.
- Mehr Detail kostet Dreiecke: Im Testgelände zeichnet das LOD bei Sichtweite 32 etwa dreimal so viele Dreiecke wie
  bisher. Die Pixel der Ferne sind dafür mit dem neuen Shader billiger.

### Wolken
- Die Wolken sind wieder 4 Blöcke hohe, halbdurchsichtige Kästen wie bis 2.00 (erst ein Tiefendurchgang, dann die
  vorderste Fläche halbdurchsichtig). Ober- und Unterseiten werden zu großen Rechtecken zusammengefasst, Seiten gibt es nur
  zu wolkenfreien Nachbarzellen.

### Behoben
- Am Rand der echten Chunks bekam das Meer zum noch nicht geladenen Nachbarn eine Wasserwand bis zum Grund, sichtbar als
  dunkler Strich auf dem Wasser vor der fernen Landschaft. Wasser setzt sich dort jetzt fort.

## 2.09 – 09.12.2026

### Leistung
- **Gleiche Flächen zusammengefasst.** Volle Blockflächen mit derselben Kachel und überall gleichem Licht werden je
  Höhenabschnitt, Richtung und Ebene gesammelt und zu möglichst großen Rechtecken vereint, ebenso stille
  Wasseroberflächen gleicher Tiefe. Der Welt-Shader kachelt das Bild über das Rechteck: Jeder Block behält seine Kachel
  und dieselbe zufällige Drehung wie vorher (gleiche Rechnung wie beim Bauen der Flächen), das Bild bleibt unverändert.
  Die Angaben dazu reisen in den vier Bytes der Ecken-Schatten, die solche Flächen nicht brauchen; das Eckenformat bleibt
  bei 20 Byte. Ausgenommen sind Flächen mit Ecken-Schatten, Leuchtkacheln, Glas, Laub, gerichtete Blöcke, Stämme sowie
  Chunks mit Lampen- oder Phantomlicht. Im Testgelände: 12 bis 17 Prozent weniger Ecken auf der Grafikeinheit an Land,
  über dem Meer 41 Prozent weniger Ecken und 54 Prozent weniger gezeichnete Dreiecke.
- **Grafikchip-Zeit in der Leistungsanzeige.** Die aufgeklappte Anzeige misst mit einer Zeitabfrage der Grafikeinheit,
  wie lange ein Bild dort braucht (Mittel über eine halbe Sekunde), und nennt, ob Grafikchip oder Prozessor bremst. Wo
  die Zeitabfrage fehlt, steht „nicht messbar“.

### Weltenauswahl
- Jede Welt zeigt, wann sie zuletzt gespielt wurde und die gesamte Spielzeit (in der Welt-Einstellungsdatei gespeichert;
  ältere Welten nehmen als Datum die letzte Speicherung).
- Den Namen antippen benennt die Welt direkt um.
- Neuer Knopf zum Kopieren: Spielstand, Einstellungen und Vorschaubild kommen in den ersten freien Platz, der Name
  bekommt „KOPIE“ angehängt.

### Rezeptbuch
- Den grünen Haken eine halbe Sekunde gedrückt halten stellt so viele her, wie die Zutaten reichen.

### Verschlossene Truhen
- **Silberschlüssel statt Dietrich.** Gruftschreiter lassen mit 5 Prozent einen Silberschlüssel fallen. Er öffnet eine
  verschlossene Truhe der unterirdischen Räume und wird dabei verbraucht; danach bleibt die Truhe offen. Ein Schlüssel im
  Inventar oder Rucksack genügt.
- Das Schlossknacken-Minispiel und der Dietrich sind entfernt, ebenso sein Rezept und seine Bilder. Dietriche aus älteren
  Spielständen verschwinden beim Laden.

### Behoben
- Schnee, Regen und Asche sprangen beim Springen mit, weil ihre Höhe an der Kamera hing. Die Teilchen liegen jetzt fest in
  der Welt und fallen in festem Takt; die Kamera wählt nur aus, welche Wiederholung um sie herum gezeichnet wird. Der
  Sandsturm weht an der Bodenhöhe statt an der Augenhöhe.
- Die Chunk-Maske der Überblendung zwischen Fernansicht und echten Chunks wurde abseits des Weltursprungs an falscher
  Stelle gelesen, weil der Ursprung der Zeichenkoordinaten im Shader nie gesetzt wurde.
- Der Handbuchtext zum FPS-Limit nannte noch das Schlossknacken als Ausnahme von den 30 Bildern pro Sekunde in Menüs.

## 2.08 – 09.12.2026

### Leistung beim Laufen durch neues Gelände
- **Packen im Mesh-Thread.** Die Ecken neuer Chunks werden jetzt im Mesh-Thread in das kompakte Format der
  Grafikeinheit gebracht (neu: `core/ChunkPack.h`); vorher geschah das beim Hochladen im Haupt-Thread und machte dort den
  größten Teil der Ladezeit aus. Der Haupt-Thread füllt nur noch die Puffer.
- **Hintergrund-Threads mit niedrigerer Priorität.** Erzeuger- und Mesh-Threads laufen mit Nice 5, damit sie den
  Haupt-Thread beim Aufwecken nicht verdrängen. Der Thread für Änderungen durch den Spieler behält die volle Priorität.
- **Höchstens zwei neue Chunks je Bild einhängen** (jeder kostet einen Durchgang durch alle Blöcke für fließendes Wasser);
  beim Laden einer Welt ohne Grenze.
- Messung beim Sprinten durch neues Gelände (Testrechner, 25 Sekunden): Ladezeit im Haupt-Thread je Bild im Mittel
  0,43 → 0,21 ms, bei 95 Prozent der Bilder höchstens 3,0 → 1,0 ms, bei 99 Prozent 6,6 → 2,7 ms; alle Chunks im
  Sichtkreis sind wie vorher rechtzeitig da.

### Behoben
- Der Ladebildschirm einer Welt lief seit 2.07 mit der Menü-Bildrate von 30 und lud dadurch langsamer; er ist davon
  jetzt ausgenommen.

## 2.07 – 09.12.2026

### Leistung
- **Ein Puffer je Chunk.** Alle acht Höhenabschnitte eines Chunks liegen in einem gemeinsamen Ecken- und Indexpuffer;
  nebeneinanderliegende sichtbare Abschnitte (leere dazwischen eingeschlossen) gehen in einem Zeichenaufruf. Im
  Testgelände sinken die Zeichenaufrufe von 358 auf 157 bei gleicher Dreieckszahl. Wird nur ein Abschnitt neu gebaut
  (Block gesetzt), kopiert die Grafikeinheit die Ecken der übrigen aus dem alten Puffer; die Indizes werden aus einer
  kompakten 16-Bit-Kopie neu zusammengesetzt.
- **Strompuffer.** Ecken, die jedes Bild neu entstehen (Tiere, Spieler, Gegenstand in der Hand, Teilchen, Wetter,
  Geschosse), laufen über einen gemeinsamen Puffer auf der Grafikeinheit statt bei jedem Zeichenaufruf aus dem
  Arbeitsspeicher übergeben zu werden.
- **Verdeckte Tiere.** Tiere in Abschnitten, die die Verdeckungsprüfung ausblendet (Höhlen hinter Fels), werden nicht
  mehr gebaut.
- **Ferne Jäger.** Jäger, die weiter als 40 Blöcke entfernt sind und nicht jagen, rechnen wie ruhige Tiere nur jeden
  2. bis 8. Takt (sie bemerken den Spieler höchstens auf 24 Blöcke).
- **FPS-Limit 60 als Vorgabe** statt 120. Die alte Vorgabe 120 wird einmalig auf 60 gesetzt; ein selbst gewählter
  anderer Wert bleibt.
- **30 Bilder pro Sekunde in Menüs**, bei offenem Inventar, Truhe, Werkbank, Ofen, Rucksack und Karte; nicht beim
  Schlossknacken.
- **Leistungsmodus mit drei Stufen:** AUS, MITTEL (der bisherige Leistungsmodus) und HOCH. HOCH zeichnet alles Laub
  ohne Löcher und ohne Alpha-Test: die Lücken sind mit einem dunklen, leicht gesprenkelten Ton der jeweiligen
  Blattfarbe gefüllt, am Blattrand etwas heller, sodass die Blattstruktur erkennbar bleibt (eigene Kacheln für alle
  sieben Laubsorten).

### Schlossknacken
- Schwerer: Ein Stift steht nur noch 0,09 bis 0,20 Sekunden oben (vorher 0,16 bis 0,44), eingerastet wird nur, solange
  er oben steht, und jeder Fehlgriff zerbricht den Dietrich.

### Behoben
- **Dunkle Verläufe auf Tieren und Gegenständen in der Hand.** Seit 2.05 bekam alles ohne eigene Ecken-Schatten-Angabe
  den GL-Vorgabewert (0, 0, 0, 1), sodass eine Ecke jeder Fläche als ganz verschattet galt. Der Wert wird jetzt jedes
  Bild auf 0 gesetzt.

### Handbuch
- Grafik: Leistungsmodus mit drei Stufen, FPS-Limit und Bildrate in Menüs, Zeichnen je Chunk. Schlossknacken an die
  neuen Regeln angepasst.

## 2.06 – 09.12.2026

### Schlossknacken
- **Verschlossene Truhen.** Die Truhen der unterirdischen Räume sind verschlossen, bis sie zum ersten Mal geknackt
  werden. Danach bleiben sie offen und sind normale Truhen. Verschlossen lassen sie sich nicht abbauen.
- **Dietrich.** Neuer Gegenstand: An der Werkbank werden aus 1 Eisenbarren 4 Dietriche. Er muss nicht in der Hand
  liegen, ein Dietrich im Inventar oder im Rucksack genügt. Eigenes Pixelbild, im Rezeptbuch bei den Werkzeugen.
- **Minispiel.** Beim Antippen einer verschlossenen Truhe öffnet sich das Schloss: drei bis fünf Stifte mit Federn in
  einem Gehäuse aus Eisen und Messing, jede Truhe mit festem eigenem Schloss. Ein angetippter Stift wird vom Dietrich
  hochgedrückt, bleibt kurz oben stehen und leuchtet auf; wird er genau dann noch einmal angetippt, rastet er ein.
  Zu früh oder zu spät fällt er zurück, und mit etwa einem Drittel Wahrscheinlichkeit bricht der Dietrich, wobei alle
  eingerasteten Stifte zurückfallen. Sind alle Stifte eingerastet, ist das Schloss geknackt, ein Dietrich wird
  verbraucht und die Truhe öffnet sich. Mit Controller wählt das Steuerkreuz den Stift. Im Mehrspieler legt wie bisher
  der Gastgeber die Beute.

### Neues Accessoire: Schleiermond
- Violette Mondsichel an einer Kette wie beim Herzschlag-Anhänger. Liegt mit derselben Wahrscheinlichkeit wie die
  anderen Accessoires in den Truhen der unterirdischen Räume.
- Macht den Spieler samt Rüstung und Gegenstand in der Hand halb durchsichtig (Außenansicht und für Mitspieler) und
  halbiert die Entfernung, aus der Gegner einen bemerken. Mit dem Schattenmantel zusammen ein Viertel.

### Neues Tier: Schneefuchs
- Lebt im Winterwald, in der Hälfte der Chunks statt der Pinguine. Kleiner Fuchs mit weißem Fell, grauen Pfoten und
  dunkler Nase. Wehrt sich wie der Rubinfuchs, Beute Fleisch und Leder. Mit Handbuchseite, Statistik und Todesursache.

### Nachrücken
- Ist der Stapel in der Hand aufgebraucht oder zerbricht ein Werkzeug, rückt dasselbe aus dem Inventar nach, sonst aus
  dem Rucksack. Bei Werkzeugen, Waffen und Rüstung genügt dieselbe Sorte. Die übrige Schnellleiste bleibt unverändert.

### Welten exportieren und importieren
- **Exportieren** in den Einstellungen einer Welt (Zahnrad), neben SPEICHERN. Spielstand, Einstellungen und
  Vorschaubild kommen in eine `.dvw`-Datei, deren Ort Android abfragt.
- **Importieren** oben rechts in der Weltenauswahl, nur wenn einer der drei Plätze frei ist. Die Welt kommt in den
  ersten freien Platz; fremde oder beschädigte Dateien werden abgelehnt.
- Dafür kommt eine unsichtbare Zwischen-Activity für die Dateiauswahl dazu (`WorldFileActivity`).

### Himmel
- **Sternschnuppen.** In klaren Nächten zieht etwa alle 6 bis 24 Sekunden eine Sternschnuppe mit verglühendem Schweif
  über den Himmel.
- **Polarlichter in allen Richtungen.** Statt zwei bis vier Bändern im Norden drei bis sechs Vorhänge, verstreut über
  den ganzen Himmel, verschieden lang und hoch.

### Grafik
- **Option KONTRAST** unter GRAFIK: NORMAL (Vorgabe) zeigt die Farben ohne Farbkurve und dunkleren Bildrand, HOCH
  schaltet die Abstimmung aus 2.05 ein.

### Behoben
- **Geist flackerte.** Nah am Spieler drehte er sich ständig hin und her und schwebte in den Spieler hinein und zurück;
  die kleinen Fetzen sprangen am Ende ihres Wegs nach oben. Jetzt dreht er sich ruhig, hält ganz nah seine Richtung,
  bleibt vor dem Spieler stehen, und die Fetzen wachsen oben aus dem Nichts und schrumpfen unten wieder weg.

### Handbuch
- Neue Seiten SCHLOSSKNACKEN, NACHRÜCKEN sowie WELTEN EXPORTIEREN UND IMPORTIEREN; Schneefuchs, Dietrich und
  Schleiermond eingetragen; unterirdische Räume, Polarlichter mit Sternschnuppen und Grafik (Kontrast) ergänzt.

## 2.05 – 08.12.2026

### Leistung
In 2.04 ist die Bildrate deutlich gesunken, weil der Pixel-Shader der Welt wieder viel je Pixel rechnete. 2.05 bringt ihn
auf den schlanken Stand von 2.03 zurück (Textur, Licht, Nebel) und behält die Optik weitgehend:
- **Licht aus Richtung der Sonne entfernt.** Die Flächenrichtung je Pixel (Ableitungen, Kreuzprodukt, Normalisieren) fällt weg.
- **Nebel in Himmelsfarbe je Ecke statt je Pixel.** Die Himmelsformel läuft jetzt im Vertex-Shader; über eine Fläche
  ändert sich die Farbe kaum.
- **Farbkurve einmal am Ende statt je Pixel.** Statt Kontrastkurve und Sättigung in jedem Pixel (bei Laub, Wasser und
  Wolken mehrfach) gibt es eine vereinfachte Kurve (etwas mehr Kontrast, goldene Tönung am Morgen und Abend, kühle in der
  Nacht): zwei Flächen über das fertige Weltbild, die nur mischen und keine Textur lesen. Mit Renderqualität unter 100
  erledigt das der ohnehin vorhandene Vergrößerungs-Shader ohne zusätzliche Fläche. Die Sättigungsanhebung entfällt.
- **Vignette als schmaler Ring.** Der dunklere Bildrand wird als Ring aus Dreiecken nur am Rand gezeichnet.
- **Ecken-Schatten ohne Potenz und ohne Entpacken.** Die vier Eckwerte kommen fertig als vier Bytes je Ecke an
  (bisher 16 Bit, im Shader zerlegt); der Shader verläuft sie nur noch bilinear über die Fläche.
- Im LEISTUNGSMODUS entfallen Farbkurve und Vignette ganz.

### Handbuch
- Grafik-Eintrag angepasst (Farbe und Nebel statt Licht aus Richtung der Sonne).

## 2.04 – 07.12.2026

### Mehrspieler
- **Gastgeber im Hintergrund.** Wechselt der Gastgeber ins Handymenü oder in eine andere App, läuft die Welt für die
  Mitspieler weiter (bisher wurden sie nach 15 Sekunden getrennt). Ohne Grafik laufen alle 50 ms Netz, Tageszeit, Wetter,
  Wasser, Öfen und Tiere weiter, Chunks um die Mitspieler werden weiter erzeugt, Blöcke lassen sich weiter abbauen und
  setzen. Der Gastgeber steht in dieser Zeit still und wird nicht angegriffen. Ein Vordergrunddienst mit Hinweis in der
  Benachrichtigungsleiste hält die App dabei wach (Prozessor und WLAN); er läuft nur, solange das Handy Gastgeber ist.
  Wird die App ganz geschlossen, endet das Spiel für alle. Dafür kommen ein kleiner Java-Teil (`HostService`) und die
  Berechtigungen für Vordergrunddienste und Wach-Sperre dazu.
- **Namensänderung im laufenden Spiel.** Ein in den Optionen geänderter Spielername wird sofort an alle übertragen, und
  der Gastgeber führt das gespeicherte Inventar unter dem neuen Namen weiter. Bisher galt die Änderung erst nach dem
  nächsten Beitreten.
- **Spieler schlagen.** Andere Spieler lassen sich wie Tiere antippen. Der Schaden richtet sich nach der Waffe (auch mit
  Gemüsesuppe und Zornstein), die Rüstung des Getroffenen schützt, und er wird zurückgestoßen, mit Schwert oder Kraftfaust
  weiter. Der Name des Getroffenen leuchtet kurz rot auf. Neue Todesursache „Von einem Mitspieler erschlagen“.
- **Spieler auf der Karte.** Alle Spieler erscheinen auf der Karte als farbiger Punkt mit Namen. Ein neuer Knopf oben rechts
  (mit Controller die Taste Y) blendet sie aus und ein; die Einstellung wird gespeichert.

### Grafik
- **Licht aus Richtung der Sonne.** Flächen, die zur Sonne zeigen, sind heller und warm, abgewandte etwas dunkler und kühl;
  morgens und abends stärker, nachts schwach vom Mond. Die Flächenrichtung berechnet der Shader selbst, die Chunks
  brauchen dafür keine zusätzlichen Daten.
- **Nebel in der Himmelsfarbe der Blickrichtung.** Ferne Landschaft geht in genau die Himmelsfarbe über, vor der sie steht,
  mit derselben Formel wie der Himmel: Berge Richtung Sonnenuntergang glühen orange, auf der anderen Seite bläulich.
- **Farbabstimmung.** Etwas mehr Kontrast und Sättigung, eine leichte goldene Tönung am Morgen und Abend, eine kühle in der
  Nacht, grauere Farben in Höhlen und ein sanft dunklerer Bildrand. Alles im vorhandenen Shader, ohne zusätzlichen
  Zeichendurchgang.
- **Weichere Ecken-Schatten.** Die Verdunklung der vier Ecken einer Blockfläche wird jetzt gepackt an den Shader gegeben und
  dort gleichmäßig über die Fläche verlaufen; die bisherigen Knicke und Rauten entlang der Dreiecks-Diagonale entfallen.
  Dafür wächst eine Chunk-Ecke im Grafikspeicher von 16 auf 20 Byte.
- **Ecken-Schatten auch für weitere Blöcke.** Laub, Stufen, Treppen, Möbel und Zäune werfen halb so starke Schatten.
  Möbel, Zäune, Stufen, Treppen und Amboss bekommen selbst Ecken-Schatten (z. B. dunkler am Boden), Gras und Pflanzen
  sind am Fuß dunkler. Die ferne Landschaft (LOD) hat dunklere Talböden und Felsfüße.
- Im LEISTUNGSMODUS entfallen das seitliche Sonnenlicht und der dunkle Bildrand.

### Handbuch
- Mehrspieler-Eintrag ergänzt (Hintergrund, Namensänderung, Schlagen, Karte); Grafik-Eintrag um Licht, Farbe und
  Ecken-Schatten ergänzt.

## 2.03 – 07.12.2026

### Mehrspieler im eigenen WLAN
- **Neuer Knopf MEHRSPIELER im Hauptmenü.** Ein Gerät ist Gastgeber: Es erstellt dort eine neue Welt oder öffnet eine
  vorhandene Einzelspielerwelt. Die Welt bleibt beim Gastgeber und wird nur dort gespeichert; Mitspieler laden beim
  Beitreten den aktuellen Spielstand und erzeugen das übrige Gelände selbst aus dem Seed.
- **Spiele finden.** Offene Spiele im selben WLAN erscheinen automatisch in einer Liste (Gastgeber, Welt, Spielerzahl).
  Wird ein Spiel nicht gefunden, kann die Adresse des Gastgebers eingegeben werden, die bei ihm angezeigt wird.
  Bis zu 7 Mitspieler; alle brauchen dieselbe Spielversion.
- **Gemeinsame Welt.** Abgebaute und gesetzte Blöcke, Tageszeit, Wetter und Tiere sind für alle gleich. Gegner greifen den
  jeweils nächsten Spieler an. Wer ein Tier erlegt, bekommt die Beute. Alle Spieler sind mit ihrem Skin und ihrem Namen
  zu sehen.
- **Behälter.** Truhen, Öfen, Polymerisator, Zerkleinerer, Recycler und Grabsteine teilen sich alle Spieler; geöffnet sein
  kann ein Behälter immer nur bei einem Spieler, die anderen sehen dann einen Hinweis.
- **Eigenes Inventar.** Jeder Spieler hat sein eigenes Inventar mit Rüstung und Lebenspunkten. Der Gastgeber speichert es
  zu seiner Welt, beim nächsten Beitreten ist es wieder da.
- **Spielername.** Beim ersten Öffnen des Mehrspielers muss ein Name festgelegt werden; danach lässt er sich nur noch in den
  Optionen unter ALLGEMEIN bei SPIELERNAME ändern.
- Der Schwefelbruch ist im Mehrspieler gesperrt. Beendet der Gastgeber das Spiel oder bricht die Verbindung ab, kehren die
  Mitspieler mit einem Hinweis ins Hauptmenü zurück.
- Die App fordert dafür die Berechtigungen für Netzwerk- und WLAN-Zugriff an.
- Der Menüpunkt WELTEN heißt jetzt **EINZELSPIELER**.

### Weltgenerierung
- **Unterirdische Räume nur noch im festen Fels.** Räume wurden bisher oft mitten in eine Höhle gesetzt und versperrten sie
  mit ihren Ziegelwänden. Jetzt muss die gesamte Hülle samt einer Schicht darum aus Gestein bestehen, und ein kurzer Gang
  führt in eine richtige Höhle (keine kleine Luftblase). Je Chunk werden mehrere Lagen versucht; die Häufigkeit wurde so
  angepasst, dass es etwa so viele Räume gibt wie vorher (53 statt 56 in einem Testgebiet von 4.800 Chunks).
- **Wasser ruht von Anfang an.** Beim Erzeugen eines Chunks werden alle Stellen geschlossen, an denen Wasser oder Erdöl
  in einen Hohlraum fließen könnte. Bisher floss beim ersten Besuch Wasser aus Seen und Ufern in Höhlen und Nischen; die
  betroffenen Chunks galten dadurch als verändert und wurden gespeichert. In einem Testgebiet gibt es jetzt keine offene
  Wasserzelle mehr und kein Chunk wird durch fließendes Wasser verändert.

### Spielmechanik
- **Bewegung in festen Teilschritten.** Spieler (höchstens 1/60 s), fallende Gegenstände (1/60 s) und Tiere (1/30 s)
  werden bei großen Zeitschritten in mehrere kleine Schritte zerlegt. Bei niedriger Bildrate oder einem Ruckler fällt so
  nichts mehr durch eine dünne Decke, und die Geschwindigkeit bleibt gleich.
- **Der Polymerisator läuft auch mit Walfett** statt Kohle.

### Oberfläche
- **Rezeptbuch:** Bei Accessoires und anderen Gegenständen mit Wirkung steht die Wirkung jetzt auch im Rezeptbuch unter dem
  Namen, wie im Inventar.

### Handbuch
- Neuer Eintrag „Mehrspieler im WLAN“; ergänzt: ruhiges Wasser bei der Weltentstehung, feste Teilschritte, Räume im Fels,
  Walfett im Polymerisator, EINZELSPIELER statt WELTEN.

## 2.02 – 06.12.2026

### Weltgenerierung
- **Sanfte Küsten (Geländestand 10, für neue Welten).** Wo Land an den Ozean grenzt, senkte der Ozean bisher nur den Grund
  ab. Berge und das zerklüftende Geländerauschen wirkten dort fast ungebremst weiter, sodass senkrechte Sand- und Felswände
  sowie Sandtafeln mit glatten Wänden und zackigem Steinsockel direkt aus dem Wasser ragten. Jetzt wird Gelände über dem
  Meeresspiegel zum Ozean hin heruntergezogen, das Rauschen darüber gedämpft, und Berge laufen vor der Küste aus.
  In einem Testgebiet sank die Zahl der Säulen, die mindestens zwölf Blöcke hoch direkt am Ozean stehen, von 825 auf 7;
  die Küsten haben dafür breite Strände und sanfte Hänge. Das Landesinnere bleibt Block für Block gleich.
  Bestehende Welten behalten ihren Geländestand, damit an den Grenzen zu bereits erkundeten Gebieten keine Kanten entstehen.

### Behoben
- **Seltsame dumpfe Geräusche ohne erkennbaren Ursprung.** Ruhige Tiere in mehr als 64 Blöcken Entfernung werden seit 1.96
  nur in jedem achten Takt bewegt, dafür mit entsprechend größerem Zeitschritt. Bei so einem Schritt fiel ein Tier in einem
  Zug mehr als einen Block tief und wurde beim Aufsetzen einen Block zu tief, also in den Boden, gesetzt. So sank es Schritt
  für Schritt bis unter die Welt, starb dort und löste das Beute-Geräusch aus, das unabhängig von der Entfernung immer gleich
  laut war. Tiere setzen jetzt immer auf der obersten freien Höhe auf. Tiere, die dennoch unter die Welt geraten, verschwinden
  still und ohne Beute, und das Beute-Geräusch wird mit der Entfernung leiser (ab 20 Blöcken nicht mehr hörbar).
  In Simulationen an drei Küsten (je 8 bis 10 Minuten stehen) starben vorher 1 bis 3 Tiere je 10 Minuten auf diese Weise,
  jetzt keines mehr.

## 2.01 – 06.12.2026

### Behoben
- **Weit erkundete Welten ließen sich nicht mehr öffnen.** Beim Öffnen wurden alle gespeicherten veränderten Chunks sofort
  und auf einmal erzeugt. Dazu zählen auch Chunks, in denen nur Wasser aus der Weltentstehung weitergeflossen ist, sodass
  eine erkundete Welt schnell Hunderte davon hat. Seit dem Auslagern veränderter Chunks in 1.99 wuchs diese Zahl beim
  Erkunden ständig, bis das Öffnen so lange dauerte, dass das System die App als nicht mehr reagierend meldete.
  Gespeicherte Chunks werden jetzt beim Öffnen nur geprüft und kompakt ausgelagert; erzeugt und eingesetzt werden sie erst,
  wenn man in ihre Nähe kommt. In einer Testwelt mit 241 gespeicherten Chunks sank die Ladezeit von 7,2 auf 0,04 Sekunden.
  Spielstände bleiben unverändert lesbar, es geht nichts verloren.
- Mit eingeschaltetem LOD wurden ausgelagerte veränderte Chunks beim Einschalten alle auf einmal für die ferne Landschaft
  zusammengefasst. Das geschieht jetzt nach und nach, höchstens etwa eine Millisekunde pro Bild.
- **Flimmern der fernen Landschaft beim Bewegen:**
  - Bei einer Renderqualität unter 100 hatte das Zwischenbild nur 16 Bit Tiefe. In 200 Blöcken Entfernung fielen so Flächen,
    die bis zu sechs Blöcke auseinanderliegen, auf denselben Tiefenwert und flimmerten gegeneinander. Das Zwischenbild hat
    jetzt 24 Bit Tiefe.
  - Wände der LOD-Landschaft, die genau auf einer Chunkgrenze stehen, wurden je Pixel mal dem echten Chunk, mal der
    LOD-Säule zugeordnet. Sie gehören jetzt eindeutig zur Säule dahinter.
  - LOD-Kacheln jeder Stufe, in denen echte Chunks liegen, werden immer mit Abdeckungsmaske gezeichnet (vorher nur die
    feinste Stufe).

### Geändert
- **Wolken:** Die Wolken sind jetzt flache, zweidimensionale Scheiben statt Kästen. Benachbarte Wolkenzellen werden zu
  großen Rechtecken zusammengefasst, und die Wolken brauchen nur noch einen Zeichendurchgang.

## 2.00 – 05.12.2026

### Leistung
- **Nachladen mit LOD deutlich entlastet.** Beim Laufen mit eingeschaltetem LOD und großer Sichtweite kam es zu kurzen
  Lastspitzen, sobald neue Chunks nachgeladen wurden. Die Arbeit dafür ist jetzt anders verteilt:
  - **Kein doppeltes Erzeugen:** Chunks, die das LOD für die ferne Landschaft bereits erzeugt hat, werden kompakt
    aufgehoben. Kommt der Spieler näher, werden sie nur noch ausgepackt statt ein zweites Mal vom Weltgenerator berechnet.
    In einer Messung (20 Sekunden Laufen, Sichtweite 16) sank die Rechenzeit über alle Threads um rund 20 Prozent.
  - **Zusammenfassung im Hintergrund:** Die Höhen- und Farbzusammenfassung eines neuen Chunks für das LOD wird direkt im
    Erzeuger-Thread berechnet statt im Haupt-Thread.
  - **Eine Kachel je Bild:** Pro Bild wird höchstens eine fertige LOD-Kachel an die Grafikkarte übergeben.
  - **Abdeckungsmaske nur bei Änderung:** Die Maske, welche Chunks echt gezeichnet werden, wird nur noch hochgeladen, wenn
    sie sich ändert, und abwechselnd in zwei Texturen geschrieben, damit die Grafikkarte nicht warten muss.
  - **Echte Chunks haben Vorrang:** Die LOD-Threads laufen mit niedrigerer Priorität. Solange echte Chunks auf Erzeugung
    oder Aufbau warten, wird höchstens eine LOD-Kachel gleichzeitig berechnet.
  - **Schneller Shader für ruhige Kacheln:** LOD-Kacheln, die gerade nicht überblendet werden, laufen über einen Shader ohne
    Dithering und Maskenabfrage.
  - Echte Chunks, hinter denen noch kein LOD liegt, blenden aus der Himmelsfarbe ein statt per Dithering.

### Geändert
- **Leistungsanzeige:** Die aufgeklappte Anzeige hat eine zusätzliche Zeile, die die Rechenzeit je Bild in Millisekunden
  aufteilt: Spiel, Laden, LOD und Zeichnen, dazu das längste Bild der letzten Sekunde als Spitze. So lässt sich erkennen,
  woher ein Ruckler kommt.

## 1.99 – 05.12.2026

### Neu
- **LOD (Detailstufen ferner Landschaft):** Neuer Schalter unter Einstellungen, GRAFIK. Ist er an, bleiben bis 8 Chunks um
  den Spieler alle Chunks echt; dahinter zeigen Detailstufen die Landschaft vereinfacht: Stufe 1 fasst 2 x 2 Blöcke zu einem
  Voxel zusammen, jede weitere Stufe beginnt doppelt so weit weg und halbiert die Auflösung (bis 16 x 16).
  - Höhe und Farbe eines Voxels sind das Mittel aller Blöcke, die er ersetzt, aus dem echten Gelände: mit Bäumen, Wasser,
    Ufern, schwebenden Inseln und eigenen Bauten. Am Übergang gibt es keinen Farbsprung.
  - Gleiche Flächen werden zu großen Rechtecken zusammengefasst; die ganze ferne Landschaft braucht nur wenige Dutzend
    Zeichenaufrufe. Schürzen an den Kachelrändern verhindern Spalten zwischen den Stufen.
  - Jeder Wechsel (echter Chunk zu LOD, Stufe zu Stufe, in beide Richtungen) wird in 0,4 Sekunden mit Blue Noise
    überblendet. Eine neue Stufe übernimmt erst, wenn sie vollständig fertig ist, dadurch entstehen keine Löcher. Hysterese
    verhindert Hin- und Herspringen.
  - Licht, Nebel und Tageszeit kommen aus demselben Shader wie bei den echten Chunks.
  - Bei Sichtweite 16 sinken in einer Testszene die gezeichneten Dreiecke von rund 1,95 auf 0,54 Millionen und die
    Zeichenaufrufe von 1687 auf 440.

### Geändert
- **Funkenfeuerstein:** Jeder Nahkampftreffer setzt Gegner in Brand (vorher mit 10 Prozent Chance).
- **Kraftfaust:** Stößt Gegner deutlich weiter zurück.

### Entfernt
- Der Böenkristall. Gespeicherte Böenkristalle verschwinden beim Laden; den Doppelsprung gibt weiterhin die Blitzkette.

### Leistung
- Vom Spieler veränderte Chunks bleiben nicht mehr dauerhaft im Arbeitsspeicher. Sind sie weit genug entfernt, wird ihr
  Inhalt im Format des Spielstands aufbewahrt (meist wenige KB statt mehr als 32 KB) und beim Zurückkehren wieder
  eingesetzt. Der Spielstand schreibt ausgelagerte Chunks unverändert mit.

## 1.98 – 05.12.2026

### Geändert
- Mit ALLE ROHSTOFFE enthält das Rezeptbuch jetzt alle 13 Accessoires. Der wirkungslose Gegenstand, der nur „Accessoire“
  hieß, ist entfernt.
- Ketten, Accessoires und der Rucksack stehen im Rezeptbuch unter AUSRÜSTUNG statt unter SONSTIGES, die Accessoires direkt
  hinter den Ketten.
- Fischschwärme erscheinen jetzt in allen Gewässern: im Ozean wie bisher ab fünf Blöcken Tiefe, in Seen und Flüssen ab
  drei Blöcken. Pfützen und flache Ufer bleiben leer.

### Behoben
- Unter SONSTIGES stand mit ALLE ROHSTOFFE ein Salz aus einer früheren Version, das beim nächsten Laden zum Salzblock wurde.
  Es ist entfernt; der Salzblock steht wie gewohnt unter BLÖCKE.
- Das Symbol des Walfetts hatte in der Mitte ein durchsichtiges Pixel, das als schwarzer Punkt erschien. Es ist jetzt
  gefüllt.

## 1.97 – 05.12.2026

### Geändert
- **Leistungsanzeige vereinfacht:** Statt vieler technischer Werte zeigt sie oben links eine kleine Zeile in der Schrift
  des Spiels mit drei Werten und je einem Ampelpunkt: Bilder pro Sekunde, Handy-Auslastung und Anteil am Arbeitsspeicher
  des Handys. Grün heißt alles gut, gelb am Limit, rot zu viel. Antippen klappt sie mit Erklärung auf, dazu ein Tipp, wenn
  es eng wird, und ein Hinweis, wenn das Handy warm wird (ab Android 11). Sind die Koordinaten eingeschaltet, steht die
  Anzeige direkt darunter.
- Die Schalter in den Einstellungen und die Knöpfe in den Welteinstellungen sind immer grau, unabhängig von der gewählten
  Einstellung. Der Zustand steht weiter im Text. Auch ERSTELLEN bzw. SPEICHERN in den Welteinstellungen und WELTEN im
  Hauptmenü sind jetzt grau.
- Die Welteinstellungen zeigen keine Beschreibungen mehr unter den Knöpfen und sind dadurch kompakter.

### Leistung
- Chunks werden kreisförmig entladen, so wie sie auch geladen werden. Bisher blieben in den Ecken eines Quadrats
  zusätzliche Chunks im Speicher. Das gilt ebenso für die fertigen Meshes auf der Grafikeinheit.

## 1.96 – 05.12.2026

### Neu
- **Leistungsanzeige:** Unter Einstellungen, ALLGEMEIN lässt sich eine Leistungsanzeige einschalten. Sie zeigt links oben
  Bilder pro Sekunde, die mittlere und die längste Bildzeit, die Rechenzeit für Spiellogik, Nachladen und Zeichnen, die
  gezeichneten Chunks mit Zeichenaufrufen und Dreiecken, geladene Chunks, Tiere, Teilchen, belegten Arbeitsspeicher und
  die Sichtweite. Die Einstellung wird gespeichert.

### Geändert
- Leere Accessoire-Plätze zeigen kein Platzhaltersymbol mehr.
- Das Laub im Azurwald ist kräftiger blau und wirkt nicht mehr grau.
- Jede Holzart schaltet jetzt auch die allgemeinen Holzrezepte frei, etwa Werkbank, Truhe, Stöcke und Holzwerkzeuge.
  Damit lassen sich alle Holzrezepte auch mit Rostholz und den anderen Holzarten herstellen, ohne vorher Eichenholz
  aufgehoben zu haben.
- Neue Rezepte werden weiterhin freigeschaltet, aber ohne Hinweis auf dem Bildschirm.

### Entfernt
- Das Grubenlicht. Gespeicherte Grubenlichter verschwinden beim Laden, die Truhen enthalten die übrigen 13 Accessoires.
- Die Lichtmuster unter Wasser. Der Wassernebel bleibt.

### Leistung
- Ganz deckende Flächen werden mit einem eigenen Shader ohne Alpha-Test gezeichnet. So kann die Grafikeinheit verdeckte
  Pixel früh verwerfen; Laub, Glas und Pflanzen folgen danach mit Alpha-Test. Das Bild bleibt gleich.
- Ruhige Tiere ab 64 Blöcken Entfernung werden nur noch jeden achten Welttakt berechnet.
- Das Licht der Fischschwärme wird einmal je Schwarm statt für jeden Fisch bestimmt.
- Die Liste des Rezeptbuchs wird zwischengespeichert und nur neu berechnet, wenn sich Suche, Rubrik, Filter oder Inventar
  ändern.
- Blockzustände belegen nur noch in Chunks Speicher, die tatsächlich welche haben. Das spart bei den meisten Chunks 32 KB,
  auch in den Kopien für den Mesh-Aufbau.

## 1.95 – 05.12.2026

### Neu
- **Accessoires:** Neben der Rüstung gibt es jetzt acht Accessoire-Plätze in zwei Spalten zu je vier. Sie ersetzen die
  früheren Kettenplätze, und alle Ketten lassen sich dort tragen. Dazu kommen 14 neue Accessoires: Dornenreif, Kraftfaust,
  Manaquarz-Ring, Schattenmantel, Grubenlicht, Herzschlag-Anhänger, Kiemenmuschel, Sturzfeder, Wurzelschild, Böenkristall,
  Zornstein, Gezeitenperle, Funkenfeuerstein und Giftzahn-Amulett. Jede zweite Truhe in den unterirdischen Räumen enthält
  eines davon, jede Sorte gleich wahrscheinlich. Wählt man ein Accessoire im Inventar aus, steht seine Wirkung unter dem
  Namen. Das Handbuch listet alle Accessoires mit Wirkung auf einer Seite. Bestehende Ketten bleiben beim Laden in den
  Plätzen erhalten.
- **Favoriten:** Mit dem Sternknopf lassen sich Inventarplätze als Favoriten markieren. Favorisierte Gegenstände bleiben beim
  Einlagern in Truhe oder Rucksack, beim Schnellstapeln und beim Sortieren an ihrem Platz. Der Stern wandert beim
  Verschieben mit. Beim Tod landen auch Favoriten im Grabstein.
- **Suche im Rezeptbuch:** Ein Suchfeld oben rechts filtert die Rezepte nach Namen (deutsch und englisch), schon beim Tippen.
  Die Suche zeigt auch Rezepte, die gerade nicht herstellbar sind.
- **Fledermäuse und Möwen:** Im Schwefelbruch flattern kleine Fledermäuse mit grellgrünen Augen, über dem Ozean kreisen
  am Tag Möwen. Wie Schmetterlinge und Libellen bestehen sie aus Körper und zwei schlagenden Flügeln im Raum: Die Fledermaus
  flattert schnell, die Möwe gleitet und schlägt ab und zu kräftig. Je Tier sind es nur sechs kleine Flächen.
- **Türgeräusche:** Türen haben eigene Geräusche beim Öffnen und Schließen.

### Geändert
- Nach einem Nahkampftreffer durch ein Tier ist man eine halbe Sekunde unverwundbar (mit dem Herzschlag-Anhänger eine
  Sekunde). Geschosse wie die Nebelkugeln sind davon ausgenommen.
- Die Lichtmuster unter Wasser bilden kein regelmäßiges Gitter mehr, sondern ein natürlich wirkendes, wanderndes Netz.
- Der Orca ruft öfter, etwa alle 10 bis 24 Sekunden.
- Das Symbol der Glastür zeigt die Tür mit Scheibe, so wie sie gesetzt aussieht.
- Die Truhen der unterirdischen Räume enthalten keine Ketten mehr, die Ketten werden hergestellt.

## 1.94 – 05.12.2026

### Neu
- **Glastüren, farbige Glastüren und Kunststofftüren:** An der Werkbank ergeben 3 Glas eine Glastür, 3 farbige Glasblöcke
  einer Farbe eine farbige Glastür und 3 Kunststoffblöcke einer Farbe eine Kunststofftür, jeweils in allen 14 Farben. Sie
  funktionieren genau wie Holztüren. Glastüren haben die Glastextur und sind durchsichtig, farbige Glastüren
  halbdurchsichtig. Kunststofftüren haben einen eigenen Stil: eine glatte Fläche mit Rahmen, zwei eingelassene Felder und
  einen Hebelgriff aus Metall.
- **Todesursache:** Der Bildschirm nach dem Tod zeigt, woran man gestorben ist, etwa „Vom Gruftschreiter erschlagen“,
  „Ertrunken“ oder „In der Lava verbrannt“.
- **Fischschwärme im Ozean:** Kleine, flache Fische in drei Arten ziehen in Schwärmen umher und beleben das Wasser.
- **Orca-Rufe:** Der Orca ruft ab und zu leise. Zu hören ist das nur in seiner unmittelbaren Nähe und nur, wenn man selbst im
  Wasser ist.

### Geändert
- **Basaltkönig** deutlich leichter: 4000 statt 6000 HP, Schlag 120 statt 400 HP und Nebelkugel 70 statt 240 HP vor der
  Rüstung. Mit voller Schattenrüstung übersteht man jetzt etwa elf Schläge statt vier. Sein Leben bleibt erhalten, wenn man
  den Kampf oder die Welt verlässt. Seine Lebensleiste bleibt sichtbar, solange man weniger als 20 Blöcke von ihm entfernt ist.
- **Nachtgegner:** Geister, Mumien, Trolle und Yetis erscheinen in ihren Gebieten gleich häufig. Trolle kommen jetzt in allen
  Wäldern vor, auch im Rosthain, und in der Sonnenheide. Gruftschreiter, Mumie, Troll, Yeti und Geist verursachen ohne Rüstung
  einheitlich 50 HP Schaden je Treffer.
- **Lava:** Mit dem Kopf in der Lava sieht man nur noch etwa zwei Blöcke weit, statt durch Wände.
- **Unendlich Leben und Mana:** Auch der Manabalken ist in solchen Welten ausgeblendet.
- **Weltenauswahl:** Die Weltkarten sind quadratisch, und der Weltname überlappt das Vorschaubild nicht mehr.
- **Musik im Schwefelbruch:** Sieben Stücke mit starken tiefen Frequenzen wurden im Bassbereich abgesenkt. Auf
  Handylautsprechern schnarrt es dadurch nicht mehr, der Klang bleibt sonst gleich.
- **Handbuch:** Alle Tiere sind einheitlich beschrieben, mit Verhalten, Leben, Schaden ohne Rüstung und Beute. Die Erze nennen
  alle die nötige Spitzhacke, und farbiges Glas heißt überall gleich.

### Behoben
- Nach langer Zeit im Hintergrund blieb das Spiel beim Zurückkehren stumm. Der Audiostrom wird jetzt im Hintergrund
  geschlossen, beim Zurückkehren neu geöffnet und während des Spiels überwacht.
- In etwa jeder fünften Basaltfestung fehlte vor der Halle eine Treppenreihe, so dass man ohne Bauen nicht hineinkam. Neue
  Festungen sind vollständig begehbar, bestehende bekommen die fehlenden Treppen, sobald man in die Nähe kommt.
- Magmakrokodile versuchten auch an Lavaseen zu erscheinen, die neben einer Pilzhöhle gar nicht erzeugt werden.

## 1.93 – 04.12.2026

### Neu
- **Glastreppen und Glasstufen** aus Glas und aus Buntglas in allen 14 Farben, mit eigenen Symbolen. An der Werkbank ergeben
  6 Glas 4 Treppen und 3 Glas 6 Stufen, ebenso aus Buntglas einer Farbe. Glastreppen liegen und verbinden sich wie andere
  Treppen: Sie hängen auch umgedreht und bilden mit Nachbartreppen jeder Art Innen- und Außenecken. Zwei passende Stufen
  ergeben einen ganzen Glas- bzw. Buntglasblock. Beim Abbau fallen sie als sie selbst heraus. Buntglas ist halbdurchsichtig
  wie die Buntglasblöcke.
- **Rezepte schalten sich frei:** In neuen Welten ist das Rezeptbuch anfangs leer. Hat man eine Zutat zum ersten Mal im
  Inventar, erscheinen alle Rezepte mit ihr, und ein kurzer Hinweis nennt das neue Rezept bzw. wie viele es sind. Welten aus
  älteren Versionen und Welten mit „Alle Rohstoffe“ zeigen weiter alle Rezepte.

### Geändert
- **Höhlen** in neuen Welten: etwa ein Drittel weniger Höhlengänge tief unter der Erde, damit man sich nicht mehr so leicht
  verläuft. Ein Teil der tiefen Gänge beginnt stattdessen näher an der Oberfläche und bricht dort ins Freie. So gibt es mehr
  natürliche Höhleneingänge, im Mittel ist der nächste etwa 20 Blöcke entfernt (vorher etwa 25). Bestehende Welten behalten
  ihr Gelände.

### Behoben
- Unterirdische Räume konnten in eine Pilz- oder Spinnenhöhle ragen; deren violettes Gras und Pilze überdeckten dann Tisch und
  Stühle. In neuen Welten liegen Räume nicht mehr in solchen Höhlen.

## 1.92 – 04.12.2026

### Neu
- **Bedienfelder in der Größe der Anzeige:** Inventar, Werkbank, Ofen, Truhen, Rucksack, Grabstein, Recycler, Rezeptbuch,
  Sägetisch und Karte werden mit dem Regler kleiner oder größer, samt Schrift. Vergrößert wird nur so weit, wie das Feld noch
  ganz auf den Bildschirm und unter die Knöpfe am oberen Rand passt.

### Geändert
- Der Regler **Größe der Anzeige** steht jetzt unter Optionen > Grafik.
- **MENU und KARTE** werden mit der Größe der Anzeige auch schmaler bzw. breiter, ihre Schrift wächst und schrumpft mit.
- **Ozean** in neuen Welten an den tiefsten Stellen 2 Blöcke tiefer; die flachen Ufer bleiben. Welten aus 1.91 behalten ihr
  Gelände.

### Behoben
- **Orcas** erschienen in den flacheren Ozeanen von 1.91 kaum noch: Sie brauchten mindestens 8 Blöcke Wasser. Jetzt genügen 5,
  sie erscheinen 20 bis 56 Blöcke vom Spieler entfernt, und solange keiner in der Nähe ist, wird alle 3 statt alle 8 Sekunden
  gesucht.

## 1.91 – 04.12.2026

### Neu
- **Rückstoß bei allen Gegnern:** Jeder Treffer eines Gegners stößt den Spieler ein Stück vom Angreifer weg, dazu ein kleiner
  Hüpfer. Stärkere Treffer stoßen weiter. Das gilt für Bisse und Schläge ebenso wie für die Nebelkugeln des Glimmauges;
  Stürze, Lava, Feuer und Ertrinken stoßen nicht.
- **Größe der Anzeige:** neuer Regler unter Optionen > Allgemein (60 bis 140). Er macht Schnellleiste, Lebens- und Manabalken,
  Sprung-, Ess- und Inventar-Knopf sowie den Joystick kleiner oder größer. Die Schnellleiste passt dabei immer auf den
  Bildschirm.

### Geändert
- **Sichtweite unter Wasser** verdreifacht: etwa 60 statt 20 Blöcke (mit Nachtsicht mehr).
- **Ozean** in neuen Welten flacher: im Mittel etwa 15 statt 23 Blöcke tief.
- **Ozeangrund:** Vom Strand fällt der Grund jetzt in Stufen ab, gut einen Block je Block, nach außen etwas steiler. Vorher
  endete der flache Uferstreifen nach vier Blöcken an einer senkrechten Sandwand von bis zu 20 Blöcken. Auch im offenen Ozean
  ist der Grund ruhiger. Bestehende Welten behalten ihr Gelände.

### Behoben
- **Orca:** Rücken-, Brustflossen und Fluke zeigten an ihren schmalen Kanten dunkle Linien um die Form. Die Kopf- und
  Endflächen hatten durchsichtige Ecken und einen schrägen Rand; jetzt sind sie dunkel mit einem waagerechten weißen
  Streifen unten, passend zu den Seiten. Auch die Übergänge zwischen den Körperabschnitten passen nun dazu.
- Beim Erzeugen der Texturen wurde für einige Kacheln hinter dem Ende der Erzmaske gelesen. Das konnte beim Laden einer
  Welt zum Absturz führen.

## 1.90 – 04.12.2026

### Neu
- **Ozean:** neues Biom in neuen Welten. Es gibt etwa so viele Ozeane wie Gebiete jedes anderen Bioms, jeder ist aber im
  Mittel doppelt so groß; zusammen nehmen sie gut ein Fünftel der Fläche ein, die übrigen sieben Biome teilen sich den Rest
  gleichmäßig. Das Wasser ist meist 20 bis 40 Blöcke tief, der Grund aus Sand mit einzelnen Kiesflecken. Unter dem Ozean liegt
  Diamant. Neue Welten beginnen immer an Land.
- **Orca:** lebt im tiefen Wasser des Ozeans, schwimmt in allen Tiefen und taucht ab und zu auf. Er greift nur an, wenn man ihn
  angreift: dann verfolgt er den Spieler eine halbe Minute lang im Wasser und beißt (60 HP je Biss). 500 HP, an Land hilflos.
  Lässt 8 bis 16 **Walfett** fallen, das im Ofen so lange brennt wie Kohle.
- **Rostgrasblock und Rostgrassamen:** Gras im Rosthain und Rostgrasblöcke lassen wie die anderen Grasarten Samen fallen; auf
  Erde gesät wird daraus ein Rostgrasblock. Der Rostgrasblock steht im Rezeptbuch bei den anderen Grasblöcken.
- **Rostholz in allen Formen:** Möbel aller sechs Arten am Sägetisch, Rostholztür, Rostholzfloß aus Rostholzstämmen und
  -brettern. Rostholz brennt im Ofen wie anderes Holz. Unterirdische Räume können Rostholzmöbel und einen Boden aus
  Rostholzbrettern haben.

### Geändert
- **Oranges Granulat** entsteht jetzt aus Rostgrassamen und 4 weißem Granulat statt aus Rot und Gelb.
- **Biomgrenzen** verlaufen unregelmäßiger, mit Buchten und Zungen statt glatter Linien. Bestehende Welten behalten ihre
  Biomanteile und bekommen keine Ozeane.
- Die Bretter aus Rostholz heißen **Rostholzbretter**.

### Behoben
- Rostholzstämme hießen im Rezeptbuch „Verbrannte Erde“ und ließen beim Abbau Erde fallen; Rostholzbretter und Rost-Setzlinge
  hatten ebenfalls noch Namen, Härte und Beute der entfernten Blöcke. Auch Salz und Salzziegel trugen in der Blockliste noch
  ihre früheren Namen.
- Türen aus Rostholz wurden in der Welt in Eiche gezeichnet.

## 1.89 – 04.12.2026

### Neu
- **Rosthain (Rustwood):** neues Waldbiom mit orange-braunem Gras, Wildgras und Laub, etwa so häufig wie Rubin- und Azurwald.
  Seine Bäume liefern **Rostholzstämme**; aus einem Stamm werden 4 **Rostbretter**, daraus wie bei den anderen Holzarten
  Rostholztreppe, Rostholzstufe, Werkbank, Stöcke, Truhe und alles andere aus beliebigen Brettern. Das Laub lässt Rost-Setzlinge fallen.
- **Feueropal:** neuer Edelstein unter dem Rosthain, so selten wie Diamant und die anderen Edelsteine. Daraus entstehen am Amboss
  Feueropal-Werkzeuge, -Schwert und -Rüstung; die volle Rüstung macht immun gegen Feuer und Lava. Für die Schattenrüstung werden
  jetzt die Feueropal-Teile gebraucht.
- **Fuchs:** Im Rosthain lebt ein Fuchs in Fuchsfarben (rotorange mit hellem Bauch und weißer Schwanzspitze).
- **Schwefelkette:** Aus dem Schwefelkern des Basaltkönigs und 1 Garn. Sie hat einen eigenen Platz im Inventar neben dem der
  Spinnenkette und macht immun gegen das Gift des Schwefelsuds. Der Schwefelkern hängt in der Mitte der Kette.

### Geändert
- **Magmakrokodil:** lebt nur noch an den Lavaseen im Untergrund, schwimmt in der Lava hin und her, steigt an Land und wieder
  hinein und greift Spieler an.
- **Basaltfestung:** Die Halle des Basaltkönigs ist immer quadratisch, 23 mal 23 Blöcke (vorher 23 mal 11 oder 15). Dafür ist
  der Grundriss etwas größer (10 oder 11 Zellen je Seite).
- **Kohle** ist wieder schwarz, als Gegenstand und im Erz.
- Die Sondererze heißen jetzt überall **Edelsteine**.
- Die Schwefeltiefe heißt jetzt **Schwefelbruch** (Sulfur Rift).
- Die Glanzpunkte auf dem Feueropal sind goldgelb.

### Entfernt
- **Ascheöde** mit verbrannter Erde, Glutsträuchern, Asche und Ascheregen. In bereits gespeicherten Gegenden wird verbrannte Erde
  zu Gras bzw. Erde, verbrannte Sträucher verschwinden; Asche im Inventar entfällt.
- **Obsidianit:** Erz, Edelstein, Werkzeuge und Rüstung sind jetzt Feueropal. Vorhandene Obsidianit-Gegenstände werden zu den
  entsprechenden Feueropal-Gegenständen, gespeichertes Obsidianit-Erz zu Feueropal-Erz.
- **Grillen.**

### Behoben
- Schatten von Tieren und Gegnern lagen an Kanten und Stufen teilweise in der Luft. Sie erscheinen jetzt nur noch auf Boden
  in ihrer Höhe.
- Das Gesims aus Basalttreppen an den Türmen der Basaltfestung fehlte auf der Seite zur Festung und an den Tortürmen über dem Weg.
- Schwefelkristalle schwebten manchmal in der Luft: an den Türmen über dem Dach und dort, wo die Festung oder ein Becken ihren
  Halt entfernt hatte.
- Der Name des Setzlings fehlte in einer Liste der Gegenstandsnamen.

## 1.88 – 04.12.2026

### Geändert
- **Ziegel:** Aus 4 Blöcken entstehen jetzt immer 4 Ziegel (vorher 2): Serpentinit, Gneis, Fluorit, Rhyolith, Limonit, Salz und
  Blauschiefer; Schneeziegel aus 4 Schneebällen ebenfalls 4.
- **Metallgitter** bestehen aus echten Stäben mit geschlossenen Seiten: Von der Seite sieht man nicht mehr in die Stäbe hinein.
- **Basaltkönig:** 6000 statt 16000 HP und nur noch anderthalbmal so groß wie der Basaltkoloss (vorher doppelt). Die glühenden
  Spalten auf der Brust sitzen mittig. Seine Lebensleiste erscheint nur noch, solange man in seiner Halle steht.
- **Basaltkoloss und Glimmauge** haben je 400 HP (vorher 1600 und 640); Treffer gegen sie zählen weiterhin halb.
- **Die Halle des Basaltkönigs** hat doppelt so viel Fläche: 23 Blöcke breit und 11 oder 15 tief (vorher 11 bzw. 15 mal 11).
  Die Pfeiler stehen auf der langen Seite etwa auf einem Viertel der Länge.
- **Treffer bis zum Kopf:** Basaltkönig und Basaltkoloss lassen sich auf ihrer ganzen Höhe treffen, nicht mehr nur unten.
- **Ladebildschirm** erscheint sofort beim Antippen einer Welt, das Laden beginnt erst danach.
- Die Kammer am Schwefelloch der Oberwelt hat keine gewöhnliche Fackel mehr, dort leuchten nur die Schwefelkristalle.

### Behoben
- Seebrücken in der Schwefeltiefe endeten an manchen Chunkgrenzen mitten über dem Sud, wenn auf derselben Linie zwei Seen dicht
  hintereinander lagen. Jetzt reichen sie immer von Ufer zu Ufer; auch in schon besuchten Gegenden wird die fehlende Hälfte ergänzt.
- Die Lebensleiste des Basaltkönigs war auch außerhalb der Festung zu sehen, etwa im Kampf mit einem Basaltkoloss.
- Im Handbuch steht beim Salz kein Hinweis mehr auf den früheren weißen Marmor.

## 1.87 – 04.12.2026

### Neu
- **Metallgitter:** 4 Eisenbarren ergeben 8 Metallgitter. Sie werden wie Glasscheiben gesetzt (am Rand oder in der Mitte des
  Blocks, auch als Ecke, T-Form oder Kreuz), benachbarte Gitter gehen ineinander über. Man sieht hindurch, kommt aber nicht
  hindurch; am schnellsten mit der Spitzhacke abgebaut. Im Rezeptbuch hinter der Glasscheibe.
- **Knopf „Verbinden“ für den Chitinverband:** Mit dem Verband in der Hand erscheint über dem Sprung-Knopf (wie beim Essen) der
  Knopf VERBINDEN. Die Figur wickelt den Verband etwa 2,5 Sekunden lang in Kreisen um, doppelt so lange wie Essen; erst dann heilt
  er. Wer dabei den Platz wechselt, bricht ab und behält den Verband. Antippen des Bildschirms legt ihn nicht mehr an.
- **Schwefelkern und Schwefelstab:** Der Basaltkönig lässt immer genau einen Schwefelkern fallen. Mit 2 Stöcken wird daraus an der
  Werkbank der Schwefelstab. Er schießt die Nebelkugel des Glimmauges und ist doppelt so stark wie die anderen Zauberstäbe:
  140 Schaden beim Treffer, danach Gift mit 20 Schaden je Sekunde für 3 Sekunden.

### Geändert
- **Basaltfestungen neu gestaltet** (bei gleicher Größe):
  - Die Gänge sind 3 Blöcke breit und 4 hoch und liegen auf zwei Ebenen, mit Treppen dazwischen. Die Halle liegt noch eine Ebene
    höher, mit einem Podest und Pfeilern mit Fuß und Kapitell.
  - Schwefelkristalle an Decken, Pfeilern und am Tor dienen als Beleuchtung.
  - Die Fenster liegen in Augenhöhe und sind mit Metallgittern verschlossen, ebenso die Schießscharten der Türme.
  - Außen gliedern Strebepfeiler, Gesimse aus Treppen und Stufen an den Dachkanten die Mauern.
  - Die Türme sind hohl: Eine Wendeltreppe aus Basaltziegeltreppen führt bis aufs Dach.
  - Das Tor liegt immer auf der Seite mit dem tiefsten Gelände. Der Weg davor ist stets frei und führt mit Stufen hinauf, neben dem
    Eingang leuchten Schwefelkristalle.
- **Neue Namen in der Schwefeltiefe:** Der Schluchtgänger heißt jetzt Basaltkoloss, das Dunstauge Glimmauge und der
  Schluchtwächter Basaltkönig.
- **Basaltkönig:** Erscheint jetzt auch, wenn man fliegt oder mit unendlichem Leben spielt, und greift dann auch an. Nur im
  friedlichen Modus bleibt die Halle leer.
- **Zauberstäbe nutzen sich ab** wie Werkzeuge, Waffen und Rüstung: Jeder Zauber kostet einen Einsatz, ein Balken in der
  Schnellleiste zeigt den Rest. Feuer-, Frost- und Blitzstab halten 250 Zauber, der Schwefelstab 400.
- **Gift** (vom vergifteten Schwert oder Schwefelstab) wirkt jetzt auf alle Wesen, auch in der Schwefeltiefe, und zeigt seinen
  Schaden als Zahl an.
- **Welteinstellung „Unendlich Leben und Mana“** (vorher „Unendlich Leben“): Zauberstäbe kosten dabei kein Mana mehr.
- **Koordinaten in der Schwefeltiefe** zählen ab dem Schwefelloch: Die Mitte des Schwefellochs liegt bei X 0, Z 0. Das gilt auch
  für die Wegpunkte.

## 1.86 – 03.12.2026

### Neu
- **Basaltfestungen:** Sehr selten steht in der Schwefeltiefe eine Festung aus Basaltziegeln, Basaltziegelstufen und
  Basaltziegeltreppen, meist Hunderte Blöcke vom Schwefelloch entfernt. Jede ist anders: Größe, Lage von Tor und Halle, Zahl und
  Höhe der Türme, Zinnen. Ein Torhaus mit breiter Treppe führt hinein; innen verbinden 4 Blöcke breite Gänge die Festung wie ein
  Labyrinth, mit Bögen in den Durchgängen, Bänken in Sackgassen und Lichtschächten. Am Ende liegt eine große, hohe Halle mit vier
  Pfeilern.
- **Schluchtwächter (Endgegner):** Erscheint, sobald man die Halle betritt. Doppelt so groß wie der Schluchtgänger und breiter, mit
  dem grünen Auge des Dunstauges als Gesicht und drei kreisenden Scherben. 16000 HP mit Lebensleiste oben. Im Nahkampf ein weiter
  Schlag (400 HP vor der Rüstung, starker Rückstoß), auf Abstand drei Nebelkugeln im Fächer (je 240 HP vor der Rüstung).
- **Unzerstörbare Rüstung als Belohnung:** Wer den Schluchtwächter besiegt, dessen gerade getragene Rüstung nutzt sich nie mehr ab.
  Solche Teile schimmern violett mit wanderndem Glanz, im Inventar und an der Figur in der Außenansicht. Dazu 8 bis 12
  Schwefelkristalle; jede Festung hat nur einen Wächter.
- **Salzkrabbe:** Lebt an den Ufern der Schwefeltiefe, wo Salz am Sud liegt, und bleibt in der Nähe. Verhält sich wie die Krabbe
  und lässt 1 bis 3 Chitin fallen.
- **Plastiklampen** lassen sich auch mit einer Schwefelfackel statt einer Fackel herstellen.

### Geändert
- **Die Schwefeltiefe ist eine eigene Welt:** Beim Sprung in das Schwefelloch erscheint ein Ladebildschirm, während die Umgebung
  aufgebaut wird, ebenso auf dem Rückweg und beim Wiederbeleben in der Oberwelt. Bestehende Spielstände werden beim Laden
  aufgeteilt; Bauwerke in der Schwefeltiefe bleiben erhalten. In der Oberwelt endet die Welt dort, wo früher die Schwefeltiefe lag.
- **Schattenrüstung und Schattenwerkzeuge nutzen sich wieder ab**, halten aber ein Viertel länger als die aus Edelsteinen.
- **Rückweg immer möglich:** Das Schwefelloch der Schwefeltiefe führt auch ohne Schattenrüstung zurück, etwa wenn sie verloren
  ging oder zerbrochen ist.
- Hinweis am Schwefelloch: „Eintritt nur mit vollständiger Schattenrüstung“; der Text passt immer ganz auf den Bildschirm.
- Im Rezeptbuch heißt die Rubrik „Werkzeuge“ jetzt „Ausrüstung“.
- **Weichere Ziegel:** Die Fugen aller Ziegelbilder sind heller, auch bei ihren Treppen und Stufen.
- Der Schluchtgänger hat weiße Schultern aus Salz.

## 1.85 – 03.12.2026

### Neu
- **Eigene Musik für die Schwefeltiefe:** Zehn düstere, ruhige Ambient-Stücke, die nur dort laufen: „Sudnebel“, „Basaltgrund“,
  „Schwefelglut“, „Tiefes Echo“, „Dunstmeer“, „Sudstrom“, „Schluchtwind“, „Nebelgrotte“, „Kraterschlaf“ und „Aschenhall“. Sie
  bleiben wie die Musik der Oberwelt leise im Hintergrund und haben kaum hohe Töne: langsame dunkle Flächen, tiefe Glocken und
  Zupftöne, blubbernder Sud, Wind und ein ferner Chor ohne Worte. Die Stücke der Oberwelt spielen in der Schwefeltiefe nicht, die
  der Schwefeltiefe nie in der Oberwelt.
- **Musik „Normal“ oder „Immer“:** Neuer Schalter im Reiter Sound. Bei „Immer“ folgt nach jedem Stück nach 4 bis 8 Sekunden Pause
  das nächste, ohne harten Übergang; bei „Normal“ kommt wie bisher etwa alle 10 Minuten ein Stück.

### Geändert
- **Musik beim Weltenwechsel:** Läuft beim Gang durch das Schwefelloch noch ein Stück der anderen Welt, blendet es in gut zwei
  Sekunden aus. Das erste Stück der neuen Welt beginnt nach einer halben bis ganzen Minute (bei „Immer“ nach wenigen Sekunden).
- **Höhere Brücken in der Schwefeltiefe:** Wo die Berge es hergeben, spannen sich die Brücken jetzt zufällig in verschiedenen
  Höhen, von knapp über dem Tal bis zu etwa 20 Blöcken Luft darunter.
- **Schwefelloch in der Schwefeltiefe frei stehend:** Keine Basaltkammer mehr, keine Wände und keine Decke: das Schwefelloch steht
  offen auf der ebenen Fläche, auf einem Boden aus Basaltziegeln mit vier niedrigen Pfeilern und Schwefelkristallen. In
  bestehenden Welten bekommt es die neue Form, solange dort nichts abgebaut oder gebaut wurde.
- **Schneeblock aus 4 Schneebällen** statt aus 2.
- **Erkundete Gebiete der Schwefeltiefe bleiben erhalten:** Ändert ein Update das Gelände der Schwefeltiefe, werden schon
  erkundete Chunks nicht mehr neu erzeugt; sie bleiben, wie sie waren, nur neue Gebiete bekommen das neue Gelände. Das gilt ab
  jetzt für jede künftige Version (in dieser Version schon für alles, was mit 1.84 erkundet wurde).

### Behoben
- Ein gesetzter grüner Grasblock (etwa aus dem Kreativmodus) und mit grünen Grassamen gesätes Gras wurden im Rubinwald rot und im
  Azurwald blau; sie bleiben jetzt grün.

## 1.84 – 03.12.2026

### Neu
- **Grillen und Libellen:** Im Gras der Wälder und Wiesen sitzen Grillen, die ab und zu ein Stück weiterspringen und nicht ins
  Wasser hüpfen; tagsüber schwirren Libellen dicht über Teichen und Seen, fliegen schnell und gerade und stehen dazwischen in der
  Luft. Beide sind wie die Schmetterlinge einfache flache Figuren. Bei Regen verschwinden sie, nachts bleiben nur die Grillen.
- **Schneeblock und Schneestufe:** Aus 2 Schneebällen entsteht ein Schneeblock aus reinem weißem Schnee; 3 Schneeblöcke ergeben an
  der Werkbank 6 Schneestufen. Zwei Schneestufen übereinander werden wieder ein Schneeblock. Beide stehen im Rezeptbuch bei den
  Schneeziegeln.
- **Sudbecken auf Stufen:** An den Hängen der Schwefeltiefe liegen bis zu drei runde Sudbecken hintereinander, jedes tiefer als das
  vorige und mit Salzrand; aus einer Kerbe im Rand fließt der Sud als kleiner Fall ins nächste Becken.

### Geändert
- **Portalkammer neu gestaltet (in beiden Welten):** Eine Höhlenkammer mit rauen Basaltwänden und unebener Decke mit leuchtenden
  Schwefeladern, Boden aus Basaltziegeln, vier Ziegelpfeiler mit breiten Kapitellen und je einem Schwefelkristall. In der Mitte
  liegt eine Stufe tiefer und mit Ziegeln eingefasst das Becken mit dem Nebel. Flache Salzkrusten am Boden, neben dem Eingang eine
  Fackel, in der Schwefeltiefe eine Schwefelfackel. Nach der Reise steht man auf dem Ziegelboden neben dem Becken.
- **Fließende Hänge:** Die Landschaft der Schwefeltiefe steigt ohne Terrassenstufen an: weiche Hügel und Berge mit gratigen Rücken,
  die sich begehen lassen, ohne bei jedem Schritt springen oder bauen zu müssen. Die Felsnadeln bleiben steil. Basalttreppen an den
  Hängen gibt es nicht mehr; die Treppen aus Basaltziegelstufen an den Seebrücken bleiben.
- **Brücken enden auf festem Boden:** Hochbrücken beginnen und enden auf ebenem Gelände derselben Höhe, ohne Abgrund oder Wand
  dahinter, und an ihren Enden liegt kein Sudbecken. Die Rampen der Seebrücken steigen in halben Stufen an.
- **Neue Texturen für Basalt und Salz**, auch für Basaltziegel und Salzziegel.
- **Weniger Schwefelkristalle im Untergrund:** In Höhlen und an unterirdischen Ufern wachsen nur noch halb so viele.
- **Schluchtgänger und Dunstaugen erscheinen öfter.**
- Bereits erkundete Gebiete der Schwefeltiefe werden einmalig neu erzeugt; die Oberwelt bleibt unverändert.

## 1.83 – 03.12.2026

### Neu
- **Zutritt zur Schwefeltiefe nur mit vollständiger Schattenrüstung:** Ohne alle vier Teile stößt der Nebel des Schwefellochs einen
  wieder hinaus, und ein Hinweis erscheint. Zurück in die Oberwelt geht es immer.
- **Schwefelloch auf der Karte:** In der Schwefeltiefe ist das Schwefelloch immer markiert (statt des Startpunkts), in der Oberwelt
  das zuletzt benutzte.
- **Floß auf Schwefelsud:** Das Floß schwimmt auch auf Schwefelsud; so lassen sich die großen Sudseen überqueren.

### Geändert
- **Landschaft der Schwefeltiefe neu:** Große Sudseen mit kleinen Basaltinseln und gewundene Sudflüsse; gleich hinter schmalen
  Salzufern steigen Tafelberge in Terrassen an, mit dünner Salzkappe und einzelnen herabhängenden Salzzapfen statt großer
  Schwefelflächen. Gruppen hoher Felsnadeln, nach oben in Absätzen schmaler, tragen leuchtend gelbgrüne Spitzen. Flacher Talboden
  kommt kaum noch vor. Die Ufer liegen eben mit dem Sud, so steigt man leicht heraus; das Land steigt dahinter fließend an, teils
  in weichen Stufen mit sanften Hängen, teils in Klippen. Die Fläche ums Schwefelloch ist kleiner. Bereits erkundete Gebiete der
  Schwefeltiefe werden einmalig neu erzeugt.
- **Seebrücken:** Über viele der großen Sudseen führen lange, flache Brücken aus Basaltziegeln von Ufer zu Ufer, mit Brüstung,
  Pfeilern und Bögen und mit Treppen an beiden Enden.
- **Himmel der Schwefeltiefe jetzt tatsächlich giftgrün:** Der graue Aschehimmel der Ascheöde und Wetter aus der Oberwelt färben ihn
  nicht mehr. Das Licht dort ist fast neutral, damit Salz cremeweiß und Basalt schwarz bleiben.
- **Schluchtgänger und Dunstauge deutlich stärker:** Schluchtgänger 1600 HP, Schlag 300 HP vor der Rüstung (mit Schattenrüstung 45);
  Dunstauge 640 HP, Nebelkugel 160 HP vor der Rüstung (mit Schattenrüstung 24). Treffer gegen beide zählen nur halb.
- **Karte:** Treppen und Stufen aus einem zweiten Material erscheinen in dessen Farbe, Basalttreppen also wie Basalt statt braun.

## 1.82 – 03.12.2026

### Neu
- **Schwefeltiefe neu gestaltet:** Statt sehr hoher Plateaus und tiefer Schluchten liegen jetzt Täler knapp über dem Sudspiegel,
  durch die sich Sudflüsse winden, und weite Sudseen mit kleinen Basaltinseln und Salzrand. Darüber steigen Tafelberge in
  Terrassen auf, mit säulig zerklüfteten Klippen, weißen Salzkappen und Schwefeladern, die die Wände hinablaufen; dazwischen
  einzelne hohe Felssäulen. Auf den Terrassen liegen runde Sudbecken mit erhöhtem Salzrand, Brücken mit Bögen und Pfeilern
  verbinden gleich hohe Terrassen, an Hängen führen Basalttreppen hinauf. Bereits erkundete Gebiete der Schwefeltiefe werden
  einmalig neu erzeugt.
- **Höhlen in der Schwefeltiefe:** Gewundene Gänge und Hallen im Basalt, manche münden am Fuß der Klippen. Schwefelkristalle
  wachsen an Boden, Wänden und Decken.
- **Schwefelseen:** Ganz unten in der Schwefeltiefe liegen Seen aus Schwefelsud in flachen Hallen, aufgebaut wie die Lavaseen der
  Oberwelt (Oberfläche auf Höhe 6), mit Salzrand und Kristallen am Ufer. Im Untergrund liegen Salzadern und Schwefeladern; Schwefeladern
  reichen auch bis an die Oberfläche.
- **Schwefelkristalle an Wand und Decke:** Kristalle lassen sich auf den Boden, an die Decke und an jede Wand setzen und fallen
  ab, wenn ihr Halt abgebaut wird.
- **Schwefelblock und Schwefelziegel:** 4 Schwefelkristalle ergeben einen Schwefelblock, 4 Schwefelblöcke 4 Schwefelziegel,
  daraus Schwefelziegeltreppen und Schwefelziegelstufen.
- **Schwefelfackel:** Aus einem Stock und einem Schwefelkristall entstehen 4 Schwefelfackeln. Sie leuchten so hell wie Fackeln,
  aber hellgrün, stehen auf dem Boden oder hängen an Wänden und leuchten auch aus der Zweithand.
- **Salz:** Das Bleichsalz heißt jetzt Salz und ersetzt den weißen Marmor vollständig. Aus Salz entstehen Salzziegel, Salztreppen
  und Salzstufen, aus den Ziegeln Salzziegeltreppen und Salzziegelstufen. Marmor in bestehenden Welten und im Inventar wird zu Salz.

### Geändert
- **Einheitliches Ziegelbild:** Steinziegel, Schneeziegel, Basaltziegel sowie die neuen Salz- und Schwefelziegel haben dasselbe
  Ziegelmuster wie die übrigen Gesteinsziegel; ihre Treppen und Stufen ebenso.
- **Erze leuchten wieder vollständig:** Auch Kohle und einzelne Adernpixel leuchten. Helle Gesteinspixel leuchten weiterhin nicht.
- **Beete:** Nach der Ernte eines reifen Gemüses ist die Erde wieder trocken.
- **Himmel der Schwefeltiefe** ist giftgrün; der Nebel dort ist etwas weniger dicht.
- **Kein gelber Krustenblock** mehr in der Schwefeltiefe.
- **Basalt** wird wie Salz und andere Gesteine zufällig gedreht dargestellt.
- **Schluchtgänger:** Die Schulterkruste bewegt sich mit dem Arm, der Schlag geht als einfacher, flüssiger Hieb gerade nach vorn
  (der Rückstoß damit nach hinten), und er hat jetzt ein Gesicht mit grünen Augen und glühendem Mundspalt.
- **Standardlautstärken:** Musik 30, Wetter 20. Wer die bisherigen Vorgaben nie geändert hat, erhält die neuen.
- Weißer Marmor entsteht nicht mehr in der Oberwelt.

### Behoben
- **Abbau-Risse und Zielmarkierung weit vom Ursprung:** Die Welt wird relativ zu einem Bezugspunkt nahe der Kamera gezeichnet. Damit
  flimmern die Risse beim Abbauen und die Umrandung in der Schwefeltiefe nicht mehr.

## 1.81 – 03.12.2026

### Neu
- **Schwefeltiefe:** Eine eigene Welt aus schwarzem Basalt – endlose Schluchten zwischen hohen Plateaus, Felsnadeln, die im grünen
  Dunst verblassen, und alte Basaltziegelbrücken mit Brüstung zwischen den Klippen. Oben führen Wege über offene Plateaus und
  Treppen aus Basalt; weiter unten gibt es kurze Durchgänge durch den Fels und Becken aus Schwefelsud. Der Himmel ist grün, es gibt
  weder Sonne noch Mond noch Wetter. Kanten tragen eine gelbe Schwefelkruste und weißes Bleichsalz, an den Ufern wachsen
  leuchtende Schwefelkristalle.
- **Schwefelloch und Basalthöhle:** Selten liegt tief unter der Erde ein kleiner, mit Basaltziegeln ausgekleideter Raum mit einem
  kurzen Gang zur nächsten Höhle. In der Mitte des Bodens öffnet sich ein quadratisches Loch voll wirbelndem grünem Nebel; wer
  hineinspringt und darin versinkt, landet in einem ebensolchen Raum auf einem Plateau der Schwefeltiefe. Dort gibt es nur dieses
  eine Schwefelloch; es führt zurück zu dem Loch, durch das man gekommen ist.
- **Schwefelsud:** Grüne Flüssigkeit, die wie Wasser fließt und fast so durchsichtig ist, nur etwas dichter. Sie schimmert schwach,
  über ihr steigen grüne Nebelschwaden auf, und sie ist giftig: 10 HP je Sekunde, durch jede Rüstung. Mit einem leeren Eimer lässt
  sich eine Quelle schöpfen (Schwefelsudeimer) und auch in der Oberwelt ausgießen. Lava und Schwefelsud ergeben Basalt.
- **Schluchtgänger:** Etwa vier Blöcke großer, aufrechter Basaltriese mit breiten Schultern, langen Armen und grün glühenden
  Schlitzen in der Brust. Er geht langsam über Plateaus und Brücken; hat er den Spieler bemerkt, bleibt er kurz stehen, holt mit
  einem Arm aus, macht einen langen Schritt und schlägt seitlich zu (60 HP). Der Schlag stößt weit zur Seite – auf schmalen
  Brücken besonders gefährlich.
- **Dunstauge:** Schwebt einige Blöcke über dem Boden und kreist auf Abstand. Drei dunkle Steinscherben umkreisen einen grünen Kern;
  kurz vor dem Schuss ziehen sie sich eng zusammen, dann fliegt eine Nebelkugel auf den Spieler (30 HP).
- **Neue Blöcke:** Basalt, Basaltziegel (4 Basalt ergeben 4 Ziegel), Bleichsalz und Schwefelkristall (leuchtet hellgrün). Aus
  Basalt, Basaltziegeln und Bleichsalz lassen sich jeweils Treppen (6 ergeben 4) und Stufen (3 ergeben 6) herstellen. Alle stehen
  an passender Stelle im Rezeptbuch.
- **Handbuch:** Einträge zur Schwefeltiefe, zum Schwefelloch, zum Schwefelsud und zu den beiden neuen Gegnern.

### Geändert
- **Wasserfarbe:** Der Farbübergang zwischen seichtem und tiefem Wasser verläuft jetzt fließend über die Fläche, statt an den
  Blockkanten in Stufen zu springen.

## 1.80 – 03.12.2026

### Neu
- **Gießkanne:** An der Werkbank aus einem leeren Eimer und 2 Eisenbarren. Sie wird wie ein Werkzeug in der Hand gehalten,
  aufrecht und räumlich, mit dem Ausguss nach links. Solange man sie hält, erscheint über dem Sprung-Knopf der Knopf GIESSEN:
  Die Figur kippt die Kanne, Wasser rinnt aus dem Ausguss, und ein Feld von 3 × 3 Blöcken um die anvisierte Stelle wird nass.
  Das Wasser geht nie aus.
- **Nasse Beete:** Gegossene Erde ist dunkler und glänzt. Gemüse auf nasser Erde wächst 30 % schneller; erreicht die Pflanze
  ihre nächste Stufe, ist die Erde wieder trocken. Regen gießt Beete unter freiem Himmel von selbst. Nackte nasse Erde trocknet
  nach einer Weile.
- **Schnellstapeln in der Truhe:** Ein neuer Knopf rechts neben dem Inventar legt alles in die Truhe, was dort schon liegt – aus
  dem Inventar und aus dem Rucksack. Die Schnellleiste bleibt unverändert.
- **Fließendes Wasser bewegt sich:** Wasserfälle zeigen Schlieren, die nach unten rinnen; fließendes Wasser am Boden strömt
  sichtbar in Richtung des Gefälles. Stehendes Wasser bleibt wie bisher.

### Geändert
- **Höhleneingänge** in Wüste, Winterwald und Ascheöde: statt gleichförmiger, 45 bis 60 Grad steiler Stollen jetzt drei Formen –
  flach gewundene Gänge wie die übrigen Höhlen, trichterförmige Senken mit anschließendem Gang und schmale hohe Spalten. Sie
  beginnen an der Geländeoberfläche, haben zwischendurch ebene Stücke und kommen nur noch in 14 % statt 30 % der Chunks vor.
  Bereits erkundete Gebiete behalten ihre alten Eingänge.
- **Abbauen und Bauen ohne Verzögerung:** Nach einem Eingriff wird zuerst nur der eigene Chunk sofort neu gebaut, ein Nachbar nur,
  wenn der Block an dessen Rand liegt. Übrige Nachbarn (Himmelslicht) folgen über mehrere Bilder verteilt. Das verkürzt die
  Wartezeit bis zum sichtbaren Ergebnis und mildert Bildrateneinbrüche beim Bauen.

### Behoben
- **Helle Punkte an Erzen:** Kohleerz leuchtet nicht mehr; bei allen Erzen leuchten nur noch zusammenhängende Adern, nie ein
  einzelnes Pixel oder eines am Blockrand.

## 1.79 – 02.12.2026

### Neu
- **Tiere der Umgebung:** Tagsüber flattern Schmetterlinge in drei Farben über dem Gras in Wald, Sonnenheide, Rubinwald und
  Azurwald (nicht bei Regen). Nachts leuchten in den Wäldern Glühwürmchen als kleine blinkende Punkte dicht über dem Boden. Ab und
  zu zieht am Tag ein Vogelschwarm knapp unter den Wolken über den Himmel. Alle bestehen nur aus flachen Flächen; im
  Leistungsmodus gibt es weniger davon.
- **Funken über Lavaseen** und **leuchtende Sporen in der Pilzhöhle**.
- **Leuchtende Pixel:** Erzadern, der Leuchtpilz, die Punkte auf den Hüten der Großpilze und die Augen der Gegner bleiben im
  Dunkeln sichtbar, ohne Licht auszusenden. Die Leuchtmaske wird nur auf Flächen gelesen, die leuchten können.
- **Runde Schatten** unter Tieren, Gegnern, Gegenständen am Boden und dem Spieler in der Außensicht; je höher etwas schwebt, desto
  schwächer der Schatten. Im Leistungsmodus aus.
- **Sichtbares Sterben:** Besiegte Tiere und Gegner kippen zur Seite und verblassen in etwa einer Sekunde.
- **Renderqualität:** Neuer Regler in den Optionen unter GRAFIK (50 bis 100, Vorgabe 100). Unter 100 wird die Welt in ein
  kleineres Zwischenbild gezeichnet und bildschirmfüllend vergrößert; Bedienelemente und Schrift bleiben scharf. Funktioniert auch
  mit Rändern durch Kameraausschnitt oder Navigationsleiste.
- **Handbuch:** Einträge zu Grafik und Leistung sowie den Tieren der Umgebung.

### Geändert
- **Nebel in Höhlen:** Unter der Erde geht der Nebel ins dunkle Braun statt in die Himmelsfarbe; mit Nachtsicht heller.
- **Unter Wasser:** Naher blauer Nebel nach Tageslicht statt einer blauen Fläche über dem Bild, dazu tanzende Lichtflecken.
- **Wasser:** Tiefes Wasser ist dunkler und dichter als seichtes.
- **Lavaseen:** Die Halle über einem See wächst mit seiner Größe: kleine Seen 3 bis 4 Blöcke, mittlere 4 bis 8, riesige 14 bis
  17 Blöcke hoch (vorher höchstens 9).
- **Shader:** Fehler beim Verknüpfen der Grafikprogramme werden jetzt ebenfalls gemeldet.
- **APK-Bau:** Der alte Workflow beim Hochladen ist entfernt; die APK entsteht über ein Release mit der Projekt-ZIP.

### Behoben
- Gras wuchs auf die Erde unter Gemüse- und Baumwollpflanzen zurück.

## 1.78 – 02.12.2026

### Neu
- **Gemüse:** Brokkoli, Bohnen, Blumenkohl, Karotten und Tomaten, jeweils mit eigenen Samen. Samen lassen sich auf jede Erde und
  jedes Gras säen; Gras wird dabei zu Erde. Die Pflanze wächst in 20 bis 30 Stunden Spielzeit vom Spross über die junge zur reifen
  Pflanze, jede Stufe mit eigener Textur. Reif geerntet gibt sie ein Gemüse und ein bis zwei Samen, unreif nur den Samen zurück.
  Gemüse wächst, solange die Gegend geladen ist.
- **Samen in Truhen:** Die Truhen in den unterirdischen Räumen enthalten Gemüsesamen: eine oder zwei Sorten, zusammen 8 bis 16 Stück.
- **Gemüse essen:** Jedes Gemüse heilt 10 HP.
- **Gemüsesuppe:** Aus je einem Brokkoli, Bohnen, Blumenkohl, Karotte und Tomate. Heilt 100 HP und macht einen Spieltag lang
  15 % stärker und 15 % schneller; lässt sich dafür auch mit vollen HP essen. Die verbleibende Zeit steht im Inventar oben neben
  dem Helm, auch gleichzeitig mit der Nachtsicht des Leuchtpilzes. Die Wirkung bleibt beim Speichern erhalten.
- **Handbuch und Rezeptbuch:** Eintrag zu Gemüse und Suppe; die Samen stehen bei den Baumwollsamen, Gemüse und Suppe beim Essen.

### Geändert
- **Lava im Untergrund:** Höhlen füllen sich nicht mehr bis zum Grund mit Lava. Lava gibt es unten nur noch in Lavaseen: kleine und
  mittelgroße sehr häufig, ab und zu ein riesiger See mit über 30 Blöcken Durchmesser und höherer Höhle darüber.
  Lavaseen werden nur noch direkt neben dem Raum einer Pilzhöhle ausgelassen, nicht mehr entlang ihrer Gänge.
- **Erdölteiche:** Deutlich größer, 6 bis 11 Blöcke breit, manchmal mit Ausbuchtung.
- **Handbuch:** Leben und Schaden stehen überall in HP, zum Beispiel 70 HP Schaden beim Troll und Yeti, 20 HP je Biss der Spinne,
  800 HP Leben der Spinnenkönigin.
- **Skin-Editor:** Der Radierer färbt jetzt weiß, auch auf dem Standard-Skin, statt den Standard-Skin wiederherzustellen.

## 1.77 – 02.12.2026

### Geändert
- **Spinnen:** Neues Aussehen für die kleinen Spinnen und die Spinnenkönigin: hoher, dunkelvioletter Hinterleib mit hellem Kreuz,
  niedrigere Kopfbrust mit leuchtend magentafarbenen Augen, zwei helle Kieferklauen und acht kräftige, gegliederte Beine, die schräg
  zum Knie hinauf und dann nach außen zum Boden führen und beim Laufen nach vorn und hinten schwingen.
- **Spinnen- und Pilzhöhle:** Beide sind jetzt immer ein einzelner großer Raum mit einer gewölbten Kuppel, jedes Mal anders groß und
  gestreckt; Pilzhöhlen bestehen nicht mehr aus mehreren Kuppeln. Gänge verbinden jeden Raum mit den normalen Höhlen, über die er zu
  finden ist. Ein Gang führt nie in den Raum einer anderen Pilz- oder Spinnenhöhle, und zwei solche Räume liegen nie direkt nebeneinander.
- **Spinnen in der Spinnenhöhle:** Mit der Spinnenkönigin erscheinen nur noch drei bis fünf kleine Spinnen um ihr Nest; weitere kleine
  Spinnen tauchen nicht auf, und die Königin ruft im Kampf keine mehr herbei.
- **Häufigkeit:** Pilzhöhlen liegen jetzt in etwa 30 % der Gebiete, Spinnenhöhlen in etwa 24 %.
- **Lava:** Lavaseen kommen sehr häufig vor. Reicht eine Höhle tief genug hinab, steht an ihrem Grund ein Lavasee; dazu kommen
  deutlich mehr eigenständige Lavaseen. Die Lava reicht weiterhin höchstens bis Höhe 6 und ist drei bis vier Blöcke tief; in der Nähe
  von Pilzhöhlen gibt es keine.
- **Säulen:** Die Säulen in Pilz- und Spinnenhöhlen sind jetzt unterschiedlich: schlank bis dick, rund oder oval, leicht schräg, an
  Boden und Decke etwas breiter.
- **Fackel in der Hand:** Eine Fackel oder Phantomfackel leuchtet jetzt auch in der Hand, wenn ihr Platz in der Hotbar ausgewählt ist.
- **Hall:** Der Hall entsteht nur noch in Höhlen, nicht mehr unter Überhängen oder Dächern an der Oberfläche. Klicks im Inventar und
  das Einsammeln von Gegenständen klingen immer ohne Hall.
- **Farbiges Glas:** Heißt jetzt nach seiner Farbe, zum Beispiel „Blaues Glas“ und „Blaue Glasscheibe“.
- **Violettes Granulat:** Entsteht wieder nur aus rotem und blauem Granulat; der Leuchtpilz färbt nicht mehr.

### Entfernt
- **Eiersäcke:** Gibt es nicht mehr. Vorhandene Eiersäcke verschwinden beim Laden.

### Behoben
- Kleine Spinnen und die Spinnenkönigin hatten zusätzlich Teile des Skorpions (Scheren, Schwanz, Beine).
- Unterirdische Seen konnten Teile einer Spinnen- oder Pilzhöhle mit Stein verschließen.

## 1.76 – 02.12.2026

### Neu
- **Zerkleinerer:** Neue Werkstation aus 6 Eisenbarren und 8 Bruchstein. Stein und Bruchstein werden zu Kies, Kies wird zu Sand.
  Brennstoff wie im Ofen: 10 Sekunden je Stück, eine Kohle reicht für 8 Stück, ein Stapel von 128 braucht 16 Kohle. Eigene Texturen für
  alle sechs Seiten; während er arbeitet, leuchtet der rote Knopf. Steht im Rezeptbuch bei den Arbeitsplätzen.
- **Knopf ESSEN:** Mit etwas Essbarem in der Hand (Fleisch, Fisch, Leuchtpilz) erscheint über dem Sprung-Knopf ein eigener Knopf.
  Gegessen wird nicht mehr sofort: Die Figur isst einen Moment lang, mit Kaugeräusch, Krümeln und einer Bewegung des Essens zum Mund.
  Ein Wechsel des Gegenstands bricht ab, das Stück bleibt erhalten.
- **Lavaseen:** Tief unten liegen häufig Lavaseen in vielen Größen und Formen. Die Lava reicht höchstens bis Höhe 6 und ist drei bis vier
  Blöcke tief, darüber liegt eine flache Höhle mit Steinufer.

### Geändert
- **Pilzhöhle:** Immer ein großer Raum aus einer bis drei ineinander übergehenden Kuppeln, jedes Mal anders geformt und verschieden groß,
  mit einem Teich oder See, in dem Quallen schwimmen. Der Bach entfällt, die Gänge bleiben kahl. Etwa doppelt so häufig, etwas höher
  gelegen, aber nie an der Oberfläche und nie in der Nähe von Lava.
- **Spinnenhöhle:** Deutlich häufiger, aber seltener als die Pilzhöhle.
- **Anschluss:** Beide Höhlen haben vier lange Gänge, die bis in die Höhe der übrigen Höhlen steigen und so immer an andere Höhlen
  anschließen.
- **Höhlen ohne Lavafüllung:** Tiefe Höhlen sind nicht mehr mit Lava gefüllt; Lava gibt es unter der Erde nur noch in den Lavaseen.
- **Wasser:** Wasser aus der Weltentstehung, neben oder unter dem Luft ist, fließt beim Laden ganz normal weiter und fällt nach unten.
- **Erdöl:** Erdölteiche kommen doppelt so oft vor.
- **Buntglas:** Hat jetzt genau die Textur des normalen Glases in der jeweiligen Farbe; Blöcke und Scheiben derselben Farbe verschmelzen
  wie Glas, der Rahmen läuft nur am Außenrand.
- **Leuchtpilz:** Der violette Pilz heißt jetzt Leuchtpilz. Mit 4 weißem Granulat ergibt er an der Werkbank 4 violettes Granulat
  (zusätzlich zur Mischung aus Rot und Blau).
- **Spinnen:** Spinnen lassen 1-3 Chitin fallen, die Spinnenkönigin 3-5 Chitin und das Spinnenherz.
- **Unsterblich:** In Welten mit der Einstellung UNSTERBLICH greifen feindliche Tiere nicht mehr an.
- **Klang:** Abbauen von Stein und Erzen klingt deutlich weicher; Schritte auf Sand und Kies sind leiser und weicher.
- **Musik:** Rauschen und Knacken in den atmosphärischen Stücken wurden entfernt.
- **Texturen:** Der Atlas hat jetzt Platz für 4096 Kacheln (vorher 1024).

### Entfernt
- **Spinnenseide:** Gibt es nicht mehr. Vorhandene Spinnenseide wird beim Laden zu Chitin; Spinnweben und Eiersäcke lassen nichts mehr
  fallen.

### Behoben
- Ein Leuchtpilz in der Hand zeigte das Bild der früheren Spinnenseide.
- Gegenüberliegende Gebiete der Welt (gespiegelt um den Ursprung) hatten dieselben Spinnen- und Pilzhöhlen.

## 1.75 – 02.12.2026

### Neu
- **Spinnenhöhle:** Eine seltene, große Halle tief unter der Erde mit Spinnweben, Eiersäcken und einem erhöhten Nest. Drei Gänge führen
  bis zu 80 Blöcke weit zu den übrigen Höhlen.
- **Spinnen:** Kleine Spinnen (3 Herzen, Biss 1 Herz) greifen sofort an und klettern Wände hoch, um dem Spieler zu folgen. Sie lassen 1-2
  Spinnenseide fallen und schlüpfen auch aus zerstörten Eiersäcken.
- **Spinnenkönigin:** Bewacht das Nest wie ein Boss: 40 Herzen, Biss 4 Herzen, klettert ebenfalls und ruft im Kampf kleine Spinnen zu Hilfe.
  Oben zeigt eine Leiste ihr Leben. Sie lässt 3-5 Spinnenseide und das violette **Spinnenherz** fallen; jedes Nest hat nur eine Königin.
- **Spinnenseide:** 2 Seide ergeben 1 Garn. Spinnweben bremsen, gehen mit allem schnell kaputt und geben Seide.
- **Spinnenkette:** Aus dem Spinnenherz und 1 Garn. Sie hat einen eigenen Platz im Inventar und lässt jede Wand hochklettern, die Hände
  bleiben dabei frei.
- **Pilzhöhle:** Eine seltene, tief gelegene und geräumige Halle (etwa 35 bis 40 Blöcke breit), die weich violett leuchtet, mit violettem Gras, hohem violettem Gras, Leuchtpilzen, Großpilzen, Ranken an der
  Decke und einem Bach mit See, in dem Quallen schwimmen. Ebenfalls mit drei Gängen zu den übrigen Höhlen.
- **Violettes Gras:** Gibt beim Abbauen Erde und oft violette Grassamen. Gesät breitet es sich an der Oberfläche wie Gras auf Erde aus;
  Wildgras darauf wächst violett.
- **Großpilze** werden wie Bäume gefällt und lassen 2-4 Leuchtpilze fallen. **Leuchtpilze** leuchten violett und geben gegessen
  4 Minuten Nachtsicht; die verbleibende Zeit steht im Inventar.
- **Buntglas:** 1 Glas und 1 Granulat ergeben einen durchsichtigen Glasblock in 14 Farben; 4 Buntglas ergeben 8 Buntglasscheiben.
- **Hall in Höhlen:** Unter der Erde hallen Schritte, Abbauen und Tiere nach, je nach Tiefe und Enge der Höhle.

### Geändert
- **Kunststofflampen:** Beide Fackelarten ergeben dieselbe Lampe; es gibt nur noch 14 Lampen. Phantomlampen aus älteren Spielständen werden
  zu normalen Lampen.
- **Buntglasscheiben** entstehen aus Buntglas statt direkt aus Granulat; Kunststoffscheiben heißen jetzt Buntglasscheiben.
- **Granulat mischen:** Je 1 und 1 Granulat ergeben 2 der Mischfarbe (vorher 2 und 2 = 4).
- **Rezeptliste nach Typen:** Innerhalb der Rubriken stehen gleiche Dinge zusammen: alle Spitzhacken, dann Äxte, Schaufeln, Schwerter, je
  vom Holz bis zum Schatten; Rüstung nach Teil; Bretter, Ziegel, Treppen, Stufen; Möbel nach Art in allen Holzarten und Farben. Auch Truhen
  sortieren in dieser Reihenfolge.
- **Kletterkrallen entfernt:** Die Spinnenkette ersetzt sie. Kletterkrallen aus älteren Spielständen verschwinden beim Laden.
- **Floß:** In der Ich-Sicht steht man vorn am Bug, das Segel verdeckt die Sicht nach vorn nicht mehr.
- **Geräusche:** Schwimmen und Floßfahren klingen weich und ruhig statt nach Schritten mit Blubbern; Schritte auf Gras sind leiser und weicher.
- **Skin-Editor:** Linke und rechte Seite werden nicht mehr gespiegelt und lassen sich verschieden gestalten. Spiegeln lässt sich bei Bedarf
  weiterhin einschalten.
- **README** aufgeräumt: nur noch Beschreibung, Steuerung und Aufbau des Projekts; die Änderungen stehen ausschließlich hier.

### Behoben
- **Alle Rohstoffe:** Holzmöbel zeigen in der Rezeptliste wieder ihr Rezept, die Kosten am Sägetisch.

## 1.74 – 01.12.2026

### Neu
- **Skin-Editor:** Neuer Knopf **SKINS** im Hauptmenü mit acht Plätzen für eigene Skins neben dem Standard-Skin. Gemalt wird direkt auf
  die Figur in fünf Ansichten (vorn, hinten, links, rechts, oben) mit Stift, Füllen, Pipette, Radierer, Spiegeln und Rückgängig; 32 Farben,
  jede heller und dunkler einstellbar. Mit Plus und Minus lässt sich bis zu vierfach heranzoomen, die Hand verschiebt den
  Ausschnitt. **Benutzen** legt den Skin im Spiel an (Außenperspektive und Arm in der Ich-Sicht). Seiten, die man
  im Editor nicht sieht, werden passend ergänzt.
- **Floß:** schwimmt auf dem Wasser; Auf- und Absteigen wie beim Heißluftballon. Es gleitet träge an, dreht den Bug in die Fahrtrichtung,
  plätschert und knarrt beim Fahren und hält an Ufern und unter Brücken. Beim Absteigen geht man ans nächste Ufer. In allen sechs
  Holzarten, an der Werkbank aus 4 Stämmen, 4 Brettern, 2 Stöcken und 1 Stoff. Neue Statistik „Mit dem Floß gefahren“.
- **Kunststofflampen** in 14 Farben: 4 Granulat und 1 Fackel ergeben eine Lampe, die ihre Umgebung in der Farbe ihres Kunststoffs
  beleuchtet. Die **Phantomlampe** aus 4 Granulat und 1 Phantomfackel leuchtet genauso, sieht aber anders aus; die schwarze Lampe
  leuchtet als violettes Schwarzlicht. Alle Lampen haben dieselbe Form, ein Kreuz teilt das Leuchtfeld in vier Felder; nur die
  Farbe wechselt.
- **Kunststoffscheiben** in 14 Farben: durchsichtige, farbige Scheiben (6 Granulat ergeben 8 Scheiben), gesetzt wie Glasscheiben;
  Scheiben derselben Farbe verschmelzen zu einem Fenster.
- **Lieblingsrezepte:** Der Stern über dem Ergebnis markiert ein Rezept. Lieblinge stehen in jeder Rubrik ganz oben und tragen einen
  kleinen Stern; die Auswahl bleibt gespeichert.

### Geändert
- **Herstellen nur nach Menge:** Rezepte bestehen nur noch aus Zutaten und ihrer Anzahl, das frühere Raster ist vollständig entfallen.
  Inventar und Werkbank unterscheiden weiterhin einfache Rezepte und Werkbank-Rezepte.
- **Kunststoffmöbel nur aus Granulat** in der Farbe des Möbels: Hocker 4, Stuhl 6, Tisch 8, Bank 8, Kommode 12, Couch 8 und 3 Stoff.
- **Kunststoffblock:** 4 Granulat ergeben jetzt 1 Kunststoffblock statt 2.
- **Alle Rohstoffe:** Die Rezeptliste zeigt beim gewählten Eintrag weiterhin das echte Rezept mit Zutaten, Menge und Arbeitsplatz;
  bei Barren, Glas und gebratenem Essen den Ofen. Hergestellt wird in diesem Modus weiterhin kostenlos.
- **Polymerisator** aus 8 Eisenbarren.
- **Yeti** so groß und stark wie der Troll: 15 Herzen, dreieinhalb Herzen je Schlag, passt nicht durch zwei Blöcke hohe Türen.
- **Erdöl im Ofen:** Ein Eimer reicht jetzt immer für 128 Stück. Er brennt nur, solange geschmolzen oder gebraten wird, und wartet sonst
  ohne Flamme; der leere Eimer bleibt im Brennstoffplatz und lässt sich herausnehmen.

### Behoben
- **Rezeptliste:** Der Name des gewählten Rezepts steht wieder über dem Fenster und verdeckt die Rubriken nicht mehr.
- **Statistik „Hergestellt“** zählt wieder alles, was über die Rezeptliste entsteht.
- Bei Türen zeigte die Zutatenanzeige Bretter aller Holzarten als vorhanden an, obwohl nur Bretter derselben Art zählen.

## 1.73 – 01.12.2026

### Neu
- **Kunststoff:** Der neue **Polymerisator** macht aus Erdöl Kunststoffgranulat. Er entsteht an der Werkbank aus einem Amboss mit einem
  Diamanten darauf. Ein Erdöleimer und eine Kohle ergeben in 20 Sekunden 16 weißes Granulat; der leere Eimer bleibt im Feld. Während
  er arbeitet, leuchtet seine Anzeige.
- **14 Kunststofffarben:** Granulat wird an der Werkbank gefärbt (4 weiße und ein Farbstoff: Kohle schwarz, Rubingrassamen rot, gelbe
  Grassamen gelb, Grassamen grün, Azurgrassamen blau, Ektoplasma türkis) und gemischt (je 2 und 2: pink, hellblau, hellgrün, mint, orange,
  violett, magenta).
- **Kunststoffblöcke, -stufen, -treppen und -möbel:** Aus 4 Granulat entstehen 2 Kunststoffblöcke, daraus Stufen, Treppen sowie Stuhl,
  Hocker, Tisch, Kommode, Bank und Couch, alle in der Farbe des Kunststoffs.
- **Rubriken an der Werkbank:** Die Rezeptliste lässt sich nach Alles, Werkzeuge, Blöcke, Möbel und Sonstiges filtern. Kunststoff-Rezepte
  anderer Farben erscheinen in der Gesamtansicht erst, wenn man Kunststoff dieser Farbe besitzt; alle Färberezepte
  sind sichtbar, sobald man Granulat hat.
- **Troll:** streift nachts durch Wald, Rubinwald und Azurwald und jagt den Spieler. Mit 2,5 Blöcken Größe zäh (15 Herzen) und langsam,
  schlägt aber hart zu (dreieinhalb Herzen) und passt nicht durch zwei Blöcke hohe Türen. Beute: 1 bis 3 Leder.
- **Yeti:** taucht ab und zu nachts im Winterwald auf und jagt den Spieler, so stark wie der Gruftschreiter. Beute: 1 bis 3 Schneebälle und
  1 bis 2 Leder. Troll und Yeti versinken bei Tagesanbruch im Boden.
- **Treppen umgedreht und über Eck:** An die Unterseite eines Blocks oder in die obere Hälfte einer Seitenfläche gesetzt, hängen Treppen
  umgedreht. Benachbarte Treppen verbinden sich automatisch zu Innen- und Außenecken, für schönere Dächer.
- **Einstellungen im Spiel:** Ein Zahnrad links neben dem Handbuch-Knopf im Inventar öffnet die Einstellungen (Allgemein, Grafik, Sound);
  der Pfeil führt zurück ins Inventar.
- **Lautstärkeregler WETTER** im Reiter Sound. Regen und Sandsturm sind außerdem leiser.

### Geändert
- **Wesen der Nacht:** Geister erscheinen häufiger (bis zu vier in der Nähe) und kosten mit einem Treffer drei Herzen. Geister, Mumien,
  Trolle und Yetis bemerken den Spieler nachts schon von Weitem und jagen schneller.
- **Schwimmende Gegner:** Wer den Spieler jagt, folgt ihm jetzt auch ins Wasser und schwimmt; von sich aus gehen Tiere weiterhin nicht
  ins Wasser. Jagende Gegner springen bis zu drei Blöcke tief hinunter, statt an der Kante stehen zu bleiben.
- **Sandsturm:** deutlich weitere Sicht (etwa 45 statt 25 Blöcke), und Sandstürme gibt es nur noch tagsüber.
- **Edelsteine** (Obsidianit, Glasit, Frostium, Rubin, Azurit, Voltarit) lassen sich wie Diamanterz schon mit der Eisenspitzhacke abbauen.
- **Holztüren** entstehen aus drei Brettern statt drei Stämmen (weiterhin in jeder Holzart).
- **Baumfällen** nur noch bei gewachsenen Bäumen: Selbst gesetzte Stämme fallen nicht mehr als ganzer Stamm, Bauwerke bleiben heil.
- **Unterirdische Räume** sind nochmals häufiger.
- **Android 16:** Das Spiel ist auf die neueste Android-Version ausgerichtet. Auf Geräten, die bis an den Bildschirmrand zeichnen, bleiben
  Kameraausschnitt und Navigationsleiste frei; die Zurück-Taste funktioniert wie gewohnt.

### Behoben
- **Wetter nach dem Neuladen:** Ein laufender Regen (und jedes andere Wetter) ist nach dem Verlassen und erneuten Betreten der Welt weiter da.
- **Kurzer Blick ins Leere beim Abbauen:** An der Grenze zweier Gebiete erscheinen die angrenzenden Blöcke jetzt im selben Moment, in dem
  der abgebaute Block verschwindet.
- **Schneeziegeltreppen** klingen beim Darüberlaufen nach Schnee statt nach Holz.
- **Herstellungsliste:** Lange Mengenangaben unter den Zutaten werden verkleinert, statt in die Nachbarzahl zu laufen.

## 1.72 – 13.11.2026

### Neu
- **Wetter:** Jedes Biom hat sein eigenes Wetter, das ab und zu für einige Minuten aufzieht: Regen in Wald, Sonnenheide, Rubinwald und
  Azurwald, Schneefall im Winterwald, Ascheregen in der Ascheöde und Sandstürme in der Wüste. Der Himmel wird grauer, die Sichtweite sinkt,
  im Sandsturm auf wenige Blöcke. Unter Dächern, Bäumen und in Höhlen bleibt es trocken. Regen und Sandsturm haben eigene Geräusche, Schnee
  und Asche fallen lautlos. Beim Wechsel in ein anderes Biom geht das Wetter fließend über.
- **Welteinstellung WETTER:** normal (Standard), immer an oder immer aus. Die Zeile Tag/Nacht teilt sich dafür in zwei Felder.
- **Mumie:** Neuer Gegner, der nachts in der Wüste aus dem Sand steigt, die Arme nach vorn streckt und auf den Spieler zuschlurft. Bei
  Tagesanbruch versinkt sie wieder. Sie ist so stark wie der Gruftschreiter (gleiche Leben, gleicher Schaden) und klingt wie er.
  Beute: 0 bis 3 Stoff.
- **Schnee-Erde:** Der Schneeblock ist jetzt ein Grasblock mit Schneedecke. Abgebaut ergibt er einen Erdblock und einen **Schneeball**.
  Ein Schneeball auf einem Erdblock verwandelt ihn in Schnee-Erde.
- **Schneeziegel:** 4 Schneebälle ergeben 2 Schneeziegel, daraus entstehen Schneeziegeltreppen und Schneeziegelstufen.
- **Handbuch im Spiel:** Bei geöffnetem Inventar öffnet ein Buch-Knopf oben rechts (neben der Perspektive) das Handbuch. Der Pfeil führt
  zurück ins Inventar.

### Geändert
- **Savanne heißt jetzt Sonnenheide.**
- **Werkbank und Inventar** zeigen Werkzeuge, Schwerter und Rüstungen ab Diamant nicht mehr an, auch nicht in der Ansicht aller Rezepte.
  Diese Gegenstände findet man ausschließlich am Amboss.
- **Unterirdische Räume** sind etwa 50 % häufiger.
- **Blockauswahl:** eine dünne schwarze Umrandung an allen Kanten statt der weißen, durchsichtigen Fläche.

### Behoben
- **Knacken und Rauschen im Ton:** Musik und Geräusche setzen nicht mehr kurz aus, wenn gleichzeitig ein neues Geräusch startet. Die Musik
  läuft in Stereo und mit größerem Vorlauf, auch während des Speicherns und in Menüs. Geräusche werden an Anfang und Ende weich ein- und
  ausgeblendet, laute Stellen werden nicht mehr verzerrt, und die Audioausgabe hat mehr Puffer gegen Aussetzer.

## 1.71 – 09.11.2026
- **Kein Crafting-Gitter mehr:** Die Werkbank öffnet beim Antippen gleich die Liste aller Rezepte, im Inventar führt der Knopf mit dem
  Buch zu den einfachen Rezepten. Die Liste zeigt, was man gerade herstellen kann; der Knopf unter der Liste zeigt alle Gegenstände (fehlende
  grau). Rechts stehen nur noch die Zutaten mit ihrer Menge nebeneinander und darunter, wie viel man davon hat (wie beim Sägetisch); die
  Mengen sind dieselben wie vorher. Auch das Handbuch zeigt die Zutaten so. Die Werkbank hat eine neue Oberseite ohne 3x3-Feld (Hammer und
  Winkel). Herstellen-Knopf und Seitenpfeile im Stil der anderen Menüs.
- **X-Ray** zeigt auch die unterirdischen Räume: Ziegel, Bretter, Möbel, Werkbank, Ofen, Truhen und Fackeln.
- **Noclip** ohne Flackern: Bei Noclip und X-Ray werden Höhlen und Gelände immer vollständig gezeichnet.
- **Fackeln in den Räumen leuchten** (die Welterzeugung trug sie bisher nicht als Lichtquelle ein).
- **Welteinstellung TAG/NACHT:** normal, immer Tag oder immer Nacht. Zurück auf NORMAL läuft die Zeit von dort weiter.
- **Lichtungen:** In neuen Welten haben die Wälder ab und zu kleine Lichtungen (zwei bis vier Bäume fehlen).
- **Polarlichter** in allen Biomen außer der Ascheöde; jede Nacht eine andere Spielart: grün, violett, blau, blaugrün, grün-violett oder
  grün-rosa, mit zwei bis vier Bändern in anderer Lage, Höhe und mit anderen Farbübergängen.
- **Amboss als zweite Werkbank:** Antippen öffnet seine Rezeptliste (wie an der Werkbank, mit Zutaten und Mengen, auch aus Truhen im
  Umkreis). Alle Werkzeuge, Schwerter und Rüstungen ab Diamant (Diamant, Obsidianit, Glasit, Frostium, Rubin, Azurit, Voltarit) entstehen
  nur noch hier, ebenso die Schattenteile, die jetzt als gewöhnliche Rezepte in der Liste stehen (sieben Rüstungsteile bzw. sechs
  Werkzeuge derselben Art). An der Werkbank gibt es Werkzeuge, Schwerter und Rüstung nur noch aus Holz, Stein und Eisen; bei ALLE stehen
  die Amboss-Sachen dort grau mit Amboss-Symbol am Knopf.
- **Holztüren in allen Holzarten:** drei Stämme derselben Holzart übereinander ergeben eine Tür in deren Farbe (Eiche, Rubin, Palme,
  Nadelholz, Azur, Gold). Die Holzart bleibt beim Öffnen und Abbauen erhalten.
- **Giftflasche** ohne Gitter: im Inventar auf ein Schwert ziehen vergiftet es (5 Ladungen).
- **Fehler behoben:** Teilen eines Stapels (Doppeltippen) vergaß bei Möbeln, Steinziegeltreppen und -stufen das Material.

## 1.70 – 09.11.2026
- **Unterirdische Räume:** etwa so selten wie die fliegenden Inseln, tief unter der Erde, mit einem Gang aus einer Höhle. Wände und Decke
  aus einer Ziegelart (alle Gesteinsziegel und die neuen Steinziegel), der Boden aus einer Holzart, alle Möbel aus einer anderen (für mehr
  Kontrast). Alles steht an den Wänden: Tisch mit Fackel und Stühlen daneben, Werkbank, Ofen, Truhe, manchmal Kommode, Bank oder Couch.
  Die Truhe enthält 1-3 Diamanten, 5-10 Eisenbarren, 3-5 Goldbarren, 5-15 Kohle, bis zu 5 Stoff, 1-3 Chitinverbände und mit je 10 %
  eine Bonus-Kette und einen Feuer-, Frost- oder Blitzkern, zufällig in der Truhe verteilt (auch aufgeteilt).
- **Steinziegel** aus 4 Stein (4 Stück), dazu Steinziegeltreppe und Steinziegelstufe; zwei Stufen ergeben wieder einen Steinziegel.
- **Welteinstellungen:** NOCLIP (durch Blöcke fliegen, Höhensteuerung wie im Ballon, kein Fall- und Ertrinkungsschaden) und X-RAY
  (alles außer den Erzen wird durchsichtig).
- **Weltenliste** mit quadratischem Bild vom letzten Moment je Welt.
- **Kommode** zwei Blöcke breit mit vier Schubladen, wie ihr Symbol.
- **Nadelholzblätter** so dicht wie die anderen Blätter, mit Nadelstrichen.
- **Quallen** schwimmen in allen Tiefen umher statt am Grund.
- **Fehler behoben:** Der Schlitz im Sägetisch liegt jetzt in jeder Richtung unter dem Blatt; das Zauntor schließt oben mit dem Zaun ab;
  Glasit, Glasit-Spitzhacke, -Axt und -Schaufel ließen sich seit 1.69 als Glasscheibe setzen.

## 1.69 – 08.11.2026
- **Schaden, Leben und Mana zehnfach:** Spieler und Tiere haben 200 statt 20 Leben, Mana 200 (10 je Sekunde zurück, 50 je Zauber),
  Schwerter, Zauber, Steinschleuder, Gift, Brand, Lava, Fallschaden und Ertrinken machen zehnmal so viel Schaden. Die Zahl der Treffer
  bleibt in beide Richtungen genau gleich, mit jeder Rüstung (auch nur einzelnen Teilen) und jedem Schwert. Alte Spielstände werden beim Laden umgerechnet (Leben, Mana, Tiere, Statistik).
- **Möbel und Sägetisch:** Der Sägetisch (oben 3 Eisenbarren, darunter 6 Bretter jeder Holzart, auch gemischt) hat einen eigenen Bildschirm
  ohne Crafting-Gitter: links alle Möbel in allen sechs Holzarten, rechts nur die Kosten und ein Haken zum Herstellen. Stuhl (3 Bretter +
  2 Stöcke), Hocker (2 + 2), Tisch mit vier Beinen (3 Bretter + 4 Stöcke), Kommode mit Schubladen (6 Bretter), Bank (4 Bretter + 2 Stöcke,
  zwei Blöcke breit) und Couch mit Stoffpolster (4 Bretter + 3 Stoff, zwei Blöcke breit), jeweils im Muster der Bretter. Das Sägeblatt
  steht gerade.
- **Sitzen:** Stuhl, Hocker, Bank oder Couch antippen; Bank und Couch haben links und rechts je einen Platz. Aufstehen mit dem Knopf über
  dem Sprung-Knopf (wie beim Ballon), am Controller mit A.
- **Fackeln** und Phantomfackeln kann man auf Tisch und Kommode stellen.
- **Glasscheiben** stehen am nahen Rand, in der Mitte oder am fernen Rand des Blocks (auf den Boden zielen: genau dort; auf eine Wand: an
  die Wand). Mehrere in einem Block: bis zu vier an den Rändern und dazu in der Mitte, als Ecke, T-Form oder Kreuz.
- **Erdöl:** kleine, seltene Teiche tief unter der Erde. Fließt wie Wasser, ist aber schwarz; man schwimmt langsamer darin und bekommt
  keine Luft.
- **Eimer** aus 5 Eisenbarren in U-Form: nimmt Quellen aus Wasser, Lava und Erdöl auf und gießt sie wieder aus. Ein
  Erdöleimer brennt im Ofen für 128 Stück, danach liegt der leere Eimer im Brennstoffplatz.
- **Unterirdische Seen:** 10 bis 20 Blöcke groß, bis 3 Blöcke tief, mit flacher Höhle darüber, in unregelmäßigen Formen (gedrehte Ovale
  mit welligem Rand, oft mit Ausbuchtung). Dort leben Quallen.
- **Polarlichter** wehen nachts über dem Winterwald am Nordhimmel.
- **Optionen > Grafik:** Regler 0-100 für die Transparenz der Oberfläche (Schnellleiste, Inventar, Knöpfe).
- Wieder **drei Welten** statt fünf, und wer eine Welt verlässt, landet wieder im **Hauptmenü**.
- Handbuch (Deutsch und Englisch) ergänzt: Möbel und Sägetisch, Sitzen, Eimer und Erdöl, unterirdische Seen, Polarlichter, Glasscheiben,
  alle neuen Gegenstände und die neuen Werte.

## 1.68 – 02.11.2026
- **Hauptmenü neu:** untereinander die Knöpfe WELTEN, OPTIONEN, STATISTIKEN, HANDBUCH und SPIEL VERLASSEN. Die Welten liegen jetzt auf
  einer eigenen Seite, mit **fünf statt drei** Plätzen. Beim Erstellen (und später übers Zahnrad) bekommt eine Welt einen **eigenen Namen**
  über die Bildschirmtastatur; ohne Namen heißt sie "Welt 1", "Welt 2" usw. Der Name steht in der Weltenauswahl und beim Laden.
- **Zurück-Pfeil** oben links auf jeder Seite unter dem Hauptmenü (Welten, Neue Welt/Einstellungen, Optionen, Statistiken, Handbuch); die
  bisherigen ZURÜCK-Knöpfe unten sind weg. Wer eine Welt verlässt, landet in der Weltenauswahl.
- **Optionen in drei Rubriken** (Reiter oben): ALLGEMEIN (Blickempfindlichkeit, Sprache, Koordinaten, Uhr, Auto-Springen, neu **Blick
  umkehren**), GRAFIK (Sichtweite, FPS-Limit, Helligkeit, Sichtfeld, FPS-Anzeige, Leistungsmodus, Texturdrehung) und SOUND.
  Unter SOUND neben Gesamtlautstärke und Musik eigene Regler für **Blöcke und Schritte, Tiere, Kampf und Zauber, Wasser und Umgebung,
  Einsammeln sowie Menüs und Knöpfe**.
- **Handbuch** (neu im Hauptmenü): Grundlagen (Steuerung, Abbauen, Herstellen, Ofen, Leben und Essen, Tag und Nacht, Tod und Grabstein,
  Rüstung und Sets, Amboss, Ketten, Mana und Zauberstäbe, Truhen und Sortieren, Recycler, Angeln, Ballon, Karte und Wegpunkte, fliegende
  Inseln, Wasser und Lava, Biome und Edelsteine, Pflanzen), alle Gegenstände (mit Rezept als Gitter, Werten und Wirkung), Blöcke mit
  besonderer Funktion und alle Erze sowie alle Tiere (Lebensraum, Verhalten, Beute, Leben). Deutsch und Englisch; jeder Gegenstand und jedes Tier hat einen
  Eintrag.
- **Wasser fließt wie Lava:** fällt nach unten, breitet sich auf festem Grund bis zu 3 Blöcke weit aus (alle 0,5 s ein Schritt) und weicht
  ohne Nachschub zurück; fließendes Wasser ist je Stufe niedriger. Trifft es auf Lava, entsteht Stein. Seen und Meere bleiben, wie sie sind,
  bis man daneben etwas verändert.
- **Neue Bilder:** Kohle und Glasit. Die Rüstung (Helm, Brustpanzer, Hose, Stiefel) im neuen Stil, aus der Eisenrüstung
  für alle neun Materialien in deren Farben umgefärbt. Alles 16 x 16 Pixel.
- **Zauberstäbe:** nur noch 1 Sekunde Pause statt 3.
- **Fehler behoben:** Voltariterz fehlte im Rezeptbuch (Modus "alle Rohstoffe"); jetzt ist es dort und lässt sich setzen. Nach erneutem
  Betreten einer Welt ließen sich keine Leuchtstäbe werfen (ebenso blieben Tierrufe eine Weile stumm). Geworfene Leuchtstäbe wurden im
  Modus "alle Rohstoffe" nicht verbraucht.

## 1.67 – 02.11.2026
- **Zauberstäbe:** Feuer-, Frost- und Blitzstab. Rezept: Kern oben, darunter zwei Stöcke. Jeder Treffer macht 7 Schaden
  und danach 3 Sekunden lang 1 Schaden je Sekunde. Der Feuerstab setzt das Ziel sichtbar in Brand, der Froststab verlangsamt es, der
  Blitzstab lähmt es (keine Bewegung, kein Angriff), jeweils 3 Sekunden. Feuer- und Frostkugel fliegen leuchtend geradeaus mit Schweif,
  der Blitz trifft sofort als flackernde Zickzack-Linie; alle reichen höchstens 16 Blöcke. Nach einem Schuss braucht ein Stab 3 Sekunden
  Pause (gelber Balken unter dem Platz in der Schnellleiste). Jeder Schuss kostet 5 Mana.
- **Kerne:** Feuerkern aus 9 Obsidianit, Frostkern aus 9 Frostium (Bild neu gezeichnet: Schneekristall), Blitzkern aus 9 Voltarit.
- **Manabalken:** blau, rechts über der Schnellleiste, im Stil des Lebensbalkens mit 20 Punkten; 1 Mana je Sekunde zurück. Die
  Rüstungsanzeige rückt darüber.
- **Voltarit:** neuer Edelstein nur auf den fliegenden Inseln, in kleinen Nestern, etwa dreimal so dicht wie die Edelsteine im Untergrund. Gelbe **Voltaritrüstung**, so stark wie die anderen
  Sonderrüstungen. Volles Set: **Gleiten** – in der Luft die Sprungtaste halten, dann segelt man langsam nach vorn und unten (6 Blöcke je
  Sekunde vorwärts, 2 abwärts, kein Fallschaden). Die Wirkung steht wie bei den anderen Rüstungen unter dem Namen.
- **Amboss** mit sieben Feldern: Für ein Schattenteil kommt ein Voltaritteil dazu; die Schattenrüstung kann damit auch gleiten.
  Schattenwerkzeuge brauchen weiter sechs Teile.
- **Blitzkette** (Garn über dem Blitzkern): **Doppelsprung**. Dafür gibt es einen vierten Kettenplatz im Inventar.
- **Leuchtstäbe**: drei Ektoplasma oder drei Quallengelee in einer Reihe (waagerecht, senkrecht oder schräg) ergeben
  16 Stück. Antippen wirft einen ein paar Meter weit; er bleibt am Boden liegen, leuchtet hellblau wie eine Phantomfackel und verschwindet
  nach 5 Minuten (auch über Speichern und Laden hinweg). Aufheben durch Abbauen.
- **Tag und Nacht:** ein ganzer Tag dauert 24 Minuten, eine Spielstunde eine Minute. Sonnenaufgang 06:00, Sonnenuntergang 22:00, die Nacht
  dazwischen (8 Minuten). Neue **Uhr** oben in der Mitte, in den Optionen ein- und ausschaltbar.
- **Optionen:** Regler für die **Blickempfindlichkeit**, Schalter für den **Leistungsmodus** (weniger Partikel, keine Wolken, keine
  Flächen zwischen benachbartem Laub – in Baumkronen etwa ein Viertel der Flächen). Die Schalter stehen jetzt in zwei Reihen.
- **Treppen für alle Gesteine:** neu Treppen aus Serpentinit, Gneis, Fluorit, Rhyolith, Limonit, Marmor und Blauschiefer (aus dem rohen
  Gestein) und die Sandsteintreppe. Holz- und Ziegeltreppen sowie alle Stufen gab es schon. Die bisherigen
  heißen jetzt eindeutig "...ziegeltreppe".
- **Wegpunkte auf der Karte:** Fähnchen-Knopf unten links setzt einen Wegpunkt am Fadenkreuz in der Kartenmitte und öffnet eine
  Bildschirmtastatur für den Namen. Antippen eines Wegpunkts: in der Welt an/aus, umbenennen, Farbe, löschen. Eingeschaltete Wegpunkte
  sieht man in der Welt durch Wände mit Name und Entfernung. **Dein Grabstein** erscheint so ebenfalls, aber nur, wenn beim Tod Sachen
  zurückgeblieben sind.
- **Rüstung sichtbar** am Spielermodell in der Außenansicht (in den Farben des Materials, das Gesicht bleibt frei).
- **Schadenszahlen** steigen über getroffenen Tieren auf.
- **Magnet:** Gegenstände bis 4,5 Blöcke Entfernung fliegen zum Spieler, wenn im Inventar Platz ist.
- **Sortieren** auch im Inventar (ohne Schnellleiste) und im Rucksack, mit demselben Knopf wie bei den Truhen.
- **Goldadler** hat jetzt 20 statt 16 Lebenspunkte.
- **Nachtrag (gleiche Version):**
  - **Fehler behoben: flackernde riesige Flächen und Dreiecke am Himmel** nach dem Zurückkehren in die App.
  - **Wolken wieder einfach:** eine einzige Schicht aus flachen, 4 Blöcke dicken Kästen statt der Stufenwolken. Das beseitigt das Ruckeln.
  - **Kartenknöpfe** im Stil der übrigen Bedienflächen (eckige Felder mit Nieten statt grauer Kreise). "Wegpunkt hinzufügen" zeigt eine
    gelbe Wegpunkt-Raute mit grünem Plus-Abzeichen.
  - **Zauberstäbe und Leuchtstab** werden wie Werkzeuge schräg in der Hand gehalten (Ich-Sicht und Außenansicht).
  - **Liegender Leuchtstab** kleiner (60 % der Blockbreite, mittig).
  - **Voltaritwerkzeuge:** Spitzhacke, Axt, Schaufel und Schwert (Muster wie bei Azurit, Werte wie die anderen Sonderwerkzeuge, Schwert
    10 Schaden). Für Schattenwerkzeuge am Amboss werden sie nicht gebraucht.
  - **Doppeltipp auf Rüstung oder eine Kette** (Inventar, Schnellleiste, Rucksack) zieht sie an; was dort schon getragen wird, tauscht den
    Platz. Ketten kommen in den ersten freien Kettenplatz, sonst wird die erste getauscht.
  - **Truhe:** neben dem Sortierknopf für die Truhe jetzt auch einer für das eigene Inventar (ebenso im Rucksack).
  - **Optionen:** neuer Schalter **Texturdrehung** (Vorgabe an). Aus: Stein, Erde, Sand, Erze usw. werden nicht mehr zufällig gedreht und
    gespiegelt. Die Schalter stehen in zwei Reihen zu je vier.
  - **Zaubergeräusche:** Neue Aufnahmen für Feuer-, Frost- und Blitzstab.

## 1.66 – 01.11.2026
- **Fehler behoben: riesige, sich drehende Flächen mit Tier-Texturen** auf manchen Geräten (man sah nichts mehr). Tiere werden wieder
  zuverlässig auf allen Grafikchips dargestellt.
- **Fehler: Sonne und Mond vor den Blöcken.** Seit der gebündelten Oberfläche (1.65) wurden Sterne, Sonne und Mond erst nach der Welt
  gezeichnet. Der Himmel wird jetzt sofort gezeichnet; das Bündel setzt beim Zeichnen sein Programm und seinen Zustand selbst.
- **Neue Sonne und neuer Mond** (16 x 16), beide gleich groß am Himmel.
- **Kletterkrallen:** Lederhandschuhe mit Stahlkrallen (Textur, 16 x 16). Rezept: oben 3 Eisenbarren, darunter
  3 Leder. Sind sie in der Schnellleiste ausgewählt, klettert man an jeder festen Wand wie an einer Leiter (Springen halten oder nach
  vorn drücken = hoch, loslassen = langsam hinunterrutschen, kein Fallschaden beim Klettern).
- **Statistiken:** neu "Mit dem Ballon geflogen" (waagerechte Strecke) und "Geklettert" (Höhe an Leitern und mit Krallen). Schaden und
  Tode stehen jetzt rechts über den Tieren; die Zeilen passen sich der Höhe an.
- **Leistung:** Gespeichert wird im Hintergrund, ohne Ruckeln. Ferne, ruhige Tiere brauchen weniger Rechenzeit, Gebiete in Blickrichtung
  laden zuerst, die Welt entsteht schneller, und unberührte Gegenden kosten fast keine Rechenzeit mehr.
- **Karte:** Neu erkundete Gebiete erscheinen sofort, wenn die Karte offen ist.
- **Weniger Berge, mehr Ebenen** (neue Welten, Geländestand 4): Berggebiete berühren etwa 23 statt 33 % der Fläche, und um sie herum liegt ein
  Band, in dem das Gelände zur Ebene geglättet wird. Bestehende Welten behalten ihr Gelände.

## 1.65 – 01.11.2026
- **Kein Ruckeln mehr beim Setzen und Abbauen:** Nur der betroffene Teil der Welt wird neu aufgebaut, und das im Hintergrund.
- **Leistung:** Bedienoberfläche, Gelände und Tiere werden mit deutlich weniger Aufwand gezeichnet.
- **Heißluftballon** taucht nicht mehr ins Wasser (auch Lava): er setzt auf der Wasseroberfläche auf. Ein Ballon, der schon im
  Wasser steckt, wird auf die Oberfläche gehoben.
- **Sanftere Gewässerböden** (neue Welten, Geländestand 3): Unter dem Meeresspiegel wirkt die Berg-Zerklüftung nicht mehr (keine
  Steilwände und tiefen Schächte unter Wasser), und Gewässer werden weniger stark vertieft (kleine Gewässer bleiben flach).
  Stufen von 3 Blöcken und mehr am Gewässergrund: etwa 3 % statt 7-10 %; keine Löcher tiefer als 18 Blöcke mehr.

## 1.64 – 01.11.2026
- **Sichtweite bis 32 Chunks** (vorher 16). Alle Chunks werden voll gezeichnet; große Sichtweiten brauchen entsprechend Leistung und
  Speicher. (Vereinfachte ferne Chunks waren kurz eingebaut, sind aber wieder entfernt.)
- **Bessere Leistung:** Was von der Kamera aus nicht zu sehen ist, etwa Höhlen hinter Fels, wird nicht mehr gezeichnet.
- **Optionen:** neuer Regler **Sichtfeld** (60-120 Grad, Vorgabe 70) und neuer Schalter **FPS-Anzeige** (standardmäßig aus; zeigt
  oben in der Mitte die Bilder pro Sekunde, grün ab 50). Die Regler sind dafür etwas kompakter.
- **Ziegel:** Alle sieben Ziegelsorten haben jetzt Struktur: jeder Ziegel zeigt einen anderen Ausschnitt des Gesteins, oben und links
  eine helle, unten und rechts eine dunkle Kante, leicht unterschiedliche Helligkeit je Ziegel. Fluoritziegel sehen wieder aus wie das
  Fluoritgestein (violett und mintgrün gesprenkelt). Gneis bleibt hell, Blauschiefer blau. Die Ziegelstruktur ist dieselbe.
- **Tierstimmen** nur noch in der Nähe (bis 14 statt 28 Blöcke); der Höhenunterschied zählt doppelt, sodass man Gruftschreiter
  tief unter der Erde an der Oberfläche nicht mehr hört.
- **Flüsse** (nur neue Welten): doppelt so breit, mit breiterem, flacherem Tal, und deutlich verschnörkelter (stärkere Bögen und
  eine dritte, feine Verzerrung für Schlingen).
- **Quallen leuchten** wie Geister hellblau in ihre Umgebung (bis zu 8 Lichter von Geistern und Quallen gleichzeitig).
- **Fehler behoben:** Seit 1.63 entstanden beim Erkunden auch in älteren Welten Berge. Ältere Welten behalten jetzt ihr ursprüngliches
  Gelände, neue Welten bekommen das neueste.

## 1.63 – 01.11.2026
- **Berge (neu, nur in neuen Welten):** Etwa ein Fünftel der Landschaft sind jetzt Berggebiete mit zerklüfteten Klötzchen-Bergen: steile Felswände mit freiliegendem Stein und Erdflecken, Überhänge, Felsbögen, Schluchten und
  vereinzelte schwebende Brocken – jedes Mal zufällig anders, bewusst nicht realistisch. Ein eigenes, großräumiges Rauschen
  bestimmt, wo Berge liegen (weicher Übergang zum flachen Land). Gipfel
  bleiben unter den fliegenden Inseln (ab y = 96 werden sie heruntergedrückt). Flüsse schneiden Schluchten hinein.
  Welten aus älteren Versionen behalten ihr Gelände (sonst entstünden an bebauten Stellen Kanten).
- **Quallengelee (neu):** Quallen lassen beim Tod 1-3 Quallengelee fallen (Symbol, 16x16).
- **Geleeblock (neu):** 9 Quallengelee im 3x3-Gitter (Werkbank). Halbdurchsichtig (Textur, 16x16), aneinander
  liegende Geleeblöcke verschmelzen. Landet man darauf, gibt es keinen Fallschaden: man federt wie von Gummi zurück, jeder
  Hüpfer etwa ein Drittel so hoch wie der vorige (aus 15 Blöcken: gut 5, knapp 2, gut ½ Block), danach steht man normal.
- **Schwimmgeräusch:** Eine neue Aufnahme ersetzt das alte Plätschern. Sie läuft als nahtlose Schleife, solange man sich im Wasser
  bewegt, und blendet weich ein und aus (im Menü stumm). Der Platsch beim Hineinspringen bleibt.
- **Quallen leichter zu finden:** Als See oder Fluss gilt jetzt Wasser, das in mindestens 5 von 8 Richtungen binnen 64 Blöcken
  Ufer hat (1.62: 6 von 8 binnen 32 – das schloss die meisten Seen aus); 2 Blöcke Tiefe reichen. Alle 5 s bis zu 24 Versuche
  (vorher 8 s, 12), bis zu 8 Quallen in der Nähe.
- **Goldadler** fliegen nur noch Inseln in der Nähe des Spielers an (weiter weg blieben sie in der Luft stehen, weil dort nichts
  mehr bewegt wird).
- **Wildgras** steht jetzt auf dem Boden: Vier der zwölf Formen hatten unten eine leere Pixelreihe und schwebten.
- **Ziegel:** Gneisziegel deutlich heller, Blauschieferziegel kräftig blau, Fluoritziegel bunt wie das Gestein (jeder Ziegel
  violett, mintgrün, türkis oder flieder). Die Ziegelstruktur ist dieselbe.

## 1.62 – 01.11.2026
- **Qualle (neu)**: Schirm, der sich beim Schwimmstoß zusammenzieht, darunter wehende Tentakel, leuchtet leicht.
  Erscheint nur in Seen und Flüssen (mindestens 3 Blöcke tief; offenes Meer zählt nicht: in mindestens 6 von 8 Richtungen muss binnen
  32 Blöcken Ufer liegen), 1-3 zusammen, höchstens 6 in der Nähe. Treibt langsam (etwa ein Stoß alle 2,4 s), bleibt immer im Wasser,
  greift nie an und wehrt sich nicht. 20 HP wie die anderen Tiere, lässt (noch) nichts fallen. In der Statistik als "Qualle".
- **Tierstimmen (neu)**: Goldadler, Rubinfuchs (auch der Azurluchs), Wildschwein und Gruftschreiter rufen alle
  paar Sekunden (zufällig einer von 3 Rufen) und haben ein eigenes Todesgeräusch. Leiser mit der Entfernung (bis 28 Blöcke),
  nie mehrere Rufe übereinander.
- **Blut:** Ein Treffer auf ein Tier oder einen Gegner lässt kleine rote Pixelpartikel spritzen (nicht beim Geist und bei der Qualle).
- **Wildgras (neu):** wächst zufällig als gekreuzte Flächen auf allen Grasarten (Gras, Rubin-, Azur- und gelbes Gras) und hat deren
  Farbe (12 Formen). Die Auswahlbox ist nur so groß wie das Gras. Abbauen gibt zu 50 % **Wildgrassamen** (eine Sorte);
  gesät auf eine beliebige Grasart wächst Wildgras in deren Farbe. Wird der Block darunter abgebaut, fällt das Wildgras mit ab;
  ein gesetzter Block ersetzt es.
- **Werkbank holt sich Zutaten aus Truhen:** An der Werkbank zählen alle Truhen (auch Phantomtruhen) im Umkreis von 16 Blöcken mit.
  Das Rezeptbuch zeigt Rezepte als baubar und nimmt fehlende Zutaten aus diesen Truhen (zuerst aus dem Inventar).
- **Karte: letzter Tod.** Wo man zuletzt gestorben ist, zeigt die Karte ein Grabstein-Symbol mit "LETZTER TOD" – nur das letzte
  Grab und nur, solange es noch steht (leer geräumt verschwindet der Punkt). Gespeichert im Zusatzblock FCXI.
- **Perspektive:** Der Knopf im Inventar schaltet jetzt in drei Stufen: Ich-Sicht -> von hinten -> von vorn (Blick ins Gesicht der
  Figur) -> Ich-Sicht. Das Symbol zeigt Auge, Figur bzw. Gesicht.
- **Heißluftballon:** Die Höhensteuerung ist so durchsichtig wie der Sprungknopf; der Aussteigeknopf hat jetzt denselben Stil
  (Pixelrahmen, gleich durchsichtig) und sitzt direkt über der Steuerung.
- **Grundgestein:** nur noch eine flache Schicht ganz unten (y = 0); darüber normaler Untergrund.
- **Bäume:** Die Äste in manchen Kronen waren Holzstämme neben dem Stamm, die nach dem Fällen mit Blättern in der Luft blieben.
  Sie sind jetzt Blätter (Blätter bleiben bis 8 Blöcke vom Stamm erhalten).
- **Goldadler:** bleibt nicht mehr unter Baumkronen hängen (weicht seitlich, nach unten oder zurück aus) und landet auch, wenn
  Äste neben dem Landeplatz das letzte Stück Sinkflug behindern; Wildgras am Landeplatz stört nicht.
- **Neue Ziegeltexturen** für die 7 Spezialgesteine (Serpentinit, Gneis, Fluorit, Rhyolith, Limonit, Marmor, Blauschiefer): dieselbe
  Ziegelstruktur, jeweils in der Farbe des Gesteins.

## 1.61 – 26.10.2026
- **Neuer Name: Delvehollow.** Durch den neuen Namen ist 1.61 für Android eine neue App: Sie installiert sich neben der alten Version und
  beginnt ohne die alten Welten (die alte App kann deinstalliert werden).
- **Goldadler (neu)**: goldgelbes Gefieder, helle Brust, dunkler Hakenschnabel, große Flügel (einfache, grobe
  Texturen mit 8x8 Pixeln je Fläche; jeder Flügel ist ein durchgehendes Stück ohne Fransen). Er lebt auf den
  fliegenden Inseln (bis zu 3 in der Nähe, nie mehr als Inseln da sind): sitzt 8-22 s auf dem Gras oder einer Baumkrone, fliegt
  dann langsam (4 Blöcke/s) in Reiseflughöhe über den Inseln zu einer anderen Insel in der Nähe und landet dort. Im Flug schlägt
  er mit den Flügeln und gleitet zwischendurch. Er greift nur an, wenn man ihn angreift: dann verfolgt er den Spieler und hackt
  alle 1,5 s für 2 HP zu (30 s lang, im friedlichen Modus nie). 8 HP. Besiegt lässt er zu 50 % eine **Feder** fallen.
  In der Statistik als "Goldadler".
- **Federkette (neu):** Garn und 3 Federn, beliebig im 2x2- oder 3x3-Gitter. Getragen gibt es keinen Fallschaden.
  Dafür hat das Inventar einen **dritten Kettenplatz** (neben den beiden anderen, der Rucksack rückt eins nach rechts).
- **Steinschleuder (neu)**: oben Garn, Leder, Garn; Mitte links und rechts je ein Stock; unten in der Mitte ein Stock. Mit ihr in der Hand
  schießt Antippen einen **kleinen Stein** (1 Bruchstein = 9 kleine Steine) mit 26 Blöcken/s; er fällt im Flug leicht ab
  (nach 13 Blöcken etwa 0,9 Blöcke tiefer). Treffer: 2 HP, Pause zwischen zwei Schüssen 1 s. Die Steine kommen aus Hotbar,
  Inventar oder Rucksack. Ein Stein, der einen Block trifft, zerbröselt.
- **Stoff (neu):** 4 Garn im Quadrat. **Heißluftballon (neu)**: unten 3 Bretter (jede Holzsorte), in der Mitte
  eine Fackel, der Rest Stoff. Als Gegenstand im Inventar; antippen setzt ihn auf den angetippten Block, wenn ringsum genug Platz
  ist (Korb 1,5 Blöcke breit, Hülle 3 Blöcke breit, gut 5 Blöcke hoch). Den Ballon antippen: Man steigt in den Korb. Dann bewegt
  der Joystick den Ballon (5 Blöcke/s, in Blickrichtung), und statt des Sprung-Knopfs erscheint die **Höhensteuerung**:
  obere Hälfte gedrückt halten = steigen, untere = sinken (3 Blöcke/s); die gedrückte Hälfte leuchtet. Losgelassen hält der
  Ballon seine Höhe. Er stößt an Blöcke und kommt nicht über die Baugrenze. Aussteigen: im Korb nach unten auf den Boden oder die
  Wand tippen, man steht dann neben dem Korb. Abbauen: gedrückt halten (1 s), der Ballon kommt ins Inventar. Ballons und der Platz
  im Korb werden gespeichert. Am Controller: A steigen, X sinken. Solange man im Ballon sitzt, gibt es über der Höhensteuerung
  einen **Aussteigen-Knopf** im Stil des Inventar-Knopfs (Figur, die aus dem Korb steigt). Der Ballon ist schlicht gehalten: ohne
  Sandsäcke und ohne Laterne.
- **Stapel bis 128** (vorher 64), auch beim Herstellen und Sortieren.
- **Spielermodell (neu)** mit eigener Textur für jede Seite von Kopf, Rumpf, Armen und Beinen:
  hellbraune Haare, schwarzer Mantel mit Riemen, schwarze Hose und Stiefel; schmale Arme (3 Pixel), 1,8 Blöcke hoch.
  In der Ich-Sicht ist der rechte Arm zu sehen. **Werkzeuge** (Spitzhacke, Axt, Schaufel, Schwert, Angel) hält er wie die Figur in der
  Außenperspektive: der Griff liegt im rechten Winkel in der Faust, Kopf bzw. Klinge zeigen nach vorn. Ein Schlag holt kurz nach oben
  aus und schlägt dann nach vorn unten durch (um die Schulter, leicht zur Bildmitte). Mit leerer Hand derselbe Arm; Blöcke und andere
  Gegenstände bleiben, wo sie waren, mit dem Arm darunter. Auch die **Steinschleuder** hält der Arm jetzt genau wie ein Werkzeug
  (Griff in der Faust, Gabel nach oben). Der Arm sitzt tiefer (auch unter Blöcken), die Werkzeuge sind gut 10 % größer, und die **Angel** ist am
  Stiel gedreht, so dass die Schnur nach unten hängt.
- **Außenperspektive (neu):** Der Knopf links neben dem Inventar-Knopf (Auge; nur bei geöffnetem Inventar sichtbar und wählbar) schaltet die Kamera hinter den Spieler (bis 4 Blöcke,
  nie in eine Wand hinein); dann sieht man die ganze Figur, die beim Laufen Arme und Beine schwingt und mit dem Blick nickt.
  Sie hält den gewählten Gegenstand in der rechten Hand (Werkzeuge und Schwerter nach vorn oben, Blöcke klein vor der Faust,
  andere Gegenstände aufrecht), der Arm ist dabei leicht angehoben und schlägt beim Abbauen und Angreifen mit.
  Noch einmal drücken: zurück in die Ich-Sicht (das Symbol zeigt dann eine Figur).
- **Bernsteinkette:** 20 % schneller laufen (vorher 10 %).
- **Koordinaten** sind jetzt standardmäßig aus (auch wenn sie vorher an waren); in den Optionen lassen sie sich wieder einschalten.
- **Federkette:** neues Symbol, die Feder ist jetzt groß und deutlich zu sehen.
- **HP statt Herzen:** Die Statistik zeigt Schaden in HP.
- **Neue Glastextur** (Metallrahmen, Lichtreflexe in zwei Ecken); verbundene Glasblöcke und Scheiben nutzen sie mit.
- **Sonne und Mond stehen fest am Himmel:** Bisher waren sie unendlich weit weg und machten jede Bewegung mit (beim Springen
  wanderten sie mit nach oben). Jetzt ziehen sie auf einem Bogen von 250 Blöcken Halbmesser um einen Punkt in fester Höhe langsam
  von Aufgang bis Untergang über den Spieler. Springt oder fliegt man nach oben, bleiben sie stehen und rutschen im Bild ein wenig nach unten.
- **Statistik-Korrektur:** Gezählt wird "abgebaut" nur, wenn wirklich ein Block abgebaut wurde. Ein kurzes Tippen zum Setzen konnte
  aber als Halten (= Abbauen) gelten, wenn das Spiel gerade ein langes Bild hatte (nach dem Setzen wird der Chunk sofort neu gebaut).
  Halten zählt jetzt erst, wenn der Finger mindestens drei Bilder lang liegt.

## 1.60 – 20.10.2026
- **Fliegende Inseln (neu).** Über allen Biomen schweben ab und zu Inseln (in gut jeder dritten Zelle von 112x112 Blöcken
  eine), so hoch, dass die höchste Baumkrone gerade noch unter die Baugrenze passt (Gras auf y = 112-113). Jede Insel hat
  ihre eigene Form (unregelmäßiger Rand, etwas länglich, 6-12 Blöcke Radius) und läuft nach unten zapfenartig zu: oben gelbes
  Gras, darunter Erde, dann Stein mit etwas Kohle. Auf vielen liegt ein kleiner Teich. Auf den Inseln wachsen Goldbäume.
- **Gelbes Gras (neu):** wächst auf den Inseln; abgebaut fallen mit 20 % gelbe Grassamen (wie bei den anderen Grassorten),
  die man auf Erde säen kann und die sich ausbreiten.
- **Goldholz (neu):** Goldholzstamm (dunkle Rinde, innen gelbes Holz), Goldblätter, Goldbretter (4 aus einem Stamm),
  Goldholztreppe, Goldholzstufe, Gold-Setzling (aus den Blättern; wächst mit denselben Kronenformen wie die anderen Bäume).
- **Einheitlicher Boden:** Erdblock, der Erdteil aller Grasseiten und der verbrannten Erde und alle Unterseiten sind dieselbe
  Erde. Normales Gras, Rubingras, Azurgras, gelbes Gras und verbrannte Erde haben dasselbe Muster, nur ihre eigene Farbe.
- **Glasblöcke verbinden sich** wie Glasscheiben: der Metallrahmen läuft nur am Außenrand einer Glasfläche.
- **Wasser und Lava sind gar nicht mehr anwählbar**, auch die Oberfläche nicht: Blöcke lassen sich nicht mehr auf Wasser setzen.
- **Glasscheiben:** neues Rezept 4 Glas im Quadrat ergeben 8 Scheiben (geht auch im Inventar). Das Rezept mit Eisen entfällt.
- **Statistiken (neu):** Knopf STATISTIKEN zwischen OPTIONEN und SPIEL VERLASSEN, Hintergrund wie im Hauptmenü. Spielzeit, abgebaute und gesetzte Blöcke, meistgenutzter
  Block, gelaufene und geschwommene Strecke, Sprünge, hergestellte Gegenstände, geangelte Fische, gegessene Mahlzeiten,
  erhaltener und ausgeteilter Schaden, Tode und besiegte Mobs (gesamt und je Art). Über alle Welten zusammen, gespeichert in
  stats.dat.
- **Lebensbalken:** ein roter Balken ersetzt die 10 Herzen (20 Stufen: 0 bis 10 in Schritten von 0,5). Das Leben selbst
  funktioniert wie bisher.
- **Ketten zeigen ihre Wirkung** unter dem Namen (wie Rüstungen): Bernsteinkette „10 PROZENT SCHNELLER“, Kreuzkette
  „ERMOEGLICHT AUF WASSER LAUFEN“.

## 1.59 – 19.10.2026
- **Zaun und Zauntor (neu).** Texturen (geflochtenes Holz, Pfosten mit Moos, Pfostenkopf mit Jahresringen).
  Zäune verbinden sich von selbst mit Nachbarzäunen, Toren und festen Blöcken und gehen um die Ecke. Das Tor öffnet und
  schließt durch Anklicken und schwingt vom Spieler weg auf; offen kann man hindurchgehen. Spieler können über Zaun und
  geschlossenes Tor springen (1 Block hoch), Tiere nicht. Rezepte: 9 Stöcke ergeben 3 Zäune; Zauntor aus Stock, Brett,
  Stock in zwei Reihen (an der Werkbank).
- **Glasscheiben (neu)** mit Metallrahmen. Benachbarte Scheiben (auch übereinander) verschmelzen zu einem
  Fenster, der Rahmen läuft nur am Außenrand. Scheiben verbinden sich mit Scheiben, Glas und festen Blöcken, auch um Ecken.
  Rezept: 4 Eisenbarren in den Ecken, die übrigen 5 Felder Glas ergeben 9 Scheiben. Abgebaut fällt die Scheibe heraus.
- **Glasblock** mit der neuen 16x16-Textur (Rahmen) auf allen Seiten.
- **Verbrannte Erde:** neue Textur; der Erdteil der Seite ist pixelgenau der Erdteil der Grasseiten, die
  Unterseite ist Erde.
- **Block in der Hand** sitzt jetzt so weit rechts wie die Werkzeuge (vorher auf breiten Bildschirmen zu weit links).
- **Wasser:** Wasser unter der Oberfläche ist nicht mehr anwählbar (kein Auswahlrahmen), Blöcke lassen sich dort nicht mehr
  schwebend setzen, nur an den Grund oder an andere Blöcke. Die Wasseroberfläche bleibt anwählbar.
- **Unter Wasser gibt es kein Gras und keine verbrannte Erde mehr:** der Weltgenerator legt dort Erde, und im Spiel wird
  überflutetes Gras bzw. überflutete verbrannte Erde nach kurzer Zeit zu Erde.
- **Flachere Ufer:** Am Übergang vom Land ins Wasser ist das Wasser jetzt etwa zwei Blöcke breit nur 1 Block tief, dann 2,
  dann 3, erst danach die volle Tiefe (Meere, Seen und Flüsse). Aufgefüllt wird mit Sand neben Sandstränden, sonst mit dem
  Boden des Gewässers. Bereits veränderte Chunks bleiben, wie sie sind.
- Die Werkbank bleibt bei 4 Brettern (9 Bretter würden ins 2x2-Feld des Inventars nicht passen).

## 1.58 – 19.10.2026
- **Weltgenerator wieder wie in 1.55 (Perlin-Rauschen).** OpenSimplex2, die Gebirgszüge mit Schneegipfeln (1.56) und die
  breiteren Flüsse (1.57) sind entfernt; Gelände, Flüsse, Biome und ihre Anteile entsprechen wieder 1.55. Behalten wurde nur
  die Korrektur der Spiralkrone (Laub direkt über dem Stamm), weil sie die Baumform betrifft. Alle übrigen Änderungen aus 1.56
  und 1.57 (Karte, liegende Stämme, Amboss, Recycler, Licht usw.) bleiben.
- **Verbrannte Erde ersetzt den Ascheblock.** Neue Texturen: Oberseite und vier gleiche Seiten, die Unterseite sieht aus wie
  Erde. Auf den Seiten ist nur der Rand grau, der Erdteil ist genau der Erdteil der Grasseite
  (kein sichtbarer Schnitt zu Grasblöcken). Im Aschebiom liegt verbrannte Erde nur noch oben, darunter normale Erde (auch in den Aschesäulen und an den
  aufgefüllten Seeufern). Wird verbrannte Erde zugedeckt, wird sie wie Gras nach kurzer Zeit zu Erde. Bestehende Welten
  behalten ihre Blöcke (gleiche ID), sie sehen jetzt wie verbrannte Erde aus; bereits erzeugte Chunks werden nicht neu erzeugt. Abbauen ergibt Erde und mit 20 % (wie Grassamen
  bei Grasblöcken) zusätzlich **Asche**.
- **Asche (neues Item, eigene Textur):** wie Grassamen auf Erde pflanzbar und macht daraus verbrannte Erde, breitet sich aber
  nicht aus. Mit Asche in der Hand kann man jeden Grasblock (normal, Rubin, Azur) anklicken und in verbrannte Erde verwandeln.
- **Fehler behoben:** Bei offener Karte ließ sich der MENÜ-Knopf oben links nicht drücken.
- **Rezeptbuch:** Werkzeuge, Schwerter und Rüstungen sind nach Material geordnet (Holz, Stein, Eisen, … Diamant, …), je Material
  erst Werkzeuge, dann Schwert, dann Rüstung.
- **Truhen: Sortierknopf** unter den Pfeilen. Fasst gleiche Stapel zusammen und ordnet den Inhalt in der Reihenfolge des
  Rezeptbuchs (gilt auch für die Phantomtruhe).

## 1.57 – 19.10.2026
- **Fehler behoben: unruhiges Gelände mit vielen 2 Blöcke hohen Stufen (seit 1.56).** Ursache: OpenSimplex2 hat bei gleichen
  Koordinaten deutlich feinere Formen als das vorherige Perlin-Rauschen (etwa 1,7-mal so fein). Das Gelände wurde dadurch unruhig und an Hängen stufig. Jetzt werden die Koordinaten gestreckt (3D um
  0,61, 2D um 0,58), sodass die Formgröße wieder der von 1.55 entspricht. 2 und mehr Blöcke hohe
  Stufen sind wieder so selten wie vor 1.56; der Meeresanteil ist neu abgestimmt (26 %), die Biomanteile bleiben 20/20/12 %.
- **Breitere Flüsse mit sanften Ufern:** Das Flussprofil wird jetzt in Blöcken berechnet statt in Einheiten des Fluss-Rauschens
  (das sich je nach Ort bis zu viermal so schnell ändert, darum waren manche Flüsse schmal und von Steilhängen eingefasst).
  Das Bett ist etwa 14 Blöcke breit (vorher oft 6-10), am Rand flaches Wasser und ein Ufer auf Wasserhöhe, danach steigt der
  Hang gleichmäßig an (1 Block je 1,6 Blöcke), egal wie hoch das Gelände daneben ist.
- Die Gebirgszüge aus 1.56 bleiben; durch das ruhigere Gelände sind ihre Hänge jetzt ebenfalls gleichmäßiger.
- Wie in 1.56 gilt das für neue Welten und in alten Welten für alle Chunks, die noch nicht verändert wurden. Chunks, die mit
  1.56 schon gespeichert wurden (weil dort etwas verändert wurde), bleiben, wie sie sind; an ihrem Rand kann es Kanten geben.

## 1.56 – 19.10.2026
- **Weltgenerator mit OpenSimplex2:** Alle Rauschen des Generators (Gelände, Oberfläche, Klima, Biome, Flüsse) beruhen jetzt auf
  OpenSimplex2 statt auf Perlin- bzw. dem alten Simplex-Rauschen. Weniger Rasterstruktur, weichere Formen. Die Werte sind so skaliert, dass Höhen, Meeresanteil (etwa 26 %)
  und die Schwellen des Generators passen; die Biomanteile sind neu abgestimmt (Wald und Savanne je 20 %, die
  anderen fünf je 12 %). Die Welt entsteht etwa ein Drittel schneller. Gilt für neue Welten und in alten Welten für alle
  Chunks, die noch nicht verändert wurden (an der Grenze zu veränderten Chunks kann es Kanten geben).
- **Gebirgszüge:** Ein eigenes, großräumiges Grat-Rauschen hebt das Land entlang langer Bergketten an (bis etwa 30 Blöcke,
  dazu einzelne Gipfel und Sättel). Eine noch gröbere Maske entscheidet, wo es überhaupt Gebirge gibt, so entstehen einzelne
  Ketten quer durch alle Biome statt eines Netzes (etwa 13 % der Fläche liegt im Einflussbereich). Gipfel erreichen 100 bis gut
  115 Blöcke (vorher waren über 95 selten); oberhalb von etwa 100 liegt Schnee, an steilen Hängen ab 90 nackter Fels. Die Form
  der Hügel bleibt erhalten (die Landspalten werden als Ganzes angehoben), Meer und Seen bleiben, an der Küste läuft die
  Anhebung aus. Flüsse schneiden tiefe Schluchten durch die Ketten. Biomanteile und Meeresanteil ändern sich dadurch nicht.
- **Holzstämme seitlich setzen:** Ein Stamm liegt quer zur angetippten Seite (Achse im Blockzustand); die Rinde läuft entlang des
  Stamms, die Jahresringe sind an den Enden. Alle fünf Holzarten.
- **Laub über dem Stamm:** Bei der Spiralkrone (in Wald, Rubinwald und Azurwald) war der oberste Stamm oben offen. Bei
  allen Kronenformen, Fichten und Palmen ist er jetzt bedeckt (bereits gewachsene Bäume bleiben, wie sie sind).
- **Bretter je Holzart:** Normale Bretter gibt es nur noch aus normalen Stämmen; aus Rubin-, Palmen-, Nadel- und Azurholz nur die
  passenden Bretter. Das Rezeptbuch hatte bisher jede Holzart für das Bretter-Rezept genommen; ebenso behalten Stufen ihre
  Holzart. Alles andere aus Holz (Stöcke, Werkbank, Truhe...) geht weiterhin mit jeder Holzart.
- **Höhlen dunkler als die Nacht:** Neues Lichtmodell: Grundlicht (wie ganz ohne Himmel) plus Himmelsanteil darüber, und nur der
  Himmelsanteil wird nachts dunkel. Vorher waren Höhlen nahe am Eingang nachts heller als draußen. Jetzt ist es nachts draußen
  etwas heller (bläulich) als in jeder Höhle, auch am Eingang.
- **Karte:** Neuer Knopf KARTE links unter MENU im Inventar. Zeigt alles Erkundete von oben (Norden oben, nicht gedreht,
  rechteckig, etwa so groß wie das Inventar): Biome in den Farben ihrer Blöcke, Höhen schattiert, Wasser nach Tiefe, Gebautes
  (Bretter, Ziegel, Glas, Bruchstein, Truhen...) mit dunklem Rand. Startpunkt (rot), Respawnkerne (hellblau) und der Spieler
  (Pfeil in Blickrichtung) sind markiert; liegen sie außerhalb, stehen sie am Rand. Verschieben mit einem Finger, Zoomen mit
  zwei Fingern oder + und -, ein Knopf springt zum Spieler, der Pfeil oben links führt zurück ins Inventar. Mit Controller:
  Select öffnet, Stick verschiebt, LB/RB zoomen, X zum Spieler, B zurück. Die Karte wird im Spielstand gespeichert (je
  erkundetem Chunk etwa 280 Byte).
- **Recycler:** Die Rückgabe richtet sich nach der Abnutzung (das war schon so, aber abgerundet: fast neue Teile verloren Zutaten).
  Jetzt gerundet: Diamantspitzhacke neu oder kaum benutzt 3 Diamanten, halb verbraucht 2, fast kaputt 0. Kohleverbrauch gleich.
- **Amboss mit sechs Feldern:** Schattenteile brauchen jetzt zusätzlich das Diamantteil (Rüstung, Spitzhacke, Axt, Schaufel,
  Schwert): Diamant + Obsidianit + Glasit + Frostium + Rubin + Azurit.
- **Sonderwirkung im Namen:** Hält man im Inventar ein Rüstungsteil aus einem Edelstein, steht unter seinem Namen die Wirkung des vollen
  Sets (Obsidianit: immun gegen Lava und Feuer, Glasit: 30 Prozent schneller, Frostium: kein Fallschaden, Rubin: Gegner und Tiere
  können nicht schaden, Azurit: unter Wasser atmen, Schatten: unzerstörbar und alle Wirkungen).

## 1.55 – 18.10.2026
- **Truhen:** Die Pfeile oben rechts (alles hinein / alles heraus) gibt es jetzt auch bei geöffneter Truhe und Phantomtruhe:
  Sie räumen den Rucksackteil des Inventars in die Truhe bzw. aus der Truhe zurück.
- **Phantomfackel in der linken Hand:** leuchtet wie die Fackel um den Spieler, nur hellblau.
- **Licht:** Höhlen sind dunkler (Grundlicht ohne Himmel 0,17 statt 0,26), Nächte draußen etwas heller, damit eine Höhle
  nachts nicht heller ist als draußen. Tiere und Splitter in Höhlen sind ebenfalls dunkler.
- **Helligkeitsregler** in den Einstellungen (0–100, Standard 50), wird in options.cfg gespeichert.
- **Tag und Nacht:** Der Himmel hat jetzt einen Verlauf (Horizont heller, oben kräftiger blau) und kräftiges Morgen- und
  Abendrot: Um die tief stehende Sonne leuchtet der Himmel orange bis rot (morgens eher rosa-golden), der ganze Horizont
  färbt sich, oben wird es violett, und die Welt bekommt warmes Licht. Die Dämmerung richtet sich nach der Höhe der Sonne
  und dauert deutlich länger als die bisherige eine Minute; das Rot glüht nach Sonnenuntergang noch etwas nach.
- **Gewässer tiefer:** Meere und Seen sinken um gut die Hälfte ihrer Tiefe (mittlere Tiefe 4,0 → 6,4 Blöcke), die Küsten
  bleiben genau gleich; Flussbetten 3–6 statt 2–4 Blöcke tief.
- **Biome 20 % größer**, die Anteile bleiben gleich. Das gilt für neue Welten und in alten Welten für alle Chunks, die noch nicht verändert wurden; an der Grenze zu
  veränderten (gespeicherten) Chunks kann es Kanten geben. Steht man beim Laden in einem neu entstandenen Chunk im Gestein,
  kommt man auf den nächsten freien Platz darüber.
- **Splitter beim Abbauen** in der Farbe des Blocks (Ausschnitte seiner Textur) gab es schon; neu: sie nehmen das Licht ihrer
  Umgebung an und leuchten in dunklen Höhlen nicht mehr.
- **Neue Chunks blenden sanft ein** (0,7 s aus der Himmelsfarbe) statt aufzuploppen.
- **Fester Takt:** Die Welt (Tiere, Gegenstände am Boden, Wachstum, Laub, Lava, Öfen, Recycler) rechnet mit 20 Takten pro
  Sekunde, unabhängig von der Bildrate; Tiere und Gegenstände werden zwischen zwei Takten weich gezeichnet. Die Bewegung des
  Spielers läuft in festen Schritten von 1/240 s: Sprunghöhe bei 20, 30, 60 und 144 Bildern/s gleich.

## 1.54 – 18.10.2026
- **Fehler behoben: Licht in Höhlen ohne Fackel oder Lava.** Manche Höhlen wurden fälschlich aufgehellt, wenn ein angrenzendes Gebiet
  beim Aufbau noch fehlte. Das passiert nicht mehr.
- **Geist:** 10 statt 8 Herzen, lässt beim Besiegen zu 50 % **Ektoplasma** fallen, schimmert hellblau und strahlt ein schwaches
  hellblaues Licht in seine Umgebung. Er erscheint häufiger: alle 20 s eine Chance von 50 %, höchstens zwei in der Nähe; im Wald
  wird jetzt unter den Baumkronen gesucht (vorher scheiterte dort fast jeder Versuch am Laub). Vorher war er nachts außerdem kaum zu sehen, weil er so dunkel wie die Umgebung gezeichnet wurde.
- **Phantomfackel** (Ektoplasma über einem Stock = 4 Stück): wie die Fackel, mit hellblauer Flamme und hellblauem Licht
  (eigener Lichtkanal), stehend oder an der Wand.
- **Phantomtruhe** (8 Ektoplasma rings um eine Truhe), Textur: alle Phantomtruhen einer Welt teilen sich einen
  Inhalt (32 Plätze). Wird die letzte abgebaut, bleiben die Sachen erhalten und sind mit der nächsten gesetzten wieder da.
- **Schwertschaden neu:** Holz 1 Herz, Stein 2, Eisen 3, alle anderen 5 Herzen.
- **Rezeptbuch** ohne Lücken zwischen den Gruppen (weiter nach Art sortiert): weniger Seiten.
- Ektoplasma.

## 1.53 – 18.10.2026
- **Stufen (halbe Blöcke)** aus allen Brettern (Holz, Rubin, Palme, Nadelholz, Azur), Stein, Bruchstein, Sandstein, den sieben
  Gesteinen und ihren Ziegeln (22 Sorten). 3 Blöcke nebeneinander ergeben 6 Stufen. Eine Stufe liegt an der angetippten Seite:
  auf dem Boden unten, an einer Decke oben, an einer Wand senkrecht an dieser Wand. Zwei passende Hälften derselben Sorte
  ergeben wieder den ganzen Block. Man steht auf unteren Stufen auf halber Höhe und steigt sie wie Treppen hinauf.
- **Spielstände:** Alte Welten laden weiter, ihre Treppen werden dabei umgerechnet. Ältere Spiel-Versionen können Welten aus 1.53
  nicht mehr öffnen.
- **Neues Wesen: der Geist** (Textur). Erscheint nur nachts an Stellen ohne jedes Fackel- oder Lavalicht,
  selten (alle 30 s eine Chance von 30 %, höchstens zwei in der Nähe), schwebt etwas über dem Boden, verfolgt den Spieler und
  macht ohne Rüstung 2 Herzen Schaden. Besiegt oder bei Tagesanbruch versinkt er langsam im Boden und ist weg, sobald nichts
  mehr von ihm zu sehen ist. Friedlich: Er greift nicht an.
- **Neue Texturen:** blaues Gras (Azurgras und das Gras im Azurwald) und Lava.
- **Abbau-Risse** wieder wie vor 1.52.
- **Schwerter** stoßen Tiere doppelt so weit zurück (1,2 statt 0,6 Blöcke).
- **Schattenwerkzeuge** sind jetzt schwarz/dunkelgrau wie die Schattenrüstung (auch der Stiel).
- **Werkzeuge in der Hand** zeigen nach links (z. B. die Axtklinge) und schlagen nach links vorn.
- Kleinigkeit: Ein Block wird nur noch in eine freie Zelle (oder Wasser/Lava) gesetzt; vorher konnte er in seltenen Fällen eine
  Fackel oder einen Setzling ersetzen.

## 1.52 – 18.10.2026
- **Neues Biom Azurwald:** Wald mit blauem Holz (Stamm, Bretter, Blätter, Setzlinge) und blauem Gras.
  Bäume so dicht wie im Wald und Rubinwald. Aus Azurholz entstehen Azurbretter, Azurholztreppen und wie aus jedem Holz Stöcke,
  Werkbank, Truhe, Tür, Leiter, Werkzeuge usw. Der Azurwald ist auch als Start-Biom wählbar.
- **Neue Biom-Anteile:** Wald 20 %, Savanne 20 %, Rubinwald, Azurwald, Wüste, Ascheöde und Winterwald je 12 %.
- **Neues Tier Azurluchs** (Textur): lebt nur im Azurwald, verhält sich wie der Rubinfuchs (wehrt sich, wenn
  man ihn angreift) und lässt dieselben Sachen fallen (1–3 Fleisch, 1–3 Leder).
- **Neuer Edelstein Azurit** (tief königsblau, deutlich anders als Diamant, Frostium und Blauschiefer): nur unter dem Azurwald,
  so selten wie Obsidianit, Glasit, Frostium und Rubin. Aus Azurit: Spitzhacke, Axt, Schaufel, Schwert und eine Azuritrüstung,
  so stark wie die Rubin-Sachen. **Volle Azuritrüstung: unter Wasser atmen.**
- **Grassamen:** Beim Abbau jedes Grasblocks fällt zu 20 % ein Samen derselben Sorte (Grassamen, Rubingrassamen, Azurgrassamen;
  natürliches Gras im Rubin- und Azurwald zählt als dessen Sorte). Ein Samen auf einen freien Erdblock gesetzt macht ihn sofort
  zum passenden Grasblock. Rubin- und Azurgras behalten ihre Farbe überall und breiten sich wie normales Gras aus.
- **Neue Baumkronen:** Alle Laubbäume (Wald, Savanne, Rubinwald, Azurwald und aus Setzlingen) wachsen mit einer der 13 Kronen aus
, alle gleich wahrscheinlich: Kugel, Scheibe, Kegel, Säule, Kuppel, Etagen, Spitze, Raute, Spirale, Windform,
  Kleeblatt, Würfelabstufung, Sternform. Palmen und Fichten bleiben, wie sie sind.
- **Neue Abbau-Animation** (8 Bilder; die 10 Abbaustufen verteilen sich darauf).
- **Schattenrüstung unzerstörbar** und kann jetzt zusätzlich unter Wasser atmen. Der **Amboss hat fünf Felder**: je ein Teil aus
  Obsidianit, Glasit, Frostium, Rubin und Azurit derselben Art ergibt das Schattenteil – jetzt auch für Spitzhacke, Axt,
  Schaufel und Schwert. Die Schattenwerkzeuge sind unzerstörbar, aber nicht stärker als die einzelnen Sonderwerkzeuge.
- **Truhen haben 32 statt 24 Plätze** (vier Reihen). Alte Truhen bekommen eine leere vierte Reihe dazu.
- **Fehler behoben:** Der Inhalt von Recyclern wurde seit 1.44 beim Laden nicht mehr eingelesen (der Block stand in der Datei an
  einer anderen Stelle als erwartet). Die Zusatzblöcke werden jetzt in beliebiger Reihenfolge gelesen; Recycler-Inhalte aus
  älteren Spielständen sind damit wieder da.
- Rezeptbuch: neun Spalten, damit jede Werkzeugart von Holz bis Azurit in eine Zeile passt.

## 1.51 – 18.10.2026
- **Fünf neue Gesteine:** Fluorit, Rhyolith, Limonit, weißer Marmor und Blauschiefer (Texturen, zufällig
  gedreht wie Stein). Sie entstehen wie Serpentinit und Gneis als Blasen mit 16–32 Blöcken im Untergrund und ersetzen nur Stein,
  nie Erze, Höhlen, Wasser oder Lava. Alle sieben Gesteine sind gleich häufig (je etwa 0,65 % des Untergrunds); zusammen sind es
  jetzt etwa 4,5 % statt vorher 3,6 %. Stein bleibt mit etwa 74 % klar vorherrschend. Abbau mit der Spitzhacke.
- **Ziegel und Treppen** für alle fünf: 4 Gestein im 2×2-Quadrat ergeben 2 Ziegel, 6 Ziegel im Treppenmuster 4 Treppen.
  Die Ziegel zeigen die Farben des jeweiligen Gesteins mit dem Fugenmuster der anderen Ziegel.
- **Rezeptbuch:** Alle Gesteinsziegel und -treppen stehen jetzt in einer eigenen Gruppe (je Gestein Ziegel neben Treppe).

## 1.50 – 17.10.2026
- **Fehler behoben: Tiere ließen sich nach erneutem Öffnen einer Welt nicht mehr schlagen.** Ursache: Die Spieluhr beginnt
  beim Öffnen wieder bei 0, der Zeitpunkt des letzten Schlags aber nicht. Die Sperre "höchstens ein Schlag alle 0,5 s" hielt
  deshalb so lange, bis die Uhr die alte Zeit wieder erreicht hatte. Jetzt werden beim Öffnen alle Zeitpunkte zurückgesetzt
  (Schlag, Angel, grauer Himmel, Rucksack-Hinweis).
- **Gruftschreiter** lässt sein Eisenschwert nur noch mit 25 % Wahrscheinlichkeit fallen.
- **Musik:** Zehn eigene Musikstücke sind im Spiel (als Ogg-Vorbis in den App-Daten, dekodiert mit stb_vorbis). Etwa alle 10 Minuten
  Spielzeit (9–11 Minuten nach dem Beginn des letzten Stücks; das erste nach etwa 1,5 Minuten) beginnt ein zufälliges Stück:
  nachts Laternenweg, Grubenlampe, Dämmerlicht, Mondsee, Schlummerblock; tagsüber Kiesel, Fernes Dorf, Regenfenster, Uferwind,
  Werkbank. Nie zweimal hintereinander dasselbe. Beim Verlassen der Welt hört die Musik auf. Der Ton-Knopf schaltet auch die
  Musik stumm.
- **Optionen:** zwei Lautstärke-Regler: "GERÄUSCHE" (wie bisher) und neu "MUSIK" (0–100, Start 60), unabhängig voneinander.
- **Werkzeuge, Schwerter und Angel in der Hand:** wieder sichtbar, gehalten wie (Griff unten rechts, Kopf
  nach links oben), klein ganz unten rechts in der Ecke (nachgebessert: 30 % kleiner, damit sie die Sicht nicht versperren; der Griff sitzt
  jetzt bei jedem Seitenverhältnis direkt in der unteren rechten Bildschirmecke, vorher bei breiten Handys zu weit links).
  Beim Schlagen und Abbauen kippen sie in einem ruhigen Bogen um den Griff nach vorn, vom Spieler weg, und zurück (ohne
  Nachwippen, nicht zur Seite); beim Abbauen wiederholt sich der Schlag ohne Pause.
- **Neue Gesteine Serpentinit und Gneis** (Texturen, zufällig gedreht wie Stein): als Blasen mit 16–32
  Blöcken im Untergrund, beide gleich oft. Sie ersetzen nur Stein, nie Erze, Höhlen, Wasser oder Lava. Abbau mit der Spitzhacke.
- **Serpentinitziegel und Gneisziegel** (nicht gedreht): 4 Gestein im 2×2-Quadrat ergeben 2 Ziegel (geht auch im Inventar).
  Aus den Ziegeln gibt es **Serpentinit- und Gneistreppen** (6 Ziegel im Treppenmuster ergeben 4, wie bei den anderen Treppen).
  Polierte Varianten gibt es bewusst nicht.

## 1.49 – 17.10.2026
- **Palme:** Palmblätter lassen jetzt (wie anderes Laub, 5 %) einen **Palmen-Setzling** fallen. Er wächst auf Gras, Erde und
  auch auf Sand zu einer Palme. Palmenstämme ergeben jetzt eigene **Palmenbretter** (Textur), daraus gibt es
  **Palmenholztreppen**.
- **Nadelholz im Winterwald:** Die Fichten bestehen jetzt aus **Nadelholzstamm** und **Nadelholzblättern** (neue Texturen;
  die Stirnseite zeigt Jahresringe in den Farben des Nadelholzes). Dazu **Nadelholzbretter**, **Nadelholztreppen** und
  **Nadelholz-Setzlinge** (wachsen auf Gras, Erde und Schnee zu Fichten). Die Setzlinge von Palme und Nadelholz haben eigene
  kleine Pixelbilder. In schon besuchten, veränderten Chunks bleiben vorhandene Bäume, wie sie sind.
- **Alle Holzarten gleichwertig:** Bretter aus normalem Holz, Rubin-, Palmen- oder Nadelholz (auch gemischt im Gitter)
  ergeben Stöcke, Werkbank, Truhe, Holzwerkzeuge, Holzschwert usw.; jeder Holzstamm ergibt die Tür. Die Ergebnisse sehen aus wie
  bisher (keine neuen Texturen). Das Rezeptbuch nimmt dafür automatisch die Holzart, von der genug da ist. Treppen behalten ihr
  eigenes Holz. Alle neuen Hölzer brennen im Ofen wie Holz und werden mit der Axt abgebaut.
- **Steinkreise in der Savanne:** Ring (Radius 5–6) aus Stein und Bruchstein: 2–3 Tore aus zwei Pfeilern mit Deckstein (manchmal
  fehlt er), einzelne, teils abgebrochene oder doppelte Pfeiler und ein paar umgefallene Steine. Nur auf ebenem Grund; etwa so
  selten wie Oasen.

## 1.48 – 17.10.2026
- **Oasen in der Wüste:** kleiner, unregelmäßiger See (Radius 3–4, innen 2 Blöcke tief), rundherum ein etwa 2 Blöcke breiter
  Grasring mit Erde darunter und 2–4 Palmen am Ufer. Dünen werden dafür eingeebnet, mit einer Böschung zum Rand hin. Zwei Oasen
  liegen nie direkt nebeneinander.
- **Palmen**: neuer Palmenstamm und neue Palmblätter (neue Texturen), Krone aus vier langen,
  herabhängenden Wedeln und vier kurzen schrägen. Ein Palmenstamm ergibt 4 normale Holzbretter und zählt überall als Holzstamm
  (z. B. für die Tür, als Brennstoff, Baumfällen, Laubzerfall). Palmblätter lassen keinen Setzling fallen.
- **Kakteen entfernt:** Sie werden nicht mehr erzeugt, verschwinden aus gespeicherten Welten und aus Inventaren/Truhen und
  stehen nicht mehr im Katalog. Das übrige Gelände bleibt bei gleichem Seed exakt gleich.
- **Rezeptbuch neu geordnet:** nach Art statt nach Material. Jede Gruppe beginnt in einer neuen Zeile: Grundlagen, Bauen,
  Spitzhacken, Äxte, Schaufeln, Schwerter (jeweils Holz bis Rubin in einer Zeile), Helme, Brustpanzer, Hosen, Stiefel,
  Besonderes; im Katalog danach Blöcke, Rohstoffe und Essen. Die Rubinholztreppe steht jetzt bei den anderen Treppen.
  Gleiche Ergebnisse (Bretter aus Holz oder Palmenstamm) erscheinen nur einmal.
- **Name im Rezeptbuch:** Der Name des gewählten Rezepts steht jetzt über dem Buch, wie beim Inventar.
- **Ladebalken auch beim Öffnen** einer vorhandenen Welt ("WELT 1 WIRD GELADEN"): Das Spiel beginnt, wenn die Umgebung
  erzeugt und gezeichnet ist.
- **Friedlich:** Man kann Mobs weiterhin angreifen; getroffene Mobs fliehen nur und schlagen nie zurück.
- **Feste Schriftgröße:** Auf den Knöpfen der Optionen und der Welt-Einstellungen bleibt die Schrift immer gleich groß,
  egal welche Einstellung gewählt ist.
- **Namen:** Hinweis "MOBS GREIFEN NICHT AN" (statt "TIERE …"), Schneebiom heißt jetzt Winterwald (englisch "WINTER FOREST"),
  Aschebiom heißt Ascheöde.

## 1.47 – 17.10.2026
- **Block bricht:** neues Geräusch, für alle Blöcke (auch für jeden Stamm beim Baumfällen).
- **Schwimmen:** Sobald Füße, Körper oder Kopf Wasser berühren, gibt es nur noch Schwimmgeräusche. Auch beim Auf und Ab an der
  Oberfläche mit gehaltener Sprungtaste kommen keine Schritte und kein Aufprall mehr. Nach dem Verlassen des Wassers bleibt es
  0,5 s still, damit das Wippen an der Oberfläche keine Schritte auslöst. Das Platschen beim Eintauchen kommt nur noch beim
  echten Hineingehen.
- **Sonne und Mond:**
  - Das helle Quadrat um die Sonne (ihr "Schein") ist weg.
  - Beide sind jetzt feste Flächen am Himmel. Sie drehen sich nicht mehr mit dem Blick mit, sondern liegen wie ein Gegenstand
    in der Welt: Wer unter ihnen den Kopf dreht, sieht sie schräg.
- **Optionen (neu angeordnet):**
  - **Sprache:** Deutsch oder Englisch. Alle Menüs, Hinweise und Gegenstandsnamen gibt es auf Englisch.
  - **FPS-Limit:** Regler von 30 bis 120 (in 5er-Schritten, mit [-]/[+] in 10er-Schritten). Bei 120 bestimmt wie bisher nur das
    Display die Bildrate.
  - **Auto-Springen:** springt beim Laufen automatisch auf Kanten, die 1 Block hoch sind (nur wenn über der Kante Platz ist).
  - Alles wird gespeichert.
- **Neue Welt erstellen:**
  - **Seed eingeben** über einen Ziffernblock (bis 4294967295). Bleibt das Feld leer, gibt es einen zufälligen Seed.
  - **Start-Biom:** zufällig, Wald, Savanne, Wüste, Rubinwald, Aschebiom oder Schneebiom. Das Spiel sucht im Biom-Rauschen eine
    Stelle mitten im gewählten Biom (bis etwa 5000 Blöcke weit) und setzt den Startpunkt dorthin.
  - **Schwierigkeit:** normal oder friedlich. Im friedlichen Modus greift kein Tier und kein Gruftschreiter an; bei normal bleibt
    alles wie gewohnt. Die Schwierigkeit lässt sich über das Zahnrad auch später ändern, Seed und Start-Biom nicht.
  - **Ladebildschirm mit Ladebalken:** Prozentanzeige und Stufe (Startpunkt suchen, Gelände erzeugen, Welt aufbauen). Das Spiel
    beginnt erst, wenn alle Chunks im Umkreis von 4 Chunks erzeugt und fertig gezeichnet sind (vorher war die Welt am Anfang
    kaum zu sehen).
- **Spiel verlassen** schließt die App jetzt ganz: speichern, die App aus der Liste der letzten Apps entfernen, Prozess beenden.
- Schrift: neue Zeichen = , / und <.

## 1.46 – 17.10.2026
- **Rucksack-Knopf** sitzt jetzt rechts neben dem Rucksack, statt darüber (überschnitt sich mit dem Crafting-Feld). Der
  Inventarrahmen ist dafür etwas breiter.
- **Leere Kettenplätze** sehen verschieden aus: der erste zeigt blass die Bernsteinkette, der zweite die Kreuzkette.
- **Gruftschreiter:**
  - Ohne Licht ist er nicht mehr ganz schwarz, sondern so dunkel wie die Blöcke um ihn herum (Grundhelligkeit wie Blöcke ohne
    Himmelslicht). Die Textur bleibt erkennbar.
  - Er springt auch von Kanten, unter denen es 3 Blöcke hinuntergeht. Erst bei 4 Blöcken dreht er um.
  - Er läuft nur noch halb so schnell.
- **Schnee** mit neuer Textur.
- **Geräusche:**
  - Schritte auf Stein, Sand (gilt auch für Asche und Kies), Holz, Erde, Gras und Schnee: aus jeder Aufnahme sind 4 einzelne
    Schritte geschnitten, die abwechselnd mit leicht schwankender Tonhöhe abgespielt werden.
  - Schwimmen.
  - Beim Abbauen: die Spitzhacke für alle Blöcke, die man mit der Spitzhacke abbaut, die Schaufel für alle Schaufelblöcke.
    Das gilt auch beim Schlagen mit der Faust. Holz und Laub behalten ihre bisherigen Geräusche.
  - Treffer an Tieren (alle Tiere).
  - Gras hat dafür ein eigenes Schrittgeräusch (vorher wie Erde).
- **Sonne und Mond** mit neuen Texturen (Sonne mit schwachem Schein, Mond blendet mit der Nacht ein). Sie ziehen
  genau über den Spieler hinweg (Osten -> Zenit -> Westen). Vorher war ihre Bahn seitlich versetzt.

## 1.45 – 17.10.2026
- **Gruftschreiter:**
  - Sein Schwert ist jetzt das echte Eisenschwert-Bild (eine dünne Platte in der Hand) statt eines silbernen Streifens.
  - Er leuchtet in Höhlen nicht mehr. Ursache: Tiere bekamen unter der Oberfläche immer mindestens 45 % Himmelslicht und
    wirkten dadurch in dunklen Höhlen hell.
  - Jetzt fällt das Himmelslicht für Tiere ab etwa 4 Blöcken Tiefe schnell auf 0. Fackeln in der Nähe beleuchten sie wie
    die Blöcke (eine Stufe je Block Abstand). Das gilt für alle Tiere.
- **Angelhaken:** Ein silberner Haken als Bild, das wie ein liegender Gegenstand immer zum Spieler zeigt.
  Er schwimmt halb im Wasser; beißt etwas an, wird er hinabgezogen und zuckt.
- **Wassertextur**, durchsichtig wie bisher.

## 1.44 – 17.10.2026
- **Goldenes Kreuz und Kreuzkette** (Symbole):
  - Angeln ergibt jetzt 90 % Fisch, 5 % Bernstein und 5 % goldenes Kreuz.
  - Kreuzkette: 1 Garn über 1 goldenem Kreuz, wie die Bernsteinkette (geht auch im 2x2-Feld).
  - Wer die Kreuzkette trägt, kann auf Wasser laufen: Von oben kommend steht man auf der Oberfläche wie auf festem Boden.
    Wer schon im Wasser ist, schwimmt normal.
- **Zweiter Kettenplatz:**
  - Reihe neben den Stiefeln: Kette 1, Kette 2, Rucksack. Der Knopf zum Öffnen des Rucksacks sitzt jetzt darüber.
  - Beide Plätze nehmen Bernstein- und Kreuzkette an; beide Wirkungen gelten zusammen.
  - Y am Controller legt eine Kette in einen freien Kettenplatz.
  - Der zweite Platz wird gespeichert (Zusatzblock FCXC) und landet beim Tod im Grabstein.
- **Angelhaken:** Statt des rot-weißen Schwimmers liegt ein kleiner silberner Haken flach auf dem Wasser. Beißt etwas an,
  wird er unter Wasser gezogen und zuckt.
- **Gruftschreiter statt Grottenratte:**
  - Die Ratte ist entfernt. Ein Skelettkrieger mit Helm, glühenden Augen und Lederfetzen (Texturen) ersetzt sie.
  - So groß wie der Spieler (1,8 Blöcke), mit derselben groben Pixeldichte wie die anderen Tiere (16 Pixel je Block).
  - 20 Lebenspunkte.
  - Er hält ein Eisenschwert, holt damit beim Angriff aus und trifft so stark wie ein Eisenschwert (3 Herzen). Beim Tod
    lässt er das Schwert fallen.
  - Er erscheint genau wie bisher die Ratte: nur in Höhlen, auf Stein, in völliger Dunkelheit (kein Himmels-, Fackel- oder
    Lavalicht), mit derselben Rate.
  - Ratten aus alten Spielständen werden beim Laden zu Gruftschreitern.

## 1.43 – 17.10.2026
- **Aschebiom mit neuer Landschaft**:
  - Zerklüftete Felsnadeln und gestufte Tafeln aus Asche. Die Spitzen sind meist mittelhoch, einzelne ragen bis knapp unter
    die Höhengrenze.
  - Grundlage ist ein Raster aus 12x12-Zellen, von denen 40 % eine Spitze tragen. Lage, Breite und Höhe sind fest aus der
    Weltposition, also nahtlos über Chunk-Grenzen.
  - Am Rand steigt das Gelände weich an: Die Höhe wächst von der Biomgrenze nach innen über etwa 20-30 Blöcke von 0 auf den
    vollen Wert, mit flachen Hügeln zuerst.
  - Das Magmakrokodil und die toten Baumstämme bleiben.
- **Ascheblock** mit neuer Textur (dunkles Gestein mit rostroten Flecken).
- **Glühstrauch** statt verbranntem Busch: rote, korallenartige Zweige mit glühenden Spitzen. Er leuchtet leicht von selbst.
- **Lavaseen:**
  - Etwa jeder 4. hat die 2-3-fache Fläche.
  - Alle Ufer sind unregelmäßig statt rund.
  - Ein bis zu 2 Blöcke tieferer Rand wird zu einem Aschewall aufgefüllt.
- **Grauer Himmel im Aschebiom:**
  - Der Himmel wird zu Grau. Nachts ist er entsprechend dunkler, weil die Helligkeit des normalen Himmels erhalten bleibt.
  - Der Übergang beginnt kurz vor der Grenze und ist nach etwa 60 Blöcken vollständig.
  - Zusätzlich wird über mehrere Stichproben um den Spieler gemittelt und über die Zeit geglättet. So wechselt der Himmel
    flüssig von Blau zu Grau.
- Die neue Landschaft gilt nur für neu erzeugte Chunks.

## 1.42 – 16.10.2026
- **Erzmengen nach neuen Zielwerten** (im Mittel):
  - Kohle 167,8, Eisen 91,8 und Gold 10,1 pro Chunk (vorher 109 / 64 / 6,6).
  - Tiefe Erze pro Chunk im eigenen Biom: Diamant 4,9 (Wald und Savanne), Frostium 4,8, Glasit 5,3, Obsidianit 5,4, Rubin 5,3.
  - Rubin ist damit so häufig wie die anderen (vorher etwa 0,5).
  - Eingeschlossenes Erz bleibt jetzt vollständig. An Höhlenwänden bleibt weiterhin nur die Hälfte (bei den tiefen Erzen ein Viertel).
  - Die zusätzlichen Kohle-, Eisen- und Goldadern an Höhlenwänden entfallen; dafür gibt es 21 statt 20 Kohle- und Eisenadern
    und mit 20 % Wahrscheinlichkeit eine dritte Goldader.
  - Die Zusatzader der tiefen Erze kommt in 27 % der Chunks (vorher 50 %).
- **Baumwolle** wächst jetzt auch in der Savanne, genauso oft wie im Wald.
- **Gröbere Pixel bei Skorpion, Magmakrokodil und Krabbe:**
  - Beine, Scheren, Schwänze, Arme sowie Körper und Kopf von Skorpion und Krokodil zeigen die Textur jetzt mit derselben Pixeldichte
    wie das Wildschwein (16 Pixel je Block). Vorher war die Textur auf die kleinen Teile gestaucht.
  - Beine zeigen dabei den unteren Rand ihrer Textur (Fuß bzw. Spitze).
  - Panzer und Stielaugen der Krabbe bleiben wie bisher.
- **Flüsse schlängeln sich stärker:**
  - Großräumige Verzerrung 45 statt 30 Blöcke, dazu eine zweite, feinere Verzerrung (14 Blöcke) für engere Schlingen.
  - Das Flussbett ist etwas breiter, damit die Flüsse in den Kurven nicht abreißen.
- Alle Änderungen an der Welt gelten nur für neu erzeugte Chunks.

## 1.41 – 16.10.2026
- **Truhe:**
  - Neue Texturen: vorne mit Schloss, hinten, links, rechts, oben und unten.
  - Beim Setzen zeigt das Schloss immer zum Spieler.
  - Schon gesetzte Truhen zeigen nach Süden.
- **Tiefe Erze gleich häufig:** Frostium (Schneebiom), Glasit (Wüste) und Obsidianit (Aschebiom) entstehen jetzt genau wie Diamant
  unter Wald und Savanne: dieselben Adern auf Höhe 0-16, dieselbe Zusatzader und dieselben Höhlenwand-Adern.
  - Sie sind damit etwa achtmal so häufig wie vorher.
  - Rubin im Rubinwald bleibt bei der bisherigen, selteneren Verteilung (etwa 50).
  - Gilt nur für neu erzeugte Chunks.

## 1.40 – 16.10.2026
- **Nur noch sechs Biome:**
  - Regenwald, Sumpf, Buschland, Laubwald, Ebene und Taiga werden nicht mehr erzeugt.
  - Die Anteile sind über 8 Welten zu je 12 x 12 km abgestimmt: Wald 20 %, Savanne 20 %, Wüste 15 %, Rubinwald 15 %,
    Aschebiom 15 %, Schneebiom 15 %. Je Welt weichen sie höchstens etwa 1 Prozentpunkt davon ab.
  - Das Klima entscheidet nur noch zwischen Wald (feucht) und Savanne (trocken). Wüste, Rubinwald, Aschebiom und Schneebiom
    kommen wie bisher aus eigenen Rauschen.
  - Zwischen Wüste und Schnee liegt weiterhin immer ein Streifen Wald oder Savanne.
  - Seen und Flüsse sind unverändert.
- **Schneebiom:**
  - Nadelbäume aus normalem Holz und Laub.
  - Pinguine.
  - Frostium im Untergrund.
  - Schnee liegt nur noch dort, nicht mehr in kalten Gegenden oder auf Bergen anderer Biome.
- **Wald und Savanne:**
  - Hier leben die Wildschweine, in der Savanne nur noch halb so viele.
  - Diamanten gibt es nur noch unter diesen beiden Biomen. Die übrigen Biome haben ihr eigenes Erz.
- **Keine kahlen Steinflecken mehr** an der Oberfläche: Es liegt immer mindestens eine dünne Schicht Erde, Sand oder Asche.
- **Tür im Inventar:** Das Symbol ist jetzt die verkleinerte Vorderseite der gesetzten Tür.
- **Controller:**
  - Y verschiebt Gegenstände aus dem ganzen Inventar in den geöffneten Behälter, nicht nur aus der Hotbar.
    Der Fehler lag in der Grenze des Inventarbereichs: Sie umfasste nur die Hotbar. Deshalb landeten Gegenstände aus dem
    Inventar falsch.
  - Y auf einem leeren Platz (oder auf dem MENU-Knopf) tut nichts mehr. Das Inventar schließt B.
- In schon bestehenden Welten werden nur neue Chunks nach den neuen Regeln erzeugt. An den Grenzen zu alten Gebieten
  können daher Kanten entstehen.

## 1.39 – 16.10.2026
- **Controller, Y in Kiste, Ofen, Recycler, Rucksack und Grabstein:**
  - Ein gewählter Gegenstand aus Inventar oder Hotbar wandert immer in den geöffneten Behälter.
  - Im Ofen landet Schmelzbares im Eingang und Brennbares im Brennstoffplatz.
  - Im Recycler landet Kohle im Kohleplatz und Recycelbares in den Eingängen.
  - Passt der Gegenstand nicht (nicht brennbar, nicht recycelbar, voll), passiert nichts.
  - Aus dem Behälter geht es zurück ins Inventar, dann in die Hotbar.
  - Das Verschieben ist neu geschrieben: Was nicht passt, bleibt immer im Quellplatz. Vorher konnten Gegenstände verschwinden.
- **Controller, MENU-Knopf:** Der Knopf im Inventar ist jetzt mit dem gelben Rahmen anwählbar (vom Inventar nach oben links).
- **Seltene Erze in Höhlen:** Diamant und die Edelsteine (Obsidianit, Glasit, Frostium, Rubin) liegen an Höhlenwänden deutlich seltener.
  - An Wänden bleibt nur ein Viertel statt der Hälfte.
  - Diamant-Wandadern gibt es nur noch in jedem 4. Chunk, Edelstein-Wandadern in jedem 8.
- **Gegenstand in der Hand** wird nicht mehr gespiegelt, sondern so gezeigt wie im Inventar.
- **Tür:**
  - Neue Texturen: Vorderseite mit Griff, Rückseite, beide Kanten, Ober- und Unterseite. Der Griff sitzt immer
    auf der Schlossseite.
  - Beim Setzen kommt das Scharnier auf die Seite mit einem Block daneben.
  - Steht daneben schon eine Tür, kommt das Scharnier auf die andere Seite. So öffnen Doppeltüren nach außen und behindern sich nicht.
  - Alte Türen behalten ihr Scharnier.
- **Recycler:** alle vier Seiten mit dem hellblauen Ring (oben und unten wie bisher).
- **Sandstein** passt jetzt zur neuen Sandtextur: gleiche Farben, etwas ruhiger, Seiten mit Schichtfugen, Oberseite mit Rand.

## 1.38 – 16.10.2026
- **Wasser:** wieder die alte Textur. Die Textur aus 1.37 ist entfernt.
- **Laub:**
  - Laub, das von selbst zerfällt, ist lautlos. Nur Laub, das der Spieler abbaut, macht noch ein Geräusch.
  - Es zerfällt 20 % langsamer: nach 2,4 bis 30 statt 2 bis 25 Sekunden.
  - Laub lässt nur noch in 5 % statt 25 % der Fälle einen Setzling fallen, beim Zerfallen und beim Abbauen.
- **Recycler** (neuer Block, Textur):
  - Rezept an der Werkbank: 8 Eisenbarren im Kreis, 1 Diamant in der Mitte.
  - Er zerlegt hergestellte Gegenstände wieder in ihre Zutaten. Liefert ein Rezept mehrere Stück, braucht der Recycler genauso viele,
    zum Beispiel 4 Fackeln für 1 Kohle und 1 Stock.
  - Es läuft immer nur ein Gegenstand gleichzeitig. Jeder dauert 10 s wie ein Stück im Ofen und kostet 1 Kohle.
  - Der Bildschirm hat oben 8 Eingangsplätze, rechts daneben den Kohleplatz, darunter einen Fortschrittsbalken und 16 Ausgabeplätze.
    Der Platz, der gerade zerlegt wird, ist türkis umrandet.
  - Abgenutzte Werkzeuge, Schwerter, Rüstung und Angeln geben nur den noch übrigen Anteil zurück (abgerundet).
  - Gegenstände ohne Rezept (Erze, Barren, Schattenrüstung) bleiben liegen.
  - Er arbeitet weiter, auch wenn man weit weg ist, und wird gespeichert (Zusatzblock FCXB). Beim Abbauen fällt der Inhalt heraus.
- **Werkbank** mit neuen Texturen, jede Seite eigen und je 16x16 Pixel.
  - Werkbank und Recycler zeigen beim Setzen ihre Vorderseite zum Spieler.
  - Schon gesetzte Werkbänke zeigen nach Süden.
- **Schaufeln** bauen Sand, Kies, Erde und Gras höchstens so schnell ab wie eine Diamantspitzhacke Stein (0,28 s).
- **Grottenratten:** In dunklen Höhlen erscheinen mehr. Es gibt doppelt so viele Versuche und bis zu 10 statt 4 Ratten in der Nähe.
- **Erze an Höhlenwänden:**
  - Etwa halb so viel Erz an Höhlenwänden, insgesamt aber gleich viel. Dafür ist eingeschlossenes Erz wieder häufiger.
  - Gesamt vorher -> nachher: Kohle 21430 -> 22152, Eisen 13005 -> 12799, Gold 1438 -> 1375, Diamant 1089 -> 1037.
  - Gilt nur für neu erzeugte Chunks.
- **Controller:**
  - Der weiße Zeiger ist entfernt. Hauptmenü, Optionen, Welt-Einstellungen und Rezeptbuch springen wie das Inventar mit
    Steuerkreuz oder linkem Stick von Knopf zu Knopf. Der gewählte Knopf ist gelb umrandet, A drückt ihn.
  - **Y im Inventar:**
    - Rüstung, Rucksack und Bernsteinkette werden angezogen. Getragenes tauscht dabei den Platz.
    - Getragenes wird abgelegt.
    - Alles andere wandert von der Hotbar ins Inventar bzw. umgekehrt. In Truhe, Ofen und Recycler kommt es ins Inventar.
    - Auf einem leeren Platz schließt Y das Inventar wie bisher.
  - **Tauschen:** Legt man einen aufgenommenen Stapel mit A auf einen anderen Gegenstand, tauschen die beiden die Plätze, wenn der
    Herkunftsplatz noch frei ist. Gleiche Gegenstände werden weiterhin zusammengelegt.
  - **LB/RB** blättern im Rezeptbuch.
  - **RT greift Tiere an.** Gehalten schlägt man alle 0,5 s zu; ohne Tier im Visier baut RT wie bisher ab. LT setzt nur noch.

## 1.37 – 16.10.2026
- **Neue Wassertextur**, als 16x16-Ausschnitt, der sich nahtlos wiederholt. Durchsichtig wie bisher (80 % deckend).
- **Angel:**
  - Die Angel wird nicht mehr in der Hand gezeigt, und die Schnur gibt es nicht mehr. Nur der Schwimmer im Wasser bleibt.
  - Neues Rezept an der Werkbank: 3 Stöcke diagonal von unten links nach oben rechts, Garn rechts in der Mitte, Eisenbarren unten rechts.
- **Edle Werkzeuge angeglichen:** Werkzeuge und Schwerter aus Obsidianit, Glasit, Frostium und Rubin bauen genauso schnell ab und
  machen genauso viel Schaden wie Diamant. Bisher bauten sie gut ein Drittel schneller ab, und die Schwerter machten 8 statt 7 Schaden.
  Haltbarkeit, Abbaustufe und Sonderwirkungen bleiben.
- **Rucksack-Knopf:** Das Symbol ist nur noch ein Pfeil nach rechts, also der Zurück-Pfeil aus dem Rucksack gespiegelt.

## 1.36 – 16.10.2026
- **Ferne Tiere verschwinden:** Tiere außerhalb von 4 Chunks werden nicht mehr gezeichnet (bisher standen sie dort still herum).
  Sie bleiben gespeichert und tauchen an derselben Stelle wieder auf, sobald man wieder näher als 4 Chunks ist.
- **Rucksack-Knopf:** Der Knopf zum Öffnen ist jetzt ein grüner Knopf mit kleinem Rucksack und weißem Pfeil und sieht damit nicht
  mehr aus wie der Rucksack selbst. Im Rucksack-Bildschirm führt oben rechts ein Pfeil-Knopf zurück zum normalen Inventar
  (die beiden Umräum-Pfeile sitzen darunter).
- **Leistung:** Die Welt wird schneller aufgebaut und braucht weniger Grafikspeicher; auch die Weltgenerierung ist etwas schneller.
- **Neue Gegenstände** (Texturen):
  - **Angel:** Werkbank, 3 Stöcke schräg und 2 Garn als Schnur. Hält 64 Fänge.
  - **Bernstein**
  - **Fisch** und **gebratener Fisch:** wie Fleisch. Roh heilt Fisch 1 Herz, gebraten 4. Rohen Fisch im Ofen braten.
  - **Bernsteinkette:** 1 Garn über 1 Bernstein, geht auch im 2x2-Feld.
- **Angeln:** Mit der Angel in der Hand aufs Wasser tippen (bis 16 Blöcke weit). Der rot-weiße Schwimmer landet an der Oberfläche
  und hängt an einer Schnur. Nach 5–10 Sekunden beißt etwas an und der Schwimmer taucht ab. Dann nochmals tippen zum Einholen:
  - Mit 95 % Wahrscheinlichkeit ein Fisch, mit 5 % ein Bernstein.
  - Wer zu früh einholt, fängt nichts.
  - Ein Wechsel des Gegenstands, mehr als 24 Blöcke Abstand oder der Tod holen die Schnur ein.
- **Schmuckplatz:** neuer Platz neben den Stiefeln, nur für die Bernsteinkette. Rucksack-Platz und Rucksack-Knopf rücken eins weiter.
  - Die getragene Kette macht 10 % schneller.
  - Mit voller Glasit-Rüstung zusammen 1,3 × 1,1 = 43 % schneller.
  - Wird gespeichert (Zusatzblock FCXA) und landet beim Tod im Grabstein.
- **Sand und Kies** haben neue Texturen. Sie werden weiterhin zufällig gedreht.

## 1.35 – 16.10.2026
- **Tiere nur in der Nähe:** Tiere bewegen sich und werden animiert nur bis 4 Chunks um den Spieler; weiter entfernte stehen still.
  Neue Tiere entstehen ebenfalls nur bis 4 Chunks Entfernung (Chunks weiter weg bekommen ihre Tiere erst, wenn man näher kommt).
- **Schlagen höchstens alle 0,5 Sekunden.** Antippen dazwischen trifft nicht, setzt aber auch keinen Block.
- **Tiere schieben:** Läuft man gegen ein Tier, schiebt man es langsam (höchstens 1,5 Blöcke/s) in die Laufrichtung; man selbst wird
  dabei entsprechend gebremst.
- **Leder:** Wildschwein und Rubinfuchs lassen zusätzlich zum Fleisch 1-3 Leder fallen (Symbol).
- **Baumwolle:** neue, 2 Blöcke hohe Pflanze, nur im normalen Wald und selten.
  Abbauen ergibt 1-2 **Garn** und 0-1 **Baumwollsamen**. Samen auf Gras oder Erde säen: Es erscheint ein kleiner Spross auf
  aufgelockerter Erde, nach 5 Minuten wächst daraus eine neue Baumwollpflanze (wenn darüber Platz ist). Bricht der Block darunter
  weg, fällt die Pflanze mit ab. Texturen.
- **Rucksack:** 8 Leder im Kreis und 1 Garn in der Mitte. Er hat im Inventar einen eigenen Platz neben den Stiefeln; liegt er dort,
  öffnet der Knopf daneben den Rucksack mit 32 weiteren Plätzen (so viele wie das Inventar ohne Hotbar). Dort lassen sich Stapel
  zwischen Inventar und Rucksack hin- und herlegen; der Pfeil nach oben bringt alles aus dem Inventar (ohne Hotbar) in den Rucksack,
  der Pfeil nach unten alles zurück. Ein Rucksack mit Inhalt lässt sich nicht abnehmen. Beim Tod (ohne „Inventar behalten“) kommt
  auch der Rucksack samt Inhalt in den Grabstein; reichen 48 Plätze nicht, entsteht darüber ein weiterer Grabstein.
- **Rubinholztreppe:** 6 Rubinbretter als Stufe ergeben 4 Rubinholztreppen.

## 1.34 – 16.10.2026
- **Grottenratten** erscheinen nur noch in Höhlen auf Steinblöcken und nur in völliger Dunkelheit (kein Himmels-, Fackel- oder
  Lavalicht, berechnet wie beim Zeichnen), in allen Biomen.
- **Erze an Höhlenwänden:** Erz, das rundum in Stein eingeschlossen ist, kommt nur noch etwa halb so oft vor; dafür gibt es zusätzliche
  Adern direkt an Höhlenwänden (auch an Lavahöhlen).
  Gilt auch für Obsidianit, Glasit, Frostium und Rubin.
- **Neues Tier: Rubinfuchs** im Rubinwald, 10 Herzen. Friedlich, wehrt sich aber, wenn man ihn angreift:
  dann verfolgt er den Spieler und beißt wie die Ratte (2 Herzen, höchstens einmal pro Sekunde). Lässt 1-3 Fleisch fallen.
- **Neues Tier: Krabbe** an Stränden auf Sand, nie in der Wüste. 10 Herzen, wehrt sich wie der Fuchs.
  Gräbt sich ab und zu für ein paar Sekunden halb in den Sand ein und kommt dann wieder heraus (bei einem Angriff sofort).
  Lässt 1-3 **Chitin** fallen.
- **Wildschwein, Magmakrokodil und Skorpion** wehren sich jetzt ebenfalls, wenn man sie angreift (Schaden wie die Ratte), statt
  wegzulaufen. Nach 30 s oder wenn man mehr als 32 Blöcke Abstand hat, lassen sie ab. Der Pinguin läuft weiter weg.
  Der Skorpion lässt jetzt zusätzlich zur Giftflasche 1-3 Chitin fallen.
- **Chitin und Chitinverband** (Symbole): 4 Chitin (2x2) ergeben einen Chitinverband. Antippen mit dem Verband in
  der Hand heilt alle fehlenden Herzen (wie Essen, nur bei fehlendem Leben).
- Die volle Rubin- bzw. Schattenrüstung schützt weiterhin vor allen Tierbissen.

## 1.33 – 14.10.2026
- **Grottenratte**: lebt nur in Höhlen, 10 Herzen. Sie jagt den Spieler in der Nähe (bis 14 Blöcke) und beißt
  höchstens einmal pro Sekunde für 2 Herzen (Rüstung fängt wie bei jedem Schaden einen Teil ab). Getroffen flieht sie nicht.
  Alle 5 s kann 12-40 Blöcke entfernt in einer Höhle eine neue Ratte erscheinen (höchstens 4 in der Nähe); weit entfernte Ratten
  verschwinden. Sie lässt nichts fallen. Modell: graubraunes Fell, rote Augen, rosa Ohren, Nase, Füße und ein langer,
  schlängelnder Schwanz aus vier Gliedern.
- **Neues Biom: Rubinwald.** So selten und groß wie die Wüste (rund 9-10 % der Welt), aufgebaut wie der Wald: gleiche Baumformen
  und Dichte, aber **Rubinholz** (fast schwarze Rinde, innen rotes Holz) und **rotes Laub**. Das Gras hat die normale Textur, nur in
  weichem Altrosa. Kein Schnee auf dem Rubinwald.
  * Rubinholz ergibt 4 **Rubinbretter**. Rubinbretter und Rubinholz gehen in allen Rezepten für Bretter bzw. Holz (Stöcke, Werkbank,
    Truhe, Tür...) und brennen im Ofen. Rubinlaub lässt **Rubin-Setzlinge** fallen, die zu Rubinbäumen wachsen.
  * **Rubinerz** nur unter dem Rubinwald, auf derselben Höhe und ebenso selten wie Glasit, Frostium und Obsidianit. Die anderen Edelsteine gibt es dort nicht.
- **Rubin-Werkzeuge, Rubin-Schwert, Rubinrüstung:** gleiche Rezepte wie bei den anderen Materialien, so stark wie Glasit, Frostium und
  Obsidianit. Die volle Rubinrüstung macht **immun gegen Angriffe von Tieren**.
- **Amboss mit 4 Feldern** im Quadrat: Obsidianit + Glasit + Frostium + Rubin (je ein Teil derselben Art) ergeben ein Schattenteil.
  Die volle Schattenrüstung hat damit auch den Rubin-Schutz.
- **Flüsse:** schmale, gewundene Flüsse ziehen sich durch alle Biome (auch Wüste, Schnee und Rubinwald) und münden ins Meer.
  Das Flussbett liegt 2-4 Blöcke unter dem Meeresspiegel, die Ufer steigen zum Gelände an (in Bergen als Schlucht).
  Im Aschebiom und an seinem Rand laufen sie aus.
- **Stufenwolken:** an der obersten Baugrenze ziehen langsam eckige Wolken über den Himmel. Statt einer flachen Schicht haben sie bis zu
  drei Stufen übereinander (unten breit, nach oben eingerückt). Nachts werden sie dunkel, in der Ferne verschwinden sie im Nebel.

## 1.32 – 14.10.2026
- **Weicheres Licht und weichere Schatten:**
  * Neues Himmelslicht: Es fällt von oben bis zum ersten festen Block, Laub schluckt einen Teil, und von dort breitet es sich zur Seite
    und nach unten aus. Unter Bäumen, Dächern und Überhängen liegen dadurch weiche Schatten (vorher blieb es bis 4 Blöcke unter
    einem Dach voll hell), Höhleneingänge werden nach innen allmählich dunkel.
  * „Weiches Licht“: Jede Ecke einer Fläche mittelt das Licht der angrenzenden freien Zellen. Fackel- und Lavalicht
    verlaufen dadurch fließend statt in Stufen je Block.
  * Ecken-Verdunklung und die dunkleren Seiten/Unterseiten sind etwas sanfter.
  * Fackellicht und Tageslicht werden weich überlagert, ohne harten Rand.
  * Tiere unter Bäumen oder Dächern werden je nach Tiefe sanft dunkler statt schlagartig.
- **Gröbere Pixel bei kleinen Tierteilen:** Borstenkamm, Schwänzchen und Ohren des Wildschweins sowie die Rückenhöcker des
  Magmakrokodils zeigen nicht mehr die ganze Textur verkleinert, sondern einen Ausschnitt mit derselben Pixelgröße wie der Körper.
- **Respawnkern-Symbol** mit nur noch einem Kristall.
- **Mehr Tannen im Schneebiom:** überall lockere Tannengruppen, über Wald-Gegenden dichter Tannenwald. Tannen wachsen jetzt auch dort,
  wo schon Schnee liegt (deswegen gab es bisher kaum welche).
- **Rand des Aschebioms am Wasser:** Statt einer senkrechten Aschewand bis zum Meeresgrund steigt die Asche jetzt mit dem Abstand zur
  Grenze stufenweise vom Grund bis zur Ascheebene an.

## 1.31 – 14.10.2026
- **Wildschwein statt Reh** (friedlich, 10 Herzen, 1-3 Fleisch): mit eigenen Texturen für jede Seite von Kopf und
  Körper, rosa Rüssel mit Nasenlöchern, hellen Hauern, Ohren, dunklem Borstenkamm über Kopf und Rücken, pendelndem Schwänzchen und kurzen
  Beinen mit dunklen Hufen. Spawnt wie vorher das Reh auf Grasboden. Rehe aus alten Spielständen werden zu Wildschweinen.
- **Größere Aschebiome:** die einzelnen Aschegebiete sind jetzt etwa 110-200 Blöcke groß (vorher 80-150), ihr Anteil an der Welt bleibt
  ungefähr gleich (rund 5 %).
- **Schnee und Wüste getrennt:** Auf Sand liegt nie mehr Schnee, und um jede Wüste liegt ein Gürtel ohne Schnee (Grasland), auch wo das
  Klima kalt ist. Schneebiom und Wüste grenzen nie direkt aneinander.
- **Volle Glasit-Rüstung:** 30 % schneller laufen (vorher 20 %).
- **Luft unter Wasser:** Ist der Kopf unter Wasser, leert sich über den Herzen ein blauer Balken in 10 Sekunden. Danach verliert man jede
  Sekunde ein Herz (Rüstung hilft nicht), der leere Balken blinkt. Über Wasser füllt er sich in 2 Sekunden wieder und verschwindet.

## 1.30 – 14.10.2026
- **Reh neu gestaltet**: geflecktes Fell, helle Brust und heller Bauch, Kopf mit Gesicht (Augen), großen Ohren mit rosa
  Innenseite und eigener Schnauze mit dunkler Nase, verzweigtes dunkles Geweih (Stange mit mehreren Sprossen), heller Schwanz, kräftigere
  Beine mit braun-hellem Verlauf und dunklen Hufen.
- **Neues Tier: Magmakrokodil** (friedlich, 10 Herzen) – nur im Aschebiom. Langer, flacher Körper mit dunklen Schuppen und glühenden Rissen
  (Texturen), Rückenhöcker, lange Schnauze, orange Augen, dreiteiliger Schwanz, der hin und her schwingt, kurze seitlich
  abstehende Beine. Es leuchtet leicht warm.
- **Nur noch eine Fleischsorte:** „Fleisch“ und „Gebratenes Fleisch“ (roh 1 Herz, gebraten 4 Herzen). Reh, Pinguin und Magmakrokodil
  lassen zufällig 1-3 Fleisch fallen; der Skorpion weiterhin eine Giftflasche. Reh- und Pinguinfleisch aus alten Spielständen wird beim
  Laden automatisch zu Fleisch bzw. gebratenem Fleisch.
- **Rehe überall in normalen Biomen:** Sie spawnen auf jedem Grasboden, nicht mehr nur im Wald unter Bäumen.
- **Alle Tiere springen einen Block hoch** (höherer Sprung; vorher schafften kleine Tiere die Stufe nicht immer).
- **Werkzeuge und Schwerter werden nicht mehr in der Hand** unten rechts gezeigt. Blöcke und andere Gegenstände schon.

## 1.29 – 14.10.2026
- **Tiere (friedlich, 10 Herzen):** Skorpione in der Wüste, Pinguine im Schneebiom, Rehe im Wald. Modelle aus Quadern mit den Felltexturen aus
 ; Rehe mit Geweih und Schwanz, Pinguine mit Schnabel, Flügeln und Füßen, Skorpione mit Scheren,
  6 Beinen und gebogenem Stachelschwanz. Sie stehen herum und laufen langsam in zufällige Richtungen; Beine (Pinguin: auch Flügel, dazu
  Watscheln) bewegen sich beim Laufen. Sie meiden Wasser, Lava und tiefe Kanten und springen auf Stufen von einem Block.
  * Erscheinen: Beim ersten Laden eines Chunks mit 10 % Wahrscheinlichkeit eine Gruppe von 2-4 Tieren
    (passender Boden: Sand, Schnee bzw. Gras unter Bäumen), dazu alle 20 s eine Gruppe 3-8 Chunks entfernt, solange in der Nähe weniger
    als 10 Tiere sind. Tiere werden gespeichert.
  * Angreifen: ein Tier antippen (Reichweite 4). Faust ½ Herz, Werkzeuge 1-2 Herzen, Schwerter je nach Material 2-4 Herzen. Getroffene
    Tiere leuchten rot auf, werden zurückgestoßen und laufen ein paar Sekunden schnell weg.
  * Beute: Reh 1-2 Rehfleisch, Pinguin 1-2 Pinguinfleisch, Skorpion eine Giftflasche.
- **Essen:** Fleisch in der Hand und antippen: roh 1 Herz, im Ofen gebraten 4 Herzen (gilt für Reh- und Pinguinfleisch).
- **Keine Erholung mehr von allein:** Leben kommt nur noch durch Essen zurück.
- **Gift-Schwert:** Schwert und Giftflasche zusammen ins Crafting-Gitter legen (auch 2x2) ergibt ein vergiftetes Schwert mit 5 Ladungen.
  Jeder Treffer verbraucht eine Ladung und vergiftet das Tier: 1 Herz Schaden pro Sekunde, bis zu 5 Herzen (vergiftete Tiere sind leicht
  grün). Solange Gift drauf ist, zeigt das Schwertsymbol oben rechts einen kleinen grünen Punkt (im Namen „+GIFT n“).
  Schwerter nutzen sich beim Schlagen ab.
- **Neue Schlagbewegung:** Die Hand schwingt zur Mitte und nach unten und dreht sich dabei bis zu 80 Grad nach vorn (0,3 s je Schlag).
- **Brennender Ofen gut sichtbar:** Solange er brennt, ist er ein eigener Block mit hellem Feuer in der Öffnung und glühendem Rand und
  leuchtet wie eine Fackel; danach wird er wieder zum normalen Ofen.
- **Rezeptbuch sortiert:** Grundlagen, Bauen, Werkzeuge (je Material Spitzhacke, Axt, Schaufel), Schwerter, Rüstung, Besonderes.

## 1.28 – 14.10.2026
- **Tür ohne unsichtbare Wand:** Fest ist nur noch die dünne Türplatte (3/16 Block). Geschlossen versperrt sie den Durchgang, offen steht sie an
  der Angelseite und man läuft daneben durch. Ebenso stoßen Amboss, Respawnkern und Grabstein nur noch mit ihrer wirklichen Form an.
- **Volle Baumkronen:** Laub zeigt jetzt auch die Flächen zu benachbartem Laub. Von hinten und durch Lücken sieht man die inneren Blätter
  statt leerer Löcher (mehr Dreiecke in Wäldern).
- **Gegenstand in der Hand räumlich:** Werkzeuge, Schwerter und Items werden als 1/16 dickes Pixelmodell gezeichnet (Vorder-, Rückseite
  und Kanten), Blöcke als kleiner Würfel; mit eigener Projektion vor der Welt und mit Tageslicht und Handfackel beleuchtet.
- **Schlag nach vorn:** Der Gegenstand kippt um den Griff vom Spieler weg nach vorn unten und bewegt sich dabei etwas in die Tiefe
  (statt nach links zu schwenken).
- **Weichere Geräusche:** Schritte, Schläge beim Abbauen und das Zerbrechen sind dumpfer (Höhen deutlich gedämpft), setzen langsamer ein
  und sind etwa halb so laut.
- **App-Symbol:** die Bruchstein-Textur aus dem Spiel (Launcher-Symbol in allen Auflösungen, auch als adaptives Symbol ab Android 8).

## 1.27 – 14.10.2026
- **Rezeptbuch so groß wie das Inventar:** 8 Spalten x 4 Reihen = 32 Rezepte pro Seite (vorher 18).
- **Hotbar halb durchsichtig** (Rahmen und Felder; das gewählte Feld bleibt deutlich, die Gegenstände voll sichtbar).
- **Neue Werkzeug- und Schwertbilder** (Spitzhacke, Schwert, Axt, Schaufel mit schwarzem Umriss), Kopf bzw. Klinge in den
  Farben des Materials (Holz, Stein, Eisen, Diamant, Obsidianit, Glasit, Frostium), Stiel und Griff aus Holz.
- **Inventar-Knopf oben rechts im neuen Stil:** kleines Schiefer-Feld mit 2x2-Raster statt des grauen Kreises; der MENU-Knopf im Inventar
  ebenso.
- **Holztür:** Rezept 3 Holzstämme übereinander (Werkbank). Wird als zwei Blöcke hoch gesetzt (zwei freie Zellen, fester Boden darunter) und
  sitzt an der Seite der Zelle, in die man schaut. Antippen öffnet und schließt sie (sie dreht sich um die Angel); offen kann man
  hindurchgehen. Oben ein kleines Fenster mit Sprossen zum Durchschauen. Abbauen (beide Hälften) gibt eine Tür; wird der Block darunter
  abgebaut, fällt die Tür heraus.
- **Grabstein beim Tod:** Statt alles auf den Boden fallen zu lassen, steht am Todesort ein Grabstein (erste freie oder flüssige Zelle ab
  den Füßen) mit allen Sachen: Inventar, Hotbar, Rüstung, Zweithand. Antippen öffnet ihn wie eine Truhe (48 Plätze); der Knopf mit dem Pfeil
  nimmt alles auf einmal (Rüstung direkt in freie Rüstungsplätze). Ein leerer Grabstein verschwindet beim Schließen; abgebaut fällt sein
  Inhalt heraus. Gilt nicht mit „Inventar behalten“. Grabsteine werden im Spielstand gespeichert.

## 1.26 – 14.10.2026
- **Gegenstand in der rechten Hand:** Der gewählte Hotbar-Gegenstand wird unten rechts gezeigt (links neben dem Sprung-Knopf).
  Werkzeuge und Schwerter mit dem Griff unten rechts und dem Kopf nach oben, Blöcke als kleiner Würfel (Oberseite hell, Seiten dunkler),
  andere Items (Barren, Fackeln …) aufrecht. Beim Laufen wippt die Hand mit.
- **Schlaganimation:** Beim Abbauen schlägt die Hand im Takt des Schlaggeräuschs (alle 0,27 s) nach vorn unten; Werkzeuge und Schwerter
  kippen dabei um den Griff. Beim Setzen eines Blocks gibt es einen einzelnen Schlag.
- **Neuer Stil für Inventar und Hotbar** (Aufteilung wie bisher): dunkler Schiefer mit Pixelrahmen und Eckbeschlägen,
  Felder dunkel eingesetzt mit hellerer Kante und kleinen Nieten in den Ecken, gewähltes Feld mit hellem, blaugrauem Rahmen. Gilt für
  Inventar, Werkbank, Ofen, Truhe, Amboss, Rezeptbuch, Hotbar und Zweithand. Leere Rüstungsplätze zeigen blasse Symbole.
- **Respawnkern:** neuer Block (Sockel mit Säule und türkisem Kristall). Rezept an der Werkbank: 8 Eisenbarren im Kreis, ein Diamant in
  der Mitte. Ist ein Respawnkern gesetzt, wird man nach dem Tod oben auf ihm wiederbelebt; bei mehreren auf einem zufälligen. Wird ein Kern
  abgebaut, zählt er nicht mehr. Ohne Kern wie bisher am Startpunkt der Welt. Die Kerne werden im Spielstand gespeichert.
- **Wasser dunkler und weniger durchsichtig** (Deckkraft 0,80 statt 0,65, Farbe etwa ein Viertel dunkler).

## 1.25 – 14.10.2026
- **Flüssigeres Nachladen:** Neue Gebiete werden im Hintergrund erzeugt und aufgebaut; beim Laufen ruckelt das Spiel kaum noch.
  Abbauen und Setzen direkt beim Spieler erscheinen weiterhin sofort.
- **Amboss:** Das Symbol im Inventar zeigt jetzt einen Amboss (Arbeitsfläche mit Horn, Hals, Fuß). Rezept: 9 Eisenbarren im 3x3-Gitter.
- **Eisenblock entfernt:** Rezepte, Katalog und Block sind weg. Eisenblöcke aus 1.24 verschwinden beim Laden (in der Welt und im Inventar).
- **Schattenrüstung statt freiem Kombinieren:** Der Amboss hat drei Felder. Je ein Obsidianit-, Glasit- und Frostium-Teil derselben Art
  (z.B. drei Helme, Reihenfolge egal) ergeben ein Schattenteil: Schattenhelm, Schattenbrustpanzer, Schattenhose, Schattenstiefel.
  Die Schattenrüstung ist schwarz, hat die Rüstungspunkte von Obsidianit, hält anderthalbmal so lange und zählt für die Set-Wirkungen als
  Obsidianit, Glasit und Frostium zugleich: Eine volle Schattenrüstung macht immun gegen Lava, schneller und immun gegen Fallschaden.
  Teile aus 1.24 mit übertragenen Wirkungen behalten diese, neue lassen sich so nicht mehr bauen.

## 1.24 – 14.10.2026
- **Goldschwert entfernt** (Rezept, Katalog). Ein vorhandenes Goldschwert verschwindet beim Laden des Spielstands.
- **Koordinaten abschaltbar:** neuer Schalter „KOORDINATEN: AN/AUS“ in den Optionen des Hauptmenüs.
- **Neuer Sprung-Knopf** (dunkle Fläche, heller Rahmen, weißer Pfeil), halb durchsichtig; beim Drücken etwas deutlicher.
- **Ton-Knopf oben links entfernt.** Die Lautstärke (0 = stumm) steht in den Optionen. Der MENU-Knopf im Inventar und die Koordinaten
  rücken an den linken Rand.
- **Texturen zufällig gedreht:** Flächen ohne Richtung (Stein, Erde, Sand, Kies, Asche, Schnee, Bruchstein, Grundgestein, Laub, Erze,
  Grasoberseite, Baumstamm-Schnitt, Sandstein-Oberseite) werden je Block zufällig um 0/90/180/270 Grad gedreht und evtl. gespiegelt
  (fest je Position). Große Flächen sehen dadurch nicht mehr wie ein Raster aus. Grasseiten, Holz, Bretter, Öfen usw. bleiben ausgerichtet.
- **Eisenblock und Amboss:**
  * Eisenblock: 9 Eisenbarren im 3x3-Gitter (und zurück: Eisenblock allein ergibt 9 Barren). Abbau mit mindestens Steinspitzhacke.
  * Amboss: 9 Eisenblöcke im 3x3-Gitter (an der Werkbank). Eigene Form aus Fuß, Hals und Arbeitsfläche. Antippen öffnet den Amboss.
  * Im Amboss legt man zwei Rüstungsteile derselben Art (z.B. zwei Helme) ein. Das Ergebnis ist das Teil mit mehr Rüstungspunkten, und es
    trägt zusätzlich die Sonderwirkungen beider Teile: Obsidianit (Lava), Glasit (Tempo), Frostium (kein Fallschaden). So lässt sich z.B.
    ein Obsidianit-Helm mit Frostium und Glasit bauen. Eine Wirkung gilt, wenn alle vier getragenen Teile sie haben (eigenes Material
    oder übertragen). Übertragene Wirkungen zeigen farbige Punkte oben rechts am Symbol und stehen im Namen (z.B. „OBSIDIANIT-HELM +FROSTIUM“).
    Rüstungswert und Abnutzung kommen vom Grundteil.

## 1.23 – 13.10.2026
- **Einstellungen je Welt über ein Zahnrad:** Auf jeder vorhandenen Weltkarte im Startmenü sitzt unter dem Löschen-Kreuz ein gleich großer
  Knopf mit Zahnrad. Er öffnet „WELT N: EINSTELLUNGEN“ mit drei Schaltern: „Alle Rohstoffe“, „Unsterblich“ und „Inventar behalten“, dazu
  SPEICHERN und ZURUECK. Dieselben drei Schalter gibt es beim Erstellen einer neuen Welt.
  * Die Einstellungen stehen in einer eigenen kleinen Datei je Welt und gelten ab dem nächsten Betreten der Welt.
  * „Inventar behalten“ gilt jetzt je Welt; der bisherige Schalter in den Optionen entfällt. Welten ohne eigene Einstellung übernehmen
    beim ersten Öffnen den alten Optionen-Schalter, Welten aus 1.21/1.22 ihren Gottmodus.
- **Das Wort „Gottmodus“ ist weg:** keine Anzeige mehr unter den Koordinaten, der Erstellen-Bildschirm heißt „NEUE WELT N“.
- **Unsterblich:** Herzen und Rüstungsanzeige über der Hotbar werden ausgeblendet.

## 1.22 – 12.10.2026
- **Frostium gibt weiße Kristalle:** Das Frostium-Erz lässt jetzt „Frostium-Kristall“ fallen, ein Büschel aus drei weißen Eiskristallen
  (vorher ein einzelner, erzartiger Brocken). Vorhandenes Frostium im Inventar wird automatisch zu Kristallen (gleicher Gegenstand,
  neues Bild und neuer Name). Rezepte bleiben gleich.
- **Schwerter** für Holz, Stein, Eisen, Gold, Diamant, Obsidianit, Glasit und Frostium. Rezept: zwei Material
  übereinander, darunter ein Stock (Werkbank nötig). Schaden je Treffer und Haltbarkeit sind schon festgelegt (Holz 2 Herzen/59, Stein
  2,5/131, Eisen 3/250, Gold 2/32, Diamant 3,5/1561, Obsidianit/Glasit/Frostium 4/3122), werden aber erst mit Gegnern wichtig.

## 1.21 – 12.10.2026
- **Gottmodus, wählbar beim Erstellen einer Welt:** Tippt man im Startmenü auf „NEUE WELT“, erscheint erst ein Bildschirm mit zwei Schaltern
  (beide zunächst aus), dann „ERSTELLEN“ oder „ZURUECK“:
  * **Alle Rohstoffe:** Das Rezeptbuch wird zum Katalog aller 80 Blöcke und Items (Erze, Edelsteine, Werkzeuge, Rüstung, Treppen, Leitern …),
    alles gratis und ohne Werkbank. Karte antippen wählt gleich einen ganzen Stapel (Werkzeuge und Rüstung einzeln), der grüne Haken legt
    ihn ins Inventar. Das normale Crafting-Gitter funktioniert weiter wie gewohnt.
  * **Unsterblich:** kein Schaden durch Fallen, Lava oder Brennen.
  Die Einstellung gehört zur Welt, wird im Spielstand gespeichert und lässt sich danach nicht mehr ändern. Im Spiel steht unter den Koordinaten,
  welcher Gottmodus aktiv ist. Bestehende Welten bleiben normal.

## 1.20 – 12.10.2026
- **Fackeln direkt aus der Zweithand setzen:** Hält die Hand (gewählter Hotbar-Platz) keinen Block, also leer, ein Werkzeug oder ein Item,
  setzt kurzes Antippen eine Fackel aus der Zweithand (an die Wand oder auf den Boden). Mit einem Block in der Hand wird wie bisher der Block
  gesetzt. Die Fackel wird aus der Zweithand verbraucht.
- **Name des Gegenstands in der Hand:** Solange im Inventar ein Stapel „in der Hand“ schwebt (angetippt oder mit dem Controller aufgenommen),
  steht sein Name mittig über dem Inventar, z.B. „BRUCHSTEIN“ oder „DIAMANTSPITZHACKE“. Alle Blöcke und Items haben deutsche Namen
  (Umlaute als AE/OE/UE, weil die Pixelschrift keine Umlaute hat).

## 1.19 – 12.10.2026
- **Seltene Erze auf y = 0 bis 16:** Diamant, Frostium, Glasit und Obsidianit entstehen jetzt alle auf dieser Höhe (vorher Diamant 0-15,
  die anderen drei 0-11). Gilt für neu erzeugte Chunks. Die untersten Schichten bleiben teils Grundgestein.
- **Zweithand:** neuer Platz links neben der Hotbar, nur für Fackeln. Liegen dort Fackeln, leuchtet es rund um den Spieler wie eine
  gesetzte Fackel (mit dem Abstand schwächer werdend, etwa 12 Blöcke weit). Das Licht wirft keine Schatten und scheint daher auch durch
  dünne Wände. Die Fackeln werden dabei nicht verbraucht.
  * Im Spiel: Zweithand antippen tauscht sie mit dem gewählten Hotbar-Platz (wenn dort Fackeln liegen oder er leer ist).
  * Im Inventar: eigener Platz in der Ausrüstungsspalte unter den Rüstungsplätzen (auf Höhe der Hotbar), in der Truhe links der Hotbar;
    hineinziehen lassen sich nur Fackeln. Auch mit dem Controller erreichbar.
  * Beim Tod fällt die Zweithand mit heraus (außer mit „Inventar behalten“). Sie wird im Spielstand gespeichert.
- Todesbildschirm: Mit „Inventar behalten“ steht dort jetzt „DEINE SACHEN SIND NOCH IM INVENTAR“.

## 1.18 – 12.10.2026
- **Mehr Höhleneingänge in Wüste, Schneebiom und Aschebiom.** Bisher fraßen sich Höhlen nur durch Stein, Erde und Gras, also nie durch die
  Sand- und Sandsteinschicht der Wüste oder die Ascheschicht. Jetzt gehen sie auch durch Sand, Sandstein, Asche und Schnee. Dazu kommen in
  diesen drei Biomen eigene schräge Stollen (45-60 Grad), die von der Oberfläche bis auf y = 28-45 hinabführen und unten in einer kleinen
  Kammer enden. Gilt für neu erzeugte Chunks.
- **Schalter „Inventar behalten“** in den Optionen des Hauptmenüs: Ist er an, fällt beim Tod nichts heraus. Inventar, Hotbar und Rüstung
  sind nach dem Wiederbeleben vollständig da. Die Einstellung gilt für alle Welten.
- **Fünfte Inventarreihe:** 8 Plätze mehr (jetzt 4 Reihen Rucksack plus Hotbar, 40 Plätze), auch im Truhen-Bildschirm. Die Rüstungsplätze
  stehen jetzt in den oberen vier Reihen. Alte Spielstände laden normal, die neue Reihe ist dann leer.
- **Fackeln an der Wand:** Tippt man mit einer Fackel die Seite eines ganzen Blocks an, hängt sie schräg an der Wand.
  Oben auf einen Block gesetzt, steht sie wie bisher. Wird der Block abgebaut, fällt die Fackel herunter. Sie leuchtet genauso hell.
- **Rezeptbuch und Hotbar:** Zutaten in Hotbar und Rucksack werden mitgezählt. Behoben: Ein Stapel, den man gerade „in der Hand“ hielt (z.B. mit
  dem Controller aus der Hotbar aufgenommen), wurde beim Öffnen des Buchs nicht mitgezählt. Jetzt kommt er vorher ins Inventar zurück.

## 1.17 – 12.10.2026
- **Welten bleiben bei Updates erhalten:** Jede neue Version lässt sich einfach über die alte installieren, ohne vorher zu deinstallieren.
  Die automatische Sicherung von Android ist abgeschaltet, sie spielte beim Neuinstallieren alte Stände der Welten zurück.
  **Einmalig** muss die alte Version noch deinstalliert werden.
- **Koordinatenanzeige** oben links neben dem Ton-Knopf: X, Y und Z (Blockposition der Füße), im Spiel bei geschlossenem Inventar.
- **Knopf „SPIEL VERLASSEN“** im Startmenü (rechts neben OPTIONEN) beendet die App; auch mit dem Controller-Cursor bedienbar.

## 1.16 – 12.10.2026
- **Bessere Leistung: nur noch Sichtbares zeichnen.** Gezeichnet wird nur noch, was im Blickfeld liegt, auch beim Wasser. Geradeaus
  blickend ist das nur noch etwa ein Drittel der Welt.
- **Neue Asche-Textur** vom 12.10. (dunkles Grau mit orange glimmenden Glutnestern).
- **Karge, abgestorbene Bäume im Aschebiom:** nackte Stämme (3–6 Blöcke hoch) ohne Krone, teils mit 1–2 kurzen Aststummeln;
  im Schnitt etwa ein Baum auf 1,5 Chunks. Sie lassen sich wie andere Bäume fällen.
- **Neue Axt-Symbole:** hohes Blatt links vom Stiel mit heller Schneide und dunklem Hals, für alle Materialien.

## 1.15 – 12.10.2026
- **Rezeptbuch stellt direkt her:** Rezept wählen (mehrfach antippen = mehrfach herstellen) und den grünen Haken unten antippen: Die Gegenstände
  werden sofort hergestellt und ins Inventar gelegt; das Buch bleibt offen. Die Zutaten kommen aus dem Inventar. Fehlen Zutaten oder passt
  das Ergebnis nicht mehr ins Inventar, passiert nichts (leises Klicken). Rezepte mit 3x3-Muster brauchen weiterhin die Werkbank.
- **Inventar mit dem Controller:** In Inventar, Werkbank, Ofen und Truhe springt die Auswahl (gelber Rahmen) mit dem linken Stick oder dem
  Steuerkreuz von Feld zu Feld. **A** nimmt einen Stapel auf; der Stapel bleibt in der Hand, bis man ihn mit **A** auf einem Feld ablegt
  (zusammenführen oder tauschen). **X** nimmt den halben Stapel bzw. legt ein einzelnes Stück ab. Auf dem Ergebnisfeld stellt A her, auf der
  Ofen-Ausgabe entnimmt A, auf dem Mülleimer löscht A den Stapel in der Hand, der Buch-Knopf öffnet das Rezeptbuch (dort mit Zeiger).
  **B** geht zurück bzw. schließt (der Stapel in der Hand kommt ins Inventar), **Y** schließt das Inventar.

## 1.14 – 12.10.2026
- **Controller-Unterstützung** (Xbox, PlayStation und andere Android-Gamepads, per Bluetooth oder Kabel; jederzeit an- und abstecken):

  | Xbox | PlayStation | Funktion |
  |---|---|---|
  | linker Stick | linker Stick | laufen (in Menüs/Inventar: Zeiger bewegen) |
  | rechter Stick | rechter Stick | umsehen |
  | A | Kreuz | springen / hochklettern (in Menüs/Inventar: antippen, gehalten ziehen) |
  | RT | R2 | gedrückt halten = abbauen |
  | LT | L2 | setzen bzw. Werkbank/Ofen/Truhe öffnen (gehalten wiederholt) |
  | LB / RB | L1 / R1 | Hotbar links / rechts (auch Steuerkreuz links/rechts) |
  | Y | Dreieck | Inventar öffnen/schließen |
  | B | Kreis | zurück (Rezeptbuch, Inventar, Optionen) |
  | Start / Menü | Options | speichern und ins Hauptmenü |

  Auf dem Todesbildschirm belebt A wieder. Der Touch-Joystick hat Vorrang, wenn beides gleichzeitig benutzt wird.
- **Kleinere Auswahl bei kleinen Blöcken:** Fackeln, Setzlinge, verbrannte Büsche und Leitern bekommen einen Auswahlrahmen (und Risse)
  in ihrer eigenen Größe statt eines ganzen Würfels. Man trifft sie auch nur noch dort; daneben zielt man durch sie hindurch.
- **Optionen im Hauptmenü:** Sichtweite 4–16 Chunks (Standard 8) und Lautstärke 0–100 (Standard 80), per Regler oder [-]/[+];
  wird gespeichert. Der Nebel passt sich der Sichtweite an. Damit große Sichtweiten nicht den Speicher füllen, werden
  unveränderte Chunks weit außerhalb wieder freigegeben (veränderte bleiben für den Spielstand im Speicher).
- **Neue Bruchstein-Textur** (auch als Grundlage der Ofenseite).

## 1.13 – 10.10.2026
- **Aschebiom wesentlich kleiner:** eigenes, feineres Rauschen und höhere Schwelle.
  Wüste und Schneebiom bleiben bei rund 11 %.
- **Übergang nicht mehr fleckig:** Statt verstreuter Asche- und Erdflecken gibt es jetzt eine zusammenhängende, leicht gewellte Grenze
  (glattes Rauschen mit etwa 9 Blöcken Wellenlänge): Asche, davor ein schmaler Saum verbrannter Erde, dann der normale Boden.
  Auch die Küste ist jetzt eine glatte Linie statt einzelner Asche-Inselchen. Lava hält weiterhin Abstand zu Wasser.

## 1.12 – 10.10.2026
- **Gegenstände fallen heraus:** Beim Abbauen landet nichts mehr direkt im Inventar. Alles, was ein Block hergibt, fällt als schwebender
  Gegenstand heraus und wird eingesammelt, wenn man nah genug herangeht: der Block selbst bzw. sein Ertrag, Setzlinge aus
  Laub, Fackeln, Setzlinge und Leitern, die daran hingen, sowie der ganze Inhalt von Truhen und Öfen. Truhen und Öfen lassen sich dadurch
  auch mit vollem Inventar abbauen. Gegenstände am Boden verschwinden nach 5 Minuten; höchstens 256 liegen gleichzeitig herum.
- **Bäume fällen:** Baut man einen Baumstamm ab, fallen alle Stammblöcke direkt darüber mit (bis zur ersten Lücke, höchstens 32).
  Jeder lässt einen Stamm fallen und nutzt das Werkzeug in der Hand um 1 ab (zerbricht es, hört das Fällen auf).
  Seitliche Äste großer Bäume bleiben stehen; das Laub zerfällt danach wie gewohnt.
- **Sandstrände statt Kiesstränden:** Wo früher Kiesstrände lagen, ist jetzt Sand; nur stellenweise liegen kleine Kiesflecken darin
  (etwa ein Siebtel der früheren Kiesstellen).

## 1.11 – 10.10.2026
- **Weicher Übergang am Aschebiom:** Statt einer harten Kante läuft das Biom über etwa 15–25 Blöcke aus. Davor liegen Ascheflecken und
  verbrannte, kahle Erde im Gras, Sand oder Kies; im Wasser davor entstehen kleine Asche-Inselchen (unregelmäßige Küste); innen am Rand
  mischen sich Flecken verbrannter Erde unter die Asche. Das Muster ist fleckig (grobe 3x3-Flecken plus Einzelpixel), nicht gestreift.
- **Wasser und Lava berühren sich nicht mehr:** Ein Lavasee entsteht nur, wenn im Umkreis von 3 Blöcken (auch etwas darunter und darüber)
  kein Wasser ist.
- **Seltene Erze etwas häufiger:** Obsidianit, Glasit und Frostium in jedem 2. statt jedem 3. Chunk ihres Bioms; Diamant bekommt zusätzlich
  zur bisherigen Ader in jedem 2. Chunk eine weitere.

## 1.10 – 09.10.2026
- **Häufigere Höhlen:** Statt jedem 15. Gebiet bekommt jetzt jedes 5. ein Höhlensystem.
- **Schönere Erztexturen:** Die Erze sind jetzt 4–5 einzelne Klumpen mit dunklem Rand und hellem Glanz links oben, die alle mindestens
  2 Pixel vom Rand entfernt liegen. Dadurch ziehen sich keine Flecken mehr über die Blockkanten.

## 1.9 – 09.10.2026
- **Neue Asche-Textur:** dunkles, fleckiges Grau mit orange glimmenden Glutnestern (16x16).
- **Kein Wasser mehr im Aschebiom:** Meere und Seen werden dort bis zum Meeresspiegel mit Asche aufgefüllt (flache Ascheebenen).
- **Etwas mehr Lava:** 3 Versuche je Gebiet zu je 1/2 (vorher 2 zu je 2/3), und Lavaseen entstehen jetzt auch auf den Ascheebenen in Höhe
  des Meeresspiegels. Seen berühren sich nicht, damit sie klein bleiben.
- **Wüste, Schneebiom und Aschebiom je etwa 10 %** der Fläche (je Welt etwa 7–17 %).

## 1.8 – 09.10.2026
- **Wüste, Schneebiom und Aschebiom haben jetzt je ein eigenes Rauschen** und sind deutlich häufiger: im Mittel Wüste und Asche je etwa 15 %,
  Schnee etwa 18 %. Je Welt schwankt das etwa zwischen 11 und 24 %. Die Wüste aus dem Klima wird zur Savanne.
- **Schneebiom abwechslungsreicher:** Liegt es über einer Wald-Gegend, wachsen dort verschneite Fichten (etwas lichter als im Wald), und das
  Gelände ist dort hügeliger; sonst bleibt es eine offene, flachere Schneelandschaft.
- **Glasit und Frostium getauscht:** volle **Glasit**-Rüstung lässt einen jetzt 20 % schneller laufen, volle **Frostium**-Rüstung macht immun
  gegen Fallschaden. Nur volle Obsidianit-Rüstung schützt weiterhin vor Lava.
- **Neue Texturen:** Gras (Seite), Erde, Stein, Baumstamm, Holzplanken und Blätter sind neu gestaltet
   (16x16). Gras oben und die Jahresringe des Stamms sind passend dazu berechnet.
  Alle Erze liegen jetzt auf der neuen Steintextur; die Werkbank benutzt die neuen Bretter.
- Hinweis: In bestehenden Welten bleibt das Gelände dort, wo schon gebaut wurde; anderswo entstehen die neuen Biome (Kanten möglich).

## 1.7 – 09.10.2026
- **Neues Erz Frostium** nur unter dem Schneebiom (Tundra), genauso selten wie Obsidianit unter der Asche und Glasit unter der Wüste:
  Stein mit weißen Punkten, nur mit Diamant- (oder besserer) Spitzhacke abbaubar. Es lässt **Frostium** fallen (weiß-eisblauer Kristall),
  das ohne Schmelzen direkt verarbeitet wird.
  - **Frostium-Werkzeuge** (Spitzhacke, Axt, Schaufel) so stark wie Obsidianit und Glasit.
  - **Frostium-Rüstung** mit denselben Rüstungspunkten wie Obsidianit und Glasit; **volle Frostium-Rüstung lässt einen 20 % schneller laufen**
    (an Land). Sie schützt nicht vor Fall- oder Lavaschaden über den normalen Rüstungsschutz hinaus.
- Im Schneebiom liegt jetzt überall eine Schneedecke (vorher hing das an der Temperatur der einzelnen Spalte).
- **Wüste, Schneebiom und Aschebiom sind gleich häufig:** im Mittel bedecken sie je etwa 7 % der Fläche.
  Dafür wurde das Aschebiom etwas seltener. Wüste und Tundra entstehen weiter aus dem Klima, deshalb schwankt ihr Anteil
  von Welt zu Welt; gleich ist er im Durchschnitt.

## 1.6 – 09.10.2026
- **Neues Biom „Aschebiom“:** heruntergekommene Ödnis aus **Asche** (neuer Block, mit Schaufel abbaubar). Liegt über einem eigenen,
  großräumigen Rauschen über allen anderen Biomen; etwa 6 % der Welt, in Gebieten von ein paar hundert Blöcken. Keine Bäume, kein Schnee.
  - **Lavaseen:** klein und flach (Radius 2–4 Blöcke, 1–2 Blöcke tief, am Rand nur 1), nur auf ebenem Grund, damit die Lava ringsum gehalten wird.
  - **Verbrannte Büsche:** 1 Block groß, braun, auf der Asche; man läuft hindurch, sie brechen sofort und lassen nichts fallen.
- **Obsidianit** entsteht nur noch unter dem Aschebiom (in etwa jedem dritten Chunk dort eine kleine Ader unter y = 12).
- **Volle Obsidianit-Rüstung macht immun gegen Lava** (kein Lavaschaden, kein Nachbrennen).
- **Neues Erz Glasit** nur unter der Wüste, genauso selten wie Obsidianit unter der Asche: Stein mit hellgrünen Punkten, nur mit
  Diamant- (oder besserer) Spitzhacke abbaubar. Es lässt **Glasit** fallen (grünes Erz), das ohne Schmelzen direkt verarbeitet wird.
  - **Glasit-Werkzeuge** (Spitzhacke, Axt, Schaufel) so stark wie Obsidianit (Geschwindigkeit 11, Haltbarkeit 3122).
  - **Glasit-Rüstung** mit denselben Rüstungspunkten wie Obsidianit; **volle Glasit-Rüstung macht immun gegen Fallschaden** (aber nicht gegen Lava).
- Hinweis: In bestehenden Welten erscheinen Aschebiom und Glasit nur in Gegenden, die noch nicht verändert wurden; an Stellen, an denen schon gebaut
  oder abgebaut wurde, bleibt das alte Gelände (dort kann eine Kante zum neuen Gelände entstehen).

## 1.5 – 09.10.2026
- **Mehrfach herstellen:** Im Rezeptbuch wählt das erste Antippen einer Rezeptkarte das Rezept, jedes weitere Antippen derselben Karte
  erhöht die Menge um eins (so oft die Zutaten reichen). Der grüne Knopf legt dann entsprechend viele Zutaten je Feld ins Gitter, und das
  Ergebnisfeld zeigt die ganze Menge (z.B. 2x Werkbank). Beim Herausnehmen werden alle Sätze auf einmal hergestellt.
  Das gilt auch, wenn man die Zutaten von Hand mehrfach je Feld hineinlegt. Werkzeuge und Rüstung stapeln nicht und gehen weiterhin einzeln.
- **Gras wächst nach:** Erde, die Licht von oben bekommt und Gras in der Nähe hat (1 Block seitlich, 1 tiefer bis 3 höher), wird mit der Zeit
  wieder zu Gras – einzelne Lücken nach etwa einer Minute, größere Flächen wachsen langsam von den Rändern her zu.
  Gras unter einem darauf gesetzten festen Block wird mit der Zeit zu Erde.
- **Leitern:** Rezept 6 Stöcke, 2 breit und 3 hoch (an der Werkbank) = 1 Leiter. Leitern hängen an der Seite eines ganzen Blocks
  (dorthin tippen). Hochklettern: Springen halten oder den Joystick nach vorn drücken; sonst rutscht man langsam hinunter.
  Auf der Leiter gibt es keinen Fallschaden. Wird der Block dahinter abgebaut, fällt die Leiter ab (ins Inventar).

## 1.4 – 09.10.2026
- **Leben:** 10 Herzen (20 Punkte) über der Hotbar, halbe Herzen möglich. Bei wenig Leben zittern die Herzen, bei Schaden blitzt der Bildschirm rot.
- **Fallschaden:** 1 Punkt (halbes Herz) je Block über 3,5 Blöcken Fallhöhe. Wasser und Lava fangen den Fall ab.
- **Lavaschaden:** beim Eintauchen sofort und dann alle 0,5 s 4 Punkte (2 Herzen). Danach brennt man noch 8 s weiter (1 Punkt je Sekunde),
  Wasser löscht das Feuer. Ohne Rüstung ist man nach etwa 2,5 s in Lava tot.
- **Erholung:** nach 6 s ohne Schaden 1 Punkt alle 3 s (es gibt keinen Hunger).
- **Tod:** „DU BIST GESTORBEN“ mit Knopf „WIEDERBELEBEN“. Man erscheint am Startpunkt der Welt; alles aus Inventar und Rüstung fällt am Ort des Todes zu Boden
  (in Lava verbrennt es). Liegengebliebene Sachen verschwinden nach 5 Minuten und werden nicht gespeichert.
- **Rüstung aus Eisen, Diamant und Obsidianit:** Helm, Brustpanzer, Hose, Stiefel (an der Werkbank).
  Im Inventar gibt es links neben dem 2x2-Gitter vier Rüstungsplätze (leere Plätze zeigen blass, was hineingehört).
  Rüstungspunkte: Eisen 15, Diamant 20, Obsidianit 24; jeder Punkt fängt 3,5 % Schaden ab (Eisen 52 %, Diamant 70 %, Obsidianit 84 %).
  Gilt für Lava, Brennen und auch für Fallschaden. Rüstung nutzt sich bei Treffern ab (Haltbarkeitsbalken).
  Über der Hotbar rechts zeigt eine Rüstungsleiste die Punkte an.
- **Treppen aus Holz, Stein und Bruchstein:** 6 Blöcke als Stufe ergeben 4 Treppen (auch gespiegelt). Die hohe Seite zeigt beim Setzen in Blickrichtung.
  Man läuft Treppenstufen (und andere Kanten bis 0,6 Block) ohne Springen hoch.
- **Blöcke in Wasser und Lava setzen:** Trifft der Blick keinen festen Block in Reichweite (tiefes Wasser, Lavasee), wird der Block in die erste
  Wasser-/Lavazelle gesetzt, auf die man schaut (sie wird umrandet). Wie bisher ersetzt ein Block auch Flüssigkeit, wenn man an einen festen Block setzt.
- **Lichtfehler behoben:** Nachts leuchteten die Ecken von Blöcken an der Oberfläche.
- Alte Spielstände laden weiter (ohne Rüstung, mit vollem Leben; der Startpunkt wird beim ersten Wiederbeleben gesucht).

## 1.3 – 09.10.2026
- Spitzhacke, Axt und Schaufel aus Obsidianit (Geschwindigkeit 11, Haltbarkeit 3122).

## 1.2 – 09.10.2026
- Neues Erz **Obsidianit** (dunkelviolette Punkte, nur unter y = 12, etwa 7-mal seltener als Diamant, nur mit Diamant-Spitzhacke abbaubar).
- Gras etwas dunkler und weniger grell.
- Seed-Hinweis im Startmenü entfernt, dafür Versionsnummer im Startmenü.
- Glas (Sand im Ofen) war schon vorhanden und ist durchsichtig.

## 1.1 – 09.10.2026
- Neue Touch-Steuerung: rechts gedrückt halten = abbauen, kurz tippen = setzen bzw. Werkbank/Ofen/Truhe öffnen; nur noch der Sprung-Knopf rechts.
- Lava in Höhlen unter y = 10, leuchtend, fließend (bis 3 Blöcke, nach unten fallend), wird an Wasser zu Stein.
- In Lava: langsam, Bildschirm orange.

## 1.0 – 07.10.2026
- Stand vor der Versionierung: Weltgenerierung, Höhlen, Erze, Bäume, Biome, Tag und Nacht, Inventar, Crafting mit Rezeptbuch,
  Werkzeuge (Holz bis Diamant), Ofen, Truhen, Fackeln, Setzlinge, Geräusche, Startmenü mit drei Weltplätzen.
