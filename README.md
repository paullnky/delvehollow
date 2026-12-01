# Delvehollow (Android, C++ / OpenGL ES 3)

## APK bauen
1. Android Studio öffnen → *Open* → diesen Ordner wählen.
2. SDK Manager: **Android 16 (API 36)**, unter *SDK Tools* **NDK 26.1.10909125** und **CMake** installieren.
3. Falls Studio ein Gradle-/AGP-Update vorschlägt: annehmen.
4. *Build → Build Bundle(s) / APK(s) → Build APK(s)*
   → `app/build/outputs/apk/debug/app-debug.apk`
   Oder Handy per USB (USB-Debugging an) anschließen und auf ▶ drücken.

## Steuerung (Querformat)
- Linker Daumen: Joystick (erscheint dort, wo du tippst)
- Rechter Daumen ziehen: umsehen
- **Abbauen:** rechte Bildschirmhälfte gedrückt halten (ohne vorher zu wischen), bis der anvisierte Block zerbricht (Risse zeigen den Fortschritt).
  Nach etwa 0,3 s beginnt das Abbauen; danach darfst du mit demselben Finger weiter zielen.
- **Setzen:** rechte Bildschirmhälfte kurz antippen setzt den in der Hotbar gewählten Block an den anvisierten Block.
  Zeigt das Fadenkreuz auf eine Werkbank, einen Ofen oder eine Truhe, öffnet kurzes Antippen sie stattdessen.
- Rechts gibt es nur noch einen grauen Knopf, tief in der Daumenecke: **Pfeil nach oben** = springen (im Wasser bzw. in Lava:
  nach oben schwimmen, am Ufer hinaus auf die Kante springen). Mit dem Finger auf dem Knopf kannst du gleichzeitig ziehen, um dich umzusehen.
- **Aus dem Wasser springen:** Schwimm gegen eine Kante (ein Block bündig mit der Wasserfläche oder einen Block darüber) und halte **Springen**:
  Dann springst du hinaus und landest oben auf dem Block. Dafür musst du dich gegen die Kante bewegen (Joystick) und mit dem Oberkörper aus dem Wasser
  ragen; über der Kante müssen zwei Blöcke frei sein. Zwei Blöcke hohe Ufer bleiben unerreichbar, und ohne Bewegung gegen die Kante schwimmst du wie bisher nur nach oben.
- Die Kamera wippt beim Laufen leicht (ein Schritt = ein Wippen, dazu minimal seitlich und geneigt); im Stehen, im Wasser und in der Luft ruht sie,
  nach hartem Landen federt sie kurz ab. Das Zielen (Fadenkreuz) bleibt davon unberührt.
- Oben links der Lautsprecher (Ton an/aus), oben rechts der Rucksack (Inventar). Im Inventar kommt oben links der Knopf **MENU** dazu.
- Hotbar unten Mitte: Slot antippen = Blocktyp wählen
- **Zurück-Taste bzw. Zurück-Geste:** schließt erst Rezeptbuch und Inventar, dann speichert sie und bringt dich ins Startmenü.
  Im Startmenü beendet sie die App.

Texturen werden beim Start prozedural erzeugt (Atlas.h), keine Asset-Dateien nötig.

## Startmenü und Welten
Beim Start erscheint das Menü **DELVEHOLLOW** vor einer Wand aus Stein- und Bruchsteinblöcken, mit drei Weltplätzen:
- **Leerer Platz → NEUE WELT:** Es wird eine neue Welt mit einem **zufällig gewürfelten Seed** erzeugt (der Seed unterscheidet sich immer von denen
  deiner anderen Welten). Ein Ladebalken zeigt, wie weit Startpunkt-Suche und Erzeugung der Umgebung sind.
- **Belegter Platz → SPIELEN:** lädt die Welt mit Position, Inventar, Öfen, Truhen und allen Änderungen. Der Seed steht auf der Karte.
- **X oben rechts auf der Karte:** löscht die Welt. Der erste Tipp fragt nach („LOESCHEN? NOCHMAL TIPPEN“), erst der zweite löscht.
  Ohne zweiten Tipp verfällt die Abfrage nach vier Sekunden.
Jede Welt hat ihr eigenes Inventar und ihre eigenen Bauten. Ein Spielstand der früheren Ein-Welt-Version wird automatisch Welt 1.

## Speichern
Die aktive Welt wird automatisch gespeichert (beim Verlassen der App, beim Wechsel ins Menü und alle 30 s nach Änderungen).
Gespeichert werden Position, Blickrichtung, gewählter Slot, Inventar, Öfen, Truhen, die Tageszeit, die Restzeit gepflanzter Setzlinge und alle von dir veränderten Chunks, je Welt in einer eigenen Datei
(`world1.sav` bis `world3.sav` im internen App-Speicher). Alles andere entsteht beim Laden aus dem Seed neu. Einzelne Welten löschst du im Menü;
alles auf einmal: App-Daten löschen (Einstellungen → Apps → Delvehollow → Speicher).

## APK ohne Android Studio (über GitHub)
1. Auf github.com ein neues (privates) Repository anlegen und den Inhalt dieses Ordners hochladen
   (inkl. des versteckten Ordners `.github`).
2. Tab **Actions** → *APK bauen* → läuft automatisch (ca. 5–10 Min.), sonst *Run workflow*.
3. Im fertigen Lauf unter **Artifacts** `Delvehollow-APK` herunterladen, entpacken, `app-debug.apk` aufs Handy kopieren.
4. Installieren: Dateimanager öffnen, APK antippen, "Aus dieser Quelle installieren" erlauben.

## Inventar, Abbaueffekt, Texturen
- Abgebaute Blöcke landen im Inventar (Gras gibt Erde, Wasser lässt sich nicht einsammeln). Gesetzte Blöcke werden verbraucht: keine unendlichen Ressourcen.
- Die Hotbar zeigt die ersten 8 Plätze mit Stückzahl. Der Rucksack-Button oben rechts öffnet das Inventar (32 Plätze, Stapel bis 64):
  Platz antippen = aufnehmen, anderen Platz antippen = ablegen / zusammenführen / tauschen. Roter Mülleimer: Stapel in der Hand löschen.
  Ist das Inventar voll, geht ein abgebauter Block verloren.
- Beim Abbauen fliegen kurz Bruchstücke des Blocks (kleine Texturausschnitte). Der anvisierte Block wird hell umrandet.
- Neue Pixel-Art-Texturen (Paletten, nahtlos) und weiche Eckenverdunklung an den Blöcken.

## Abbauzeiten (mit bloßen Händen)
Laub 0,3 s · Erde 0,75 s · Sand 0,75 s · Gras 0,9 s · Schnee 1 s · Holz 3 s · Stein 7,5 s · Erze 15 s.
Der Block bekommt dabei 10 Stufen Risse. Wechselt das Ziel oder lässt du los, beginnt der Fortschritt von vorn.
Hier geben Stein und Erze auch ohne Werkzeug etwas (Werkzeuge gibt es noch nicht).

## Crafting
Alles läuft über das Inventar (Rucksack-Button): links der Rucksack, rechts das Crafting-Gitter. Im Inventar gibt es
ein 2x2-Gitter. Eine **Werkbank** (3x3) öffnest du, indem du sie anvisierst und kurz auf die rechte Bildschirmhälfte tippst; mit dem
Ofen geht es genauso. Das Ergebnis erscheint rechts (orange umrandet): antippen = in die Hand nehmen, die Zutaten werden verbraucht.
Platz antippen = aufnehmen, anderen Platz antippen = ablegen / tauschen / zusammenführen. Beim Schließen kommen die Zutaten zurück ins Inventar.

| Ergebnis | Muster |
|---|---|
| 4 Bretter | 1 Holz (2x2 oder 3x3) |
| 4 Stöcke | 2 Bretter übereinander |
| Werkbank | 4 Bretter als 2x2 |
| Sandstein | 4 Sand als 2x2 |
| Ofen | 8 Bruchstein als Ring (nur 3x3) |
| Spitzhacke | 3 Material oben + 2 Stöcke darunter in der Mitte |
| Axt | 2 Material oben + 1 Material und 1 Stock darunter + 1 Stock; auch gespiegelt |
| Schaufel | 1 Material, darunter 2 Stöcke |

Materialien für Werkzeuge: Bretter (Holz), Bruchstein (Stein), Eisenbarren (Eisen), Diamant.

## Werkzeuge und Abbauen
- Mit der Hand abbauen geht überall, aber Stein, Erze, Ofen, Sandstein und Schnee geben ohne passendes Werkzeug nichts.
- Spitzhacke für Stein/Erze/Sandstein/Ofen, Axt für Holz/Bretter/Werkbank, Schaufel für Erde/Sand/Gras/Schnee.
- Stufen: Holz- und Steinspitzhacke bauen Kohle ab; Eisenerz braucht mindestens Stein; Gold und Diamant brauchen Eisen.
- Abbauzeit = Härte x 1,5 (x 5 ohne passendes Werkzeug) geteilt durch die Werkzeuggeschwindigkeit (Holz 2, Stein 4, Eisen 6, Diamant 8).
  Beispiel Stein: Hand 7,5 s, Holzspitzhacke 1,1 s, Eisenspitzhacke 0,4 s.
- Haltbarkeit: Holz 59, Stein 131, Eisen 250, Diamant 1561 Blöcke. Ein Balken am Symbol zeigt die Abnutzung.
- Gras gibt Erde, Stein gibt Bruchstein, Kohleerz gibt Kohle, Diamanterz gibt Diamant, Laub und Glas geben nichts.

## Ofen
Oben das Material (Eisenerz, Golderz, Sand, Bruchstein), unten der Brennstoff (Kohle 80 s, Holz oder Bretter 15 s, Stock 5 s),
rechts das Ergebnis (nach 10 s je Stück): Eisenbarren, Goldbarren, Glas, Stein. Öfen arbeiten weiter, auch wenn du weit weg bist,
und werden mit gespeichert.

## Inventar: 2x2-Gitter, Stapel ziehen und halbieren
- Im Inventar gibt es ein **2x2**-Crafting-Gitter. Für alles Größere (Ofen, Truhe, Werkzeuge...) brauchst du die **Werkbank** mit 3x3.
  Im Rezeptbuch sind Rezepte, die nicht ins 2x2-Gitter passen, ausgegraut und tragen ein kleines Werkbank-Symbol.
- **Stapel ziehen:** Einen Stapel mit dem Finger antippen und ziehen, er folgt dem Finger. Loslassen auf einem Platz legt ihn ab
  (gleicher Typ: zusammenführen, anderer Typ: tauschen). Loslassen im Leeren schickt ihn zurück, auf dem roten Mülleimer wird er gelöscht.
  Dabei wird nichts mehr automatisch auf andere Plätze verteilt.
- **Doppeltippen** auf einen Stapel teilt ihn: die halbe Menge (aufgerundet) kommt in die Hand, die andere Hälfte bleibt liegen.
  Die Hälfte legst du mit einem Tipp auf einen Platz ab oder ziehst sie dorthin. Werkzeuge und einzelne Stücke lassen sich nicht teilen.
- Das Crafting-Ergebnis und die Ofen-Ausgabe tippst du an, um sie in die Hand zu nehmen (ist die Hand belegt, gehen sie direkt ins Inventar).
  Schließt du das Inventar bei vollem Rucksack, bleibt der Stapel in der Hand erhalten, es geht nichts verloren.

## Sound
Alle Geräusche werden beim Start im Code erzeugt (keine Dateien): Schritte je nach Boden (Stein, Erde/Gras, Sand, Holz, Laub, Schnee, Wasser),
Schläge beim Abbauen, Zerbrechen, Setzen, Landen nach einem Sprung, Plätschern, Klicken im Inventar und ein "Plop" beim Einsammeln.
Jedes Geräusch klingt leicht anders (4 Varianten, zufällige Tonhöhe). Lautsprecher-Knopf oben links = Ton an/aus.
Voraussetzung: Android 8.0 oder neuer (minSdk 26, wegen der Audio-Schnittstelle AAudio).
Mit `sound_vorschau.wav` kannst du dir die Geräusche vorab anhören.

Aktueller Stand: dumpf und weich wie in klassischen Klötzchen-Spielen. Jeder Schlag besteht aus einem tiefen, absinkenden Aufschlag plus
stark gedämpftem Rauschen. Gemessen: mittlere Frequenz ca. 560 Hz, Anteil über 2 kHz 1,8 %, Anstieg etwa 11 ms, Spitzenfaktor 3,6
(je kleiner, desto weicher). Die Töne bleiben über ca. 200 Hz, damit Handy-Lautsprecher sie wiedergeben; Rascheln und Knirschen wechseln
sanft statt zu knistern, mehrere gleichzeitige Geräusche werden weich begrenzt. Kies klingt wie Sand.

## Truhen, Fackeln, Rezeptbuch
**Truhe:** 8 Bretter als Ring (3x3, Mitte leer). Anvisieren und kurz rechts antippen öffnet sie: oben die Truhe
(24 Plätze), darunter Rucksack und Hotbar. Verschieben geht wie im Inventar (Stapel ziehen, Doppeltippen teilt).
Eine Truhe lässt sich nur abbauen, wenn ihr Inhalt samt Truhe noch ins Inventar passt, damit nichts verloren geht. Truhen werden gespeichert.

**Fackel:** 1 Kohle über 1 Stock ergibt 4 Fackeln. Eine Fackel leuchtet 14 Blöcke weit mit warmem Licht (nimmt mit der Entfernung ab,
Wände halten es auf, es reicht über Chunk-Grenzen). Sie braucht festen Boden unter sich, man kann durch sie hindurchlaufen,
und sie bricht sofort. Wird der Block unter ihr abgebaut, fällt sie ab und landet im Inventar. Höhlen sind dunkel, mit Fackeln hell.

**Rezeptbuch:** Im Inventar und an der Werkbank sitzt der Buch-Knopf direkt über dem Ergebnis-Feld neben dem Crafting-Gitter; eine grüne Marke
darauf zeigt, wie viele Rezepte du gerade bauen kannst. Das Buch zeigt zuerst **nur das, was mit den Sachen in deinem Inventar baubar ist**
(im Inventar mit dem 2x2-Gitter, an der Werkbank mit 3x3). Der Knopf unten rechts unter den Karten schaltet um: grün mit Haken = nur Baubares,
grau mit Kästchen = alle Rezepte (nicht baubare sind dann abgedunkelt). Rezept antippen = Zutaten ansehen; der grüne Haken legt die Zutaten
automatisch ins Crafting-Gitter (einen Satz), der Pfeil links unten bringt dich zurück. Danach das Ergebnis antippen.
Ist nichts baubar, zeigt das Buch ein durchgestrichenes Gitter; ein Werkbank-Symbol am Haken heißt: dieses Rezept braucht die Werkbank.

## Welt: Geländeerzeugung
Die Welt wird mit einem klassischen Dichtefeld-Verfahren erzeugt (`core/WorldGen.h`):
- **Zufall und Rauschen:** Java-kompatibler Zufallsgenerator (gegen bekannte Java-Werte getestet), Perlin-Oktaven fürs Gelände und die Oberfläche,
  Simplex-Rauschen für Temperatur und Feuchtigkeit.
- **Gelände:** Dichtefeld auf einem 5x17x5-Raster je Chunk mit Interpolation. Meeresspiegel bei y = 63; wo das Land darunter liegt, entstehen
  Ozeane, Seen und Flüsse, darüber Ebenen, Hügel und Berge (höchste Punkte etwa 100-110).
- **Biome** aus Temperatur und Feuchtigkeit: Regenwald, Sumpf, Saisonwald, Wald, Savanne, Buschland, Taiga, Wüste, Ebene, Tundra.
  Wüsten haben Sand, Sandstein und Kakteen, Wälder viele Bäume; in kalten Gegenden (Tundra, Taiga) liegt Schnee.
- **Oberfläche:** Gras über Erde, Sand- und Kiesstrände nahe dem Meeresspiegel, Sandstein unter Sand, unregelmäßige Schicht aus unzerstörbarem
  **Grundgestein** ganz unten (y 0 bis 4).
- **Höhlen:** sich windende Röhren und Hallen, verzweigt, nahtlos über Chunk-Grenzen, brechen nicht in Gewässer ein.
- **Erze** in Adern: Kohle (häufig), Eisen, Gold (nur tief), Diamant (ganz tief, selten).
- **Bäume:** Eichen und Birken, Nadelbäume in der Taiga; große Eichen sind vereinfacht. Bäume und Erze eines Gebiets
  werden gegen das unberührte Gelände ausgewertet und dann in fester Reihenfolge zusammengeführt, damit Stamm und Krone über Chunk-Grenzen hinweg
  zusammenpassen (gemessen: in über 3600 Chunks aus 5 Welten kein einziges Blatt ohne Stamm).
- **Startpunkt:** von (0,0) nach außen, bis oben Gras oder Sand über dem Meer liegt.

Nicht enthalten sind Eis, Seen/Verliese/Ton, Lavaseen außerhalb des Aschebioms, Pflanzen, Redstone und Lapis (es fehlen Blöcke bzw. Spielregeln dafür). Höhlen füllen sich unten mit **Lava** (siehe Update unten). Neue Blöcke: **Kies** (Schaufel) und **Grundgestein** (unzerstörbar). Spielstände aus Versionen vor dieser Weltgenerierung gehören zu einem anderen Gelände und werden ignoriert (der Platz erscheint leer).

## Update: Startmenü, drei Welten, graue Buttons
- **Touch-Elemente** noch weiter in der Ecke. Die Anordnung ist inzwischen: Springen oben, Abbauen links darunter, Setzen unten rechts
  (siehe Steuerung). Auf schmaleren Bildschirmen weicht der untere Knopf automatisch der Hotbar aus.
- **Alle Knöpfe grau** (Springen, Abbauen, Setzen, Rucksack, Lautsprecher, Mülleimer, Rezeptbuch, MENU); gedrückt werden sie heller.
  Springen zeigt einen Pfeil nach oben, Abbauen eine Spitzhacke.
- **Startmenü** mit Titel, Steinwand-Hintergrund und **bis zu 3 Welten**, jede mit eigenem Zufalls-Seed (siehe oben).
- Inventar: Stapel ziehen, Doppeltippen teilt; Crafting im Inventar 2x2, an der Werkbank 3x3.
- Rezeptbuch mit Baubar-Filter (siehe oben).

## Bäume, Laub und Setzlinge
- **Laub zerfällt:** Baut man den Stamm ab, verlieren die Blätter ihren Anschluss und verschwinden nach und nach (je Blatt nach 2 bis 25 Sekunden,
  mit kleinen Splittern und leisem Rascheln). Ein Blatt hält sich, solange ein Stamm über höchstens 6 Laubblöcke erreichbar ist; bleibt also ein Stück
  Stamm stehen, hält es das Laub in seiner Nähe. Das gilt auch für Bäume, die schon vor dem Laden gefällt wurden: Geänderte Chunks werden einmal auf
  verwaistes Laub geprüft. Bei noch nicht geladenen Nachbar-Chunks bleibt Laub vorsichtshalber stehen.
- **Setzlinge:** Jedes Blatt lässt mit **25 %** Wahrscheinlichkeit einen **Setzling** fallen, egal ob du es abbaust (landet im Inventar, bei vollem
  Inventar am Boden) oder es zerfällt (dann liegt er als kleines Symbol am Boden, fällt, wippt und wird eingesammelt, sobald du nahe kommst; nach
  5 Minuten verschwindet er). Gegenstände am Boden werden nicht gespeichert.
- **Pflanzen:** Setzling in die Hotbar legen, anvisieren und **+** drücken. Er braucht freien Platz und **Gras oder Erde** darunter, sieht aus wie ein
  kleiner Busch aus zwei gekreuzten Flächen, ist durchlaufbar und bricht sofort. Wird der Boden darunter abgebaut, fällt er ab.
- **Wachstum:** Nach etwa **5 Minuten** (zufällig 4:15 bis 5:45, damit nicht alle gleichzeitig wachsen) wird er zu einer Eiche (4 bis 6 Stämme hoch).
  Sie wächst nur, solange die Gegend geladen ist; fehlt der Platz, versucht er es nach 30 bis 60 Sekunden noch einmal. Die Restzeit wird mitgespeichert.

## Tag und Nacht
- Ein Zyklus dauert **25 Minuten: 15 Minuten Tag und 10 Minuten Nacht**. Neue Welten starten am Morgen. Die Tageszeit wird je Welt gespeichert
  und läuft nur, solange du spielst.
- Der Tag beginnt mit einer Minute Sonnenaufgang (Morgenrot) und endet mit einer Minute Sonnenuntergang. Die Sonne zieht von Osten nach Westen über den
  Himmel, nachts folgen der Mond (er geht beim Sonnenuntergang auf und beim Sonnenaufgang unter) und 170 Sterne, die sich mit dem Himmel drehen.
- Nachts wird das Gelände bläulich und dunkel, der Nebel färbt sich mit dem Himmel. **Fackeln leuchten nachts unverändert** warm; Höhlen sehen
  bei Tag und Nacht gleich aus, weil dort kein Himmelslicht ankommt.

## Update: Setzlinge, Tag und Nacht, Kamerawippen
- Laubzerfall, Setzlinge mit 25 %, Wachstum nach 5 Minuten (siehe oben).
- Tag und Nacht (15 + 10 Minuten) mit Sonne, Mond, Sternen und Dämmerung.
- **Springen-Button etwas höher** (später mit dem Setzen-Button getauscht, siehe unten).
- Leichtes Kamerawippen beim Laufen.
- Neuer Block **Setzling** (neue Kachel, eigene Mesh-Form). Alte Spielstände laden weiter; Tageszeit und Setzlinge sind ein optionaler Zusatzblock.

## Update: Springen und Setzen getauscht, Sprung aus dem Wasser
- **Springen** sitzt jetzt oben (bei 20:9 etwa bei 90 % der Breite und 46 % der Höhe), **Setzen** unten rechts in der Ecke (93 % / 79 %),
  **Abbauen** bleibt links dazwischen (81 % / 69 %). Gemessen mit dem echten Layout-Code: in allen Bildformaten von 4:3 bis 21:9 keine Überlappung
  der Trefferzonen, keine Berührung mit Hotbar, Rucksack oder Joystick-Zone; die Setzen-Zone reicht bis 0,04 Bildhöhen an den rechten und 0,09 an den unteren Rand.
- **Aus dem Wasser auf eine Kante springen:** Bisher trug der Auftrieb (3,5 m/s) einen nur bis knapp unter die Wasserfläche, sodass man nicht einmal auf einen
  Block auf Höhe der Wasserfläche kam. Jetzt gibt es am Ufer einen Satz hinaus (siehe Steuerung). Die Startgeschwindigkeit wird aus der Höhe der Kante berechnet
  (rund 8 bis 11 m/s), mit kleiner Reserve, damit man nicht über schmale Sandbänke hinwegfliegt.

## Update: Steuerung ohne Abbau-/Setzen-Knöpfe, Lava
- **Neue Steuerung** (wie in üblichen Handy-Bauspielen): rechts gedrückt halten = abbauen, kurz tippen = setzen bzw. Werkbank/Ofen/Truhe öffnen.
  Die Knöpfe mit Spitzhacke und + sind weg; der Sprung-Knopf sitzt jetzt allein unten rechts in der Ecke (bei 20:9 etwa 92 % Breite, 74 % Höhe;
  bei schmalen Bildschirmen rutscht er so weit hoch, dass er die Hotbar nicht berührt). Ein Finger gilt erst nach 2,5 % der Bildhöhe als „gewischt“,
  damit leichtes Wackeln beim Tippen oder Halten weder die Kamera dreht noch das Setzen/Abbauen verhindert.
- **Lava auf Grundgestein-Ebene:** Es füllen sich Höhlen unterhalb von y = 10 mit Lava (direkt über dem Grundgestein).
  Lava leuchtet (Lichtstärke 14, warm getönt wie Fackellicht) und erhellt die Höhle drumherum, auch nachts.
- **Lava fließt:** Baust du einen Block neben Lava ab, läuft sie nach (alle 1,5 s ein Schritt, nach unten fallend und bis 3 Blöcke zur Seite).
  Ohne Nachschub weicht fließende Lava wieder zurück; trifft sie auf Wasser, wird daraus Stein. Fackeln und Setzlinge verbrennen.
  Mit einem gesetzten Block kannst du Lava verdrängen bzw. absperren.
- **In der Lava** bewegt man sich sehr langsam, sinkt langsam und sieht fast nur noch Glut. Schaden gibt es (noch) nicht, weil das Spiel keine Lebenspunkte hat.
- Lava lässt sich nicht anvisieren, abbauen oder einsammeln. Vier neue Block-IDs (Quelle + 3 Fließstufen) hinten angehängt: alte Spielstände laden weiter.

## Versionen
Alle Änderungen je Version stehen auch gesammelt in **CHANGELOG.md**.
Ab jetzt hat jede Version eine Nummer. Sie steht unten im Startmenü, in `app/src/main/cpp/core/Version.h`,
als `versionName` in `app/build.gradle` und im Namen der ZIP (`delvehollow-android-v<Nummer>.zip`).
- **1.0:** Stand vor den beiden letzten Updates
- **1.1:** Steuerung ohne Abbau-/Setzen-Knöpfe, Lava (siehe oben)
- **1.2:** Obsidianit, gedämpfteres Gras, Versionsnummer im Startmenü (siehe unten)
- **1.3:** Werkzeuge aus Obsidianit (siehe unten)
- **1.4:** Leben, Fall- und Lavaschaden, Rüstung, Treppen, Setzen in Flüssigkeiten, Lichtfehler an Blockecken behoben (siehe CHANGELOG.md)
- **1.5:** Mehrfach herstellen, Gras wächst nach, Leitern (siehe CHANGELOG.md)
- **1.6:** Aschebiom mit Lavaseen und verbrannten Büschen, Obsidianit nur dort und lava-immun, Glasit unter der Wüste (siehe CHANGELOG.md)
- **1.7:** Frostium unter dem Schneebiom (volle Rüstung: 20 % schneller), Wüste/Schnee/Asche gleich häufig (siehe CHANGELOG.md)
- **1.8:** Biome je ca. 15 % mit eigenem Rauschen, Glasit/Frostium-Wirkung getauscht, Texturen (siehe CHANGELOG.md)
- **1.9:** neue Asche-Textur, kein Wasser im Aschebiom, etwas mehr Lava, Biome je ca. 10 % (siehe CHANGELOG.md)
- **1.10:** Höhlen etwa dreimal so häufig, Erze als Klumpen im Inneren der Kachel (siehe CHANGELOG.md)
- **1.11:** Weicher Übergang am Aschebiom, Lava und Wasser getrennt, seltene Erze etwas häufiger (siehe CHANGELOG.md)
- **1.12:** Gegenstände fallen beim Abbauen heraus, Bäume fällen, Sandstrände statt Kiesstrände (siehe CHANGELOG.md)
- **1.13:** Aschebiom deutlich kleiner, glatter Übergang statt Flecken (siehe CHANGELOG.md)
- **1.14:** Controller, kleinere Auswahl bei kleinen Blöcken, Optionen (Sichtweite, Lautstärke), Bruchstein-Textur (siehe CHANGELOG.md)
- **1.15:** Rezeptbuch stellt direkt her, Inventar mit Controller Feld für Feld (siehe CHANGELOG.md)
- **1.16:** Nur Sichtbares zeichnen (Leistung), neue Asche-Textur, karge Bäume im Aschebiom, neue Axt-Symbole (siehe CHANGELOG.md)
- **1.17:** Fester Signaturschlüssel und keine Auto-Sicherung (keine alten Welten mehr nach Updates), Koordinatenanzeige, Knopf „Spiel verlassen“ (siehe CHANGELOG.md)
- **1.18:** Mehr Höhleneingänge in Wüste/Schnee/Asche, Schalter „Inventar behalten“, fünfte Inventarreihe, Fackeln an der Wand (siehe CHANGELOG.md)
- **1.19:** Seltene Erze auf y = 0-16, Zweithand für eine leuchtende Fackel (siehe CHANGELOG.md)
- **1.20:** Fackeln aus der Zweithand setzen, Name des Gegenstands in der Hand (siehe CHANGELOG.md)
- **1.21:** Gottmodus beim Erstellen einer Welt: alle Rohstoffe und/oder unsterblich (siehe CHANGELOG.md)
- **1.22:** Frostium-Kristalle, Schwerter aus allen Materialien (siehe CHANGELOG.md)
- **1.23:** Zahnrad für Welt-Einstellungen, Inventar behalten je Welt, ohne Herzen bei Unsterblichkeit (siehe CHANGELOG.md)
- **1.24:** Amboss (Rüstungen kombinieren), Eisenblock, gedrehte Texturen, neuer Sprung-Knopf, Koordinaten abschaltbar, ohne Ton-Knopf und Goldschwert (siehe CHANGELOG.md)
- **1.25:** Nachladen in Hintergrund-Threads, Schattenrüstung im Amboss, Amboss aus 9 Eisenbarren, Eisenblock entfernt (siehe CHANGELOG.md)
- **1.26:** Gegenstand in der Hand mit Schlaganimation, neuer Inventar-Stil, Respawnkern, dunkleres Wasser (siehe CHANGELOG.md)
- **1.27:** Größeres Rezeptbuch, halb durchsichtige Hotbar, neue Werkzeugbilder, Holztür, Grabstein beim Tod (siehe CHANGELOG.md)
- **1.28:** Tür ohne unsichtbare Wand, volle Baumkronen, räumlicher Gegenstand in der Hand mit Schlag nach vorn, weichere Geräusche, App-Symbol (siehe CHANGELOG.md)
- **1.29:** Tiere (Skorpion, Pinguin, Reh), Fleisch und Essen, Gift-Schwert, neuer Schlag, brennender Ofen, sortiertes Rezeptbuch (siehe CHANGELOG.md)
- **1.30:** Neues Reh, Magmakrokodil im Aschebiom, eine Fleischsorte (1-3 pro Tier), Rehe überall auf Gras, Tiere springen einen Block, keine Werkzeuge in der Hand
- **1.31:** Wildschwein statt Reh, größere Aschebiome, kein Schnee mehr an/auf der Wüste, Glasit-Rüstung +30 %, Luft und Ertrinken unter Wasser
- **1.32:** Weiches Licht mit Schatten unter Bäumen und Dächern, gröbere Borsten/Schuppen, Respawnkern mit einem Kristall, mehr Tannen, gestufter Aschebiom-Rand
- **1.33:** Grottenratte, Rubinwald mit Rubinholz und Rubinerz, Rubin-Werkzeuge und -Rüstung, Amboss mit 4 Feldern, Flüsse, Stufenwolken
- **1.34:** Rubinfuchs, Krabbe, Tiere wehren sich, Chitin und Chitinverband, Ratten nur in dunklen Höhlen, mehr Erz an Höhlenwänden
- **1.35:** Tiere nur bis 4 Chunks aktiv, Schlag-Pause 0,5 s, Tiere schieben, Leder, Baumwolle mit Garn und Samen, Rucksack, Rubinholztreppe
- **1.36:** ferne Tiere unsichtbar, neuer Rucksack-Knopf und Zurück-Pfeil, schnelleres Meshen, Angeln mit Fisch und Bernstein, Bernsteinkette im Schmuckplatz, neue Sand- und Kiestextur
- **1.37:** neue Wassertextur, Angel ohne Handmodell und Schnur, neues Angel-Rezept, edle Werkzeuge so stark wie Diamant, Pfeil als Rucksack-Knopf
- **1.38:** Recycler, neue Werkbank mit Ausrichtung, Laub leiser und sparsamer, Schaufel-Tempo begrenzt, mehr Ratten, weniger Erz an Höhlenwänden, Controller ohne Zeiger mit Y-Schnellaktionen und RT-Angriff, altes Wasser
- **1.39:** Controller: Y verschiebt in Behälter, MENU anwählbar; seltene Erze an Höhlenwänden seltener; Gegenstand in der Hand ungespiegelt; neue Tür mit Scharnier zur Wand; Recycler ringsum mit Ring; Sandstein passend zum Sand
- **1.40:** sechs Biome (Wald/Savanne 20 %, Wüste/Rubin/Asche/Schnee je 15 %), Schnee nur im Schneebiom, Diamant nur unter Wald und Savanne, weniger Wildschweine in der Savanne, keine kahlen Steinflecken, Tür-Symbol, Y-Fehler behoben
- **1.41:** neue Truhe mit Schloss zum Spieler, Frostium/Glasit/Obsidianit so häufig wie Diamant
- **1.42:** Erze nach Zielwerten (Kohle 168, Eisen 92, Gold 10, tiefe Erze 5 pro Chunk), Baumwolle in der Savanne, grobe Pixel bei Skorpion/Krokodil/Krabbe, schnörkeligere Flüsse
- **1.43:** Aschebiom mit Felsnadeln und weichem Rand, neuer Ascheblock, Glühstrauch, größere unregelmäßige Lavaseen, grauer Himmel im Aschebiom
- **1.44:** goldenes Kreuz und Kreuzkette (auf Wasser laufen), zweiter Kettenplatz, silberner Angelhaken, Gruftschreiter statt Ratte
- **1.45:** Gruftschreiter mit echtem Eisenschwert und ohne Leuchten in Höhlen, Angelhaken als Bild, neue Wassertextur
- **1.46:** Rucksack-Knopf neben dem Rucksack, unterschiedliche Kettenplätze, Gruftschreiter sichtbar im Dunkeln, springt 3 Blöcke tief und ist langsamer, neue Schneetextur, echte Geräusche für Schritte, Schwimmen, Abbauen und Treffer, Sonne und Mond mit neuen Texturen und mittig
- **1.47:** neues Block-bricht-Geräusch, im Wasser nur Schwimmgeräusche, Sonne und Mond fest am Himmel ohne Quadrat, Sprache Deutsch/Englisch, FPS-Limit, Auto-Springen, Seed-Eingabe, Start-Biom, Schwierigkeit friedlich/normal, Ladebalken beim Erstellen, Spiel verlassen schließt die App ganz
- **1.48:** Oasen mit Palmen in der Wüste, Kakteen entfernt, Rezeptbuch nach Art geordnet mit Namen über dem Buch, Ladebalken auch beim Öffnen einer Welt, friedlich: Mobs fliehen, feste Schriftgrößen, Winterwald und Ascheöde
- **1.49:** Palmen-Setzlinge, Palmenbretter und -treppen, Nadelholz im Winterwald (Stamm, Blätter, Bretter, Treppen, Setzlinge), alle Holzarten für alles aus Holz, Steinkreise in der Savanne
- **1.50:** Schlag-Fehler nach erneutem Öffnen behoben, Gruftschreiter-Schwert nur zu 25 %, zehn Musikstücke (Tag/Nacht, etwa alle 10 Minuten) mit eigenem Regler, Werkzeuge mit Schlag- und Abbau-Animation in der Hand, Serpentinit und Gneis im Untergrund mit Ziegeln und Treppen
- **1.51:** fünf neue Gesteine (Fluorit, Rhyolith, Limonit, weißer Marmor, Blauschiefer) im Untergrund, mit Ziegeln und Treppen
- **1.52:** Azurwald mit Azurluchs und Sondererz Azurit (Werkzeuge, Rüstung zum Atmen unter Wasser), neue Biom-Anteile, Grassamen, 13 neue Baumkronen, neue Abbau-Animation, Amboss mit fünf Feldern und unzerstörbare Schattenrüstung und -werkzeuge, Truhen mit 32 Plätzen
- **1.53:** Stufen (halbe Blöcke) in allen Richtungen aus Brettern, Steinen und Ziegeln, Blockzustand für Treppen und Stufen, der Geist (nachts im Dunkeln), neue Texturen für blaues Gras und Lava, alte Abbau-Risse, mehr Rückstoß mit Schwertern, schwarze Schattenwerkzeuge, Werkzeuge zeigen in der Hand nach links
- **1.54:** Lichtfehler in Höhlen behoben, Geist mit 10 Herzen, Ektoplasma und blauem Schimmer (erscheint häufiger), Phantomfackel mit hellblauem Licht, Phantomtruhe mit gemeinsamem Inhalt, neuer Schwertschaden, Rezeptbuch ohne Lücken
- **1.55:** Morgen- und Abendrot mit Himmelsverlauf, dunklere Höhlen und Helligkeitsregler, Phantomfackel in der linken Hand, Sortierpfeile an Truhen, tiefere Gewässer, Biome 20 % größer, sanft einblendende Chunks, Blockdaten als JSON, fester Welttakt
- **1.56:** Weltgenerator mit OpenSimplex2, Gebirgszüge mit Schneegipfeln, liegende Holzstämme, Karte im Inventar, Höhlen nachts dunkler als draußen, Bretter nur aus passendem Holz, Amboss mit sechs Feldern (Diamant), Recycler nach Abnutzung gerundet, Sonderwirkungen der Rüstungen im Namen, Laub über allen Baumstämmen
- **1.57:** Gelände wieder ruhig (Fehler aus 1.56: viele 2-Blöcke-Stufen behoben), breitere Flüsse mit sanften Ufern
- **1.58:** Weltgenerator wieder wie 1.55 (Perlin), verbrannte Erde statt Ascheblock mit pflanzbarer Asche, MENÜ bei offener Karte, Rezeptbuch nach Material, Sortierknopf an Truhen
- **1.59:** Zaun und Zauntor, Glasscheiben mit verschmelzendem Metallrahmen, neues Glas, neue verbrannte Erde, Block in der Hand weiter rechts, kein Setzen mitten im Wasser, Erde statt Gras unter Wasser, flachere Ufer
- **1.60:** Fliegende Inseln mit gelbem Gras, Goldbäumen und Teichen, Goldholz, einheitliche Gras- und Erdtexturen, Glasblöcke verbinden sich, kein Setzen auf Wasser, Glasscheiben aus 4 Glas, Statistiken, Lebensbalken statt Herzen, Wirkung der Ketten
- **1.61:** Neuer Name Delvehollow, Goldadler mit Federn und Federkette (dritter Kettenplatz, kein Fallschaden), Steinschleuder mit kleinen Steinen, Stoff und Heißluftballon, Stapel bis 128, HP statt Herzen, neue Glastextur, Sonne und Mond stehen fest am Himmel, Statistik-Korrektur, Spielermodell und Außenperspektive, Bernsteinkette 20 %
- **1.62:** Qualle in Seen und Flüssen, Tierstimmen, Blutpartikel, Wildgras mit Samen, Werkbank nimmt Zutaten aus Truhen (16 Blöcke), letzter Tod auf der Karte, Sicht von vorn, flaches Grundgestein, keine schwebenden Äste mehr, neue Ziegel, durchsichtige Ballonknöpfe
- **1.63:** Berge in neuen Welten, Quallengelee und federnder Geleeblock, neues Schwimmgeräusch als Schleife, Quallen in mehr Seen, Wildgras auf dem Boden, neue Farben für Gneis-, Fluorit- und Blauschieferziegel
- **1.64:** Sichtweite bis 32 Chunks, Verdeckungsprüfung, Sichtfeld-Regler, FPS-Anzeige, Ziegel mit Struktur, Tierstimmen nur in der Nähe, breitere und verschnörkeltere Flüsse, leuchtende Quallen
- **1.65:** Kein Ruckeln beim Bauen (nur geänderte Abschnitte, eigener Thread), gebündelte Bedienoberfläche, kompakte Chunk-Ecken mit VAOs, zwei Mesh-Threads, Tiere auf der Grafikkarte, Ballon schwimmt auf dem Wasser, sanftere Gewässerböden
- **1.66:** Grafikfehler mit Tier-Texturen und Sonne vor den Blöcken behoben, neue Sonne und neuer Mond, Kletterkrallen, Ballon- und Kletter-Statistik, Speichern im Hintergrund, sparsamere Tiere, Laden in Blickrichtung, schlankerer Shader, Wasser-Culling, weniger Berge
- **1.68:** Neues Hauptmenü, fünf Welten mit eigenen Namen, Zurück-Pfeile, Optionen in Rubriken mit Sound-Reglern je Geräuschart und Blick umkehren, Handbuch, fließendes Wasser, neue Rüstungs-, Kohle- und Glasitbilder, 1 s Pause bei den Zauberstäben, Fehlerbehebungen (Voltariterz im Rezeptbuch, Leuchtstäbe)
- **1.67:** Zauberstäbe (Feuer, Frost, Blitz) mit Mana, Voltarit und gleitende Voltaritrüstung, Blitzkette mit Doppelsprung, Leuchtstäbe, 24-Minuten-Tag mit Uhr, Wegpunkte, Treppen für alle Gesteine, Leistungsmodus, Blickempfindlichkeit, sichtbare Rüstung, Schadenszahlen, Magnet, Sortieren, Voltaritwerkzeuge, Anziehen per Doppeltipp, Texturdrehung-Schalter, Zaubergeräusche, einschichtige Wolken (Flackerfehler behoben)
- **1.69:** Schaden, Leben und Mana zehnfach (gleiche Trefferzahl), Sägetisch mit Möbeln in allen Holzarten, Sitzen, Fackeln auf Tisch und Kommode, freie Glasscheiben (Rand, Mitte, Ecke, T, Kreuz), Erdöl, Eimer, unterirdische Seen mit Quallen, Polarlichter, Transparenz der Oberfläche, wieder drei Welten
- **1.70:** Unterirdische Räume mit Möbeln und Truhenbeute, Steinziegel mit Treppe und Stufe, Noclip und X-Ray als Welteinstellung, Vorschaubild je Welt, zwei Blöcke breite Kommode, dichtere Nadelblätter, freischwimmende Quallen, Fehlerbehebungen (Sägetisch-Schlitz, Zauntor, Glasit)
- **1.71:** Herstellen ohne Gitter (Liste mit Zutaten und Mengen), neue Werkbank-Oberseite, X-Ray zeigt die Räume, Noclip ohne Flackern, leuchtende Fackeln in den Räumen, Tag/Nacht-Einstellung, Lichtungen im Wald, Polarlichter überall mit wechselnden Farben, Amboss als zweite Werkbank (alles ab Diamant und die Schattenteile), Holztüren in allen Holzarten
- **1.73:** Kunststoff aus dem Polymerisator in 14 Farben (Blöcke, Stufen, Treppen, Möbel), Rubriken an der Werkbank, Troll und Yeti, umgedrehte Treppen und Treppenecken, Einstellungen im Spiel, Wetter-Lautstärke, Wetter bleibt gespeichert, schwimmende Gegner, Android 16
- **1.72:** Wetter je Biom (Regen, Schneefall, Ascheregen, Sandsturm) mit Welteinstellung, Mumie, Schnee-Erde, Schneebälle und Schneeziegel, Handbuch im Inventar, Sonnenheide, sauberer Ton ohne Knacken

## Update 1.2: Obsidianit, Gras, Versionsnummer
- **Obsidianit-Erz:** Stein mit dunkelvioletten Punkten, aufgebaut wie die anderen Erze. Nur unter y = 12, in etwa jedem dritten Chunk eine kleine
  Ader (bis 4 Blöcke); in einer Testwelt rund 7-mal seltener als Diamant. Härte 8 (Diamant 3): nur mit der **Diamant-Spitzhacke** einsammelbar,
  damit dauert es 1,5 s (Diamanterz 0,56 s). Gibt einen **Obsidianit**-Kristall (eigenes Symbol). Die Zufallsfolge für Erze und Bäume bleibt unverändert.
- **Gras** etwas dunkler und weniger grell.
- Der Hinweis zum Seed unten im Startmenü ist weg; dort steht jetzt die Versionsnummer.
- **Glas** gab es schon: Sand im Ofen schmelzen ergibt Glas, das innen durchsichtig ist (nur der helle Rahmen bleibt sichtbar).
  Abgebautes Glas gibt nichts zurück.

## Update 1.3: Obsidianit-Werkzeuge
- **Spitzhacke, Axt und Schaufel aus Obsidianit** als neue, fünfte Werkzeugstufe über Diamant. An der Werkbank mit denselben Mustern wie
  die anderen Werkzeuge, nur mit Obsidianit statt Diamant (Spitzhacke 3 Obsidianit + 2 Stöcke, Axt 3 + 2, Schaufel 1 + 2). Sie stehen auch im Rezeptbuch.
- **Werte:** Abbaugeschwindigkeit 11 (Diamant 8), Haltbarkeit 3122 Einsätze (Diamant 1561). Obsidianit-Erz geht damit in 1,1 s statt 1,5 s, Stein in 0,2 s.
- Die Symbole sind dunkelviolett, im gleichen Stil wie die übrigen Werkzeuge.

## Update 1.4: Leben, Rüstung, Treppen
Ausführlich in **CHANGELOG.md**. Kurz: 10 Herzen über der Hotbar; Fallschaden ab 4 Blöcken; Lava kostet 2 Herzen je halbe Sekunde und
setzt einen 8 s in Brand (Wasser löscht). Rüstung aus Eisen, Diamant und Obsidianit (Rüstungsplätze im Inventar links neben dem 2x2-Gitter)
fängt 52 % / 70 % / 84 % des Schadens ab. Treppen aus Holz, Stein und Bruchstein (6 Blöcke als Stufe = 4 Treppen), man läuft sie ohne Springen hoch.
Blöcke lassen sich in Wasser und Lava setzen. Nachts leuchten Blockecken an der Oberfläche nicht mehr auf.

## Update 1.5: Mehrfach herstellen, Graswachstum, Leitern
Ausführlich in **CHANGELOG.md**. Kurz: Im Rezeptbuch erhöht jedes weitere Antippen derselben Rezeptkarte die Menge; das Ergebnisfeld zeigt
dann z.B. 2 Werkbänke, die auf einmal hergestellt werden. Gras breitet sich langsam auf Erde mit Licht aus. Leitern (6 Stöcke, 2x3) hängen an
Wänden; hochklettern mit Springen oder Joystick nach vorn.

## Update 1.6: Aschebiom, Glasit
Ausführlich in **CHANGELOG.md**. Kurz: neues Aschebiom (Asche, kleine flache Lavaseen, verbrannte Büsche ohne Drop). Obsidianit gibt es nur
noch darunter, und volle Obsidianit-Rüstung macht immun gegen Lava. Unter der Wüste liegt das neue Erz Glasit (hellgrüne Punkte); es gibt grünes
Glasit ohne Schmelzen, daraus Werkzeuge (so stark wie Obsidianit) und Rüstung, die voll getragen vor Fallschaden schützt.

## Update 1.7: Frostium
Ausführlich in **CHANGELOG.md**. Kurz: Unter dem Schneebiom (Tundra) liegt das neue Erz Frostium (weiße Punkte im Stein), so selten wie
Obsidianit und Glasit. Frostium-Werkzeuge sind so stark wie die anderen beiden; volle Frostium-Rüstung macht 20 % schneller, aber nicht immun
gegen Fall- oder Lavaschaden. Wüste, Schneebiom und Aschebiom sind im Mittel gleich häufig (je etwa 6,8 % der Fläche).

### Übersicht der drei Sondererze
| Erz | Vorkommen | Punkte im Stein | Volle Rüstung |
|---|---|---|---|
| Obsidianit | unter dem Aschebiom | dunkelviolett | immun gegen Lava |
| Glasit | unter der Wüste | hellgrün | 30 % schneller laufen (ab 1.31, vorher 20 %) |
| Rubin | unter dem Rubinwald | rot | immun gegen Angriffe von Tieren (ab 1.33) |
| Frostium | unter dem Schneebiom | weiß | immun gegen Fallschaden (ab 1.8) |

## Update 1.8: Häufigere Biome, getauschte Rüstungswirkung, neue Texturen
Ausführlich in **CHANGELOG.md**. Wüste, Schnee und Asche haben je ein eigenes Rauschen und bedecken je etwa 15 % (Schnee etwas mehr, teils
als verschneiter Fichtenwald). Glasit-Rüstung macht schneller, Frostium-Rüstung schützt vor Fallschaden. Gras, Erde, Stein, Baumstamm,
Holzplanken und Blätter sind neu gestaltet, die Erze sitzen auf der neuen Steintextur.

## Update 1.9: Asche-Textur, Aschebiom ohne Wasser, Biome je 10 %
Ausführlich in **CHANGELOG.md**. Asche hat eine neue Textur (dunkles Grau mit Glutnestern). Im Aschebiom gibt es kein Wasser mehr,
dafür etwas mehr kleine Lavaseen. Wüste, Schnee und Asche bedecken je etwa 10 % der Welt.

## Update 1.10: Mehr Höhlen, neue Erzflecken
Ausführlich in **CHANGELOG.md**. Höhlensysteme entstehen dreimal so oft (jedes 5. statt jedes 15. Gebiet). Die Erze sind einzelne Klumpen,
die nicht mehr an den Rand der Kachel stoßen.

## Update 1.11: Weicher Aschebiom-Rand, mehr seltene Erze
Ausführlich in **CHANGELOG.md**. Das Aschebiom franst an den Rändern aus (Ascheflecken, verbrannte Erde, Asche-Inselchen im Wasser),
Lavaseen halten 3 Blöcke Abstand zu Wasser, und Diamant, Obsidianit, Glasit und Frostium kommen etwa 1,5-mal so oft vor.

## Update 1.12: Herausfallende Gegenstände, Bäume fällen, Sandstrände
Ausführlich in **CHANGELOG.md**. Abgebaute Blöcke lassen ihre Gegenstände als einsammelbare Drops fallen (auch Truhen- und Ofeninhalt),
ein abgebauter Stamm nimmt alle Stammblöcke darüber mit, und statt Kiesstränden gibt es Sandstrände mit vereinzelten Kiesflecken.

## Update 1.13: Kleinere Aschegebiete, glatter Rand
Ausführlich in **CHANGELOG.md**. Aschegebiete sind nur noch etwa 85 Blöcke breit (vorher rund 220) und bedecken etwa 5 % der Welt.
Der Rand ist eine wellige, zusammenhängende Linie mit schmalem Saum aus verbrannter Erde.

## Update 1.14: Controller, Optionen, Bruchstein
Ausführlich (mit Tastenbelegung) in **CHANGELOG.md**. Xbox- und PlayStation-Controller werden erkannt; im Hauptmenü gibt es Optionen für
Sichtweite (4–16 Chunks) und Lautstärke (0–100). Fackeln, Setzlinge, Büsche und Leitern haben einen passenden kleinen Auswahlrahmen,
und Bruchstein hat eine neue Textur.

## Update 1.15: Direkt herstellen, Inventar per Controller
Ausführlich in **CHANGELOG.md**. Der grüne Haken im Rezeptbuch stellt das Gewählte sofort her und legt es ins Inventar. Mit dem Controller
bewegt man sich im Inventar Feld für Feld; Gegenstände werden nur mit A aufgenommen und abgelegt.

## Update 1.16: Leistung, Asche, karge Bäume, Axt
Ausführlich in **CHANGELOG.md**. Es wird nur noch gezeichnet, was im Blickfeld liegt (je Chunk und Höhenabschnitt), typischerweise etwa
ein Drittel der Dreiecke. Asche hat eine überarbeitete Textur, im Aschebiom stehen kahle Baumstämme, und die Axt sieht wie eine Axt aus.

## Update 1.17: Updates ohne Weltverlust, Koordinaten, Spiel verlassen
Ausführlich in **CHANGELOG.md**. Alle Builds werden jetzt mit demselben Schlüssel (`app/delvehollow.keystore`) signiert, und Androids
Auto-Sicherung ist aus. Neue Versionen lassen sich darüber installieren, die Welten bleiben erhalten. Beim Wechsel auf 1.17 muss die alte
Version ein letztes Mal deinstalliert werden. Oben links stehen die Koordinaten, im Startmenü gibt es „SPIEL VERLASSEN“.

## Update 1.18: Höhleneingänge, Inventar behalten, mehr Platz, Wandfackeln
Ausführlich in **CHANGELOG.md**. Höhlen brechen jetzt auch durch Sand, Asche und Schnee, und in Wüste, Schneebiom und Aschebiom führen
zusätzliche schräge Stollen in die Tiefe. In den Optionen gibt es den Schalter „Inventar behalten“ (beim Tod bleibt alles erhalten).
Das Inventar hat eine fünfte Reihe (40 Plätze). Fackeln lassen sich an die Seite eines Blocks hängen.

## Update 1.19: Erzhöhen, Zweithand mit Fackel
Ausführlich in **CHANGELOG.md**. Diamant, Frostium, Glasit und Obsidianit liegen jetzt auf y = 0 bis 16. Links neben der Hotbar gibt es
eine Zweithand für Fackeln: Liegen dort Fackeln, leuchtet es rund um den Spieler.

## Update 1.20: Zweithand-Fackeln setzen, Gegenstandsnamen
Ausführlich in **CHANGELOG.md**. Ohne Block in der Hand setzt Antippen eine Fackel aus der Zweithand. Schwebt im Inventar ein Stapel in der
Hand, steht sein Name über dem Inventar.

## Update 1.21: Gottmodus
Ausführlich in **CHANGELOG.md**. Beim Erstellen einer neuen Welt lassen sich „Alle Rohstoffe“ (Rezeptbuch als Gratis-Katalog aller Blöcke
und Items) und „Unsterblich“ einschalten, z.B. zum Testen aller Funktionen.

## Update 1.22: Frostium-Kristalle, Schwerter
Ausführlich in **CHANGELOG.md**. Frostium-Erz lässt weiße Kristalle fallen. Neu sind Schwerter aus Holz, Stein, Eisen, Gold, Diamant,
Obsidianit, Glasit und Frostium (zwei Material über einem Stock).

## Update 1.23: Welt-Einstellungen
Ausführlich in **CHANGELOG.md**. Unter dem Löschen-Kreuz jeder Weltkarte öffnet ein Zahnrad die Einstellungen der Welt (Alle Rohstoffe,
Unsterblich, Inventar behalten). Bei „Unsterblich“ sind Herzen und Rüstungsanzeige ausgeblendet.

## Update 1.24: Amboss, Eisenblock, Texturen
Ausführlich in **CHANGELOG.md**. Ein Amboss (9 Eisenblöcke, ein Eisenblock aus 9 Eisenbarren) vereint zwei gleichartige Rüstungsteile samt
ihrer Sonderwirkungen. Blocktexturen werden zufällig gedreht, der Sprung-Knopf ist neu und halb durchsichtig, die Koordinaten lassen sich in
den Optionen abschalten. Der Ton-Knopf und das Goldschwert sind entfallen.

## Update 1.25: Flüssiges Nachladen, Schattenrüstung
Ausführlich in **CHANGELOG.md**. Chunks werden in zwei Hintergrund-Threads erzeugt und gemesht; das Spiel lädt nur noch fertige Meshes
hoch (höchstens etwa 4 ms pro Bild). Im Amboss (9 Eisenbarren) ergeben je ein Obsidianit-, Glasit- und Frostium-Teil derselben Art ein
schwarzes Schattenteil mit allen drei Wirkungen. Der Eisenblock ist entfernt.

## Update 1.26: Hand, neuer Stil, Respawnkern
Ausführlich in **CHANGELOG.md**. Der gewählte Gegenstand ist unten rechts in der Hand zu sehen und schlägt beim Abbauen. Inventar und Hotbar
haben einen neuen dunklen Stil. Der Respawnkern (8 Eisenbarren um einen Diamanten) ist ein Wiederbelebungspunkt. Wasser ist dunkler.

## Update 1.27: Tür, Grabstein, neue Werkzeuge
Ausführlich in **CHANGELOG.md**. Holztür (3 Stämme übereinander) mit Fenster, zum Öffnen antippen. Beim Tod landen alle Sachen in einem
Grabstein. Neue Werkzeug- und Schwertbilder, größeres Rezeptbuch, halb durchsichtige Hotbar, Inventar-Knopf im neuen Stil.

## Update 1.28: Hand in 3D, weichere Geräusche, App-Symbol
Ausführlich in **CHANGELOG.md**. Die Tür ist nur noch eine dünne Platte, Baumkronen sind voll, der Gegenstand in der Hand ist räumlich und
schlägt nach vorn, Geräusche sind weicher, und das App-Symbol ist die Bruchstein-Textur.

## Update 1.29: Tiere, Essen, Gift
Ausführlich in **CHANGELOG.md**. Friedliche Tiere: Skorpione (Wüste), Pinguine (Schnee), Rehe (Wald). Antippen greift an; Fleisch heilt
(gebraten mehr), Leben erholt sich nicht mehr von allein. Skorpione geben Gift für Schwerter. Dazu ein neuer Schlag, ein
sichtbar brennender Ofen und ein sortiertes Rezeptbuch.

## Update 1.30: Neues Reh, Magmakrokodil, eine Fleischsorte
Ausführlich in **CHANGELOG.md**. Das Reh ist neu gestaltet (helle Brust, Ohren, Schnauze, verzweigtes Geweih). Im Aschebiom lebt
jetzt das friedliche Magmakrokodil. Es gibt nur noch „Fleisch“ und „Gebratenes Fleisch“; Reh, Pinguin und Krokodil lassen 1-3 davon fallen.
Rehe spawnen auf jedem Gras, alle Tiere springen einen Block hoch, und Werkzeuge werden nicht mehr in der Hand gezeigt.

## Update 1.31: Wildschwein, Luft unter Wasser
Ausführlich in **CHANGELOG.md**. Das Reh ist durch ein Wildschwein ersetzt (10 Herzen, 1-3 Fleisch). Aschebiome sind größer, Schnee und
Wüste berühren sich nicht mehr, volle Glasit-Rüstung macht 30 % schneller. Unter Wasser zeigt ein blauer Balken die Luft: nach 10 Sekunden
kostet jede weitere Sekunde ein Herz.

## Update 1.32: Weiches Licht
Ausführlich in **CHANGELOG.md**. Licht und Schatten sind weich: Bäume, Dächer und Überhänge werfen sanfte Schatten, Fackellicht verläuft
fließend. Dazu gröbere Pixel bei Borsten und Rückenschuppen, ein Respawnkern-Symbol mit einem Kristall, mehr Tannen im Schneebiom und ein
gestufter statt senkrechter Rand des Aschebioms am Wasser.

## Update 1.33: Grottenratte, Rubinwald, Flüsse, Wolken
Ausführlich in **CHANGELOG.md**. In Höhlen lauern **Grottenratten** (10 Herzen, beißen 2 Herzen pro Sekunde). Der seltene **Rubinwald**
hat rote Bäume mit fast schwarzer Rinde und darunter **Rubinerz**; daraus werden Werkzeuge, ein Schwert und eine Rüstung, die gegen Tiere
immun macht. Der **Amboss** hat jetzt 4 Felder (Obsidianit, Glasit, Frostium, Rubin -> Schattenteil). Dazu **Flüsse** durch alle Biome
außer dem Aschebiom und **Stufenwolken** an der Baugrenze.

## Update 1.34: Rubinfuchs, Krabbe, Chitinverband
Ausführlich in **CHANGELOG.md**. Neue Tiere: der **Rubinfuchs** im Rubinwald und die **Krabbe** an Stränden (gräbt sich ab und zu halb ein).
Fuchs, Krabbe, Wildschwein, Magmakrokodil und Skorpion wehren sich, wenn man sie angreift. Krabben und Skorpione lassen **Chitin** fallen;
4 Chitin ergeben einen **Chitinverband**, der alle Herzen wiederherstellt. Grottenratten erscheinen nur noch in völlig dunklen Höhlen auf
Stein, und Erze liegen häufiger an Höhlenwänden.

## Medien
Im Ordner **medien** liegen alle Texturen als PNG (16 x 16, nach Art sortiert, dazu der ganze Atlas) und alle Geräusche als WAV, zum
Anschauen und Anhören. Das Spiel liest sie nicht, siehe `medien/LIESMICH.md`. Die Musik liegt in `app/src/main/assets/music`.

## Update 1.73: Kunststoff, Troll und Yeti, Treppen
- **Polymerisator:** an der Werkbank aus einem Amboss mit einem Diamanten darauf. Oben ein Erdöleimer, unten eine Kohle: nach 20 Sekunden
  16 weißes Granulat, der leere Eimer bleibt im Feld.
- **Granulat färben und mischen** an der Werkbank: 4 weiße und ein Farbstoff (Kohle, Rubingras-, gelbe Gras-, Gras-, Azurgrassamen,
  Ektoplasma) oder je 2 und 2 zweier Farben. 14 Farben: weiß, schwarz, rot, gelb, grün, blau, türkis, pink, hellblau, hellgrün, mint,
  orange, violett, magenta.
- **Kunststoff:** 4 Granulat = 2 Kunststoffblöcke; daraus Stufen, Treppen und alle Möbel wie aus Holz (Werkbank).
- **Rubriken** in der Rezeptliste: Alles, Werkzeuge, Blöcke, Möbel, Sonstiges.
- **Troll** (nachts in den Wäldern) und **Yeti** (ab und zu nachts im Winterwald) jagen den Spieler und versinken bei Tagesanbruch.
- **Treppen** hängen umgedreht, wenn man sie an eine Decke oder in die obere Hälfte einer Wand setzt, und verbinden sich über Eck.
- **Zahnrad im Inventar** öffnet die Einstellungen; neuer Regler **WETTER** für Regen und Sandsturm.
- Gegner folgen dem Spieler ins Wasser und springen bis zu drei Blöcke tief hinterher; Geister häufiger und gefährlicher.
- Sondererze mit der Eisenspitzhacke, Türen aus drei Brettern, Baumfällen nur bei gewachsenen Bäumen, mehr unterirdische Räume,
  Sandstürme nur am Tag und mit mehr Sicht, das Wetter bleibt beim Neuladen erhalten.
- Ausgerichtet auf Android 16 (API 36).

## Update 1.72: Wetter, Mumie, Schnee
Ausführlich in **CHANGELOG.md**. Jedes Biom hat jetzt sein eigenes **Wetter**: Regen in den Wäldern und der Sonnenheide (früher Savanne),
Schneefall im Winterwald, Ascheregen in der Ascheöde und Sandstürme in der Wüste, mit eigener Welteinstellung. Nachts steigt in der Wüste
die **Mumie** aus dem Sand. Der Schneeblock ist jetzt **Schnee-Erde**; sie gibt Erde und einen **Schneeball**, aus dem **Schneeziegel**,
Treppen und Stufen entstehen. Das **Handbuch** lässt sich im Inventar öffnen. Musik und Geräusche laufen sauber ohne Knacken.

## Update 1.71: Herstellen ohne Gitter, Tag/Nacht, Polarlichter
Ausführlich in **CHANGELOG.md**. Das **Crafting-Gitter** ist weg: Werkbank und Inventar zeigen eine **Liste** mit den Zutaten und Mengen
nebeneinander, wie beim Sägetisch. **X-Ray** zeigt auch die unterirdischen Räume, **Noclip** flackert nicht mehr, die Fackeln in den Räumen
leuchten. Neue Welteinstellung **Tag/Nacht** (normal, immer Tag, immer Nacht). Wälder haben in neuen Welten kleine **Lichtungen**, und die
**Polarlichter** leuchten überall außer in der Ascheöde, jede Nacht in anderen Farben und Formen. Der **Amboss** ist jetzt eine zweite
Werkbank: Werkzeuge, Schwerter und Rüstungen ab Diamant und die **Schattenteile** stellt man nur noch dort her, die Werkbank macht nur noch
Holz, Stein und Eisen. **Holztüren** gibt es in allen sechs Holzarten, und die Giftflasche zieht man im Inventar auf ein Schwert.

## Update 1.70: Unterirdische Räume, Steinziegel, Noclip und X-Ray
Ausführlich in **CHANGELOG.md**. Tief unter der Erde gibt es jetzt selten **kleine Räume** mit Ziegelwänden, Holzboden, Möbeln, Werkbank, Ofen
und einer **Truhe voller Beute**; ein Gang führt aus einer Höhle hinein. Neu sind **Steinziegel** mit Treppe und Stufe. In den Welteinstellungen
gibt es **Noclip** (durch Blöcke fliegen) und **X-Ray** (nur Erze sichtbar), die Weltenliste zeigt ein **Bild vom letzten Moment**. Die Kommode
ist zwei Blöcke breit, Nadelholzblätter sehen nach Nadeln aus, Quallen schwimmen frei umher, und Sägetisch-Schlitz sowie Zauntor passen jetzt.

## Update 1.69: Möbel, Eimer, Erdöl, Polarlichter
Ausführlich in **CHANGELOG.md**. Alle **Schadens-, Lebens- und Manawerte** sind zehnmal so groß, die Zahl der Treffer bleibt mit jeder Rüstung und
jedem Schwert gleich. Der **Sägetisch** stellt Stühle, Hocker, Tische, Kommoden, Bänke und Couches in allen sechs Holzarten her; auf Sitzmöbeln
kann man **sitzen** (Bank und Couch mit zwei Plätzen), auf Tisch und Kommode stehen **Fackeln**. **Glasscheiben** lassen sich am Rand oder in der
Mitte eines Blocks setzen und kombinieren. Tief unter der Erde gibt es **Erdölteiche** und unregelmäßig geformte **Seen mit Quallen**; der
**Eimer** nimmt Wasser, Lava und Erdöl auf, ein Erdöleimer brennt im Ofen für 128 Stück. Nachts leuchten über dem Winterwald **Polarlichter**.
In den Grafik-Optionen regelt man die **Transparenz der Oberfläche**. Wieder drei Welten, und nach dem Verlassen geht es ins Hauptmenü.

## Update 1.68: Hauptmenü, Handbuch, fließendes Wasser
Ausführlich in **CHANGELOG.md**. Das Hauptmenü zeigt die Knöpfe Welten, Optionen, Statistiken, Handbuch und Spiel verlassen untereinander.
Unter **Welten** gibt es fünf Plätze, jede Welt bekommt einen eigenen Namen. Jede Unterseite hat oben links einen **Zurück-Pfeil**. Die
**Optionen** sind in Allgemein (mit der Steuerung), Grafik und Sound geteilt; unter Sound gibt es eigene Regler je Geräuschart. Das neue **Handbuch** erklärt
Spielmechaniken, alle Gegenstände (mit Rezept), Blöcke und Tiere. **Wasser fließt** jetzt wie Lava. Neue Bilder für Rüstung, Kohle und Glasit,
die Zauberstäbe haben nur noch 1 Sekunde Pause, und das Voltariterz steht im Rezeptbuch.

## Update 1.67: Zauberstäbe, Voltarit, Wegpunkte
Ausführlich in **CHANGELOG.md**. Drei **Zauberstäbe** (Kern über zwei Stöcken) schießen sichtbare Feuer-, Frost- und Blitzzauber bis 16 Blöcke
weit: 7 Schaden plus Nachschaden, Brand, Verlangsamung bzw. Lähmung, 3 Sekunden Pause, 5 von 20 **Mana**. Auf den fliegenden Inseln gibt es
**Voltarit** für eine gelbe Rüstung zum **Gleiten** und den Blitzkern; die **Blitzkette** ermöglicht einen Doppelsprung (vierter Kettenplatz).
**Leuchtstäbe** wirft man in Höhlen voraus. Ein Tag dauert 24 Minuten (**Uhr** zuschaltbar), auf der Karte setzt man benannte **Wegpunkte**,
die man in der Welt durch Wände sieht, ebenso das eigene Grab. Dazu Treppen für alle Gesteine, Leistungsmodus, Blickempfindlichkeit, sichtbare
Rüstung, Schadenszahlen, Magnet und Sortieren. Nachgereicht: Behebung der flackernden Flächen am Himmel, einschichtige Wolken, neue Kartenknöpfe,
Voltaritwerkzeuge, Anziehen per Doppeltipp, Schalter für die Texturdrehung, Zaubergeräusche und Stäbe wie Werkzeuge in der Hand.

## Update 1.66: Fehlerbehebungen, Kletterkrallen, Leistung
Ausführlich in **CHANGELOG.md**. Behoben sind die riesigen, sich drehenden Flächen mit Tier-Texturen (Tiere werden wieder auf dem Prozessor
gebaut, aber gebündelt) und Sonne/Mond vor den Blöcken. Sonne und Mond haben neue, gleich große Texturen. Neu sind **Kletterkrallen** (oben 3
Eisenbarren, darunter 3 Leder): ausgewählt klettert man jede Wand hoch wie eine Leiter. Die Statistik zählt Ballonflug und Klettern. Dazu
Speichern im Hintergrund, seltener berechnete ferne Tiere, geteilte Chunk-Schnappschüsse, Laden in Blickrichtung, ein schlankerer Pixel-Shader,
Wasser mit Rückseiten-Culling, Ruhe für unberührte Chunks, gebündelte Neubauten, zwei Erzeuger-Threads, eine Karte, die nur bei Bedarf
aktualisiert wird, und in neuen Welten weniger Berge mit mehr Ebenen.

## Update 1.65: Leistung
Ausführlich in **CHANGELOG.md**. Setzen und Abbauen ruckeln nicht mehr: nur die geänderten Höhenabschnitte werden neu gebaut, mit Licht nur in
ihrer Nähe, in einem eigenen Thread. Die Bedienoberfläche kommt gebündelt aus einem Puffer, Chunks haben kompaktere Ecken und eigene Vertex Array
Objects je Abschnitt, es gibt zwei Mesh-Threads, und die Tiere werden auf der Grafikkarte zusammengesetzt. Der Ballon setzt auf dem Wasser auf, und
in neuen Welten sind Gewässerböden sanfter.

## Update 1.64: Sichtweite 32, Verdeckung, Sichtfeld
Ausführlich in **CHANGELOG.md**. Die Sichtweite reicht bis **32 Chunks** (große Werte brauchen viel Leistung). Eine **Verdeckungsprüfung** spart Höhlen und verdeckte Abschnitte aus. Neu in den Optionen: **Sichtfeld** (60-120) und
**FPS-Anzeige**. Die Ziegel haben mehr Struktur, Fluoritziegel sehen wieder wie Fluorit aus, Tierstimmen hört man nur noch in der Nähe, Flüsse sind in
neuen Welten doppelt so breit und verschnörkelter, Quallen leuchten hellblau.

## Update 1.63: Berge, Geleeblock, Schwimmgeräusch
Ausführlich in **CHANGELOG.md**. Neue Welten haben **Berggebiete** mit steilen, zerklüfteten Klötzchen-Bergen (Überhänge, Bögen, Schluchten).
Quallen lassen **Quallengelee** fallen; 9 davon ergeben einen halbdurchsichtigen **Geleeblock**, auf dem man ohne Fallschaden landet und ein paar
Mal immer niedriger zurückfedert. Das **Schwimmgeräusch** ist eine neue Aufnahme als Schleife, Quallen erscheinen in deutlich mehr Seen, Wildgras
schwebt nicht mehr, und Gneis-, Fluorit- und Blauschieferziegel sind klar zu unterscheiden.

## Update 1.62: Qualle, Tierstimmen, Wildgras
Ausführlich in **CHANGELOG.md**. Neu ist die **Qualle**, die nur in Seen und Flüssen langsam umhertreibt (harmlos, 20 HP, noch ohne Beute).
Goldadler, Fuchs/Luchs, Wildschwein und Gruftschreiter haben **Stimmen** (Rufe und Todesgeräusch), Treffer lassen **Blut** spritzen.
Auf allen Grasarten wächst **Wildgras** in passender Farbe; es gibt **Wildgrassamen** zum Säen. Die **Werkbank** nimmt Zutaten auch aus Truhen
im Umkreis von 16 Blöcken, die **Karte** zeigt das Grab des letzten Todes, und der Perspektivknopf hat eine dritte Stufe (**von vorn**).
Grundgestein ist nur noch eine flache Schicht, Baumkronen haben keine Holzäste mehr, die Spezialgestein-Ziegel sind neu, und die
Ballonknöpfe sind durchsichtig wie der Sprungknopf.

## Update 1.61: Delvehollow, Goldadler, Steinschleuder, Heißluftballon
Ausführlich in **CHANGELOG.md**.
- Das Spiel heißt jetzt **Delvehollow** (Startmenü, App-Name, App-Kennung `com.example.delvehollow`, Bibliothek, Signaturschlüssel
  `app/delvehollow.keystore`, ZIP). Wegen der neuen App-Kennung installiert sich 1.61 als eigene App neben der alten Version;
  die alten Welten werden nicht übernommen.
- **Goldadler** auf den fliegenden Inseln: sitzt eine Weile, fliegt dann langsam mit Flügelschlag und Gleitphasen zur nächsten Insel.
  Greift nur an, wenn man ihn angreift (2 HP), lässt 0 oder 1 **Feder** fallen.
- **Federkette** (Garn + 3 Federn, beliebig angeordnet): kein Fallschaden. Dafür gibt es einen **dritten Kettenplatz**.
- **Steinschleuder** (oben Garn, Leder, Garn / Stock links und rechts / Stock unten in der Mitte): verschießt **kleine Steine** (1 Bruchstein = 9), 2 HP je Treffer,
  1 Sekunde Pause, der Stein fällt im Flug leicht ab.
- **Stoff** (4 Garn) und **Heißluftballon** (unten 3 Bretter beliebiger Sorte, Fackel in der Mitte, Rest Stoff): setzen, antippen zum
  Einsteigen, Joystick bewegt den Ballon, die Höhensteuerung (statt Springen) gedrückt halten: oben steigen, unten sinken.
  Korbboden antippen zum Aussteigen, gedrückt halten zum Abbauen (zurück ins Inventar).
- Stapel bis 128, Leben heißt HP, neue Glastextur, Sonne und Mond stehen fest am Himmel.
- **Spielermodell** (Arm in der Ich-Sicht) und **Außenperspektive** per Knopf links neben dem Inventar-Knopf (nur bei geöffnetem Inventar);
  dort hält die Figur den gewählten Gegenstand in der Hand.
- Bernsteinkette: 20 % schneller (vorher 10 %). Koordinaten standardmäßig aus. Werkzeuge (auch Steinschleuder und Angel) in der Ich-Sicht mit Arm, Griff im rechten Winkel, Schlag nach vorn.
- Im Ballon: Aussteigen-Knopf über der Höhensteuerung. Ballon ohne Sandsäcke und Laterne, Goldadler mit einfacheren Texturen.
- Korrektur: Ein Tippen zum Setzen wurde nach einem langen Bild manchmal als Abbauen gewertet.

## Update 1.60: Fliegende Inseln, Goldholz, Statistiken
Ausführlich in **CHANGELOG.md**.
- Fliegende Inseln über allen Biomen: gelbes Gras, Goldbäume, kleine Teiche, ganz oben am Himmel.
- Gelbes Gras mit Grassamen (säen, breitet sich aus); Goldholz mit Brettern, Treppe, Stufe und Setzling.
- Alle Grassorten und die verbrannte Erde mit derselben Erde und demselben Muster, nur in eigener Farbe.
- Glasblöcke verschmelzen wie Scheiben; Glasscheiben: 4 Glas im Quadrat = 8 Scheiben.
- Wasser ist nicht mehr anwählbar, auch nicht die Oberfläche.
- Statistiken im Hauptmenü (über alle Welten), roter Lebensbalken statt Herzen, Wirkung der Ketten unter dem Namen.

## Update 1.59: Zäune, Glasscheiben, flachere Ufer
Ausführlich in **CHANGELOG.md**.
- Zaun (9 Stöcke = 3 Zäune) und Zauntor (Stock, Brett, Stock in zwei Reihen): verbinden sich selbst und gehen um die Ecke;
  das Tor öffnet per Klick. Spieler springen darüber, Tiere nicht.
- Glasscheiben (4 Eisenbarren in den Ecken, 5 Glas = 9 Scheiben): Metallrahmen nur am Außenrand eines Fensters.
- Neue Texturen für Glas und verbrannte Erde.
- Block in der Hand so weit rechts wie die Werkzeuge.
- Wasser unter der Oberfläche ist nicht anwählbar; Blöcke nur am Grund setzen. Unter Wasser liegt Erde statt Gras.
- Ufer: erst etwa zwei Blöcke breit 1 Block tiefes Wasser, dann tiefer.

## Update 1.58: Perlin-Welt, verbrannte Erde, Truhen sortieren
Ausführlich in **CHANGELOG.md**.
- Weltgenerator wieder exakt wie 1.55 (Perlin-Rauschen); nur die Korrektur der Spiralkrone bleibt.
- Verbrannte Erde ersetzt den Ascheblock (neue Texturen, Unterseite wie Erde). Sie liegt nur oben, darunter ist normale Erde. Abbauen gibt Erde und mit 20 % Asche.
- Asche lässt sich wie Grassamen auf Erde pflanzen (ohne Ausbreitung) und verwandelt jeden Grasblock per Klick in verbrannte Erde.
- MENÜ-Knopf funktioniert auch bei offener Karte.
- Rezeptbuch: Werkzeuge, Schwerter und Rüstungen nach Material geordnet.
- Truhen haben einen Sortierknopf (Reihenfolge wie im Rezeptbuch).

## Update 1.57: Ruhiges Gelände und breitere Flüsse
Ausführlich in **CHANGELOG.md**.
- Fehler aus 1.56 behoben: Das Gelände hatte viele 2 Blöcke hohe Stufen, weil OpenSimplex2 feinere Formen erzeugt als Perlin.
- Flüsse sind breiter (etwa 14 Blöcke), haben flache Ufer, und die Hänge daneben steigen gleichmäßig an.

## Update 1.56: Karte und OpenSimplex2
Ausführlich in **CHANGELOG.md**.
- Neuer Weltgenerator auf Basis von OpenSimplex2 (gleiche Biomanteile, auch in alten Welten, wo noch nichts verändert wurde).
- Gebirgszüge: lange Bergketten mit Gipfeln bis gut 115 Blöcke, Schnee oben, Fels an steilen Hängen, Schluchten an Flüssen.
- Karte im Inventar (Knopf unter MENU): erkundetes Gebiet, Gebautes, Startpunkt und Spieler; verschieben und zoomen.
- Holzstämme lassen sich seitlich setzen; Laub deckt jetzt jeden Baumstamm oben ab.
- Bretter nur aus dem passenden Holz; Höhlen sind nachts dunkler als draußen.
- Amboss mit sechs Feldern (Diamantteil dazu), Recycler gibt nach Abnutzung gerundet zurück, Rüstungen zeigen ihre Sonderwirkung.

## Update 1.55: Abendrot und fester Takt
Ausführlich in **CHANGELOG.md**.
- Himmel mit Verlauf und kräftigem Morgen- und Abendrot; dunklere Höhlen, etwas hellere Nächte, Helligkeitsregler 0–100.
- Phantomfackel in der linken Hand (hellblaues Licht), Sortierpfeile auch an Truhen und Phantomtruhen.
- Tiefere Gewässer, Biome 20 % größer bei gleichen Anteilen (auch in alten Welten, wo noch nichts verändert wurde).
- Neue Chunks blenden sanft ein, Splitter nehmen das Umgebungslicht an.
- Blockdaten in `assets/blocks.json`, fester Welttakt mit 20 Takten/s, Spielerbewegung in festen 1/240-s-Schritten.

## Update 1.54: Phantomfackel und Phantomtruhe
Ausführlich in **CHANGELOG.md**.
- Fehler behoben: In Höhlen war manchmal Licht ohne Fackel oder Lava.
- Der Geist hat 10 Herzen, erscheint häufiger, schimmert hellblau und lässt zu 50 % Ektoplasma fallen.
- Aus Ektoplasma: Phantomfackeln mit hellblauem Licht und Phantomtruhen, die sich in der ganzen Welt einen Inhalt teilen.
- Schwerter: Holz 1, Stein 2, Eisen 3, alle anderen 5 Herzen. Das Rezeptbuch hat keine Lücken mehr.

## Update 1.53: Stufen und der Geist
Ausführlich in **CHANGELOG.md**.
- Stufen (halbe Blöcke) aus Brettern, Steinen und Ziegeln, unten, oben oder senkrecht an Wänden; zwei Hälften ergeben wieder einen Block.
- Der Geist erscheint selten nachts im Dunkeln, schwebt und versinkt am Morgen oder nach dem Kampf im Boden.
- Neue Texturen für blaues Gras und Lava, die Abbau-Risse sind wieder die alten.
- Schwerter stoßen weiter zurück, Schattenwerkzeuge sind schwarz, Werkzeuge zeigen in der Hand nach links.

## Update 1.52: Azurwald
Ausführlich in **CHANGELOG.md**.
- Neues Biom Azurwald mit blauem Holz, blauem Gras, dem Azurluchs und dem Sondererz Azurit (Werkzeuge und Rüstung; volle Azuritrüstung atmet unter Wasser).
- Biom-Anteile: Wald und Savanne je 20 %, die anderen fünf je 12 %.
- Grasblöcke lassen zu 20 % Samen ihrer Sorte fallen; auf Erde gesetzt entsteht sofort der passende Grasblock.
- Laubbäume wachsen mit 13 verschiedenen Kronen; neue Abbau-Animation.
- Amboss mit fünf Feldern, auch für Werkzeuge und Schwerter; Schattenrüstung und Schattenwerkzeuge sind unzerstörbar.
- Truhen haben 32 Plätze; Recycler-Inhalte werden wieder richtig geladen.

## Update 1.51: Fünf neue Gesteine
Ausführlich in **CHANGELOG.md**.
- Fluorit, Rhyolith, Limonit, weißer Marmor und Blauschiefer liegen als Blasen im Untergrund, alle sieben Gesteine gleich häufig.
- Aus jedem Gestein lassen sich Ziegel und daraus Treppen bauen.

## Update 1.50: Musik und Werkzeug-Animation
Ausführlich in **CHANGELOG.md**.
- Zehn Musikstücke, nachts andere als tagsüber, etwa alle 10 Minuten; eigener Musik-Regler in den Optionen.
- Werkzeuge, Schwerter und die Angel sind klein unten rechts in der Hand zu sehen und schwingen beim Schlagen und Abbauen nach vorn.
- Neue Gesteine Serpentinit und Gneis im Untergrund, dazu Ziegel und Treppen daraus.
- Nach dem erneuten Öffnen einer Welt kann man Tiere wieder schlagen.

## Update 1.49: Neue Hölzer und Steinkreise
Ausführlich in **CHANGELOG.md**.
- Palmen lassen Setzlinge fallen; Palmenholz hat eigene Bretter und Treppen.
- Die Fichten im Winterwald sind aus Nadelholz, mit eigenen Brettern, Treppen und Setzlingen.
- Aus jeder Holzart lassen sich Stöcke, Werkbank, Truhe, Tür, Werkzeuge usw. herstellen.
- In der Savanne stehen selten alte Steinkreise.

## Update 1.48: Oasen und Palmen
Ausführlich in **CHANGELOG.md**.
- In der Wüste gibt es kleine Oasen: ein See mit Grasring und Palmen. Palmenstämme ergeben normale Bretter.
- Kakteen gibt es nicht mehr.
- Das Rezeptbuch ist nach Art geordnet (alle Spitzhacken, alle Äxte, alle Schwerter …) und zeigt den Namen des gewählten Rezepts.
- Auch beim Öffnen einer Welt erscheint ein Ladebalken.

## Update 1.47: Sprache, Seed und Start-Biom
Ausführlich in **CHANGELOG.md**.
- In den Optionen gibt es jetzt Sprache (Deutsch/Englisch), ein FPS-Limit (30–120) und Auto-Springen.
- Beim Erstellen einer Welt wählt man Seed, Start-Biom und Schwierigkeit (friedlich oder normal); ein Ladebalken zeigt den Fortschritt.
- Neues Geräusch, wenn ein Block bricht; im Wasser gibt es keine Schritte mehr.
- Sonne und Mond hängen fest am Himmel und haben kein Quadrat mehr um sich.
- "Spiel verlassen" beendet die App vollständig.

## Update 1.46: Echte Geräusche
Ausführlich in **CHANGELOG.md**.
- Schritte, Schwimmen, Spitzhacke, Schaufel und Treffer kommen jetzt aus echten Aufnahmen.
- Der Schnee hat eine neue Textur.
- Sonne und Mond haben neue Texturen und ziehen direkt über den Spieler.
- Gruftschreiter und Inventar sind nachgebessert.

## Update 1.45: Feinschliff
Ausführlich in **CHANGELOG.md**.
- Der Gruftschreiter trägt sichtbar ein Eisenschwert und ist in dunklen Höhlen wirklich dunkel.
- Der Angelhaken ist ein silbernes Bild auf dem Wasser.
- Das Wasser hat eine neue Textur.

## Update 1.44: Kreuzkette und Gruftschreiter
Ausführlich in **CHANGELOG.md**.
- Beim Angeln fängt man jetzt manchmal ein goldenes Kreuz. Daraus wird mit Garn eine Kreuzkette, mit der man über Wasser läuft.
- Für die Kreuzkette gibt es einen zweiten Kettenplatz.
- Der Angelhaken ist jetzt ein kleiner Silberhaken.
- In dunklen Höhlen lauert statt der Ratte der Gruftschreiter: ein Skelettkrieger mit Eisenschwert, das er beim Tod fallen lässt.

## Update 1.43: Das neue Aschebiom
Ausführlich in **CHANGELOG.md**.
- Im Aschebiom ragen jetzt zerklüftete Felsnadeln in den grauen Himmel; zum Rand hin wird das Gelände weich flacher.
- Ascheblock und Glühstrauch sind neu.
- Lavaseen sind manchmal deutlich größer und unregelmäßig geformt.

## Update 1.42: Mehr Erz, schnörkelige Flüsse
Ausführlich in **CHANGELOG.md**.
- Erzmengen pro Chunk: Kohle 168, Eisen 92, Gold 10.
- Diamant, Frostium, Glasit, Obsidianit und Rubin je etwa 5 pro Chunk in ihrem Biom.
- Baumwolle wächst auch in der Savanne.
- Skorpion, Magmakrokodil und Krabbe haben jetzt grobe Pixel wie das Wildschwein.
- Flüsse winden sich stärker.

## Update 1.41: Truhe und tiefe Erze
Ausführlich in **CHANGELOG.md**. Die Truhe hat neue Texturen; ihr Schloss zeigt beim Setzen zum Spieler. Frostium, Glasit und
Obsidianit kommen in ihren Biomen jetzt genauso oft vor wie Diamant unter Wald und Savanne.

## Update 1.40: Sechs Biome
Ausführlich in **CHANGELOG.md**. Die Welt besteht nur noch aus Wald und Savanne (je 20 %) sowie Wüste, Rubinwald, Aschebiom und
Schneebiom (je 15 %). Jedes dieser vier hat sein eigenes Erz und seine eigenen Tiere; Diamanten und Wildschweine gibt es in Wald und
Savanne. Kahle Steinflecken sind verschwunden, die Tür hat ein passendes Inventar-Symbol, und Y am Controller verschiebt jetzt aus dem
ganzen Inventar in Kisten und andere Behälter.

## Update 1.39: Türen und Controller-Feinschliff
Ausführlich in **CHANGELOG.md**.
- Die Tür sieht neu aus. Ihr Scharnier kommt beim Setzen an die Wand bzw. weg von einer Nachbartür, so funktionieren Doppeltüren.
- Am Controller schiebt Y Gegenstände in Kiste, Ofen, Recycler, Rucksack und zurück; dabei geht nichts mehr verloren.
- Der MENU-Knopf im Inventar ist anwählbar.
- Diamant und Sondererze sind an Höhlenwänden seltener.
- Der Gegenstand in der Hand ist nicht mehr gespiegelt.
- Recycler und Sandstein haben angepasste Texturen.

## Update 1.38: Recycler und Controller
Ausführlich in **CHANGELOG.md**.

Der neue **Recycler** zerlegt hergestellte Gegenstände für je eine Kohle wieder in ihre Zutaten. Rezept: 8 Eisenbarren und 1 Diamant.
Die **Werkbank** sieht neu aus, und beide Blöcke drehen ihre Vorderseite zum Spieler.

Am **Controller** gibt es keinen Zeiger mehr: alles wird mit dem gelben Rahmen gewählt.
- Y zieht Rüstung an und verschiebt zwischen Hotbar und Inventar.
- LB/RB blättern im Rezeptbuch.
- RT greift Tiere an.

Außerdem:
- Laub zerfällt lautlos und langsamer und gibt seltener Setzlinge.
- Schaufeln sind gebremst.
- In Höhlen gibt es mehr Ratten und weniger Erz an den Wänden (insgesamt gleich viel).
- Das Wasser hat wieder die alte Textur.

## Update 1.37: Wasser und Feinschliff
Ausführlich in **CHANGELOG.md**.
- Das Wasser hat eine neue Textur.
- Die Angel ist in der Hand und als Schnur nicht mehr zu sehen. Sie braucht jetzt einen Eisenbarren.
- Werkzeuge aus Obsidianit, Glasit, Frostium und Rubin sind beim Abbauen und Schaden genau so gut wie Diamant.
- Der Rucksack-Knopf ist ein schlichter Pfeil nach rechts.

## Update 1.36: Angeln und Bernsteinkette
Ausführlich in **CHANGELOG.md**.

Mit der neuen **Angel** wirft man auf Wasser aus. Nach 5–10 Sekunden holt man einen **Fisch** (95 %) oder **Bernstein** (5 %) ein.
Fisch funktioniert wie Fleisch und lässt sich braten. Aus Garn über Bernstein entsteht eine **Bernsteinkette** für den neuen
**Schmuckplatz**. Sie macht 10 % schneller, auch zusätzlich zur Glasit-Rüstung.

Weitere Änderungen:
- Tiere außerhalb von 4 Chunks verschwinden, bis man zurückkommt.
- Der Rucksack-Knopf ist neu gestaltet; im Rucksack führt ein Pfeil oben rechts zurück.
- Chunks werden etwa 20 % schneller gemesht und brauchen weniger Grafikspeicher.
- Sand und Kies haben neue Texturen.

## Update 1.35: Baumwolle, Leder, Rucksack
Ausführlich in **CHANGELOG.md**. Im Wald wächst selten **Baumwolle** (Garn und Samen, Samen wachsen in 5 Minuten zu einer neuen Pflanze).
Wildschwein und Fuchs geben **Leder**; aus 8 Leder und 1 Garn entsteht ein **Rucksack** mit 32 zusätzlichen Plätzen (eigener Platz neben
der Rüstung, eigener Bildschirm mit Pfeilen zum Umräumen). Tiere sind nur noch bis 4 Chunks aktiv, lassen sich wegschieben, und man kann
höchstens alle 0,5 s zuschlagen. Neu ist auch die Rubinholztreppe.
