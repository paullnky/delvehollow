#pragma once
// ab 1.68: Handbuch (Hauptmenü > HANDBUCH). Nachschlagen von Spielmechaniken, Gegenständen, Blöcken und Tieren.
// WICHTIG: Jede neue Spielmechanik, jeder neue Gegenstand, Block und jedes neue Tier wird hier ergänzt (das Handbuch
// soll immer vollständig sein). Gegenstände erscheinen automatisch (alle Inventar-Gegenstände, mit Rezept, Werten und Wirkung);
// ein eigener Beschreibungstext gehört in itemDesc(). Die Tests t168 und t169 prüfen, dass jeder Gegenstand und jedes Tier einen Text hat (und nur erlaubte Zeichen).
// Die Pixelschrift kennt nur A-Z, 0-9 und : - . ? ! + = , / < (Kleinbuchstaben werden groß, keine Umlaute, keine Klammern).
#include <cstdint>
#include "Items.h"
#include "Mobs.h"

namespace hb {

struct Entry {
    uint8_t item;        // Symbol und Titel aus einem Gegenstand/Block (0 = siehe tile)
    uint16_t dmg;        // Zustand des Stapels (Voltariterz: Azuriterz mit 1)
    int tile;            // Atlas-Kachel als Symbol (Tiere, Wasser), -1 = keine, -2 = Wegpunkt-Raute
    const char* titleDe; // eigener Titel (nullptr = Name des Gegenstands)
    const char* titleEn;
    const char* de;
    const char* en;
};

// ---------------- Grundlagen ----------------
inline const std::vector<Entry>& basics() {
    static const std::vector<Entry> E = {
        {GRASS, 0, -1, "STEUERUNG", "CONTROLS",
         "Linke Bildschirmhaelfte: laufen. Rechte Haelfte: wischen zum Umsehen.\n"
         "Kurz tippen: Block setzen, Werkbank, Ofen oder Truhe oeffnen, einen Gegenstand benutzen. Haeltst du etwas Essbares, erscheint der Knopf ESSEN.\n"
         "Gedrueckt halten: abbauen oder ein Tier angreifen. Der Pfeil rechts unten springt.\n"
         "Unten liegt die Schnellleiste, der Knopf oben rechts oeffnet das Inventar. Dort gibt es auch die Knoepfe KARTE und MENU. MENU haelt das Spiel an und oeffnet ueber deiner Sicht das Weltmenue: WEITERSPIELEN, Optionen, Statistiken, Erfolge, Handbuch, SCREENSHOT und VERLASSEN. Die Zurueck-Taste oeffnet es auch.\n"
         "In den Optionen unter ALLGEMEIN: Blickempfindlichkeit, Auto-Springen und Blick umkehren. Unter GRAFIK die Groesse der Anzeige, von 60 bis 140: Sie macht Schnellleiste, Lebensbalken, Knoepfe, Joystick, MENU und KARTE sowie Inventar, Werkbank, Ofen, Truhen, Rezeptbuch, Saegetisch und Karte kleiner oder groesser. Ein Bedienfeld wird nur so weit vergroessert, wie es noch ganz auf den Bildschirm passt.\n"
         "Auf Handy und Tablet vibriert das Geraet beim Abbauen mit dem Finger: leicht bei jedem Schlag, deutlicher, wenn der Block zerbricht. Auch jeder angetippte Knopf ist kurz zu spueren. Der Schalter VIBRATION steht in den Optionen unter ALLGEMEIN.",
         "Left half of the screen: walk. Right half: swipe to look around.\n"
         "Short tap: place a block, open a crafting table, furnace or chest, use an item. When you hold something edible, the EAT button appears.\n"
         "Hold: mine or attack an animal. The arrow at the bottom right jumps.\n"
         "The hotbar is at the bottom, the button at the top right opens the inventory. It also has the MAP and MENU buttons. MENU pauses the game and opens the world menu: CONTINUE, options, statistics, achievements, handbook, SCREENSHOT and QUIT. The back button opens it as well.\n"
         "In the options under GENERAL: look sensitivity, auto jump and invert look. Under GRAPHICS the HUD size, from 60 to 140: it makes the hotbar, health bar, buttons, joystick, MENU and MAP as well as the inventory, crafting table, furnace, chests, recipe book, saw table and map smaller or larger. A panel only grows as far as it still fits on the screen fully.\n"
         "On phones and tablets the device vibrates when you mine by touch: lightly with every hit, stronger when the block breaks. Every button you tap gives a short pulse too. The VIBRATION switch is in the options under GENERAL."},
        {IRON_PICK, 0, -1, "ABBAUEN UND WERKZEUGE", "MINING AND TOOLS",
         "Spitzhacken bauen Stein und Erze ab, Aexte Holz, Schaufeln Erde, Sand und Kies.\n"
         "Stufen: Holz, Stein, Eisen, Diamant, danach die Edelsteine Feueropal, Glasit, Frostium, Rubin, Azurit und Voltarit. Bessere Werkzeuge bauen schneller ab und halten laenger.\n"
         "Viele Erze brauchen eine Spitzhacke einer bestimmten Stufe, sonst fallen sie nicht heraus.\n"
         "Werkzeuge, Schwerter und Ruestung aus Holz, Stein und Eisen entstehen an der Werkbank, alles ab Diamant am Amboss.\n"
         "Werkzeuge nutzen sich ab. Schattenwerkzeuge vom Amboss halten ein Viertel laenger als die aus Edelsteinen.",
         "Pickaxes mine stone and ores, axes wood, shovels dirt, sand and gravel.\n"
         "Tiers: wood, stone, iron, diamond, then the gems fire opal, glasit, frostium, ruby, azurite and voltarite. Better tools mine faster and last longer.\n"
         "Many ores need a pickaxe of a certain tier, otherwise they drop nothing.\n"
         "Tools, swords and armor of wood, stone and iron are made at the crafting table, everything from diamond up at the anvil.\n"
         "Tools wear out. Shadow tools from the anvil last a quarter longer than those made of gems."},
        {CRAFTING_TABLE, 0, -1, "HERSTELLEN", "CRAFTING",
         "Es gibt kein Crafting-Gitter: Hergestellt wird aus einer Liste. Im Inventar oeffnet der Knopf mit dem Buch die einfachen Rezepte, "
         "die Werkbank zeigt beim Antippen alle. Werkzeuge, Schwerter und Ruestung ab Diamant gibt es nur am Amboss.\n"
         "Die Liste zeigt, was man gerade herstellen kann. Der Knopf rechts unter der Liste zeigt alle Gegenstaende, die fehlenden grau. "
         "Rechts stehen nur die Zutaten mit Menge, darunter wie viel man davon hat. Erneutes Antippen erhoeht die Anzahl, der Haken stellt her. Haelt man den Haken einen Moment gedrueckt, entstehen gleich so viele, wie die Zutaten reichen.\n"
         "Die Werkbank nimmt Zutaten auch aus Truhen im Umkreis von 16 Bloecken. Oben teilen Rubriken die Liste ein: alles, Ausruestung, Bloecke, Moebel, Sonstiges. Unter Ausruestung stehen auch Ketten, Accessoires und der Rucksack.\n"
         "Rezepte schalten sich frei: Hat man eine Zutat zum ersten Mal im Inventar, erscheinen alle Rezepte mit ihr im Rezeptbuch. Jede Holzart schaltet dabei auch die allgemeinen Holzrezepte frei, etwa Werkbank und Truhe. So entdeckt man nach und nach, was sich herstellen laesst. In Welten aus Versionen vor 1.93 sind alle Rezepte frei.\n"
         "Das Suchfeld oben rechts im Rezeptbuch findet Rezepte nach dem Namen: Antippen oeffnet die Tastatur, die Liste zeigt schon beim Tippen nur noch Passendes. Das X leert die Suche.\n"
         "Welten mit ALLE ROHSTOFFE: das Rezeptbuch ist ein Katalog aller Bloecke und Gegenstaende, alles gratis. Das echte Rezept steht trotzdem daneben, bei Barren und Glas der Ofen.",
         "There is no crafting grid: things are made from a list. In the inventory the button with the book opens the simple recipes, "
         "tapping the crafting table shows all of them. Tools, swords and armor from diamond up are only made at the anvil.\n"
         "The list shows what you can make right now. The button on the right below the list shows all items, the missing ones in grey. "
         "On the right you only see the ingredients with their amount and below how many you have. Tapping again raises the amount, the tick makes it. Hold the tick for a moment to make as many as the ingredients allow.\n"
         "The crafting table also takes ingredients from chests within 16 blocks. Tabs at the top split the list: all, equipment, blocks, furniture, other. Equipment also holds necklaces, accessories and the backpack.\n"
         "Recipes unlock: the first time an ingredient is in your inventory, all recipes using it appear in the recipe book. Every kind of wood also unlocks the general wood recipes, such as crafting table and chest. So you discover step by step what can be made. In worlds from versions before 1.93 all recipes are unlocked.\n"
         "The search field at the top right of the recipe book finds recipes by name: tap it to open the keyboard, the list already shows only matches while you type. The X clears the search.\n"
         "Worlds with ALL RESOURCES: the recipe book is a catalogue of all blocks and items, everything free. The real recipe is still shown next to it, for ingots and glass the furnace."},
        {FURNACE, 0, -1, "OFEN UND BRENNSTOFF", "FURNACE AND FUEL",
         "Der Ofen schmilzt Eisen- und Golderz zu Barren, Sand zu Glas, Bruchstein zu Stein und braet Fleisch und Fisch.\n"
         "Ein Stueck dauert 10 Sekunden. Brennstoff: Kohle 80 Sekunden, Holz und Bretter 15, ein Stock 5.\n"
         "Ein Erdoeleimer reicht fuer genau 128 Stueck, einen ganzen Stapel: Er brennt nur, solange etwas im Ofen ist, und wartet sonst. Der leere Eimer liegt danach im Brennstoffplatz und laesst sich herausnehmen.\n"
         "Ein brennender Ofen leuchtet.",
         "The furnace smelts iron and gold ore into ingots, sand into glass, cobblestone into stone and cooks meat and fish.\n"
         "One piece takes 10 seconds. Fuel: coal 80 seconds, wood and planks 15, a stick 5.\n"
         "An oil bucket lasts for exactly 128 pieces, a whole stack: it only burns while there is something in the furnace and waits otherwise. The empty bucket then stays in the fuel slot and can be taken out.\n"
         "A burning furnace glows."},
        {COOKED_MEAT, 0, -1, "LEBEN UND ESSEN", "HEALTH AND FOOD",
         "Du hast 200 Lebenspunkte. Sie wachsen nicht von selbst nach.\n"
         "Essen heilt: rohes Fleisch und roher Fisch 20 HP, gebraten 80 HP. Der Chitinverband heilt alles.\n"
         "Haeltst du etwas Essbares in der Hand, erscheint rechts der Knopf ESSEN. Antippen, und die Figur isst einen Moment lang, mit Kaugeraeusch und Kruemeln, erst dann wirkt das Essen. Wer dabei wechselt, bricht ab und behaelt das Stueck. Leuchtpilze isst man ebenso.\n"
         "Den Chitinverband legt der Knopf VERBINDEN an der gleichen Stelle an. Das dauert doppelt so lange wie Essen.\n"
         "Schaden gibt es durch Tiere, tiefe Stuerze, Lava, Feuer und Ertrinken. Unter Wasser zeigt eine Leiste die Luft.\n"
         "Jeder Treffer eines Gegners stoesst dich ein Stueck zurueck, weg vom Angreifer. Je staerker der Treffer, desto weiter. Vorsicht an Abgruenden und auf Bruecken.\n"
         "Welten mit UNENDLICH LEBEN UND MANA: kein Schaden, Zauberstaebe kosten kein Mana, Lebens- und Manabalken sind ausgeblendet, und feindliche Tiere greifen dich nicht an. Nur der Basaltkoenig kaempft trotzdem, damit man den Endkampf erleben kann.",
         "You have 200 health points. They do not regenerate by themselves.\n"
         "Food heals: raw meat and raw fish 20 HP, cooked 80 HP. The chitin bandage heals everything.\n"
         "When you hold something edible, the EAT button appears on the right. Tap it and your character eats for a moment, with chewing sounds and crumbs, and only then does the food work. Switching items stops it and you keep the piece. Glowing mushrooms are eaten the same way.\n"
         "The BANDAGE button in the same place applies the chitin bandage. It takes twice as long as eating.\n"
         "Damage comes from animals, long falls, lava, fire and drowning. Under water a bar shows your air.\n"
         "Every hit from an enemy knocks you back a little, away from the attacker. The stronger the hit, the farther. Careful near cliffs and on bridges.\n"
         "Worlds with INFINITE HEALTH AND MANA: no damage, wands cost no mana, the health and mana bars are hidden, and hostile creatures do not attack you. Only the basalt king fights anyway, so you can experience the final battle."},
        {TORCH, 0, -1, "TAG UND NACHT", "DAY AND NIGHT",
         "Ein ganzer Tag dauert 24 Minuten, eine Spielstunde eine Minute.\n"
         "Die Sonne geht um 06:00 auf und um 22:00 unter, die Nacht dauert 8 Minuten.\n"
         "Nachts erscheinen im Dunkeln Geister, in der Wueste Mumien, in allen Waeldern und der Sonnenheide Trolle und im Winterwald Yetis, alle gleich haeufig. Ohne Ruestung kostet jeder ihrer Treffer 50 HP. Sie bemerken dich nachts schon von Weitem, jagen schneller und versinken bei Tagesanbruch im Boden. Fackeln und Leuchtstaebe machen Licht.\n"
         "Wer dich jagt, folgt dir auch ins Wasser und springt dir bis zu drei Bloecke tief hinterher.\n"
         "Die Uhr oben in der Mitte laesst sich in den Optionen einschalten.",
         "A whole day lasts 24 minutes, one game hour is one minute.\n"
         "The sun rises at 06:00 and sets at 22:00, the night lasts 8 minutes.\n"
         "At night ghosts appear in the dark, mummies in the desert, trolls in all forests and the sunheath, and yetis in the winter forest, all equally often. Without armour each of their hits costs 50 HP. At night they notice you from far away, hunt faster and sink into the ground at dawn. Torches and glowsticks give light.\n"
         "Whoever hunts you follows you into the water too and jumps down up to three blocks after you.\n"
         "The clock at the top can be switched on in the options."},
        {RESPAWN_CORE, 0, -1, "TOD UND GRABSTEIN", "DEATH AND GRAVESTONE",
         "Stirbst du, zeigt der Bildschirm, woran du gestorben bist, etwa VOM TROLL ERSCHLAGEN oder ERTRUNKEN.\n"
         "Deine Sachen bleiben in einem Grabstein an der Stelle zurueck. Er fasst alles, was du tragen kannst, auch den Rucksack mit seinem Inhalt. Antippen oeffnet ihn, ALLES NEHMEN holt alles zurueck.\n"
         "Auf der Karte und in der Welt zeigt der Wegpunkt DEIN GRABSTEIN, wo er steht.\n"
         "Mit einem Respawnkern bestimmst du, wo du wieder erscheinst.\n"
         "Welten mit INVENTAR BEHALTEN: beim Tod bleibt alles im Inventar.",
         "When you die, the screen shows what killed you, for example CLUBBED BY A TROLL or DROWNED.\n"
         "Your things stay behind in a gravestone. It holds everything you can carry, including the backpack and its contents. Tap it to open, TAKE ALL gets everything back.\n"
         "On the map and in the world the waypoint YOUR GRAVESTONE shows where it is.\n"
         "A respawn core decides where you appear again.\n"
         "Worlds with KEEP INVENTORY: everything stays in the inventory when you die."},
        {IRON_CHESTPLATE, 0, -1, "RUESTUNG UND SETS", "ARMOR AND SETS",
         "Helm, Brustpanzer, Hose und Stiefel geben Ruestungspunkte und verringern Schaden. Doppeltippen im Inventar zieht ein Teil an und tauscht es gegen das getragene.\n"
         "Ein volles Set aus einem Edelstein hat eine Wirkung:\n"
         "Feueropal: immun gegen Lava und Feuer. Glasit: 30 Prozent schneller. Frostium: kein Fallschaden.\n"
         "Rubin: Tiere koennen dir nicht schaden. Azurit: unter Wasser atmen. Voltarit: gleiten.\n"
         "Schatten: alle Wirkungen zusammen und ein Viertel haltbarer als die Edelsteine.\n"
         "Wer den Basaltkoenig in einer Basaltfestung des Schwefelbruchs besiegt, dessen gerade getragene Ruestung wird unzerstoerbar. Solche Teile schimmern violett, im Inventar und an der Figur.",
         "Helmet, chestplate, leggings and boots give armor points and reduce damage. Double-tap in the inventory to equip a piece and swap it with the worn one.\n"
         "A full set of one gem has an effect:\n"
         "Fire opal: immune to lava and fire. Glasit: 30 percent faster. Frostium: no fall damage.\n"
         "Ruby: animals cannot hurt you. Azurite: breathe under water. Voltarite: glide.\n"
         "Shadow: all effects together and a quarter more durable than the gems.\n"
         "Whoever defeats the basalt king in a basalt fortress of the sulfur rift gets their currently worn armour made unbreakable. Such pieces shimmer violet, in the inventory and on the figure."},
        {ANVIL, 0, -1, "AMBOSS UND SCHATTENTEILE", "ANVIL AND SHADOW GEAR",
         "Der Amboss ist eine zweite Werkbank: Antippen zeigt seine Rezeptliste. Hier entstehen alle Werkzeuge, Schwerter und Ruestungen "
         "aus Diamant, Feueropal, Glasit, Frostium, Rubin, Azurit und Voltarit, und die Schattenteile.\n"
         "Ein Schattenteil braucht je ein Teil derselben Art aus Diamant, Feueropal, Glasit, Frostium, Rubin, Azurit und Voltarit, zum Beispiel sieben Helme. "
         "Bei Werkzeugen und Schwertern genuegen sechs, ohne Voltarit.\n"
         "Wie an der Werkbank stehen rechts die Zutaten mit Menge, und der Amboss nimmt sie auch aus Truhen im Umkreis von 16 Bloecken.\n"
         "Schattenteile halten ein Viertel laenger als die aus Edelsteinen, die Schattenruestung hat alle Wirkungen.",
         "The anvil is a second crafting table: tap it to see its recipe list. All tools, swords and armor of diamond, fire opal, glasit, "
         "frostium, ruby, azurite and voltarite are made here, and the shadow gear.\n"
         "A shadow piece needs one piece of the same kind each of diamond, fire opal, glasit, frostium, ruby, azurite and voltarite, for example seven helmets. "
         "Tools and swords need six, without voltarite.\n"
         "As at the crafting table the ingredients are shown with their amount on the right, and the anvil also takes them from chests within 16 blocks.\n"
         "Shadow gear lasts a quarter longer than gem gear, shadow armor has all effects."},
        // ab 1.95 eine Seite für alle Ketten und Accessoires; der Text entsteht im Spiel aus accessoryDefs() (Items.h)
        {ACCESSORY, ACC_THORNS, -1, "ACCESSOIRES", "ACCESSORIES", "", ""},
        {FIRE_WAND, 0, -1, "MANA UND ZAUBERSTAEBE", "MANA AND WANDS",
         "Die blaue Leiste ueber der Schnellleiste ist dein Mana: 200 Punkte, 10 Punkte je Sekunde kommen zurueck.\n"
         "Jeder Zauber kostet 50 Mana. Danach braucht der Stab 1 Sekunde Pause, ein gelber Balken unter dem Platz zeigt sie.\n"
         "Alle Staebe reichen 16 Bloecke weit und machen 70 Schaden, danach 3 Sekunden lang 10 Schaden je Sekunde.\n"
         "Feuerstab: setzt in Brand. Froststab: verlangsamt. Blitzstab: trifft sofort und laehmt.\n"
         "Schwefelstab: schiesst die Nebelkugel des Glimmauges und ist doppelt so stark: 140 Schaden, danach vergiftet er das Ziel, 3 Sekunden lang 20 Schaden je Sekunde. Er entsteht aus dem Schwefelkern, den der Basaltkoenig fallen laesst, und 2 Stoecken.\n"
         "Zauberstaebe nutzen sich ab: Jeder Zauber kostet einen Einsatz, ein Balken unter dem Platz zeigt, wie viel noch uebrig ist. Feuer-, Frost- und Blitzstab halten 250 Zauber, der Schwefelstab 400.",
         "The blue bar above the hotbar is your mana: 200 points, 10 points per second come back.\n"
         "Each spell costs 50 mana. Then the wand needs a 1 second pause, a yellow bar under its slot shows it.\n"
         "All wands reach 16 blocks and deal 70 damage, then 10 damage per second for 3 seconds.\n"
         "Fire wand: sets on fire. Frost wand: slows down. Lightning wand: hits instantly and paralyzes.\n"
         "Sulfur wand: shoots the mist orb of the glimmer eye and is twice as strong: 140 damage, then it poisons the target, 20 damage per second for 3 seconds. It is made from the sulfur core dropped by the basalt king and 2 sticks.\n"
         "Wands wear out: each spell uses up one charge, and a bar under the slot shows how much is left. Fire, frost and lightning wands last 250 spells, the sulfur wand 400."},
        {CHEST, 0, -1, "TRUHEN, RUCKSACK, SORTIEREN", "CHESTS, BACKPACK, SORTING",
         "Eine Truhe hat 32 Plaetze. Die Pfeile legen alles hinein oder heraus, der Knopf mit den drei Balken sortiert.\n"
         "Die Phantomtruhe hat ueberall denselben Inhalt.\n"
         "Der Rucksack verdoppelt das Inventar. Er liegt auf einem eigenen Platz, der Knopf daneben oeffnet ihn.\n"
         "Inventar und Rucksack haben ebenfalls einen Sortierknopf. Gegenstaende in der Naehe fliegen von selbst zu dir, wenn Platz ist.\n"
         "In der Truhe legt der Knopf mit dem Pfeil auf den zwei Feldern, rechts neben dem Inventar, alles hinein, was in der Truhe schon liegt: aus dem Inventar und aus dem Rucksack, die Schnellleiste bleibt, wie sie ist.\n"
         "Favoriten: Der Knopf mit dem Stern schaltet den Favoritenmodus ein, dann setzt oder entfernt Antippen eines Inventarplatzes einen Stern. Favorisierte Gegenstaende bleiben beim Einlagern in Truhe oder Rucksack, beim Schnellstapeln und beim Sortieren an ihrem Platz, so behaelt man etwa Spitzhacke und Baubloecke. Der Stern wandert beim Verschieben mit. Beim Tod landen auch Favoriten im Grabstein.",
         "A chest has 32 slots. The arrows move everything in or out, the button with three bars sorts.\n"
         "The phantom chest has the same contents everywhere.\n"
         "The backpack doubles the inventory. It has its own slot, the button next to it opens it.\n"
         "Inventory and backpack have a sort button too. Items nearby fly to you by themselves when there is room.\n"
         "In a chest, the button with the arrow on two squares, to the right of the inventory, moves in everything that the chest already holds: from the inventory and from the backpack, the hotbar stays as it is.\n"
         "Favourites: the button with the star turns on favourite mode, then tapping an inventory slot sets or removes a star. Favourite items stay in place when storing into a chest or the backpack, when quick stacking and when sorting, so you keep your pickaxe and building blocks, for example. The star moves along with the item. When you die, favourites go into the gravestone too."},
        {RECYCLER, 0, -1, "RECYCLER", "RECYCLER",
         "Der Recycler zerlegt Werkzeuge, Schwerter und Ruestung wieder in Rohstoffe. Er braucht Kohle als Brennstoff.\n"
         "Ein Stueck dauert 10 Sekunden.",
         "The recycler takes tools, swords and armor apart into materials again. It needs coal as fuel.\n"
         "One piece takes 10 seconds."},
        {FISHING_ROD, 0, -1, "ANGELN", "FISHING",
         "Mit der Angel auf Wasser tippen wirft sie aus. Nach 5 bis 10 Sekunden beisst etwas an, dann nochmal tippen.\n"
         "Meist ist es ein Fisch, selten Bernstein oder ein goldenes Kreuz.",
         "Tap water with the fishing rod to cast it. After 5 to 10 seconds something bites, then tap again.\n"
         "Usually it is a fish, rarely amber or a golden cross."},
        {BALLOON, 0, -1, "HEISSLUFTBALLON", "HOT-AIR BALLOON",
         "Den Ballon auf den Boden setzen und antippen zum Einsteigen. Waehrend der Fahrt steuert eine Hoehenleiste rechts auf und ab, gelaufen wird wie sonst.\n"
         "Gedrueckt halten baut den Ballon wieder ab.",
         "Place the balloon on the ground and tap it to get in. While riding, a height control on the right moves up and down, steering works like walking.\n"
         "Hold to take the balloon down again."},
        {BALLOON, RAFT_DMG, -1, "FLOSS", "RAFT",
         "Das Floss entsteht an der Werkbank aus 4 Holzstaemmen, 4 Brettern, 2 Stoecken und 1 Stoff, in jeder der sieben Holzarten, Stamm und Bretter derselben Art.\n"
         "Auf offenes Wasser tippen setzt es ab. Antippen zum Aufsteigen, gesteuert wird wie beim Gehen: Das Floss gleitet traege an, dreht seinen Bug in die Fahrtrichtung und plaetschert dabei. An Land und unter Bruecken faehrt es nicht.\n"
         "Der Knopf zum Aussteigen wie beim Ballon oder Antippen des Decks bringt einen ans naechste Ufer. Gedrueckt halten baut das Floss wieder ab.",
         "The raft is made at the crafting table from 4 logs, 4 planks, 2 sticks and 1 cloth, in each of the seven wood types, logs and planks of the same kind.\n"
         "Tap open water to put it down. Tap it to get on. Steering works like walking: the raft glides off slowly, turns its bow into the direction of travel and splashes along. It does not go onto land or under bridges.\n"
         "The get-off button as on the balloon or tapping the deck takes you to the nearest shore. Hold to take the raft down again."},
        {0, 0, TILE_SPIDER_HEAD, "SPINNENHOEHLE", "SPIDER CAVE",
         "Ein einzelner grosser Raum mit gewoelbter Decke tief unter der Erde, jedes Mal anders gross, voller Spinnweben. Gaenge verbinden ihn mit den normalen Hoehlen, aber nie mit einer anderen Spinnen- oder Pilzhoehle.\n"
         "Auf dem erhoehten Nest wartet die Spinnenkoenigin, um sie herum ein paar kleine Spinnen. Beide greifen sofort an und klettern dir die Waende hinterher. Ist die Koenigin besiegt, bleibt ihr Nest leer.\n"
         "Spinnweben bremsen dich und gehen mit allem schnell kaputt. Spinnen lassen Chitin fallen.",
         "A single large domed room deep underground, a different size every time, full of cobwebs. Tunnels connect it to the normal caves, but never to another spider or mushroom cave.\n"
         "The spider queen waits on the raised nest with a few small spiders around her. Both attack at once and climb walls to follow you. Once the queen is defeated, her nest stays empty.\n"
         "Cobwebs slow you down and break quickly with anything. Spiders drop chitin."},
        {0, 0, TILE_MCAP, "PILZHOEHLE", "MUSHROOM CAVE",
         "Ein einzelner grosser, violett leuchtender Raum mit gewoelbter Decke, jedes Mal anders gross: violettes Gras mit hohem Gras, Leuchtpilze, Grosspilze und Ranken an der Decke. In jeder Pilzhoehle liegt ein Teich oder See, in dem Quallen schwimmen. Sie liegt unter der Erde, nie an der Oberflaeche und nie an Lava. Gaenge verbinden sie mit den normalen Hoehlen, aber nie mit einer anderen Pilz- oder Spinnenhoehle.\n"
         "Grosspilze faellt man wie Baeume: Stiel oder Hut abbauen, und der ganze Pilz faellt und laesst ein paar Leuchtpilze fallen. Leuchtpilze geben gegessen 4 Minuten Nachtsicht.",
         "A single large domed room glowing violet, a different size every time: violet grass with tall grass, glowing mushrooms, giant mushrooms and vines on the ceiling. Every mushroom cave holds a pond or lake with jellyfish. It lies underground, never at the surface and never next to lava. Tunnels connect it to the normal caves, but never to another mushroom or spider cave.\n"
         "Giant mushrooms are felled like trees: mine the stem or the cap and the whole mushroom falls and drops a few glowing mushrooms. Eaten, glowing mushrooms give 4 minutes of night vision."},
        {0, 0, -1, "TAENZE", "DANCES",
         "Im Inventar oeffnet der Knopf mit der Figur, die die Arme hochwirft, die Auswahl der Taenze: HAMPELMANN, SCHEIBENWISCHER, ROBOTER, FLATTERHUHN, PROPELLER, WURM, DISCOFINGER und ZAPPELPHILIPP. "
         "Die Kamera faehrt aus der Figur heraus und kreist langsam um sie, mit dem Finger laesst sie sich drehen. Getanzt wird, bis man laeuft, springt, tippt, abbaut oder getroffen wird. In der Hand haelt die Figur dabei nichts.\n"
         "Mit dem Controller startet das Steuerkreuz nach unten den naechsten Tanz der Reihe, noch einmal druecken beendet ihn. Im Mehrspieler sehen die anderen den Tanz.",
         "In the inventory, the button with the figure throwing its arms up opens the list of dances: JUMPING JACK, WINDSCREEN WIPER, ROBOT, FLAPPY CHICKEN, PROPELLER, WORM, DISCO FINGER and FIDGET. "
         "The camera pulls out of the figure and slowly circles it, drag to turn it. The dance goes on until you walk, jump, tap, mine or get hit. The hands of the figure are empty while it dances.\n"
         "With a controller, d-pad down starts the next dance in the row and pressing it again stops. In multiplayer the others see the dance."},
        {0, 0, -2, "EIGENE SKINS", "YOUR OWN SKINS",
         "Im Hauptmenue unter SKINS gibt es acht Plaetze fuer eigene Skins. Ein freier Platz oder BEARBEITEN oeffnet den Editor: Oben waehlt man die Ansicht: vorn, hinten, links, rechts, oben. Dann malt man mit dem Finger direkt auf die Figur.\n"
         "Werkzeuge: Stift, Fuellen fuer eine Flaeche gleicher Farbe im selben Koerperteil, Pipette zum Aufnehmen einer Farbe, Radierer macht Pixel weiss, auch die des Standard-Skins, dazu Rueckgaengig. Linke und rechte Seite malt man getrennt und kann sie verschieden gestalten. Wer beide Seiten gleich haben will, schaltet SPIEGELN ein, dann malt der Stift die andere Seite mit. HELLER und DUNKLER veraendern die gewaehlte Farbe. Plus und Minus links zoomen bis vierfach heran, die Hand darunter verschiebt den Ausschnitt mit dem Finger.\n"
         "FERTIG speichert. BENUTZEN legt den Skin im Spiel an. Zu sehen ist er in der Aussenperspektive und am Arm in der Ich-Sicht.",
         "The main menu has eight slots for your own skins under SKINS. An empty slot or EDIT opens the editor: choose the view at the top: front, back, left, right, top. Then paint directly on the figure with your finger.\n"
         "Tools: pen, fill for an area of one colour on the same body part, picker to take a colour, eraser turning pixels white, including those of the default skin, and undo. Left and right are painted separately and can look different. To make both sides the same, switch MIRROR on and the pen paints the other side too. LIGHTER and DARKER change the chosen colour. Plus and minus on the left zoom in up to four times, the hand below moves the view with your finger.\n"
         "DONE saves. USE puts the skin on in the game. It shows in the third-person view and on the arm in first person."},
        {0, 0, -2, "TASTATUR UND MAUS", "KEYBOARD AND MOUSE",
         "Mit einer Tastatur am Handy oder Tablet, auf einem Chromebook oder in einem Android-Emulator am Rechner laesst sich Delvehollow auch mit Tasten spielen.\n"
         "W, A, S, D: laufen. Pfeiltasten: umsehen, kurz angetippt langsam, gehalten schneller. Leertaste: springen, im Ballon steigen. Umschalttaste: im Ballon sinken. Q halten: abbauen und Tiere im Visier angreifen. F: setzen und benutzen, gehalten wiederholt es sich. E: Inventar auf und zu. 1 bis 8: Platz in der Schnellleiste, Komma und Punkt: einen Platz zurueck oder weiter. R: essen, verbinden oder giessen. X: aufstehen und aus Ballon oder Floss aussteigen. V: Perspektive. T: tanzen, jedes Mal der naechste Tanz, noch einmal druecken hoert auf. M: Karte. O: Einstellungen, das Spiel haelt solange an.\n"
         "Die Maus ist der Finger: ziehen sieht sich um, ein Klick setzt oder benutzt, gedrueckt halten baut ab. Menues, Inventar und Knoepfe bedient man mit der Maus. Wo die Bildschirmtastatur erscheint, etwa beim Namen einer Welt, schreiben die Tasten direkt hinein, die Eingabetaste bestaetigt.",
         "With a keyboard on the phone or tablet, on a Chromebook or in an Android emulator on a computer, Delvehollow can also be played with keys.\n"
         "W, A, S, D: walk. Arrow keys: look around, slowly when tapped, faster when held. Space: jump, rise in the balloon. Shift: sink in the balloon. Hold Q: mine and attack animals in sight. F: place and use, held it repeats. E: open and close the inventory. 1 to 8: hotbar slot, comma and full stop: one slot back or forward. R: eat, bandage or water. X: stand up and get out of the balloon or raft. V: perspective. T: dance, each time the next dance, press again to stop. M: map. O: settings, the game pauses meanwhile.\n"
         "The mouse is the finger: dragging looks around, a click places or uses, holding it down mines. Menus, the inventory and buttons are used with the mouse. Where the on-screen keyboard appears, for instance for the name of a world, the keys type straight into it and Enter confirms."},
        {0, 0, -2, "DELVEHOLLOW AUF DEM MAC", "DELVEHOLLOW ON THE MAC",
         "Delvehollow gibt es auch als Programm fuer den Mac, aus demselben Spiel wie auf dem Handy und mit denselben Welten.\n"
         "Im Spiel gehoert die Maus dem Blick: Bewegen sieht sich um, die linke Maustaste baut ab und greift Tiere im Visier an, die rechte setzt und benutzt, das Mausrad waehlt den Platz in der Schnellleiste. Gelaufen wird mit W, A, S, D, gesprungen mit der Leertaste, E oeffnet das Inventar. Alle weiteren Tasten stehen unter TASTATUR UND MAUS.\n"
         "Esc gibt die Maus frei. Dann ist sie der Finger wie am Handy, die Knoepfe zum Antippen sind wieder da, und ein weiteres Esc geht zurueck ins Menue. Tab faengt die Maus wieder. Im Inventar, auf der Karte und in Menues ist die Maus von selbst frei, dort geht Esc einen Schritt zurueck.\n"
         "Ctrl, Cmd und F schalten das Vollbild ein und aus. Liegt das Fenster nicht vorn, haelt das Spiel an und speichert.\n"
         "Die Spielstaende liegen im Benutzerordner unter Library, Application Support, Delvehollow. Unter EINZELSPIELER lassen sich Welten als Datei exportieren und importieren: So kommt eine Welt vom Handy auf den Mac und wieder zurueck.",
         "Delvehollow also exists as an app for the Mac, built from the same game as on the phone and with the same worlds.\n"
         "In the game the mouse belongs to the view: moving it looks around, the left button mines and attacks animals in sight, the right button places and uses, the wheel picks the hotbar slot. Walk with W, A, S, D, jump with Space, E opens the inventory. All other keys are listed under KEYBOARD AND MOUSE.\n"
         "Esc releases the mouse. It then is the finger as on the phone, the buttons for tapping are back, and another Esc returns to the menu. Tab captures the mouse again. In the inventory, on the map and in menus the mouse is free by itself, there Esc goes one step back.\n"
         "Ctrl, Cmd and F switch full screen on and off. When the window is not in front, the game pauses and saves.\n"
         "The saves are in the user folder under Library, Application Support, Delvehollow. Under SINGLEPLAYER worlds can be exported and imported as files: that is how a world gets from the phone to the Mac and back."},
        {0, 0, -2, "CONTROLLER UND XBOX", "CONTROLLER AND XBOX",
         "Delvehollow laesst sich ganz mit einem Controller spielen: auf dem Handy mit einem gekoppelten Controller, auf der Xbox im Entwicklermodus.\n"
         "Linker Stick: laufen. Rechter Stick: umsehen. A: springen, im Ballon steigen. X: essen, verbinden oder giessen, im Ballon sinken. B: aufstehen und aus Ballon oder Floss aussteigen. Rechter Trigger: abbauen und Tiere im Visier angreifen. Linker Trigger: setzen und benutzen. LB und RB oder das Steuerkreuz links und rechts: Platz in der Schnellleiste, immer genau einen weiter. Steuerkreuz oben: Perspektive. Y: Inventar. Ansicht-Taste: Karte. Menue-Taste: Weltmenue mit Optionen, Statistiken, Erfolgen und Handbuch, das Spiel haelt solange an. Ins Hauptmenue geht es dort ueber VERLASSEN.\n"
         "Im Inventar springt der Stick von Feld zu Feld, auch zu MENU, KARTE und den Knoepfen oben rechts fuer Einstellungen, Handbuch und Perspektive. A nimmt einen Stapel auf oder legt ihn ab, X nimmt den halben Stapel oder legt ein einzelnes Stueck ab, Y verschiebt schnell oder zieht an, B geht zurueck.\n"
         "In Menues wird der gewaehlte Knopf hell hervorgehoben, A drueckt ihn, B geht zurueck. Ein Regler ist als ganze Zeile gewaehlt: links und rechts verstellen ihn, gehalten laeuft er weiter. LB und RB wechseln in den Einstellungen und im Handbuch zwischen den Reitern. In der Weltenliste startet A die Welt, X oeffnet ihre Einstellungen, Y kopiert sie.\n"
         "Auf der Xbox liegen die Spielstaende im Speicher der App auf der Konsole. Das Bild wird auf der Xbox Series X in 4K gezeichnet, auf der Series S in 1440p, die Konsole passt es an den Fernseher an. Fuer die volle Leistung in Dev Home bei Delvehollow den App-Typ auf Spiel stellen. Mehrspieler im Heimnetz funktioniert wie auf dem Handy.",
         "Delvehollow can be played entirely with a controller: on the phone with a paired controller, on the Xbox in developer mode.\n"
         "Left stick: walk. Right stick: look around. A: jump, rise in the balloon. X: eat, bandage or water, sink in the balloon. B: stand up and get out of the balloon or raft. Right trigger: mine and attack animals in sight. Left trigger: place and use. LB and RB or the d-pad left and right: hotbar slot, always exactly one further. D-pad up: perspective. Y: inventory. View button: map. Menu button: world menu with options, statistics, achievements and handbook, the game pauses meanwhile. QUIT there leads to the main menu.\n"
         "In the inventory the stick jumps from slot to slot, also to MENU, MAP and the buttons at the top right for settings, handbook and perspective. A picks up a stack or puts it down, X takes half a stack or puts down a single piece, Y moves quickly or equips, B goes back.\n"
         "In menus the chosen button is highlighted brightly, A presses it, B goes back. A slider is chosen as a whole row: left and right adjust it, held it keeps going. LB and RB switch between the tabs in the settings and in the handbook. In the world list A starts the world, X opens its settings, Y copies it.\n"
         "On the Xbox the saves are kept in the storage of the app on the console. On the Xbox Series X the picture is drawn in 4K, on the Series S in 1440p, the console adapts it to the TV. For full performance set the app type of Delvehollow to game in Dev Home. Multiplayer in the home network works as on the phone."},
        {0, 0, -2, "KARTE UND WEGPUNKTE", "MAP AND WAYPOINTS",
         "Die Karte oeffnet sich im Inventar ueber KARTE. Ziehen verschiebt, zwei Finger oder Plus und Minus zoomen.\n"
         "Der Knopf mit der gelben Raute setzt einen Wegpunkt in der Kartenmitte, danach gibt man einen Namen ein.\n"
         "Antippen eines Wegpunkts: in der Welt an oder aus, umbenennen, Farbe, loeschen. Eingeschaltete Wegpunkte sieht man in der Welt durch Waende, mit Entfernung.",
         "Open the map in the inventory with MAP. Drag to move, two fingers or plus and minus to zoom.\n"
         "The button with the yellow diamond sets a waypoint in the middle of the map, then you type a name.\n"
         "Tap a waypoint: on or off in the world, rename, colour, delete. Waypoints that are on are visible through walls in the world, with distance."},
        {VOLTARITE, 0, -1, "FLIEGENDE INSELN", "FLOATING ISLANDS",
         "Hoch am Himmel schweben Inseln. Dort leben Goldadler, und nur dort gibt es Voltariterz.\n"
         "Mit der vollen Voltaritruestung kann man gleiten: in der Luft die Sprungtaste halten. Die Blitzkette gibt einen Doppelsprung.\n"
         "Hinauf kommt man mit dem Heissluftballon oder indem man hochbaut.",
         "Islands float high in the sky. Golden eagles live there, and only there is voltarite ore.\n"
         "With full voltarite armor you can glide: hold jump in the air. The lightning necklace gives a double jump.\n"
         "You get up there with the hot-air balloon or by building up."},
        {0, 0, TILE_WATER, "WASSER UND LAVA", "WATER AND LAVA",
         "Wasser und Lava fliessen: sie fallen nach unten und breiten sich auf festem Grund bis zu 3 Bloecke weit aus. Ohne Nachschub weichen sie zurueck. Fliessendes Wasser sieht man stroemen: an Wasserfaellen rinnt es nach unten, auf dem Boden in Richtung des Gefaelles. Auch stehendes Wasser lebt: Hellere und dunklere Stellen ziehen langsam ueber die Oberflaeche, im Licht blitzen kleine Funken auf. Schaust du flach darueber, spiegelt sich mehr Himmel, von oben siehst du tiefer hinein.\n"
         "Meere, Seen und Quellen liegen schon beim Entstehen der Welt ruhig: Wasser fliesst erst, wenn du in seiner Naehe etwas veraenderst.\n"
         "Treffen Wasser und Lava aufeinander, entsteht Stein.\n"
         "Lava verbrennt, Gegenstaende darin sind verloren. Wer mit dem Kopf in Lava steckt, sieht kaum zwei Bloecke weit.\n"
         "Tief unten liegen sehr viele Lavaseen, jeder in einer eigenen Halle, die mit dem See waechst: meist kleine und mittelgrosse, ab und zu ein riesiger See mit ueber 30 Bloecken Durchmesser und einer Halle bis zu 17 Bloecke hoch. Ueber der Lava steigen Funken auf. Die Lava reicht hoechstens bis Hoehe 6 und ist drei bis vier Bloecke tief. Pilzhoehlen beruehren nie Lava.",
         "Water and lava flow: they fall down and spread up to 3 blocks on solid ground. Without supply they draw back. Flowing water visibly streams: down waterfalls and downhill along the ground. Still water is alive too: lighter and darker patches drift slowly across the surface, small sparkles flash in the light. Looking across it at a low angle reflects more sky, from above you see deeper into it.\n"
         "Seas, lakes and springs are already at rest when the world is created: water only flows once you change something near it.\n"
         "Where water and lava meet, stone appears.\n"
         "Lava burns, items in it are lost. With your head in lava you can barely see two blocks.\n"
         "Deep down there are a great many lava lakes, each in its own hall that grows with the lake: mostly small and medium ones, now and then a huge lake more than 30 blocks across under a hall up to 17 blocks high. Sparks rise above the lava. The lava reaches at most height 6 and is three to four blocks deep. Mushroom caves never touch lava."},
        {AZURE_GRASS, 0, -1, "BIOME UND EDELSTEINE", "BIOMES AND GEMS",
         "Biome: Wald, Sonnenheide, Wueste, Rubinwald, Azurwald, Rosthain, Winterwald, Berge und in neuen Welten der Ozean. Der Ozean ist weit und tief, mit Sandgrund, und nimmt doppelt so viel Flaeche ein wie jedes andere Biom, dort lebt der Orca. In neuen Welten liegen auf seinem Grund ab und zu versunkene Ruinen, siehe dort. Vom Strand faellt sein Grund in Stufen ab, unter Wasser sieht man etwa 60 Bloecke weit. In neuen Welten steigt das Land an seinen Kuesten sanft an, mit breiten Straenden, und Berge laufen vor dem Meer aus statt mit senkrechten Waenden darin zu stehen. Wo ein Fluss durch die Berge fliesst, liegt in neuen Welten ein breites Tal mit sanften Haengen. In neuen Welten haben die Waelder kleine Lichtungen. Im Rosthain sind Gras und Laub orange-braun, die Baeume aus Rostholz, dort lebt der Fuchs. In Wueste und Winterwald fuehren zusaetzliche Hoehleneingaenge in die Tiefe: flach gewundene Gaenge, trichterfoermige Senken oder schmale hohe Spalten.\n"
         "Tief im Gestein, unter etwa Hoehe 16, liegt je Biom ein Edelstein: Diamant unter Wald, Sonnenheide und Ozean, Glasit unter der Wueste, Feueropal unter dem Rosthain, Frostium unter dem Winterwald, Rubin unter dem Rubinwald, Azurit unter dem Azurwald. Dafuer reicht eine Eisenspitzhacke.\n"
         "Voltarit gibt es nur auf den fliegenden Inseln.\n"
         "In neuen Welten gibt es etwa ein Drittel weniger Hoehlengaenge tief unter der Erde, dafuer brechen mehr Gaenge nahe der Oberflaeche ins Freie: Ein Hoehleneingang ist meist nur ein paar Dutzend Bloecke entfernt.",
         "Biomes: forest, sunheath, desert, ruby forest, azure forest, rustwood, winter forest, mountains and, in new worlds, the ocean. The ocean is wide and deep with a sandy floor and covers twice as much area as any other biome, and the orca lives there. In new worlds sunken ruins lie on its floor now and then, see there. From the beach its floor drops in steps, and under water you can see about 60 blocks. In new worlds the land rises gently at its coasts, with wide beaches, and mountains end before the sea instead of standing in it with sheer walls. Where a river runs through the mountains, new worlds have a wide valley with gentle slopes. In new worlds the forests have small clearings. In the rustwood grass and leaves are orange-brown and the trees are rustwood, and the fox lives there. In desert and winter forest extra cave entrances lead into the depths: gently winding passages, funnel-shaped sinkholes or narrow tall clefts.\n"
         "Deep in the rock, below about height 16, each biome has a gem: diamond under forest, sunheath and ocean, glasit under the desert, fire opal under the rustwood, frostium under the winter forest, ruby under the ruby forest, azurite under the azure forest. An iron pickaxe is enough for them.\n"
         "Voltarite only exists on the floating islands.\n"
         "In new worlds there are about a third fewer cave passages deep underground, but more passages break out near the surface: a cave entrance is usually only a few dozen blocks away."},
        // ab 1.69
        {FURNITURE, 48, -1, "MOEBEL UND SAEGETISCH", "FURNITURE AND SAW TABLE",
         "Den Saegetisch stellt man an der Werkbank her: oben 3 Eisenbarren, darunter 6 Bretter, jede Holzart, auch gemischt.\n"
         "Antippen oeffnet ihn. Links stehen alle Moebel in allen sieben Holzarten, auch Rostholz, rechts nur die Kosten. Der Haken stellt das Moebel her.\n"
         "Kosten: Stuhl 3 Bretter + 2 Stoecke, Hocker 2 Bretter + 2 Stoecke, Tisch 3 Bretter + 4 Stoecke, Kommode 6 Bretter, "
         "Bank 4 Bretter + 2 Stoecke, Couch 4 Bretter + 3 Stoff. Die Bretter muessen von der Holzart des Moebels sein.\n"
         "Moebel schauen beim Setzen zum Spieler. Kommode, Bank und Couch sind zwei Bloecke breit.\n"
         "Auf Tisch und Kommode kann man Fackeln und Phantomfackeln stellen.",
         "The saw table is made at the crafting table: 3 iron ingots on top, 6 planks below, any wood, also mixed.\n"
         "Tap it to open it. On the left are all pieces of furniture in all seven woods, rustwood included, on the right only the cost. The tick makes it.\n"
         "Cost: chair 3 planks + 2 sticks, stool 2 planks + 2 sticks, table 3 planks + 4 sticks, dresser 6 planks, "
         "bench 4 planks + 2 sticks, couch 4 planks + 3 cloth. The planks must be of the same wood as the furniture.\n"
         "Furniture faces the player when placed. Dresser, bench and couch are two blocks wide.\n"
         "Torches and phantom torches can stand on tables and dressers."},
        {FURNITURE, 32, -1, "SITZEN", "SITTING",
         "Stuhl, Hocker, Bank oder Couch antippen: man setzt sich und schaut nach vorn.\n"
         "Bank und Couch haben zwei Plaetze, links und rechts: jede Haelfte antippen.\n"
         "Aufstehen mit dem Knopf ueber dem Sprung-Knopf, wie beim Aussteigen aus dem Ballon. Am Controller: A.",
         "Tap a chair, stool, bench or couch: you sit down and look ahead.\n"
         "Bench and couch have two seats, left and right: tap either half.\n"
         "Stand up with the button above the jump button, like leaving the balloon. On a controller: A."},
        {OIL_BUCKET, 0, -1, "EIMER UND ERDOEL", "BUCKETS AND CRUDE OIL",
         "Eimer aus 5 Eisenbarren in U-Form. Ein leerer Eimer nimmt eine Quelle aus Wasser, Lava oder Erdoel auf, ein voller giesst sie wieder aus.\n"
         "Erdoel fliesst wie Wasser, ist aber schwarz. Man schwimmt langsamer darin und bekommt keine Luft, auch nicht mit Azuritruestung.\n"
         "Ein Erdoeleimer im Ofen brennt 1280 Sekunden, genug fuer 128 Stueck. Danach liegt der leere Eimer im Brennstoffplatz und kann wieder benutzt werden.",
         "A bucket is made from 5 iron ingots in a U shape. An empty bucket picks up a source of water, lava or crude oil, a full one pours it out again.\n"
         "Crude oil flows like water but is black. You swim slower in it and cannot breathe, not even with azurite armor.\n"
         "An oil bucket in the furnace burns for 1280 seconds, enough for 128 pieces. Afterwards the empty bucket stays in the fuel slot and can be used again."},
        {WATER_BUCKET, 0, -1, "UNTERIRDISCHE SEEN", "UNDERGROUND LAKES",
         "Tief unter der Erde liegen Seen mit 10 bis 20 Bloecken Durchmesser und bis zu 3 Bloecken Tiefe, darueber eine flache Hoehle.\n"
         "Dort leben Quallen.\n"
         "Seltener findet man kleine Erdoelteiche, nur ein paar Bloecke gross.",
         "Deep underground there are lakes 10 to 20 blocks wide and up to 3 blocks deep, with a flat cave above.\n"
         "Jellyfish live there.\n"
         "More rarely you find small crude oil ponds, only a few blocks wide."},
        // ab 1.70
        {CHEST, 0, -1, "UNTERIRDISCHE RAEUME", "UNDERGROUND ROOMS",
         "Selten, etwa so selten wie die fliegenden Inseln, liegen tief unter der Erde kleine Raeume. Sie sind ganz in den Fels gebaut und versperren keine Hoehle, ein kurzer Gang fuehrt aus einer Hoehle hinein.\n"
         "Waende und Decke sind aus einer Ziegelart, der Boden aus einer Holzart und alle Moebel aus einer anderen. An den Waenden stehen ein Tisch mit Fackel und Stuehlen, "
         "eine Werkbank, ein Ofen und eine Truhe, manchmal auch Kommode, Bank oder Couch.\n"
         "Die Truhe enthaelt 1 bis 3 Diamanten, 5 bis 10 Eisenbarren, 3 bis 5 Goldbarren, 5 bis 15 Kohle, bis zu 5 Stoff und 1 bis 3 Chitinverbaende, "
         "mit je 10 Prozent eine Kette mit Bonus und einen Feuer-, Frost- oder Blitzkern.\n"
         "Die Truhe ist verschlossen, bis man sie zum ersten Mal mit einem Silberschluessel oeffnet, siehe VERSCHLOSSENE TRUHEN. Danach bleibt sie offen und ist eine ganz normale Truhe. Verschlossen laesst sie sich auch nicht abbauen.",
         "Rarely, about as rare as the floating islands, there are small rooms deep underground. They are built entirely into the rock and never block a cave, and a short passage leads in from a cave.\n"
         "Walls and ceiling are made of one kind of brick, the floor of one kind of wood and all furniture of another. Along the walls stand a table with a torch and chairs, "
         "a crafting table, a furnace and a chest, sometimes also a dresser, bench or couch.\n"
         "The chest holds 1 to 3 diamonds, 5 to 10 iron ingots, 3 to 5 gold ingots, 5 to 15 coal, up to 5 cloth and 1 to 3 chitin bandages, "
         "and with 10 percent each a bonus necklace and a fire, frost or lightning core.\n"
         "The chest is locked until you open it for the first time with a silver key, see LOCKED CHESTS. After that it stays open and is a normal chest. While locked it cannot be mined either."},
        {GLASS, 0, -1, "WELT-EINSTELLUNGEN ZUM TESTEN", "WORLD SETTINGS FOR TESTING",
         "Einstellungen je Welt, unter EINZELSPIELER beim Zahnrad.\n"
         "NOCLIP: keine Schwerkraft, man fliegt durch alle Bloecke. Der Joystick bewegt in Blickrichtung, die Hoehensteuerung wie im Ballon hebt und senkt. "
         "Kein Fallschaden, kein Ertrinken.\n"
         "X-RAY: Gras, Erde, alle Gesteine und alles andere werden durchsichtig. Sichtbar bleiben die Erze und die unterirdischen Raeume: "
         "Ziegel, Bretter, Moebel, Werkbank, Ofen, Truhen und Fackeln.\n"
         "TAG/NACHT: normaler Wechsel, immer Tag oder immer Nacht. Zurueck auf NORMAL laeuft die Zeit von dort einfach weiter.\n"
         "WETTER: normal, also ab und zu, immer an oder immer aus. Siehe Grundlagen: Wetter.\n"
         "Unter EINZELSPIELER gibt es zehn Weltplaetze in zwei Spalten, links 1 bis 5, rechts 6 bis 10. Jede Welt ist ein Knopf mit ihrer Nummer, dem Namen und darunter, wann sie zuletzt gespielt wurde und wie lange insgesamt. "
         "Umbenannt wird eine Welt in ihren Einstellungen beim Zahnrad. Der Knopf mit den zwei Blaettern kopiert sie in den ersten freien Platz, mit KOPIE hinter dem Namen. "
         "Geloescht wird eine Welt ebenfalls in ihren Einstellungen: Unten stehen EXPORTIEREN, LOESCHEN und SPEICHERN, auf der Xbox nur LOESCHEN und SPEICHERN, und vor dem Loeschen fragt das Spiel noch einmal nach.",
         "Settings per world, under SINGLEPLAYER at the gear.\n"
         "NOCLIP: no gravity, you fly through all blocks. The joystick moves in your view direction, the height control like in the balloon goes up and down. "
         "No fall damage, no drowning.\n"
         "X-RAY: grass, dirt, all rocks and everything else become see-through. The ores and the underground rooms stay visible: "
         "bricks, planks, furniture, crafting table, furnace, chests and torches.\n"
         "DAY/NIGHT: normal cycle, always day or always night. Back on NORMAL the time simply goes on from there.\n"
         "WEATHER: normal, that is now and then, always on or always off. See basics: weather.\n"
         "Under SINGLEPLAYER there are ten world slots in two columns, 1 to 5 on the left, 6 to 10 on the right. Every world is a button with its number, the name and below it when it was last played and for how long in total. "
         "A world is renamed in its settings at the gear. The button with the two sheets copies it into the first free slot, with COPY after the name. "
         "A world is also deleted in its settings: at the bottom are EXPORT, DELETE and SAVE, on the Xbox only DELETE and SAVE, and the game asks once more before deleting."},
        {SNOWBALL, 0, -1, "WETTER", "WEATHER",
         "Ab und zu zieht Wetter auf, jedes Biom hat sein eigenes: Regen in Wald, Sonnenheide, Rubinwald, Azurwald und Rosthain, Schneefall im Winterwald "
         "und Sandstuerme in der Wueste. Ein Wetter dauert einige Minuten und zieht langsam auf und wieder ab.\n"
         "Der Himmel wird grauer, die Sicht kuerzer, im Sandsturm sieht man nur etwa 45 Bloecke weit. Sandstuerme gibt es nur tagsueber. Unter Daechern, Baeumen und in Hoehlen bleibt es trocken. Unter Wasser sieht und hoert man vom Wetter nichts, die Tropfen enden an der Wasseroberflaeche, und beim Auftauchen ist das Wetter sofort wieder da.\n"
         "Regen und Sandsturm hoert man, Schnee faellt lautlos. Die Lautstaerke regelt der Regler WETTER in den Optionen unter SOUND.\n"
         "Tropfen und Flocken haengen fest in der Welt: Springt man, bleiben sie an ihrem Platz, und der Sand weht immer knapp ueber dem Boden.\n"
         "Das Wetter wird mit der Welt gespeichert: Regnet es beim Verlassen, regnet es beim naechsten Mal weiter.\n"
         "In den Welt-Einstellungen: WETTER normal, immer an oder immer aus.",
         "Now and then the weather changes, and every biome has its own: rain in forest, sunheath, ruby forest, azure forest and rustwood, snowfall in the winter forest "
         "and sandstorms in the desert. Weather lasts a few minutes and slowly comes and goes.\n"
         "The sky turns greyer and you see less far, in a sandstorm about 45 blocks. Sandstorms only happen during the day. Under roofs, trees and in caves it stays dry. Under water you neither see nor hear the weather, the drops end at the water surface, and when you come up the weather is back at once.\n"
         "You hear rain and sandstorms, snow and ash fall silently. The volume is set by the WEATHER slider in the options under SOUND.\n"
         "Drops and flakes hang fixed in the world: when you jump they stay where they are, and the sand always blows just above the ground.\n"
         "The weather is saved with the world: if it rains when you leave, it keeps raining next time.\n"
         "In the world settings: WEATHER normal, always on or always off."},
        {TORCH, 0, -1, "GRAFIK UND LEISTUNG", "GRAPHICS AND PERFORMANCE",
         "Lava, Erzadern, der Leuchtpilz, die Punkte der Grosspilze und die Augen der Gegner leuchten im Dunkeln, ohne Licht auszusenden.\n"
         "In Hoehlen geht der Nebel ins Dunkle statt in die Himmelsfarbe. Unter Wasser sieht man nur ein paar Bloecke weit. Tiefes Wasser ist dunkler und dichter als seichtes.\n"
         "Tiere, Gegner und Gegenstaende werfen einen weichen runden Schatten, besiegte Tiere kippen um und verblassen.\n"
         "RENDERQUALITAET in den Optionen unter GRAFIK: 100 zeichnet die Welt in voller Aufloesung, kleinere Werte bis 50 zeichnen sie mit so viel Prozent der Aufloesung und vergroessern sie dann auf den ganzen Bildschirm. Das spart auf hochaufloesenden Handys viel Leistung, die Bedienelemente bleiben scharf.\n"
         "GAMMA unter GRAFIK veraendert die Mitteltoene des ganzen Bildes: ueber 100 heller, unter 100 dunkler und kraeftiger. Ganz Schwarz und ganz Weiss bleiben, wie sie sind. Die HELLIGKEIT dagegen hebt nur das Licht in der Welt an, vor allem in dunklen Ecken und Hoehlen. Am Fernseher hilft oft ein Gamma etwas ueber 100.\n"
         "Die Wolken sind halbdurchsichtige, 4 Bloecke hohe Kaesten an der obersten Baugrenze und ziehen langsam mit dem Wind.\n"
         "Farbe und Nebel: Der Nebel nimmt die Farbe des Himmels in Blickrichtung an, so gluehen ferne Berge Richtung Sonnenuntergang orange. Mit KONTRAST unter GRAFIK auf HOCH, der Vorgabe, kommen dazu etwas mehr Kontrast, eine leichte goldene Toenung am Morgen und Abend, eine kuehle in der Nacht und ein sanft dunklerer Bildrand. Auf NORMAL bleiben die Farben ohne diese Abstimmung, das spart auch etwas Leistung.\n"
         "Ecken-Schatten: In Ecken und an Kanten wird es weich dunkler, gleichmaessig ueber die ganze Flaeche verlaufend. Laub, Stufen, Treppen, Moebel und Zaeune werfen halb so starke Schatten. Moebel, Zaeune und Stufen sind unten am Boden dunkler, Gras und Pflanzen am Fuss. Auch die ferne Landschaft hat dunklere Talboeden und Felsfuesse.\n"
         "Deine Bewegung, die der Tiere und die von Gegenstaenden wird in festen kleinen Teilschritten berechnet. So bleibt alles gleich schnell, auch wenn das Handy kurz weniger Bilder schafft, und nichts faellt durch den Boden.\n"
         "Der LEISTUNGSMODUS unter GRAFIK hat drei Stufen. MITTEL spart: weniger Partikel und Tiere der Umgebung, keine Wolken und keine Schatten, einfachere Baumkronen ohne Flaechen zwischen den Laubbloecken, keine Farbabstimmung und kein dunkler Bildrand. HOCH zeichnet dazu alles Laub ohne Loecher: Die Luecken zwischen den Blaettern sind mit einem dunklen Ton der Blattfarbe gefuellt, die Blattstruktur bleibt sichtbar. Das entlastet den Grafikchip in Waeldern spuerbar.\n"
         "FPS-LIMIT unter GRAFIK: Vorgabe sind 60 Bilder pro Sekunde, das schont Akku und Waerme. Wer ein Handy mit 120-Hz-Bildschirm hat, kann bis 120 hochstellen. Bei offenem Inventar, Truhe, Werkbank, Karte und in den Menues zeichnet das Spiel hoechstens 30 Bilder pro Sekunde.\n"
         "Gezeichnet wird je Chunk aus einem einzigen Puffer: Nebeneinanderliegende sichtbare Hoehenabschnitte gehen in einem Zug, das spart viel Rechenzeit. Neue Chunks werden ganz im Hintergrund vorbereitet, mit niedrigerer Prioritaet als das Zeichnen, und je Bild kommen hoechstens zwei dazu, damit die Bildrate beim Laufen ruhig bleibt. Tiere hinter Fels, etwa in Hoehlen, werden gar nicht erst gebaut, und weit entfernte ruhige Tiere und Jaeger, die noch nichts bemerkt haben, rechnen nur jeden zweiten bis achten Spieltakt. Dasselbe gilt fuer Mitspieler, liegende Gegenstaende, Ballons, Floesse, umkippende Tiere und die runden Schatten: Was ganz hinter Gelaende liegt, wird weggelassen. Die Flaechen jedes Chunks sind ausserdem nach ihrer Richtung sortiert. Steht die Kamera ganz auf einer Seite eines Chunks, kann keine Wand auf der anderen Seite zu ihr zeigen, und diese Waende gehen gar nicht erst an den Grafikchip. Das spart meist ein Fuenftel bis ein Viertel der Dreiecke, ohne dass sich das Bild aendert.\n"
         "SCHATTEN: Mit RAYTRACING AN oder ULTRA werfen Baeume, Berge, Haeuser und schwebende Inseln je nach Sonnenstand Schatten, morgens und abends lange, mittags kurze. Nachts wirft der Mond schwaechere Schatten. Waende, die von der Sonne weg zeigen, liegen ebenfalls im Schatten. Die Schatten haben die eckige Form der Bloecke, auch duenne Saeulen und Zaunpfosten werfen durchgehende Schatten. Die Raender sind weich und werden mit der Entfernung zum Schattenwerfer breiter, Laub laesst etwas Licht durch. Unter dichten Baumkronen und Ueberhaengen ist das Licht gedaempft und etwas kuehler, so wirkt ein Wald auch wie ein Wald, mit hellen Flecken, wo die Sonne durch Luecken faellt. Schatten gibt es bis etwa 120 Bloecke um dich, danach blenden sie weich aus. Unter Wasser sind sie schwaecher, im Schwefelbruch gibt es keine. Fackeln und Lampen leuchten unveraendert. Ohne RAYTRACING gibt es keine Schatten.\n"
         "RAYTRACING unter GRAFIK, standardmaessig aus, mit den Stufen AN und ULTRA: Das Spiel verfolgt fuer jedes Pixel in deiner Naehe einen Lichtstrahl durch die echten Bloecke. Die Schatten kennen damit jeden einzelnen Block: Licht faellt durch Hoehleneingaenge, Fenster und Luecken im Laub, unter Bruecken und Ueberhaengen liegt der Schatten an der richtigen Stelle, und Raeume unter anderen Raeumen bleiben dunkel. Stehendes Wasser spiegelt die Landschaft mit ihren Texturen, den Himmel, die Sonne und den Mond. Flach gesehen spiegelt es stark, von oben kaum. Auch die ferne Landschaft spiegelt sich, bis etwa 240 Bloecke weit: Ein Gebirge hinter einem See liegt schon von Weitem im Wasser. Auch Fackeln, Lampen und andere Lichtquellen und das Licht in deiner Hand werfen Schatten: Saeulen, Waende und Staemme stehen dunkel gegen das Licht. Raytracing wirkt bis etwa 90 Bloecke um dich, weiter draussen kommen die Schatten aus dem Schattenbild. Auf der Stufe AN erscheinen Tiere, Gegenstaende und Mitspieler nicht in den Spiegelungen. Raytracing braucht einen schnellen Grafikchip. Wird das Bild ruckelig, hilft eine kleinere RENDERQUALITAET, sonst lieber ausschalten. Im Schwefelbruch hat es keine Wirkung.\n"
         "RAYTRACING: ULTRA, der Schalter geht von AUS ueber AN zu ULTRA: Die Strahlen sehen alles, was in der Welt steht. Pflanzen, Zaeune, Treppen, Stufen, Tueren, Leitern, Moebel, Tiere, Mitspieler, Ballons, Floesse und du selbst werfen Schatten in ihrer echten Form und erscheinen in den Spiegelungen, dazu die Wolken. Durch Laub faellt das Licht in Flecken, und die Wolken ziehen als Schatten ueber das Land. Wasser ist durchsichtig: Du siehst den Grund, mit der Tiefe wird es dunkler und blauer, und am Grund flacher Gewaesser wandern Lichtmuster. Licht faellt von beschienenen Flaechen zurueck und hellt auf, was daneben im Schatten liegt, Lava leuchtet in ihre Umgebung. Wo Licht und Schatten sich abwechseln, im Wald, am Hoehleneingang oder unter einem Loch im Dach, stehen Lichtstrahlen in der Luft. Kunststoff und Marmor spiegeln, bei Regen auch der nasse Boden. Die Schatten sind kraeftiger als auf der Stufe AN, und Tiere und Figuren werden im Schatten dunkler. Gegenstaende am Boden und Teilchen erscheinen weiterhin nicht in den Spiegelungen. ULTRA braucht mehr Rechenleistung als AN. Kann ein Geraet die Stufe nicht, bleibt es von selbst bei AN.\n"
         "WELLEN unter GRAFIK, standardmaessig aus: Springst du ins Wasser, schwimmst du, faellt etwas hinein oder regnet es, laufen Ringe ueber die Oberflaeche. Sie ueberlagern sich, werden von Ufern zurueckgeworfen und klingen nach einigen Sekunden ab. Mit RAYTRACING schwankt die Spiegelung mit. Die Wellen sind gezeichnet, das Wasser selbst bleibt, wo es ist.\n"
         "WOLKEN unter GRAFIK, REALISTISCH oder NORMAL, standardmaessig NORMAL. Mit REALISTISCH: Statt flacher Kaesten ziehen weiche, bauschige Wolken ueber den Himmel, unten flach und oben rund. Sonne und Mond beleuchten sie: Die Oberseiten sind hell, die Unterseiten grauer, und morgens und abends faerben sie sich. Sie stehen an denselben Stellen wie die Kaesten, also auch dort, wo mit RAYTRACING: ULTRA ihre Schatten ueber das Land ziehen, und reichen viel weiter in die Ferne. Bei Regen und Schneefall zieht es zu. Mit NORMAL gibt es die einfachen flachen Wolken, das spart etwas Leistung.\n"
         "Die LEISTUNGSANZEIGE unter ALLGEMEIN zeigt oben links in einer kleinen Zeile drei Werte mit Ampelpunkt: Bilder pro Sekunde, die Handy-Auslastung und wie viel vom Arbeitsspeicher des Handys das Spiel belegt. Gruen heisst alles gut, gelb am Limit, rot zu viel. Die Handy-Auslastung sagt, wie viel der Zeit fuer jedes Bild das Spiel braucht: Bei 100 Prozent kommt das Handy nicht mehr hinterher. Antippen klappt die Anzeige auf, mit Erklaerung und einem Tipp, wenn es eng wird oder das Handy warm wird. Am meisten hilft dann eine kleinere Sichtweite. Die unterste Zeile der aufgeklappten Anzeige teilt die Rechenzeit je Bild in Millisekunden auf, in Spiel, Laden, LOD und Zeichnen, und nennt das laengste Bild als Spitze. So sieht man, woher ein Ruckler kommt. Darunter steht, wie lange der Grafikchip fuer ein Bild braucht. Dahinter heisst GRAFIKCHIP BREMST, dass der Grafikchip langsamer ist als der Rest: Dann hilft eine kleinere Renderqualitaet oder der Leistungsmodus. PROZESSOR BREMST heisst, dass das Spiel selbst laenger rechnet: Dann hilft eher eine kleinere Sichtweite. Manche Handys koennen das nicht messen, dort steht NICHT MESSBAR.\n"
         "Geladen werden die Chunks in einem Kreis um dich, die Sichtweite ist sein Radius. Was weiter weg liegt, wird wieder freigegeben. Auch Chunks, die du veraendert hast, werden ausgelagert, sobald du weit genug weg bist: Ihr Inhalt wird platzsparend aufbewahrt und beim Zurueckkommen wieder eingesetzt, genau wie gebaut. Beim Oeffnen einer Welt werden sie ebenso erst geladen, wenn du in ihre Naehe kommst, deshalb oeffnet sich auch eine weit erkundete Welt schnell.\n"
         "LOD unter GRAFIK, standardmaessig an, zeigt die ferne Landschaft vereinfacht: Bis 8 Chunks um dich, auf der Xbox bis 12, bleibt alles echt. Wer am Rand hin und her geht, sieht keinen staendigen Wechsel: Echtes Gelaende bleibt, bis es einen ganzen Chunk weiter draussen liegt. Dahinter wird es in kleinen Schritten groeber: bis 12 Chunks Bloecke in voller Groesse, aber einfarbig, bis 20 Chunks je 2 mal 2 Bloecke, bis 32 Chunks je 4 mal 4. Hoehe und Farbe sind das Mittel der Bloecke, die sie ersetzen. Waende zeigen ihre Schichten wie im echten Gelaende, oben Gras, darunter Erde und Stein. Baeume bleiben Baeume: Die Kronen schweben ueber dem Boden, in der Naehe mit Stamm. Schwebende Inseln haben ihre Wiese, den Erdrand, die Steinunterseite und ihre Baeume. Ein leichtes Hell-Dunkel je Block laesst die Ferne nicht glatt wirken. Jeder Wechsel wird weich ueberblendet. Das gilt auch im Schwefelbruch: Dort zeigt die Ferne die Felsnadeln, Salzraender und die schwach leuchtenden Sudseen. Das spart viel Leistung und Speicher, gerade bei grosser Sichtweite. Chunks, die das LOD schon erzeugt hat, werden beim Naeherkommen nur noch ausgepackt statt ein zweites Mal erzeugt, und echte Chunks haben beim Nachladen immer Vorrang.",
         "Lava, ore veins, the glowing mushroom, the spots of giant mushrooms and the eyes of enemies glow in the dark without giving off light.\n"
         "In caves the fog fades into darkness instead of the sky colour. Under water you only see a few blocks far. Deep water is darker and denser than shallow water.\n"
         "Animals, enemies and items cast a soft round shadow, defeated animals topple over and fade.\n"
         "RENDER QUALITY in the options under GRAPHICS: 100 draws the world at full resolution, lower values down to 50 draw it at that percentage of the resolution and then enlarge it to the whole screen. This saves a lot of power on high-resolution phones while the controls stay sharp.\n"
         "GAMMA under GRAPHICS changes the mid tones of the whole picture: above 100 brighter, below 100 darker and richer. Full black and full white stay as they are. BRIGHTNESS on the other hand only raises the light in the world, mostly in dark corners and caves. On a TV a gamma a little above 100 often helps.\n"
         "The clouds are half transparent boxes 4 blocks high at the top build limit and drift slowly with the wind.\n"
         "Colour and fog: the fog takes on the sky colour in the direction you look, so distant mountains towards the sunset glow orange. With CONTRAST under GRAPHICS set to HIGH, the default, you also get a bit more contrast, a slight golden tint in the morning and evening, a cool one at night and a softly darker image edge. On NORMAL the colours stay without this grading, which also saves some power.\n"
         "Corner shadows: corners and edges get softly darker, blending evenly across the whole face. Leaves, slabs, stairs, furniture and fences cast half as strong shadows. Furniture, fences and slabs are darker at the bottom near the ground, grass and plants at their base. The distant landscape also has darker valley floors and cliff bases.\n"
         "Your movement, that of animals and that of items is calculated in small fixed steps. Everything keeps the same speed even when the phone briefly manages fewer frames, and nothing falls through the ground.\n"
         "PERFORMANCE MODE under GRAPHICS has three levels. MEDIUM saves: fewer particles and less wildlife, no clouds and no shadows, simpler tree tops without faces between leaf blocks, no colour adjustment and no darker image edge. HIGH also draws all leaves without holes: the gaps between the leaves are filled with a dark shade of the leaf colour, the leaf structure stays visible. This noticeably relieves the graphics chip in forests.\n"
         "FPS LIMIT under GRAPHICS: the default is 60 frames per second, which spares battery and heat. With a 120 Hz phone screen you can raise it up to 120. With the inventory, a chest, the crafting table, the map or a menu open, the game draws at most 30 frames per second.\n"
         "Each chunk is drawn from a single buffer: neighbouring visible height sections go in one go, which saves a lot of processing time. New chunks are prepared entirely in the background, at a lower priority than drawing, and at most two are added per frame so the frame rate stays steady while walking. Animals behind rock, for example in caves, are not built at all, and distant calm animals and hunters that have not noticed anything yet only calculate every second to eighth game tick. The same goes for other players, items on the ground, balloons, rafts, toppling animals and the round shadows: whatever lies completely behind terrain is left out. The faces of every chunk are also sorted by their direction. If the camera is entirely on one side of a chunk, no wall on the other side can face it, and those walls are never sent to the graphics chip. This usually saves a fifth to a quarter of the triangles without changing the picture.\n"
         "SHADOWS: With RAY TRACING ON or ULTRA trees, mountains, houses and floating islands cast shadows depending on the position of the sun, long ones in the morning and evening, short ones at noon. At night the moon casts weaker shadows. Walls facing away from the sun are in shadow as well. Shadows have the square shape of the blocks, even thin pillars and fence posts cast continuous shadows. The edges are soft and get wider the farther the shadow caster is, leaves let some light through. Under dense tree crowns and overhangs the light is dimmed and a little cooler, so a forest actually feels like a forest, with bright spots where the sun falls through gaps. Shadows reach about 120 blocks around you, then fade out softly. Under water they are weaker, in the Sulfur Rift there are none. Torches and lamps shine as before. Without RAY TRACING there are no shadows.\n"
         "RAY TRACING under GRAPHICS, off by default, with the levels ON and ULTRA: for every pixel near you the game follows a ray of light through the actual blocks. Shadows then know every single block: light falls through cave entrances, windows and gaps in the leaves, the shadow under bridges and overhangs is in the right place, and rooms below other rooms stay dark. Still water reflects the landscape with its textures, the sky, the sun and the moon. Seen at a flat angle it reflects strongly, from above hardly at all. The distant landscape is reflected too, up to about 240 blocks away: a mountain range behind a lake lies in the water from afar. Torches, lamps and other light sources and the light in your hand cast shadows too: pillars, walls and trunks stand dark against the light. Ray tracing works up to about 90 blocks around you, farther out the shadows come from the shadow map. On the ON level animals, items and other players do not appear in the reflections. Ray tracing needs a fast graphics chip. If the picture stutters, a lower RENDER QUALITY helps, otherwise better switch it off. It has no effect in the Sulfur Rift.\n"
         "RAY TRACING: ULTRA, the switch goes from OFF through ON to ULTRA: the rays see everything that stands in the world. Plants, fences, stairs, slabs, doors, ladders, furniture, animals, other players, balloons, rafts and you yourself cast shadows in their real shape and appear in the reflections, and so do the clouds. Light falls through leaves in patches, and the clouds drift across the land as shadows. Water is transparent: you see the bottom, it gets darker and bluer with depth, and patterns of light wander over the bottom of shallow water. Light bounces off sunlit surfaces and brightens what lies in the shade next to them, lava glows into its surroundings. Where light and shadow alternate, in the woods, at a cave entrance or under a hole in the roof, shafts of light stand in the air. Plastic and marble reflect, and in rain the wet ground does too. Shadows are stronger than on the ON level, and animals and figures get darker in the shade. Items on the ground and particles still do not appear in the reflections. ULTRA needs more computing power than ON. If a device cannot do it, it stays on ON by itself.\n"
         "WAVES under GRAPHICS, off by default: when you jump into water, swim, something falls in or it rains, rings run across the surface. They overlap, bounce off shores and fade after a few seconds. With RAY TRACING the reflection sways with them. The waves are drawn, the water itself stays where it is.\n"
         "CLOUDS under GRAPHICS, REALISTIC or NORMAL, NORMAL by default. With REALISTIC, instead of flat boxes soft, billowing clouds drift across the sky, flat underneath and rounded on top. Sun and moon light them: the tops are bright, the undersides greyer, and in the morning and evening they take on colour. They stand in the same places as the boxes, so also where their shadows cross the land with RAY TRACING: ULTRA, and they reach much farther into the distance. In rain and snowfall the sky clouds over. With NORMAL you get the simple flat clouds, which saves some performance.\n"
         "PERFORMANCE under GENERAL shows three values with a traffic light dot in a small line at the top left: frames per second, the phone load and how much of the phone memory the game uses. Green means all good, yellow at the limit, red too much. The phone load tells how much of the time for each frame the game needs: at 100 percent the phone can no longer keep up. Tapping it opens the display with an explanation and a tip when things get tight or the phone gets warm. A smaller view distance helps most then. The bottom line of the opened display splits the processing time per frame in milliseconds into game, loading, LOD and drawing, and names the longest frame as peak. This shows where a stutter comes from. Below that it shows how long the graphics chip needs for one frame. GRAPHICS CHIP LIMITS behind it means the graphics chip is slower than the rest: a lower render quality or the performance mode helps then. PROCESSOR LIMITS means the game itself calculates longer: a smaller view distance helps more then. Some phones cannot measure this, there it says NOT MEASURABLE.\n"
         "Chunks are loaded in a circle around you, the view distance is its radius. Whatever lies farther away is freed again. Chunks you have changed are stored away too once you are far enough: their content is kept compactly and put back when you return, exactly as built. When a world is opened they are likewise only loaded once you come near them, so even a widely explored world opens quickly.\n"
         "LOD under GRAPHICS, on by default, shows the distant landscape simplified: up to 8 chunks around you, on the Xbox up to 12, everything stays real. Walking back and forth at the edge does not switch all the time: real terrain stays until it is a whole chunk farther out. Beyond that it gets coarser in small steps: up to 12 chunks full size blocks, but in one colour, up to 20 chunks 2 by 2 blocks each, up to 32 chunks 4 by 4. Height and colour are the average of the blocks they replace. Walls show their layers like the real terrain, grass on top, below it dirt and stone. Trees stay trees: the crowns float above the ground, close by with a trunk. Floating islands keep their meadow, the dirt rim, the stone underside and their trees. A slight light and dark per block keeps the distance from looking smooth. Every change is blended softly. This also applies in the Sulfur Rift: there the distance shows the rock needles, salt rims and the faintly glowing sud lakes. This saves a lot of performance and memory, especially with a large view distance. Chunks the LOD has already generated are only unpacked when you come closer instead of being generated a second time, and real chunks always take priority while loading."},
        {GRASS, 0, -1, "TIERE DER UMGEBUNG", "WILDLIFE",
         "Tagsueber flattern Schmetterlinge ueber dem Gras in Wald, Sonnenheide, Rubinwald und Azurwald, bei Regen nicht. Nachts leuchten in den Waeldern Gluehwuermchen dicht ueber dem Boden. Ueber Seen und Fluessen schwirren am Tag Libellen, die immer wieder kurz in der Luft stehen. Im Ozean, in Seen und in Fluessen ziehen kleine Fischschwaerme umher, wo das Wasser mindestens drei Bloecke tief ist, in drei Arten: silberblau, gelb gestreift und orange. Ueber dem Ozean kreisen am Tag Moewen, im Schwefelbruch flattern Fledermaeuse mit grellgruenen Augen.\n"
         "Ab und zu zieht am Tag ein Vogelschwarm knapp unter den Wolken quer ueber den Himmel. In der Pilzhoehle schweben leuchtende Sporen.\n"
         "Sie sind nur Teil der Umgebung: Man kann sie nicht fangen, und sie tun niemandem etwas.",
         "During the day butterflies flutter above the grass in forest, sunheath, ruby forest and azure forest, but not in the rain. At night fireflies glow close to the ground in the forests. During the day dragonflies dart over lakes and rivers, stopping in mid-air again and again. In the ocean, in lakes and in rivers small schools of fish swim around wherever the water is at least three blocks deep, in three kinds: silver-blue, yellow-striped and orange. Gulls circle over the ocean by day, and bats with bright green eyes flutter through the sulfur rift.\n"
         "Now and then during the day a flock of birds crosses the sky just below the clouds. In the mushroom cave glowing spores float through the air.\n"
         "They are only part of the scenery: they cannot be caught and do no harm."},
        {0, 0, TILE_SULFUR_MIST, "DER SCHWEFELBRUCH", "THE SULFUR RIFT",
         "Eine Welt aus schwarzem Basalt unter giftgruenem Himmel. Grosse Seen und gewundene Fluesse aus leuchtendem Schwefelsud, darin kleine Basaltinseln mit weissem Salzrand. Die Ufer liegen eben mit dem Sud, dahinter steigen weiche Huegel und Berge an, und Gruppen hoher Felsnadeln mit leuchtend gelbgruenen Spitzen ragen in den Dunst. An den Haengen liegen Sudbecken auf verschiedenen Stufen hintereinander, jedes mit Salzrand, und aus einer Kerbe im Rand fliesst der Sud ins naechste hinab. Ueber allem Sud steigt gruener Nebel auf.\n"
         "Weisses Salz ueberzieht die Oberkanten der Klippen und die Ufer, einzelne Salzzapfen haengen die Waende hinab. Alte Bruecken aus Basaltziegeln mit Boegen und Pfeilern verbinden gleich hohe Haenge, manche knapp ueber dem Tal, andere bis zu 20 Bloecke hoch, und lange flache Bruecken fuehren ueber viele der grossen Sudseen, an beiden Enden mit flachen Stufen zum Ufer.\n"
         "Unter der Oberflaeche ist alles Basalt mit Salzadern und Schwefeladern. Hoehlen ziehen sich durch den Fels, an Boden, Waenden und Decken wachsen Schwefelkristalle. Ganz unten liegen Schwefelseen in flachen Hallen mit Salzrand, so wie die Lavaseen der Oberwelt. Es gibt keinen Tag und keine Nacht und kein Wetter.\n"
         "Hier leben der Basaltkoloss und das Glimmauge, und an den salzigen Ufern die Salzkrabbe. Auf schmalen Bruecken ist der Basaltkoloss besonders gefaehrlich, weil sein Schlag weit nach hinten stoesst.\n"
         "Der Schwefelbruch ist eine eigene Welt: Beim Sprung in das Schwefelloch erscheint ein Ladebildschirm, waehrend die Umgebung aufgebaut wird, ebenso auf dem Rueckweg.\n"
         "Zurueck geht es nur durch das Schwefelloch, durch das du gekommen bist: Es gibt im Schwefelbruch nur dieses eine. Zurueck laesst es dich immer, auch wenn die Schattenruestung verloren oder zerbrochen ist. Stirbst du dort, wachst du wie sonst in der Oberwelt auf.",
         "A world of black basalt under a toxic green sky. Big lakes and winding rivers of glowing sulfur brew, with small basalt islands and white salt rims. The shores lie level with the brew, behind them soft hills and mountains rise, and groups of tall rock spires with glowing yellow-green tips reach into the haze. On the slopes brew pools lie on different levels one after another, each with a salt rim, and the brew flows from a notch in the rim down into the next. Green mist rises above all brew.\n"
         "White salt covers the cliff tops and the shores, and single salt drips hang down the walls. Old bridges of basalt bricks with arches and pillars link slopes of the same height, some just above the valley, others up to 20 blocks high, and long flat bridges cross many of the big brew lakes, with shallow steps down to the shore at both ends.\n"
         "Below the surface everything is basalt with veins of salt and sulfur. Caves run through the rock, and sulfur crystals grow on their floors, walls and ceilings. At the very bottom lie sulfur lakes in flat halls with salt rims, just like the lava lakes of the overworld. There is no day, no night and no weather.\n"
         "The basalt colossus and the glimmer eye live here, and on the salty shores the salt crab. On narrow bridges the basalt colossus is especially dangerous because its blow knocks you far back.\n"
         "The sulfur rift is a world of its own: when you jump into the sulfur hole a loading screen appears while the surroundings are built, and the same on the way back.\n"
         "The only way back is the sulfur hole you came through: there is just this one in the sulfur rift. It always lets you back, even if the shadow armour was lost or broke. If you die there, you wake up in the overworld as usual."},
        {0, 0, TILE_BASALT_BRICKS, "BASALTFESTUNG", "BASALT FORTRESS",
         "Selten steht im Schwefelbruch eine Basaltfestung, oft Hunderte Bloecke vom Schwefelloch entfernt: Man muss sie wirklich suchen. Jede sieht anders aus: Mauern mit Zinnen, Gesimsen und Strebepfeilern, mehrere Tuerme und ein Torhaus, alles aus Basaltziegeln, Basaltziegelstufen und Basaltziegeltreppen. Das Tor liegt immer auf der tiefsten Seite, davor fuehrt ein freier Weg mit Stufen hinauf, neben dem Tor leuchten Schwefelkristalle.\n"
         "Innen fuehren 3 Bloecke breite, niedrige Gaenge wie ein Labyrinth durch die Festung, auf zwei Ebenen mit Treppen dazwischen, mit Boegen in den Durchgaengen und Baenken in Sackgassen. Schwefelkristalle an den Decken beleuchten die Gaenge, Fenster in Augenhoehe sind mit Metallgittern verschlossen. Die Tuerme sind hohl: Eine Wendeltreppe aus Basaltziegeltreppen fuehrt bis aufs Dach.\n"
         "Am Ende liegt eine grosse, hohe Halle, 23 Bloecke breit, mit einem Podest und vier Pfeilern. Sobald du sie betrittst, erscheint der Basaltkoenig, der Endgegner. Besiegst du ihn, wird die Ruestung, die du gerade traegst, unzerstoerbar.",
         "Rarely a basalt fortress stands in the sulfur rift, often hundreds of blocks from the sulfur hole: you really have to search for it. Each one looks different: walls with battlements, cornices and buttresses, several towers and a gatehouse, all of basalt bricks, basalt brick slabs and basalt brick stairs. The gate is always on the lowest side, a clear path with steps leads up to it, and sulfur crystals glow beside the gate.\n"
         "Inside, low corridors 3 blocks wide lead through the fortress like a maze, on two levels with stairs between them, with arches in the passages and benches in dead ends. Sulfur crystals on the ceilings light the corridors, and windows at eye level are closed with iron bars. The towers are hollow: a spiral staircase of basalt brick stairs leads up to the roof.\n"
         "At the end lies a great, high hall, 23 blocks wide, with a dais and four pillars. As soon as you enter it the basalt king, the final boss, appears. If you defeat it, the armour you are wearing becomes unbreakable."},
        {XITEM, XI_SULFUR_BLOCK, -1, "SALZ UND SCHWEFEL", "SALT AND SULFUR",
         "Salz gibt es nur im Schwefelbruch: an Klippenkanten, Ufern und Inseln und als Adern im Basalt. Wie die anderen Gesteine wird es an der Werkbank zu Salzziegeln, Salztreppen und Salzstufen, aus den Ziegeln zu Salzziegeltreppen und Salzziegelstufen.\n"
         "Schwefelkristalle wachsen an den Ufern und in den Hoehlen des Schwefelbruchs. Man kann sie auf den Boden, an die Decke und an jede Wand setzen, dort leuchten sie hellgruen. 4 Kristalle ergeben einen Schwefelblock, 4 Schwefelbloecke 4 Schwefelziegel, daraus werden Schwefelziegeltreppen und Schwefelziegelstufen. Schwefeladern liegen im Basalt, manche reichen bis an die Oberflaeche.\n"
         "Aus einem Stock und einem Schwefelkristall werden 4 Schwefelfackeln. Sie leuchten so hell wie Fackeln, aber gruen, und lassen sich wie Fackeln auf den Boden oder an Waende setzen und in die Zweithand nehmen.",
         "Salt only exists in the sulfur rift: on cliff edges, shores and islands and as veins in the basalt. Like the other rocks it makes salt bricks, salt stairs and salt slabs at the crafting table, and the bricks make salt brick stairs and salt brick slabs.\n"
         "Sulfur crystals grow on the shores and in the caves of the sulfur rift. They can be placed on the floor, on the ceiling and on any wall, where they glow light green. 4 crystals make a sulfur block, 4 sulfur blocks make 4 sulfur bricks, and those make sulfur brick stairs and sulfur brick slabs. Sulfur veins lie in the basalt, and some reach the surface.\n"
         "A stick and a sulfur crystal make 4 sulfur torches. They shine as bright as torches but green, and like torches they go on the floor or on walls and into the off hand."},
        {0, 0, TILE_BASALT, "SCHWEFELLOCH UND BASALTHOEHLE", "SULFUR HOLE AND BASALT CAVE",
         "Selten liegt tief unter der Erde, zwischen etwa y 16 und y 50, eine Basalthoehle: eine Hoehlenkammer mit rauen Basaltwaenden, einem Boden aus Basaltziegeln und vier Ziegelpfeilern, an denen Schwefelkristalle hellgruen leuchten. Ein kurzer Gang fuehrt zur naechsten Hoehle.\n"
         "In der Mitte liegt, eine Stufe tiefer und mit Ziegeln eingefasst, das Schwefelloch, eine quadratische Oeffnung voll wirbelndem gruenem Nebel. Spring hinein: Sobald du im Nebel versinkst, kommst du in den Schwefelbruch. Dort steht das Schwefelloch frei auf einer ebenen Flaeche, auf einem Boden aus Basaltziegeln mit vier niedrigen Pfeilern. Jedes Schwefelloch der Oberwelt fuehrt dorthin. Hinein laesst es dich aber nur, wenn du alle vier Teile der Schattenruestung traegst, sonst stoesst dich der Nebel wieder hinaus.\nAuf der Karte ist das Schwefelloch markiert: im Schwefelbruch immer das eine, in der Oberwelt das, durch das du zuletzt hinein bist.\n"
         "Springst du dort wieder hinein, landest du am Schwefelloch, durch das du gekommen bist. Das Schwefelloch selbst laesst sich nicht abbauen.",
         "Rarely, deep underground between about y 16 and y 50, lies a basalt cave: a cave chamber with rough basalt walls, a floor of basalt bricks and four brick pillars on which sulfur crystals glow light green. A short passage leads to the nearest cave.\n"
         "In the middle, one step lower and framed with bricks, lies the sulfur hole, a square opening full of swirling green mist. Jump in: as soon as you sink into the mist you arrive in the sulfur rift. There the sulfur hole stands in the open on flat ground, on a floor of basalt bricks with four low pillars. Every sulfur hole of the overworld leads there. But it only lets you in while you wear all four pieces of the shadow armour, otherwise the mist throws you back out.\nThe map marks the sulfur hole: in the sulfur rift always the one there, in the overworld the one you last went through.\n"
         "Jump in there again and you land at the sulfur hole you came through. The sulfur hole itself cannot be mined."},
        {0, 0, TILE_SUD, "SCHWEFELSUD", "SULFUR BREW",
         "Die gruene Fluessigkeit des Schwefelbruchs. Sie schimmert schwach, ist fast so durchsichtig wie Wasser, fliesst wie Wasser und ist giftig: Wer darin steht oder schwimmt, verliert jede Sekunde 10 HP, durch jede Ruestung, und unter der Oberflaeche geht die Luft aus. Nur die Schwefelkette macht immun gegen das Gift. Ueber dem Sud steigt gruener Nebel auf.\n"
         "Mit einem leeren Eimer laesst sich eine Quelle schoepfen und in der Oberwelt wieder ausgiessen. Trifft Lava auf Schwefelsud, wird daraus Basalt. Ein Floss schwimmt auf Schwefelsud wie auf Wasser, so kommt man ueber die grossen Sudseen.",
         "The green liquid of the sulfur rift. It glows faintly, is almost as clear as water, flows like water and is poisonous: standing or swimming in it costs 10 HP every second, through any armour, and below the surface you run out of air. Only the sulfur necklace makes you immune to the poison. Green mist rises above the brew.\n"
         "An empty bucket scoops up a source, and it can be poured out again in the overworld. Where lava meets sulfur brew, basalt forms. A raft floats on sulfur brew just like on water, which gets you across the big brew lakes."},
        {XITEM, XI_VEG0 + 4, -1, "GEMUESE", "VEGETABLES",
         "Fuenf Gemuesesorten: Brokkoli, Bohnen, Blumenkohl, Karotten und Tomaten. Ihre Samen findet man in den Truhen der unterirdischen Raeume, jeweils von ein oder zwei Sorten.\n"
         "Samen saet man auf jede Erde und jedes Gras, aus Gras wird dabei Erde. Die Pflanze waechst in 20 bis 30 Stunden Spielzeit, erst als Spross, dann jung, dann reif. Das geht nur, solange die Gegend geladen ist. Reif geerntet gibt sie 1 Gemuese und 1 bis 2 Samen, vorher nur den Samen zurueck.\n"
         "Mit der Giesskanne gegossen oder vom Regen nass waechst es 30 Prozent schneller.\n"
         "Jedes Gemuese heilt gegessen 10 HP. Alle fuenf zusammen ergeben eine Gemuesesuppe: Sie heilt 100 HP und macht dich einen Tag lang 15 Prozent staerker und 15 Prozent schneller.",
         "Five kinds of vegetable: broccoli, beans, cauliflower, carrots and tomatoes. Their seeds are found in the chests of the underground rooms, one or two kinds at a time.\n"
         "Sow the seeds on any dirt and any grass, the grass turns into dirt. The plant grows in 20 to 30 hours of game time, first as a sprout, then young, then ripe. It only grows while the area is loaded. Harvested ripe it gives 1 vegetable and 1 to 2 seeds, before that only the seed back.\n"
         "Watered with the watering can or wet from rain it grows 30 percent faster.\n"
         "Each vegetable heals 10 HP when eaten. All five together make a vegetable soup: it heals 100 HP and makes you 15 percent stronger and 15 percent faster for a day."},
        {XITEM, XI_CAN, -1, "GIESSKANNE", "WATERING CAN",
         "Die Giesskanne entsteht an der Werkbank aus einem leeren Eimer und 2 Eisenbarren. Haeltst du sie, erscheint ueber dem Sprungknopf der Knopf GIESSEN: Die Figur kippt die Kanne, und ein Feld von 3 mal 3 Bloecken um die Stelle, auf die du zielst, wird nass. Das Wasser geht nie aus.\n"
         "Nasse Erde ist deutlich dunkler und glaenzt. Gemuese auf nasser Erde waechst 30 Prozent schneller. Erreicht die Pflanze ihre naechste Stufe, ist das Wasser verbraucht und die Erde wieder trocken, also nach jeder Stufe neu giessen.\n"
         "Regen giesst von selbst: Beete unter freiem Himmel werden bei Regen ebenfalls nass. Nackte nasse Erde ohne Pflanze trocknet nach einer Weile.",
         "The watering can is made at the crafting table from an empty bucket and 2 iron ingots. While you hold it, the WATER button appears above the jump button: the figure tips the can, and a field of 3 by 3 blocks around the spot you aim at becomes wet. The water never runs out.\n"
         "Wet dirt is clearly darker and shiny. Vegetables on wet dirt grow 30 percent faster. When the plant reaches its next stage the water is used up and the dirt is dry again, so water again after each stage.\n"
         "Rain waters by itself: beds under the open sky become wet in the rain as well. Bare wet dirt without a plant dries after a while."},
        {XITEM, XI_CRUSHER, -1, "ZERKLEINERER", "CRUSHER",
         "Der Zerkleinerer mahlt Gestein klein. Er entsteht an der Werkbank aus 6 Eisenbarren und 8 Bruchstein und zeigt beim Setzen seine Vorderseite mit den Zaehnen zu dir.\n"
         "Oben kommen Stein, Bruchstein oder Kies hinein, unten Brennstoff wie beim Ofen. Stein und Bruchstein werden zu Kies, Kies wird zu Sand. Jedes Stueck dauert 10 Sekunden, eine Kohle reicht fuer 8 Stueck, ein ganzer Stapel von 128 braucht also 16 Kohle.\n"
         "Waehrend er arbeitet, leuchtet sein roter Knopf.",
         "The crusher grinds rock down. It is made at the crafting table from 6 iron ingots and 8 cobblestone and faces you with its toothed front when placed.\n"
         "Stone, cobblestone or gravel goes in at the top, fuel at the bottom as in the furnace. Stone and cobblestone become gravel, gravel becomes sand. Each piece takes 10 seconds, one coal is enough for 8, so a full stack of 128 needs 16 coal.\n"
         "While it works, its red button glows."},
        {POLYMERIZER_ITEM, 0, -1, "KUNSTSTOFF UND POLYMERISATOR", "PLASTIC AND POLYMERIZER",
         "Der Polymerisator macht aus Erdoel Kunststoffgranulat. Er entsteht an der Werkbank aus 8 Eisenbarren.\n"
         "Oben ein Erdoeleimer, unten eine Kohle oder ein Walfett: nach 20 Sekunden gibt es 16 weisses Granulat, der leere Eimer bleibt im Feld. Waehrend er arbeitet, leuchtet seine Anzeige.\n"
         "Granulat faerben an der Werkbank, aus 4 weissen und einem Farbstoff: Kohle schwarz, Rubingrassamen rot, gelbe Grassamen gelb, Grassamen gruen, Azurgrassamen blau, Ektoplasma tuerkis, Rostgrassamen orange.\n"
         "Mischen, je 1 und 1 ergeben 2: Rot und Weiss pink, Blau und Weiss hellblau, Gruen und Weiss hellgruen, Tuerkis und Weiss mint, Rot und Blau violett, Violett und Pink magenta.\n"
         "Aus 4 Granulat wird 1 Kunststoffblock, daraus Stufen und Treppen. Moebel entstehen direkt aus Granulat: Hocker 4, Stuhl 6, Tisch 8, Bank 8, Kommode 12, Couch 8 und 3 Stoff. Lampen aus 4 Granulat und einer Fackel oder Phantomfackel. 1 Glas und 1 Granulat ergeben farbiges Glas, etwa blaues Glas, 4 davon 8 farbige Glasscheiben. Alles in 14 Farben.",
         "The polymerizer turns crude oil into plastic granulate. It is made at the crafting table from 8 iron ingots.\n"
         "An oil bucket on top, a piece of coal or whale fat below: after 20 seconds you get 16 white granulate, the empty bucket stays in the slot. While it works, its display glows.\n"
         "Dye granulate at the crafting table, 4 white and one dye: coal black, ruby grass seeds red, yellow grass seeds yellow, grass seeds green, azure grass seeds blue, ectoplasm turquoise, rust grass seeds orange.\n"
         "Mix 1 and 1 to get 2: red and white pink, blue and white light blue, green and white light green, turquoise and white mint, red and blue violet, violet and pink magenta.\n"
         "4 granulate make 1 plastic block, and blocks make slabs and stairs. Furniture is made directly from granulate: stool 4, chair 6, table 8, bench 8, dresser 12, couch 8 plus 3 cloth. Lamps from 4 granulate and a torch or phantom torch. 1 glass and 1 granulate make coloured glass, such as blue glass, and 4 of it make 8 coloured glass panes. Everything in 14 colours."},
        {GOLD_STAIRS, 0, -1, "TREPPEN UND DAECHER", "STAIRS AND ROOFS",
         "Treppen zeigen mit der hohen Seite in Blickrichtung. Setzt man sie an die Unterseite eines Blocks oder in die obere Haelfte einer Seitenflaeche, haengen sie umgedreht.\n"
         "Treppen nebeneinander verbinden sich um die Ecke zu Innen- und Aussenecken, so entstehen schoene Daecher.",
         "Stairs face their high side in the direction you look. Placed against the underside of a block or the upper half of a side face, they hang upside down.\n"
         "Stairs next to each other join around corners into inner and outer corners, which makes nice roofs."},
        {SNOW, 0, -1, "POLARLICHTER UND STERNSCHNUPPEN", "NORTHERN LIGHTS AND SHOOTING STARS",
         "Nachts wehen Polarlichter am Himmel, in allen Biomen. Sie stehen nicht nur im Norden, sondern verstreut in allen Richtungen: drei bis sechs Vorhaenge, jeder an einer anderen Stelle, verschieden lang und verschieden hoch.\n"
         "Jede Nacht sehen sie anders aus: mal gruen, mal violett, blau, blaugruen oder mit rosa Spitzen, mit anderen Uebergaengen.\n"
         "In klaren Naechten zieht etwa alle 6 bis 24 Sekunden eine Sternschnuppe ueber den Himmel: ein heller Punkt mit einem Schweif, der nach knapp einer Sekunde verglueht.",
         "At night northern lights wave across the sky, in all biomes. They are not only in the north but scattered in all directions: three to six curtains, each in a different place, of different length and height.\n"
         "Every night they look different: green, violet, blue, blue-green or with pink tips, with different transitions.\n"
         "On clear nights a shooting star crosses the sky about every 6 to 24 seconds: a bright point with a tail that burns out after almost a second."},
        // ab 2.36
        {SANDSTONE, 0, -1, "VERSUNKENE RUINEN", "SUNKEN RUINS",
         "In neuen Welten liegen im Ozean ab und zu die Reste alter Bauten auf dem Grund: in der Mitte ein Tempel mit Saeulen und einer breiten Treppe, ringsum Boegen, Mauern von Haeusern, einzelne Saeulen und Pflaster. Keine Ruine gleicht der anderen.\n"
         "Sie bestehen aus Sandstein und Stein, deren Treppen und Stufen, und stehen in mindestens 11 Bloecken Tiefe. Alles laesst sich abbauen und mitnehmen. Achte auf deine Luft, und auf den Orca.",
         "In new worlds the remains of old buildings lie on the ocean floor now and then: in the middle a temple with columns and a wide staircase, around it arches, walls of houses, single columns and paving. No two ruins are alike.\n"
         "They are made of sandstone and stone, their stairs and slabs, and stand at least 11 blocks deep. Everything can be mined and taken along. Watch your air, and the orca."},
        {GLASS, 0, -1, "SCREENSHOTS UND GALERIE", "SCREENSHOTS AND GALLERY",
         "SCREENSHOT im Weltmenue macht ein Bild der Welt schraeg von oben: ein quadratischer Ausschnitt von 208 mal 208 Bloecken, in der Mitte stehst du. Seine Raender sind glatt geschnitten, dort siehst du die Schichten des Bodens, Hoehlen und Erze. Du selbst und die Wolken sind nicht darauf, Tiere in deiner Naehe schon. Es ist auf dem Bild immer Tag.\n"
         "Das dauert einige Sekunden, oben laeuft der Fortschritt mit. Du kannst dabei weiterspielen. Gehst du in dieser Zeit aus dem Spiel in eine andere App, bricht es ab.\n"
         "GALERIE im Hauptmenue zeigt alle Bilder. Antippen oeffnet eines gross, mit Plus und Minus wird es groesser und kleiner, mit dem Finger verschiebst du es. Am Controller verschiebt der rechte Stick, LB und RB blaettern.\n"
         "Auf dem Handy liegt jedes Bild ausserdem in den Bildern des Geraets, im Album Delvehollow, auf dem Mac im Ordner Bilder unter Delvehollow. LOESCHEN in der Galerie entfernt nur das Bild im Spiel, das andere bleibt. Auf der Xbox gibt es die Bilder nur in der Galerie des Spiels.",
         "SCREENSHOT in the world menu takes a picture of the world from above at an angle: a square section of 208 by 208 blocks with you in the middle. Its edges are cut clean, showing the layers of the ground, caves and ores. You and the clouds are not in it, animals near you are. It is always day in the picture.\n"
         "This takes a few seconds, the progress is shown on the screen. You can keep playing meanwhile. If you switch from the game to another app during this time, it is cancelled.\n"
         "GALLERY in the main menu shows all pictures. Tap one to open it large, plus and minus make it larger and smaller, and you move it with your finger. On a controller the right stick moves it, LB and RB switch pictures.\n"
         "On a phone every picture is also saved to the pictures of the device, in the album Delvehollow, on the Mac in the Pictures folder under Delvehollow. DELETE in the gallery only removes the picture in the game, the other one stays. On the Xbox the pictures are only in the gallery of the game."},
        // ab 2.33
        {GOLD_INGOT, 0, -1, "ERFOLGE", "ACHIEVEMENTS",
         "Im Hauptmenue zeigt ERFOLGE, was du schon geschafft hast, in sieben Rubriken: Einstieg, Bergbau, Erkundung, Kampf, Schwefelbruch, Bauen und Versteckt. Oben steht, wie viele es insgesamt sind. Erfolge, die mehrere Schritte brauchen, haben einen Balken mit dem Stand. Schaltest du einen frei, erscheint er kurz oben im Bild.\n"
         "Erfolge gelten fuer alle Welten gemeinsam, auch der Fortschritt. Gezaehlt wird nur in normalen Welten: Mit ALLE ROHSTOFFE, UNENDLICH LEBEN UND MANA, NOCLIP oder X-RAY schaltet eine Welt keine Erfolge frei und zaehlt auch nicht weiter.\n"
         "Versteckte Erfolge zeigen nur Fragezeichen, bis du sie geschafft hast. Am Controller wechseln LB und RB die Rubrik.",
         "In the main menu, ACHIEVEMENTS shows what you have already done, in seven groups: first steps, mining, exploring, combat, sulfur rift, building and hidden. The top shows how many there are in total. Achievements that take several steps have a bar with your progress. When you unlock one, it appears briefly at the top of the screen.\n"
         "Achievements are shared by all worlds, and so is the progress. Only normal worlds count: with ALL MATERIALS, INFINITE HEALTH AND MANA, NOCLIP or X-RAY a world unlocks no achievements and does not add to the progress.\n"
         "Hidden achievements show only question marks until you have done them. On a controller, LB and RB switch the group."},
        // ab 2.06
        {XITEM, XI_SILVER_KEY, -1, "VERSCHLOSSENE TRUHEN", "LOCKED CHESTS",
         "Die Truhen der unterirdischen Raeume sind verschlossen. Zum Oeffnen braucht man einen Silberschluessel. Den laesst ein Gruftschreiter manchmal fallen, etwa jeder zwanzigste. Er muss nicht in der Hand liegen, es reicht ein Schluessel irgendwo im Inventar oder im Rucksack.\n"
         "Tippt man die verschlossene Truhe an, schliesst der Schluessel sie auf und wird dabei verbraucht. Danach bleibt die Truhe fuer immer offen und ist eine ganz normale Truhe. Ohne Schluessel steht oben ein Hinweis, und verschlossen laesst sich die Truhe auch nicht abbauen.",
         "The chests of the underground rooms are locked. To open one you need a silver key. A crypt walker sometimes drops one, about one in twenty. It does not have to be in your hand, a key anywhere in the inventory or the backpack is enough.\n"
         "Tap the locked chest and the key unlocks it and is used up. After that the chest stays open for good and is a normal chest. Without a key a hint appears at the top, and while locked the chest cannot be mined either."},
        {COBBLE, 0, -1, "NACHRUECKEN", "AUTO REFILL",
         "Ist der Stapel in der Hand aufgebraucht, etwa der letzte Block gesetzt, das letzte Essen gegessen oder der letzte Stein geschossen, oder zerbricht ein Werkzeug, rueckt dasselbe von selbst nach.\n"
         "Zuerst aus dem Inventar, dann aus dem Rucksack. Bei Werkzeugen, Waffen und Ruestung reicht dieselbe Sorte, die Abnutzung darf anders sein. Die anderen Plaetze der Schnellleiste bleiben, wie sie sind.",
         "When the stack in your hand runs out, for example the last block placed, the last food eaten or the last stone shot, or a tool breaks, the same item moves up by itself.\n"
         "First from the inventory, then from the backpack. For tools, weapons and armour the same kind is enough, the wear may differ. The other hotbar slots stay as they are."},
        {GRASS, 0, -1, "WELTEN EXPORTIEREN UND IMPORTIEREN", "EXPORTING AND IMPORTING WORLDS",
         "Eine Welt laesst sich als Datei sichern oder weitergeben. Unter EINZELSPIELER beim Zahnrad einer Welt steht unten links der Knopf EXPORTIEREN. Android fragt dann, wo die Datei hin soll, etwa in die Downloads oder in einen Cloud-Ordner. Die Datei endet auf .dvw und enthaelt die ganze Welt mit Einstellungen und Vorschaubild.\n"
         "Oben rechts in der Weltenauswahl holt IMPORTIEREN eine solche Datei wieder herein. Das geht nur, wenn einer der zehn Weltplaetze frei ist, sonst ist der Knopf grau. Die Welt kommt in den ersten freien Platz.\n"
         "Auf der Xbox gibt es keine Dateiauswahl, dort fehlen beide Knoepfe.",
         "A world can be saved as a file or passed on. Under SINGLEPLAYER at the gear of a world the EXPORT button is at the bottom left. Android then asks where the file should go, for example into downloads or a cloud folder. The file ends in .dvw and contains the whole world with settings and preview image.\n"
         "At the top right of the world selection, IMPORT brings such a file back in. This only works if one of the ten world slots is free, otherwise the button is grey. The world goes into the first free slot.\n"
         "The Xbox has no file picker, both buttons are missing there."},
        {GLASS_PANE, 0, -1, "GLASSCHEIBEN", "GLASS PANES",
         "Eine Glasscheibe steht quer zur Blickrichtung, am nahen Rand, in der Mitte oder am fernen Rand des Blocks.\n"
         "Auf den Boden zielen: sie kommt genau dorthin. Auf eine Wand zielen: sie kommt direkt an die Wand.\n"
         "In einem Block lassen sich mehrere Scheiben kombinieren: bis zu vier an den Raendern, dazu in der Mitte, als Ecke, T-Form oder Kreuz.\n"
         "Gleiche Scheiben in Nachbarbloecken gehen ohne Rahmen ineinander ueber.",
         "A glass pane stands across your view, at the near edge, in the middle or at the far edge of the block.\n"
         "Aim at the floor: it goes exactly there. Aim at a wall: it goes right against the wall.\n"
         "Several panes can be combined in one block: up to four at the edges, plus the middle ones, as a corner, T shape or cross.\n"
         "Equal panes in neighbouring blocks join without a frame."},
        {COTTON_SEED, 0, -1, "PFLANZEN UND SAMEN", "PLANTS AND SEEDS",
         "Laub laesst manchmal Setzlinge fallen, daraus wachsen neue Baeume.\n"
         "Grasbloecke geben manchmal Grassamen, mit denen man Erde wieder begruent.\n"
         "Baumwollsamen auf Gras oder Erde saeen: nach 5 Minuten ist die Baumwolle reif und gibt Garn.",
         "Leaves sometimes drop saplings that grow into new trees.\n"
         "Grass blocks sometimes give grass seeds to turn dirt green again.\n"
         "Sow cotton seeds on grass or dirt: after 5 minutes the cotton is ripe and gives yarn."},
        // ab 2.03
        {CRAFTING_TABLE, 0, -1, "MEHRSPIELER IM WLAN", "MULTIPLAYER ON WIFI",
         "Im Hauptmenue unter MEHRSPIELER spielt ihr zu mehreren im selben WLAN. Beim ersten Mal legst du dort deinen Spielernamen fest, spaeter aenderst du ihn in den Optionen bei SPIELERNAME. Beleidigende, anstoessige und irrefuehrende Namen nimmt das Spiel nicht an, ebenso Telefonnummern.\n"
         "Ein Spieler ist Gastgeber: Er erstellt eine neue Welt oder oeffnet eine seiner Einzelspielerwelten. Die Welt bleibt bei ihm und wird nur bei ihm gespeichert.\n"
         "Die anderen sehen offene Spiele im WLAN in einer Liste und treten mit einem Tippen bei. Wird ein Spiel nicht gefunden, gibt man die Adresse ein, die beim Gastgeber angezeigt wird. "
         "Bis zu 7 Mitspieler koennen beitreten, alle brauchen dieselbe Spielversion.\n"
         "Alle sehen sich gegenseitig mit Skin und Namen. Bloecke, Tageszeit, Wetter und Tiere sind fuer alle gleich, und Gegner greifen jeden Spieler an. Wer ein Tier erlegt, bekommt die Beute.\n"
         "Truhen, Oefen und die anderen Behaelter teilen sich alle, offen haben kann einen Behaelter aber immer nur einer.\n"
         "Jeder hat sein eigenes Inventar. Der Gastgeber speichert es zu seiner Welt, beim naechsten Beitreten ist es wieder da.\n"
         "Spieler koennen sich gegenseitig schlagen: Antippen wie bei einem Tier. Der Schaden haengt von der Waffe ab, die Ruestung des Getroffenen schuetzt, und er wird zurueckgestossen, mit Schwert oder Kraftfaust weiter.\n"
         "Auf der Karte sind alle Spieler mit einem farbigen Punkt und ihrem Namen eingezeichnet. Der Knopf oben rechts auf der Karte blendet sie aus und wieder ein, mit Controller die Taste Y.\n"
         "Wird der Spielername in den Optionen geaendert, sehen ihn die anderen sofort. Der Gastgeber fuehrt das gespeicherte Inventar unter dem neuen Namen weiter.\n"
         "Wechselt der Gastgeber kurz ins Handymenue oder in eine andere App, laeuft seine Welt fuer die anderen weiter: Tageszeit, Tiere, Oefen und Wasser, auch Bloecke koennen weiter abgebaut und gesetzt werden. Er selbst steht dann still und wird nicht angegriffen. Ein Hinweis in der Benachrichtigungsleiste zeigt, dass die Welt offen ist. Wird die App ganz geschlossen, endet das Spiel fuer alle.\n"
         "Der Schwefelbruch ist im Mehrspieler gesperrt. Beendet der Gastgeber das Spiel, kehren alle anderen ins Hauptmenue zurueck.",
         "In the main menu under MULTIPLAYER several of you play together on the same WiFi. The first time you set your player name there, later you change it in the options at PLAYER NAME. The game does not accept insulting, offensive or misleading names, nor phone numbers.\n"
         "One player is the host: they create a new world or open one of their singleplayer worlds. The world stays with them and is only saved there.\n"
         "The others see open games on the WiFi in a list and join with a tap. If a game is not found, enter the address shown on the host. "
         "Up to 7 players can join, all need the same game version.\n"
         "Everyone sees each other with skin and name. Blocks, time of day, weather and animals are the same for all, and enemies attack every player. Whoever defeats an animal gets the loot.\n"
         "Chests, furnaces and the other containers are shared by all, but only one player can have a container open at a time.\n"
         "Everyone has their own inventory. The host saves it with their world, and it is back the next time you join.\n"
         "Players can hit each other: tap as with an animal. The damage depends on the weapon, the armour of the player hit protects, and they are knocked back, further with a sword or the power fist.\n"
         "On the map every player is marked with a coloured dot and their name. The button at the top right of the map hides and shows them, on a controller the Y button.\n"
         "If the player name is changed in the options, the others see it at once. The host keeps the saved inventory under the new name.\n"
         "If the host briefly switches to the phone menu or another app, their world keeps running for the others: time of day, animals, furnaces and water, and blocks can still be broken and placed. The host stands still and is not attacked. A notification shows that the world is open. If the app is closed completely, the game ends for everyone.\n"
         "The Sulfur Rift is closed in multiplayer. When the host ends the game, everyone else returns to the main menu."},
    };
    return E;
}

// ---------------- Blöcke mit besonderer Funktion und Erze ----------------
inline const std::vector<Entry>& blocks() {
    static const std::vector<Entry> E = {
        {PLASTIC, uint16_t(PF_BLOCK * 16), -1, "KUNSTSTOFFBLOCK", "PLASTIC BLOCK",
         "Glatter, bunter Baublock aus 4 Granulat einer Farbe, 1 Stueck. Es gibt ihn in 14 Farben. Daraus Stufen, Treppen und Moebel.",
         "Smooth, colourful building block from 4 granulate of one colour, 1 piece. It comes in 14 colours. Makes slabs, stairs and furniture."},
        {PLASTIC, uint16_t(PF_SLAB * 16), -1, "KUNSTSTOFFSTUFE", "PLASTIC SLAB",
         "Halber Block aus Kunststoff: 3 Kunststoffbloecke ergeben 6 Stufen in deren Farbe.",
         "Half block of plastic: 3 plastic blocks make 6 slabs in their colour."},
        {PLASTIC, uint16_t(PF_STAIRS * 16), -1, "KUNSTSTOFFTREPPE", "PLASTIC STAIRS",
         "Treppe aus Kunststoff: 6 Kunststoffbloecke ergeben 4 Treppen in deren Farbe. Haengt auch umgedreht und bildet Ecken.",
         "Plastic stairs: 6 plastic blocks make 4 stairs in their colour. Can hang upside down and forms corners."},
        {PLASTIC, uint16_t(PF_LAMP * 16), -1, "KUNSTSTOFFLAMPE", "PLASTIC LAMP",
         "Leuchtender Block aus 4 Granulat und einer Fackel oder Phantomfackel, beide ergeben dieselbe Lampe. Leuchtet so weit wie eine Fackel, aber genau in der Farbe ihres Kunststoffs. Die schwarze Lampe leuchtet als violettes Schwarzlicht. Ein Kreuz teilt das Leuchtfeld in vier Felder. In 14 Farben.",
         "Glowing block from 4 granulate and a torch or phantom torch, both make the same lamp. Lights as far as a torch, but exactly in the colour of its plastic. The black lamp shines as violet black light. A cross divides the glowing panel into four fields. In 14 colours."},
        {0, 0, TILE_VGRASS_SIDE, "VIOLETTES GRAS", "VIOLET GRASS",
         "Waechst in der Pilzhoehle. Abgebaut gibt es Erde und oft violette Grassamen. Breitet sich an der Oberflaeche wie Gras auf Erde aus.",
         "Grows in the mushroom cave. Mined, it gives dirt and often violet grass seeds. On the surface it spreads over dirt like grass."},
        {0, 0, TILE_MCAP, "GROSSPILZ", "GIANT MUSHROOM",
         "Heller Stiel, violetter Hut mit leuchtender Unterseite. Faellt als Ganzes wie ein Baum und laesst 2 bis 4 Leuchtpilze fallen.",
         "Pale stem, violet cap with a glowing underside. Falls as a whole like a tree and drops 2 to 4 glowing mushrooms."},
        {0, 0, TILE_COBWEB, "SPINNWEBE", "COBWEB",
         "In der Spinnenhoehle. Bremst dich, Spinnen nicht. Geht mit allem schnell kaputt und laesst nichts fallen.",
         "In the spider cave. Slows you down, but not spiders. Breaks quickly with anything and drops nothing."},
        {PLASTIC, uint16_t(PF_GLASS * 16), -1, "FARBIGES GLAS", "COLOURED GLASS",
         "Durchsichtiger, farbiger Glasblock: 1 Glas und 1 Granulat ergeben 1 farbiges Glas in der Farbe des Granulats, zum Beispiel blaues Glas. In 14 Farben, mit derselben Textur wie Glas. Bloecke derselben Farbe verschmelzen. Wie Glas geht es beim Abbauen kaputt.",
         "Transparent, coloured glass block: 1 glass and 1 granulate make 1 coloured glass in the colour of the granulate, for example blue glass. In 14 colours, with the same texture as glass. Blocks of the same colour merge. Like glass, it breaks when mined."},
        {PLASTIC, uint16_t(PF_PANE * 16), -1, "FARBIGE GLASSCHEIBE", "COLOURED GLASS PANE",
         "Farbige Scheibe wie eine Glasscheibe: 4 farbige Glasbloecke ergeben 8 Scheiben in deren Farbe. Wird an den Rand oder in die Mitte eines Blocks gesetzt. Benachbarte Scheiben derselben Farbe verschmelzen zu einem Fenster.",
         "Coloured pane like a glass pane: 4 coloured glass blocks make 8 panes in their colour. Placed at the edge or in the middle of a block. Neighbouring panes of the same colour merge into one window."},
        {CRAFTING_TABLE, 0, -1, nullptr, nullptr,
         "Antippen oeffnet die Liste aller Rezepte. Nimmt Zutaten auch aus Truhen im Umkreis von 16 Bloecken.",
         "Tap to open the list of all recipes. Also takes ingredients from chests within 16 blocks."},
        {FURNACE, 0, -1, nullptr, nullptr,
         "Schmilzt Erz zu Barren, Sand zu Glas, Bruchstein zu Stein und braet Essen. Brennstoff unten, das Ergebnis rechts.",
         "Smelts ore into ingots, sand into glass, cobblestone into stone and cooks food. Fuel below, result on the right."},
        {CHEST, 0, -1, nullptr, nullptr,
         "Lager mit 32 Plaetzen. Pfeile: alles hinein oder heraus. Drei Balken: sortieren.",
         "Storage with 32 slots. Arrows: move everything in or out. Three bars: sort."},
        {PHANTOM_CHEST, 0, -1, nullptr, nullptr,
         "Alle Phantomtruhen teilen sich einen Inhalt, egal wo sie stehen.",
         "All phantom chests share one content, wherever they are."},
        {ANVIL, 0, -1, nullptr, nullptr,
         "Zweite Werkbank fuer Werkzeuge, Schwerter und Ruestung ab Diamant und fuer die Schattenteile. Siehe Grundlagen: Amboss und Schattenteile.",
         "Second crafting table for tools, swords and armor from diamond up and for the shadow gear. See basics: anvil and shadow gear."},
        {RECYCLER, 0, -1, nullptr, nullptr,
         "Zerlegt Werkzeuge, Schwerter und Ruestung in Rohstoffe. Braucht Kohle.",
         "Takes tools, swords and armor apart into materials. Needs coal."},
        {RESPAWN_CORE, 0, -1, nullptr, nullptr,
         "Nach dem Tod erscheinst du am Respawnkern statt am Startpunkt.",
         "After death you appear at the respawn core instead of the spawn point."},
        {TORCH, 0, -1, nullptr, nullptr,
         "Gibt warmes Licht. In der Zweithand oder in der Hand, wenn ihr Platz ausgewaehlt ist, leuchtet sie auch beim Tragen.",
         "Gives warm light. In the offhand, or in your hand while its slot is selected, it also glows while carried."},
        {PHANTOM_TORCH, 0, -1, nullptr, nullptr,
         "Gibt hellblaues Licht, auch beim Tragen in der Zweithand oder ausgewaehlt in der Hand.",
         "Gives light blue light, also while carried in the offhand or selected in your hand."},
        {LADDER, 0, -1, nullptr, nullptr,
         "An eine Wand setzen und hinaufklettern.",
         "Place on a wall and climb up."},
        {WOOD_DOOR, 0, -1, nullptr, nullptr,
         "Antippen oeffnet und schliesst die Tuer. Es gibt sie in allen Holzarten: drei Bretter derselben Holzart uebereinander. Dazu die GLASTUER aus drei Glas, farbige Glastueren aus drei farbigen Glasbloecken einer Farbe und die KUNSTSTOFFTUER aus drei Kunststoffbloecken einer Farbe, jeweils in allen 14 Farben. Alle Tueren funktionieren gleich, durch Glastueren sieht man hindurch.",
         "Tap to open and close the door. It comes in every kind of wood: three planks of the same wood stacked. There is also the GLASS DOOR from three glass, coloured glass doors from three coloured glass blocks of one colour and the PLASTIC DOOR from three plastic blocks of one colour, each in all 14 colours. All doors work the same, glass doors can be seen through."},
        {FENCE, 0, -1, nullptr, nullptr,
         "Verbindet sich mit Nachbarn. Zauntor: antippen zum Oeffnen.",
         "Connects to its neighbours. Fence gate: tap to open."},
        {GLASS_PANE, 0, -1, nullptr, nullptr,
         "Duenne Glasscheibe am Rand oder in der Mitte des Blocks. Mehrere in einem Block: Ecke, T-Form, Kreuz. Siehe Grundlagen: Glasscheiben.",
         "Thin glass pane at the edge or in the middle of the block. Several in one block: corner, T shape, cross. See basics: glass panes."},
        {XITEM, XI_IRON_BARS, -1, nullptr, nullptr,
         "Aus 4 Eisenbarren werden 8 Metallgitter. Sie werden gesetzt wie Glasscheiben: am Rand oder in der Mitte des Blocks, mehrere in einem Block als Ecke, T-Form oder Kreuz. Benachbarte Gitter gehen ineinander ueber. Man kann hindurchsehen, aber nicht hindurchgehen. Am schnellsten mit der Spitzhacke abgebaut. Die Fenster der Basaltfestungen sind damit verschlossen.",
         "4 iron ingots make 8 iron bars. They are placed like glass panes: at the edge or in the middle of the block, several in one block as a corner, T shape or cross. Neighbouring bars join up. You can see through them but not walk through. Mined fastest with a pickaxe. The windows of basalt fortresses are closed with them."},
        {STONE_BRICKS_ITEM, 0, -1, nullptr, nullptr,
         "Aus 4 Stein. Daraus Steinziegeltreppen und Steinziegelstufen. Zwei Stufen ergeben wieder einen Steinziegel.",
         "Made from 4 stone. Used for stone brick stairs and slabs. Two slabs make a stone brick again."},
        {SNOW, 0, -1, nullptr, nullptr,
         "Erde mit Schnee, wie ein Grasblock mit weisser Decke. Liegt im Winterwald. Abgebaut gibt sie Erde und einen Schneeball. Ein Schneeball auf Erde macht sie wieder zu Schnee-Erde.",
         "Dirt covered in snow, like a grass block with a white top. Found in the winter forest. Mining it gives dirt and a snowball. A snowball on dirt turns it back into snowy dirt."},
        {XITEM, XI_SNOW_BLOCK, -1, nullptr, nullptr,
         "Reiner weisser Schnee, aus 4 Schneebaellen. An der Werkbank ergeben 3 Schneebloecke 6 Schneestufen. Zwei Schneestufen uebereinander werden wieder ein Schneeblock.",
         "Pure white snow, made from 4 snowballs. At the crafting table 3 snow blocks make 6 snow slabs. Two snow slabs on top of each other become a snow block again."},
        {PLANK_SLAB, 1, -1, nullptr, nullptr,
         "Halber Block aus Schnee: 3 Schneebloecke ergeben an der Werkbank 6 Schneestufen. Unten oder oben im Block setzbar, wie jede Stufe.",
         "Half block of snow: 3 snow blocks make 6 snow slabs at the crafting table. Can be placed in the lower or upper half of a block, like any slab."},
        {SNOW_BRICKS_ITEM, 0, -1, nullptr, nullptr,
         "Aus 4 Schneebaellen, 4 Stueck. Daraus Schneeziegeltreppen und Schneeziegelstufen. Zwei Stufen ergeben wieder einen Schneeziegel.",
         "Made from 4 snowballs, 4 pieces. Used for snow brick stairs and slabs. Two slabs make a snow brick again."},
        {FURNITURE, 48, -1, nullptr, nullptr,
         "Stellt Moebel her: Stuhl, Hocker, Tisch, Kommode, Bank und Couch in allen Holzarten. Siehe Grundlagen: Moebel und Saegetisch.",
         "Makes furniture: chair, stool, table, dresser, bench and couch in all woods. See basics: furniture and saw table."},
        {0, 0, TILE_OIL, "ERDOEL", "CRUDE OIL",
         "Schwarze Fluessigkeit in kleinen Teichen tief unter der Erde. Fliesst wie Wasser. Mit dem Eimer aufnehmen: guter Brennstoff.",
         "Black liquid in small ponds deep underground. Flows like water. Pick it up with a bucket: good fuel."},
        {JELLY_BLOCK, 0, -1, nullptr, nullptr,
         "Halbdurchsichtig. Wer darauf faellt, nimmt keinen Fallschaden und federt ein paar Mal zurueck.",
         "See-through. Falling onto it causes no fall damage and you bounce back a few times."},
        {COAL_ORE, 0, -1, nullptr, nullptr, "Haeufig im Gestein. Gibt Kohle. Braucht eine Holzspitzhacke.", "Common in rock. Gives coal. Needs a wooden pickaxe."},
        {IRON_ORE, 0, -1, nullptr, nullptr, "Haeufig im Gestein. Im Ofen wird daraus ein Eisenbarren. Braucht eine Steinspitzhacke.",
         "Common in rock. The furnace turns it into an iron ingot. Needs a stone pickaxe."},
        {GOLD_ORE, 0, -1, nullptr, nullptr, "Selten, tief im Gestein. Im Ofen wird daraus ein Goldbarren. Braucht eine Eisenspitzhacke.",
         "Rare, deep in rock. The furnace turns it into a gold ingot. Needs an iron pickaxe."},
        {DIAMOND_ORE, 0, -1, nullptr, nullptr, "Tief unter Wald und Sonnenheide. Gibt Diamanten. Braucht eine Eisenspitzhacke.",
         "Deep under forest and sunheath. Gives diamonds. Needs an iron pickaxe."},
        {FIRE_OPAL_ORE, 0, TILE_FIRE_OPAL_ORE, "FEUEROPALERZ", "FIRE OPAL ORE", "Tief unter dem Rosthain. Gibt Feueropal. Braucht eine Eisenspitzhacke.", "Deep under the rustwood. Gives fire opal. Needs an iron pickaxe."},
        {GLASIT_ORE, 0, -1, nullptr, nullptr, "Tief unter der Wueste. Gibt Glasit. Braucht eine Eisenspitzhacke.", "Deep under the desert. Gives glasit. Needs an iron pickaxe."},
        {FROSTIUM_ORE, 0, -1, nullptr, nullptr, "Tief unter dem Winterwald. Gibt Frostium-Kristalle. Braucht eine Eisenspitzhacke.", "Deep under the winter forest. Gives frostium crystals. Needs an iron pickaxe."},
        {RUBY_ORE, 0, -1, nullptr, nullptr, "Tief unter dem Rubinwald. Gibt Rubine. Braucht eine Eisenspitzhacke.", "Deep under the ruby forest. Gives rubies. Needs an iron pickaxe."},
        {AZURITE_ORE, 0, -1, nullptr, nullptr, "Tief unter dem Azurwald. Gibt Azurit. Braucht eine Eisenspitzhacke.", "Deep under the azure forest. Gives azurite. Needs an iron pickaxe."},
        {AZURITE_ORE, 1, -1, nullptr, nullptr, "Nur auf den fliegenden Inseln, in kleinen Nestern. Gibt Voltarit. Braucht eine Eisenspitzhacke.",
         "Only on the floating islands, in small nests. Gives voltarite. Needs an iron pickaxe."},
    };
    return E;
}

// ---------------- Tiere ----------------
inline int mobIconTile(int m) {
    switch (m) {
        case MOB_SCORPION: return TILE_SC_HEAD; case MOB_PENGUIN: return TILE_PG_FACE; case MOB_BOAR: return TILE_BR_HFRONT;
        case MOB_CROC: return TILE_CR_FACE; case MOB_CRYPT: return TILE_GS_HEAD_F; case MOB_FOX: return TILE_FX_FACE;
        case MOB_CRAB: return TILE_CB_FRONT; case MOB_LYNX: return TILE_LX_FACE; case MOB_GHOST: return TILE_GH_HF;
        case MOB_EAGLE: return TILE_EG_HEADF; case MOB_MUMMY: return TILE_MM_HEAD_F;
        case MOB_TROLL: return TILE_TR0 + SKN_HEAD_F; case MOB_YETI: return TILE_YT0 + SKN_HEAD_F;
        case MOB_SPIDER: return TILE_SPIDER_HEAD; case MOB_QUEEN: return TILE_QUEEN_HEAD;
        case MOB_WALKER: return TILE_WALKER0; case MOB_EYE: return TILE_EYE0;  // ab 1.81
        case MOB_WARDEN: return TILE_EYE0; case MOB_SALTCRAB: return TILE_SALC_FRONT;  // ab 1.85
        case MOB_RFOX: return TILE_RFX0;  // ab 1.89
        case MOB_ORCA: return TILE_ORCA0;  // ab 1.90 (Kopfabschnitt der Seite)
        case MOB_SFOX: return TILE_SFX0;  // ab 2.06
        default: return TILE_JF_SIDE;  // ab 1.75
    }
}
struct MobText { const char* nameDe; const char* nameEn; const char* de; const char* en; };
inline const MobText& mobText(int m) {
    static const MobText T[MOB_COUNT] = {
        {"SKORPION", "SCORPION", "Lebt in der Wueste. Wehrt sich, wenn man ihn angreift. Leben: 200 HP. Schaden: 40 HP je Treffer ohne Ruestung. Beute: 1 bis 3 Chitin und eine Giftflasche, mit der man Schwerter vergiftet.",
         "Lives in the desert. Fights back when attacked. Health: 200 HP. Damage: 40 HP per hit without armour. Drops: 1 to 3 chitin and a poison bottle for poisoning swords."},
        {"PINGUIN", "PENGUIN", "Lebt im Winterwald und watschelt friedlich herum. Friedlich, greift nie an. Leben: 200 HP. Schaden: keiner. Beute: 1 bis 3 Fleisch.",
         "Lives in the winter forest and waddles around. Peaceful, never attacks. Health: 200 HP. Damage: none. Drops: 1 to 3 meat."},
        {"WILDSCHWEIN", "BOAR", "Lebt in Wald und Sonnenheide. Wehrt sich, wenn man es angreift. Leben: 200 HP. Schaden: 40 HP je Treffer ohne Ruestung. Beute: 1 bis 3 Fleisch und 1 bis 3 Leder.",
         "Lives in forest and sunheath. Fights back when attacked. Health: 200 HP. Damage: 40 HP per hit without armour. Drops: 1 to 3 meat and 1 to 3 leather."},
        {"MAGMAKROKODIL", "MAGMA CROCODILE", "Lebt an den Lavaseen tief unter der Erde. Es schwimmt in der Lava, steigt ans Ufer und taucht wieder hinein. Feindlich: Es greift dich an, sobald es dich bemerkt, und folgt dir auch durch die Lava. Leben: 200 HP. Schaden: 60 HP je Biss ohne Ruestung. Beute: 1 bis 3 Fleisch.",
         "Lives at the lava lakes deep underground. It swims in the lava, climbs onto the shore and dives back in. Hostile: it attacks you as soon as it notices you and follows you through the lava too. Health: 200 HP. Damage: 60 HP per bite without armour. Drops: 1 to 3 meat."},
        {"GRUFTSCHREITER", "CRYPT WALKER", "Lauert in dunklen Hoehlen. Feindlich: Er jagt dich mit seinem Eisenschwert. Leben: 200 HP. Schaden: 50 HP je Treffer ohne Ruestung. Beute: zu 25 Prozent sein Eisenschwert, zu 5 Prozent ein Silberschluessel.",
         "Lurks in dark caves. Hostile: it hunts you with its iron sword. Health: 200 HP. Damage: 50 HP per hit without armour. Drops: its iron sword 25 percent of the time, a silver key 5 percent of the time."},
        {"RUBINFUCHS", "RUBY FOX", "Lebt im Rubinwald. Wehrt sich, wenn man ihn angreift. Leben: 200 HP. Schaden: 40 HP je Treffer ohne Ruestung. Beute: 1 bis 3 Fleisch und 1 bis 3 Leder.",
         "Lives in the ruby forest. Fights back when attacked. Health: 200 HP. Damage: 40 HP per hit without armour. Drops: 1 to 3 meat and 1 to 3 leather."},
        {"KRABBE", "CRAB", "Lebt an Straenden und graebt sich ab und zu halb ein. Wehrt sich, wenn man sie angreift. Leben: 200 HP. Schaden: 40 HP je Treffer ohne Ruestung. Beute: 1 bis 3 Chitin.",
         "Lives on beaches and sometimes digs itself in halfway. Fights back when attacked. Health: 200 HP. Damage: 40 HP per hit without armour. Drops: 1 to 3 chitin."},
        {"AZURLUCHS", "AZURE LYNX", "Lebt nur im Azurwald. Wehrt sich, wenn man ihn angreift. Leben: 200 HP. Schaden: 40 HP je Treffer ohne Ruestung. Beute: 1 bis 3 Fleisch und 1 bis 3 Leder.",
         "Lives only in the azure forest. Fights back when attacked. Health: 200 HP. Damage: 40 HP per hit without armour. Drops: 1 to 3 meat and 1 to 3 leather."},
        {"GEIST", "GHOST", "Erscheint nachts im Dunkeln, wo kein Fackellicht hinfaellt, schimmert hellblau und schwebt auf dich zu. Bei Tagesanbruch versinkt er im Boden. Feindlich. Leben: 200 HP. Schaden: 50 HP je Treffer ohne Ruestung. Beute: zu 50 Prozent Ektoplasma.",
         "Appears at night in the dark where no torchlight falls, glows light blue and floats towards you. At dawn it sinks into the ground. Hostile. Health: 200 HP. Damage: 50 HP per hit without armour. Drops: ectoplasm 50 percent of the time."},
        {"GOLDADLER", "GOLDEN EAGLE", "Lebt auf den fliegenden Inseln, sitzt eine Weile und fliegt dann zur naechsten Insel. Wehrt sich, wenn man ihn angreift. Leben: 200 HP. Schaden: 40 HP je Treffer ohne Ruestung. Beute: zu 50 Prozent eine Feder.",
         "Lives on the floating islands, sits for a while and then flies to the next island. Fights back when attacked. Health: 200 HP. Damage: 40 HP per hit without armour. Drops: a feather 50 percent of the time."},
        {"QUALLE", "JELLYFISH", "Treibt in Seen und Fluessen und leuchtet hellblau. Friedlich, greift nie an. Leben: 200 HP. Schaden: keiner. Beute: 1 bis 3 Quallengelee.",
         "Drifts in lakes and rivers and glows light blue. Peaceful, never attacks. Health: 200 HP. Damage: none. Drops: 1 to 3 jelly goo."},
        {"MUMIE", "MUMMY", "Steigt nachts in der Wueste aus dem Sand, streckt die Arme nach vorn und schlurft auf dich zu. Bei Tagesanbruch versinkt sie wieder. Feindlich. Leben: 200 HP. Schaden: 50 HP je Treffer ohne Ruestung. Beute: 0 bis 3 Stoff.",
         "Rises from the sand in the desert at night, stretches its arms forward and shuffles towards you. At dawn it sinks back into the sand. Hostile. Health: 200 HP. Damage: 50 HP per hit without armour. Drops: 0 to 3 cloth."},
        {"TROLL", "TROLL", "Streift nachts durch alle Waelder und die Sonnenheide und jagt dich. Gross, zaeh und langsam. Durch Tueren, die nur zwei Bloecke hoch sind, passt er nicht. Bei Tagesanbruch versinkt er im Boden. Feindlich. Leben: 300 HP. Schaden: 50 HP je Schlag ohne Ruestung. Beute: 1 bis 3 Leder.",
         "Roams all forests and the sunheath at night and hunts you. Big, tough and slow. It does not fit through doors only two blocks high. At dawn it sinks into the ground. Hostile. Health: 300 HP. Damage: 50 HP per hit without armour. Drops: 1 to 3 leather."},
        {"YETI", "YETI", "Taucht nachts im Winterwald auf und jagt dich. So gross wie der Troll, durch Tueren, die nur zwei Bloecke hoch sind, passt er nicht. Bei Tagesanbruch versinkt er im Schnee. Feindlich. Leben: 300 HP. Schaden: 50 HP je Schlag ohne Ruestung. Beute: 1 bis 3 Schneebaelle und 1 bis 2 Leder.",
         "Appears in the winter forest at night and hunts you. As big as the troll, it does not fit through doors only two blocks high. At dawn it sinks into the snow. Hostile. Health: 300 HP. Damage: 50 HP per hit without armour. Drops: 1 to 3 snowballs and 1 to 2 leather."},
        {"SPINNE", "SPIDER", "Lebt in der Spinnenhoehle, ein paar davon rund um die Koenigin. Greift dich sofort an und klettert dir die Waende hinterher. Flink, aber schwach. Feindlich. Leben: 60 HP. Schaden: 20 HP je Biss ohne Ruestung. Beute: 1 bis 3 Chitin.",
         "Lives in the spider cave, a few of them around the queen. Attacks you at once and climbs walls to follow you. Quick but weak. Hostile. Health: 60 HP. Damage: 20 HP per bite without armour. Drops: 1 to 3 chitin."},
        {"SPINNENKOENIGIN", "SPIDER QUEEN", "Bewacht ihr Nest tief in der Spinnenhoehle, klettert und hat ein paar kleine Spinnen bei sich. Ein Gegner wie ein Boss, oben zeigt eine Leiste ihr Leben. Jedes Nest hat nur eine Koenigin. Feindlich. Leben: 800 HP. Schaden: 80 HP je Biss ohne Ruestung. Beute: 3 bis 5 Chitin und das violette Spinnenherz.",
         "Guards her nest deep in the spider cave, climbs and keeps a few small spiders around her. A boss-like enemy, a bar at the top shows her health. Each nest has only one queen. Hostile. Health: 800 HP. Damage: 80 HP per bite without armour. Drops: 3 to 5 chitin and the violet spider heart."},
        {"BASALTKOLOSS", "BASALT COLOSSUS", "Lebt nur im Schwefelbruch: ein aufrechter Riese, etwa vier Bloecke hoch, mit breiten weissen Salzschultern, langen Armen und gruenen Spalten im Brustkorb. Er geht langsam ueber Plateaus und Bruecken. Bemerkt er dich, kommt er naeher, bleibt kurz stehen und holt mit dem rechten Arm aus. Dann macht er einen langen Schritt nach vorn und schlaegt zu, dazu ein starker Rueckstoss, auf einer schmalen Bruecke oft toedlich. Weiche zurueck, sobald er ausholt. Feindlich. Leben: 400 HP, jeder Treffer gegen ihn zaehlt nur halb. Schaden: 300 HP je Schlag ohne Ruestung, mit der Schattenruestung 45 HP. Beute: 1 bis 3 Basalt und zur Haelfte ein Schwefelkristall.",
         "Lives only in the sulfur rift: an upright giant about four blocks tall, with broad white salt shoulders, long arms and green slits in its chest. It walks slowly across plateaus and bridges. When it notices you it comes closer, stops for a moment and draws back its right arm. Then it takes a long step forward and strikes, with a strong knockback that is often deadly on a narrow bridge. Back off as soon as it draws back. Hostile. Health: 400 HP, every hit against it counts only half. Damage: 300 HP per hit without armour, 45 HP with the shadow armour. Drops: 1 to 3 basalt and half of the time a sulfur crystal."},
        {"GLIMMAUGE", "GLIMMER EYE", "Schwebt im Schwefelbruch ein paar Bloecke ueber dem Boden: ein gruener Kern mit dunkler Pupille, um den drei Steinscherben kreisen. Es haelt Abstand. Kurz bevor es eine Nebelkugel abschiesst, ziehen sich die Scherben eng um den Kern zusammen, dann fliegt die Kugel auf dich zu. Hinter Felsen bist du sicher. Feindlich. Leben: 400 HP, jeder Treffer dagegen zaehlt nur halb. Schaden: 160 HP je Nebelkugel ohne Ruestung, mit der Schattenruestung 24 HP. Beute: 1 bis 2 Schwefelkristalle.",
         "Floats a few blocks above the ground in the sulfur rift: a green core with a dark pupil, circled by three stone shards. It keeps its distance. Just before it fires a mist orb the shards pull in tight around the core, then the orb flies at you. Behind rock you are safe. Hostile. Health: 400 HP, every hit against it counts only half. Damage: 160 HP per mist orb without armour, 24 HP with the shadow armour. Drops: 1 to 2 sulfur crystals."},
        {"BASALTKOENIG", "BASALT KING", "Der Endgegner des Schwefelbruchs. Er wartet in der grossen Halle am Ende jeder Basaltfestung und erscheint, sobald man die Halle betritt. Anderthalbmal so gross wie der Basaltkoloss und breiter, mit weissen Salzschultern, statt des Gesichts das gruene Auge des Glimmauges, um seinen Kopf kreisen drei Scherben. Im Nahkampf holt er aus und schlaegt mit einem langen Schritt zu, dazu ein starker Rueckstoss. Auf Abstand hebt er die Arme, die Scherben ziehen sich zusammen, dann schiesst er drei Nebelkugeln im Faecher. Solange man weniger als 20 Bloecke von ihm entfernt ist, zeigt oben eine Leiste sein Leben. Verlaesst man den Kampf oder die Welt, behaelt er sein Leben. Feindlich. Leben: 4000 HP. Schaden: 120 HP je Schlag und 70 HP je Nebelkugel ohne Ruestung, mit der Schattenruestung 18 und etwa 10 HP. Wer ihn besiegt, dessen gerade getragene Ruestung wird unzerstoerbar und schimmert danach violett, im Inventar und an der Figur. Dazu 8 bis 12 Schwefelkristalle, 4 Basalt und immer genau ein Schwefelkern, aus dem sich der Schwefelstab herstellen laesst. Jede Festung hat nur einen Basaltkoenig, besiegt bleibt die Halle leer.",
         "The final boss of the sulfur rift. It waits in the great hall at the end of every basalt fortress and appears as soon as you enter the hall. One and a half times as tall as the basalt colossus and broader, with white salt shoulders, the green eye of the glimmer eye instead of a face, and three shards circling its head. Up close it draws back and strikes with a long step and a strong knockback. At a distance it raises its arms, the shards pull in, and it fires three mist orbs in a fan. While you are less than 20 blocks away a bar at the top shows its health. If you leave the fight or the world it keeps its health. Hostile. Health: 4000 HP. Damage: 120 HP per hit and 70 HP per mist orb without armour, 18 and about 10 HP with the shadow armour. Whoever defeats it gets their currently worn armour made unbreakable, and from then on it shimmers violet, in the inventory and on the figure. It also drops 8 to 12 sulfur crystals, 4 basalt and always exactly one sulfur core, from which the sulfur wand can be made. Each fortress has only one basalt king, once defeated the hall stays empty."},
        {"SALZKRABBE", "SALT CRAB", "Lebt nur im Schwefelbruch an den Ufern, wo Salz am Sud liegt, und entfernt sich nicht weit davon. Ein salzweisser Panzer, sonst wie die Krabbe am Strand: trippelt herum und graebt sich ab und zu ein. Wehrt sich, wenn man sie angreift. Leben: 200 HP. Schaden: 40 HP je Treffer ohne Ruestung. Beute: 1 bis 3 Chitin.",
         "Lives only in the sulfur rift, on the shores where salt lies next to the sud, and does not stray far from it. A salt-white shell, otherwise like the crab on the beach: it scuttles around and digs itself in now and then. Fights back when attacked. Health: 200 HP. Damage: 40 HP per hit without armour. Drops: 1 to 3 chitin."},
        {"FUCHS", "FOX", "Lebt nur im Rosthain: ein Fuchs in Fuchsfarben, rotorange mit heller Brust, dunklen Pfoten und weisser Schwanzspitze. Wehrt sich, wenn man ihn angreift. Leben: 200 HP. Schaden: 40 HP je Treffer ohne Ruestung. Beute: 1 bis 3 Fleisch und 1 bis 3 Leder.",
         "Lives only in the rustwood: a fox in fox colours, red-orange with a light chest, dark paws and a white tail tip. Fights back when attacked. Health: 200 HP. Damage: 40 HP per hit without armour. Drops: 1 to 3 meat and 1 to 3 leather."},
        {"ORCA", "ORCA", "Lebt im Ozean, in tiefem Wasser: schwarz mit weissem Bauch und weissem Fleck hinter dem Auge, eine hohe Rueckenflosse, etwa vier Bloecke lang. Schwimmt in allen Tiefen umher, taucht ab und zu auf und ruft leise, was man nur in seiner Naehe im Wasser hoert. Wehrt sich, wenn man ihn angreift: Dann verfolgt er dich eine halbe Minute lang im Wasser. An Land kann er nicht. Leben: 500 HP. Schaden: 60 HP je Biss ohne Ruestung. Beute: 8 bis 16 Walfett.",
         "Lives in the ocean, in deep water: black with a white belly and a white patch behind the eye, a tall dorsal fin, about four blocks long. Swims around at all depths, surfaces now and then and calls softly, which you only hear in the water close to it. Fights back when attacked: then it chases you through the water for half a minute. It cannot go on land. Health: 500 HP. Damage: 60 HP per bite without armour. Drops: 8 to 16 whale blubber."},
        {"SCHNEEFUCHS", "SNOW FOX", "Lebt im Winterwald, oft neben Pinguinen: ein kleiner Fuchs mit weissem Fell, das im Schnee kaum auffaellt, grauen Pfoten und dunkler Nase. Wehrt sich, wenn man ihn angreift. Leben: 200 HP. Schaden: 40 HP je Treffer ohne Ruestung. Beute: 1 bis 3 Fleisch und 1 bis 3 Leder.",
         "Lives in the winter forest, often next to penguins: a small fox with white fur that barely stands out in the snow, grey paws and a dark nose. Fights back when attacked. Health: 200 HP. Damage: 40 HP per hit without armour. Drops: 1 to 3 meat and 1 to 3 leather."},
    };
    return T[std::max(0, std::min(MOB_COUNT - 1, m))];
}

// ---------------- Beschreibung je Gegenstand ----------------
// Werkzeuge, Schwerter und Rüstung brauchen keinen Text (Werte und Wirkung kommen aus den Tabellen); alle anderen hier.
// ab 1.75 Höhlenfunde (Sorte im dmg)
inline void xitemDesc(int k, const char*& de, const char*& en) {
    if (isGlassStairX(uint16_t(k))) {  // ab 1.93
        de = "An der Werkbank aus 6 Glas 4 Glastreppen, aus 6 farbigen Glasbloecken einer Farbe 4 Treppen in dieser Farbe. Man sieht hindurch wie durch Glas. Sie liegt wie andere Treppen, haengt auch umgedreht und bildet mit Nachbartreppen Ecken. Faellt beim Abbau als sie selbst heraus.";
        en = "At the crafting table 6 glass make 4 glass stairs, 6 coloured glass of one colour make 4 stairs in that colour. You can see through them like glass. They sit like other stairs, can hang upside down and form corners with neighbouring stairs. Breaking them drops the stairs.";
        return;
    }
    if (isGlassSlabX(uint16_t(k))) {
        de = "An der Werkbank aus 3 Glas 6 Glasstufen, aus 3 farbigen Glasbloecken einer Farbe 6 Stufen in dieser Farbe. Ein halber Block zum Durchsehen, liegt an der angetippten Seite. Zwei passende Stufen ergeben einen ganzen Glasblock. Faellt beim Abbau als sie selbst heraus.";
        en = "At the crafting table 3 glass make 6 glass slabs, 3 coloured glass of one colour make 6 slabs in that colour. A see-through half block that sits on the tapped side. Two matching slabs make a full glass block. Breaking one drops the slab.";
        return;
    }
    switch (k) {
        case XI_SEED0: case XI_SEED0 + 1: case XI_SEED0 + 2: case XI_SEED0 + 3: case XI_SEED0 + 4:
            de = "Liegt in den Truhen der unterirdischen Raeume. Auf jede Erde und jedes Gras saeen, Gras wird dabei zu Erde. Nach 20 bis 30 Stunden Spielzeit ist die Pflanze reif und gibt beim Ernten 1 Gemuese und 1 bis 2 Samen.";
            en = "Found in the chests of the underground rooms. Sow it on any dirt and any grass, the grass turns into dirt. After 20 to 30 hours of game time the plant is ripe and gives 1 vegetable and 1 to 2 seeds when harvested."; break;
        case XI_VEG0: case XI_VEG0 + 1: case XI_VEG0 + 2: case XI_VEG0 + 3: case XI_VEG0 + 4:
            de = "Waechst aus seinem Samen. Gegessen heilt es 10 HP. Alle fuenf Gemuesesorten zusammen ergeben eine Gemuesesuppe.";
            en = "Grows from its seeds. Eaten, it heals 10 HP. All five kinds of vegetable together make a vegetable soup."; break;
        case XI_SOUP:
            de = "Aus Brokkoli, Bohnen, Blumenkohl, Karotte und Tomate, je eines. Heilt 100 HP und macht dich einen ganzen Tag lang 15 Prozent staerker und 15 Prozent schneller. Wie lange es noch wirkt, steht im Inventar oben neben dem Helm.";
            en = "Made from broccoli, beans, cauliflower, carrot and tomato, one of each. Heals 100 HP and makes you 15 percent stronger and 15 percent faster for a whole day. The inventory shows how long it lasts, top right next to the helmet slot."; break;
        case XI_BASALT: de = "Das Gesteim Schwefelbruch, entsteht auch, wenn Lava auf Schwefelsud trifft. Daraus werden Basaltziegel, Basalttreppen und Basaltstufen.";
                        en = "The rock of the sulfur rift, also forms where lava meets sulfur brew. Makes basalt bricks, basalt stairs and basalt slabs."; break;
        case XI_BASALT_BRICKS: de = "Aus 4 Basalt ergeben sich 4 Basaltziegel. Daraus werden an der Werkbank Treppen und Stufen.";
                               en = "4 basalt make 4 basalt bricks. At the crafting table they make stairs and slabs."; break;
        case XI_SUD_BUCKET: de = "Ein leerer Eimer schoepft eine Quelle Schwefelsud. Ausgegossen fliesst der Sud wie Wasser, auch in der Oberwelt, und ueber ihm steigt gruener Nebel auf. Wer darin steht oder schwimmt, verliert jede Sekunde 10 HP, durch jede Ruestung.";
                            en = "An empty bucket scoops up a source of sulfur brew. Poured out, the brew flows like water, in the overworld too, and green mist rises above it. Standing or swimming in it costs 10 HP every second, through any armour."; break;
        case XI_CRYSTAL: de = "Waechst im Schwefelbruch an den Ufern und in den Hoehlen und faellt von Basaltkoloss und Glimmauge. Gesetzt leuchtet er hellgruen, auf dem Boden, an der Decke oder an einer Wand. 4 Kristalle ergeben einen Schwefelblock, mit einem Stock 4 Schwefelfackeln.";
                         en = "Grows in the sulfur rift on the shores and in the caves and drops from basalt colossi and glimmer eyes. Placed on the floor, the ceiling or a wall, it glows light green. 4 crystals make a sulfur block, with a stick 4 sulfur torches."; break;
        case XI_SALT: de = "Salz aus dem Schwefelbruch.";
                      en = "Salt from the sulfur rift."; break;
        case XI_SULFUR_BLOCK: de = "Aus 4 Schwefelkristallen. Schwefeladern im Basalt des Schwefelbruchs bestehen daraus. 4 Schwefelbloecke ergeben 4 Schwefelziegel.";
                              en = "Made from 4 sulfur crystals. Sulfur veins in the basalt of the sulfur rift are made of it. 4 sulfur blocks make 4 sulfur bricks."; break;
        case XI_SULFUR_BRICKS: de = "Aus 4 Schwefelbloecken ergeben sich 4 Schwefelziegel. Daraus werden an der Werkbank Schwefelziegeltreppen und Schwefelziegelstufen.";
                               en = "4 sulfur blocks make 4 sulfur bricks. At the crafting table they make sulfur brick stairs and slabs."; break;
        case XI_SULFUR_CORE: de = "Laesst der Basaltkoenig fallen, immer genau einen. Mit 2 Stoecken wird daraus an der Werkbank der Schwefelstab, mit 1 Garn die Schwefelkette.";
                             en = "Dropped by the basalt king, always exactly one. With 2 sticks it becomes the sulfur wand at the crafting table, with 1 yarn the sulfur necklace."; break;
        case XI_RUST_GRASS_SEED: de = "Fallen beim Abbau von Gras im Rosthain und von Rostgrasbloecken, wie die anderen Grassamen. Auf Erde saeen: wird zum Rostgrasblock. Mit 4 weissem Granulat entsteht oranges Granulat.";
                                 en = "Dropped when breaking grass in the rustwood and rust grass blocks, like the other grass seeds. Sow on dirt: becomes a rust grass block. With 4 white granulate it makes orange granulate."; break;
        case XI_RHODO: de = "Rosa gebaendertes Gestein der Oberwelt. Liegt wie die anderen besonderen Gesteine in Blasen von 16 bis 32 Bloecken im Stein, ueberall unter der Erde und gleich haeufig. Braucht eine Spitzhacke. Daraus werden Ziegel, Treppen und Stufen.";
                       en = "Pink banded rock of the overworld. Like the other special rocks it lies in pockets of 16 to 32 blocks inside the stone, everywhere underground and just as often. Needs a pickaxe. Makes bricks, stairs and slabs."; break;
        case XI_RHODO_BRICKS: de = "Aus 4 Rhodochrosit ergeben sich 4 Rhodochrositziegel. Daraus werden an der Werkbank Treppen und Stufen.";
                              en = "4 rhodochrosite make 4 rhodochrosite bricks. At the crafting table they make stairs and slabs."; break;
        case XI_RHODO_STAIRS: de = "An der Werkbank aus 6 Rhodochrosit, 4 Stueck."; en = "At the crafting table from 6 rhodochrosite, 4 pieces."; break;
        case XI_RHODO_BRICK_STAIRS: de = "An der Werkbank aus 6 Rhodochrositziegeln, 4 Stueck."; en = "At the crafting table from 6 rhodochrosite bricks, 4 pieces."; break;
        case XI_RHODO_SLAB: de = "An der Werkbank aus 3 Rhodochrosit, 6 Stueck. Zwei passende Stufen ergeben wieder einen ganzen Block."; en = "At the crafting table from 3 rhodochrosite, 6 pieces. Two matching slabs make a full block again."; break;
        case XI_RHODO_BRICK_SLAB: de = "An der Werkbank aus 3 Rhodochrositziegeln, 6 Stueck. Zwei passende Stufen ergeben wieder einen ganzen Block."; en = "At the crafting table from 3 rhodochrosite bricks, 6 pieces. Two matching slabs make a full block again."; break;
        case XI_RUST_GRASS: de = "Orange-braunes Gras wie im Rosthain. Entsteht aus Rostgrassamen auf Erde. Beim Abbau gibt es Erde und manchmal Rostgrassamen.";
                            en = "Orange-brown grass like in the rustwood. Grows from rust grass seeds on dirt. Breaking it gives dirt and sometimes rust grass seeds."; break;
        case XI_SILVER_KEY: de = "Laesst ein Gruftschreiter manchmal fallen, zu 5 Prozent. Oeffnet eine verschlossene Truhe der unterirdischen Raeume und wird dabei verbraucht, siehe VERSCHLOSSENE TRUHEN.";
                            en = "Sometimes dropped by a crypt walker, 5 percent of the time. Opens one locked chest of the underground rooms and is used up, see LOCKED CHESTS."; break;
        case XI_WHALE_FAT: de = "Vom Orca, 8 bis 16 Stueck. Brennt im Ofen so lange wie Kohle, 80 Sekunden, und treibt wie Kohle den Polymerisator an.";
                           en = "From the orca, 8 to 16 pieces. Burns in the furnace as long as coal, 80 seconds, and powers the polymerizer like coal."; break;
        case XI_SULFUR_NECKLACE: de = "Aus dem Schwefelkern und 1 Garn. Als Accessoire getragen schadet dir der Schwefelsud nicht mehr. Unter der Oberflaeche geht trotzdem die Luft aus.";
                                 en = "Made from the sulfur core and 1 yarn. Worn as an accessory, sulfur brew no longer harms you. Below the surface you still run out of air."; break;
        case XI_IRON_BARS: de = "Aus 4 Eisenbarren werden 8 Metallgitter. Gesetzt wie Glasscheiben, man sieht hindurch, kommt aber nicht hindurch.";
                           en = "4 iron ingots make 8 iron bars. Placed like glass panes, you can see through them but not pass."; break;
        case XI_SNOW_BLOCK: de = "Reiner weisser Schnee, aus 4 Schneebaellen. 3 Schneebloecke ergeben an der Werkbank 6 Schneestufen.";
                            en = "Pure white snow, made from 4 snowballs. At the crafting table 3 snow blocks make 6 snow slabs."; break;
        case XI_SULFUR_TORCH: de = "Aus einem Stock und einem Schwefelkristall werden 4 Stueck. Leuchtet so hell wie eine Fackel, aber hellgruen. Auf den Boden oder an eine Wand setzen, oder in die Zweithand nehmen.";
                              en = "A stick and a sulfur crystal make 4. Shines as bright as a torch, but light green. Place it on the floor or on a wall, or hold it in the off hand."; break;
        case XI_CAN: de = "Aus einem leeren Eimer und 2 Eisenbarren an der Werkbank. In der Hand erscheint der Knopf GIESSEN: Er macht 3 mal 3 Bloecke Erde nass, Gemuese darauf waechst bis zur naechsten Stufe 30 Prozent schneller. Regen giesst Beete unter freiem Himmel von selbst.";
                     en = "Made from an empty bucket and 2 iron ingots at the crafting table. Holding it shows the WATER button: it wets 3 by 3 blocks of dirt, and vegetables on it grow 30 percent faster until their next stage. Rain waters beds under the open sky by itself."; break;
        case XI_CRUSHER: de = "Werkstation aus 6 Eisenbarren und 8 Bruchstein. Oben Stein, Bruchstein oder Kies hinein, unten Brennstoff wie im Ofen: Stein und Bruchstein werden zu Kies, Kies wird zu Sand. 10 Sekunden je Stueck, eine Kohle reicht fuer 8 Stueck, ein Stapel von 128 braucht 16 Kohle.";
                         en = "A workstation made from 6 iron ingots and 8 cobblestone. Stone, cobblestone or gravel goes in at the top, fuel at the bottom as in the furnace: stone and cobblestone become gravel, gravel becomes sand. 10 seconds each, one coal is enough for 8, a stack of 128 needs 16 coal."; break;
        case XI_HEART: de = "Laesst nur die Spinnenkoenigin fallen, einmal je Nest. Mit 1 Garn wird daraus die Spinnenkette.";
                       en = "Only the spider queen drops it, once per nest. With 1 yarn it becomes the spider necklace."; break;
        case XI_SPIDER_NECKLACE: de = "Aus dem Spinnenherz und 1 Garn. Als Accessoire getragen kletterst du jede Wand hoch wie an einer Leiter, und die Haende bleiben frei. Ersetzt die frueheren Kletterkrallen.";
                                 en = "Made from the spider heart and 1 yarn. Worn as an accessory, it lets you climb any wall like a ladder, with your hands free. Replaces the former climbing claws."; break;
        case XI_VIOLET_SEEDS: de = "Fallen beim Abbauen von violettem Gras aus der Pilzhoehle. Auf Erde gesetzt wird daraus violettes Gras, das sich wie Gras auf Erde ausbreitet. Wildgrassamen darauf lassen hohes violettes Gras wachsen.";
                              en = "Drop when mining violet grass from the mushroom cave. Placed on dirt they turn it into violet grass, which spreads over dirt like grass. Wild grass seeds on it grow tall violet grass."; break;
        default: de = "Waechst in der Pilzhoehle und leuchtet dort violett, Grosspilze lassen beim Faellen ein paar fallen. In der Hand erscheint der Knopf ESSEN: gegessen gibt er 4 Minuten Nachtsicht und 10 HP. Wie lange die Nachtsicht noch haelt, steht im Inventar rechts neben den Accessoire-Plaetzen.";
                 en = "Grows in the mushroom cave and glows violet there, giant mushrooms drop a few when felled. Holding it shows the EAT button: eaten, it gives 4 minutes of night vision and 10 HP. The inventory shows how long the night vision lasts, to the right of the accessory slots."; break;
    }
}
inline bool itemDesc(uint8_t t, const char*& de, const char*& en) {
    de = en = nullptr;
    switch (t) {
        case STICK: de = "Grundzutat fuer Werkzeuge, Fackeln, Zauberstaebe und mehr. Brennt 5 Sekunden."; en = "Basic ingredient for tools, torches, wands and more. Burns for 5 seconds."; break;
        case COAL: de = "Aus Kohleerz. Bester Brennstoff fuer Ofen und Recycler, 80 Sekunden. Zutat fuer Fackeln."; en = "From coal ore. Best fuel for furnace and recycler, 80 seconds. Ingredient for torches."; break;
        case IRON_INGOT: de = "Aus Eisenerz im Ofen. Fuer Eisenwerkzeuge, Eisenruestung, Recycler und Respawnkern."; en = "From iron ore in the furnace. For iron tools, iron armor, recycler and respawn core."; break;
        case GOLD_INGOT: de = "Aus Golderz im Ofen."; en = "From gold ore in the furnace."; break;
        case DIAMOND: de = "Aus Diamanterz. Fuer Diamantwerkzeuge und -ruestung, Recycler und Respawnkern."; en = "From diamond ore. For diamond tools and armor, recycler and respawn core."; break;
        case FIRE_OPAL: de = "Edelstein aus Feueropalerz unter dem Rosthain. Fuer Feueropal-Werkzeuge und -Ruestung, die volle Ruestung macht immun gegen Feuer und Lava. 9 davon ergeben einen Feuerkern."; en = "Gem from fire opal ore under the rustwood. For fire opal tools and armour, the full armour makes you immune to fire and lava. 9 make a fire core."; break;
        case GLASIT: de = "Edelstein aus Glasiterz unter der Wueste."; en = "Gem from glasit ore under the desert."; break;
        case FROSTIUM: de = "Edelstein aus Frostiumerz unter dem Winterwald. 9 davon ergeben einen Frostkern."; en = "Gem from frostium ore under the winter forest. 9 make a frost core."; break;
        case RUBY: de = "Edelstein aus Rubinerz unter dem Rubinwald."; en = "Gem from ruby ore under the ruby forest."; break;
        case AZURITE: de = "Edelstein aus Azuriterz unter dem Azurwald."; en = "Gem from azurite ore under the azure forest."; break;
        case VOLTARITE: de = "Edelstein aus Voltariterz, nur auf den fliegenden Inseln. 9 davon ergeben einen Blitzkern."; en = "Gem from voltarite ore, only on the floating islands. 9 make a lightning core."; break;
        case WOOD_DOOR: de = "Tuer zum Setzen. Antippen oeffnet und schliesst sie. An der Werkbank aus drei Brettern einer Holzart, drei Glas, drei farbigen Glasbloecken oder drei Kunststoffbloecken einer Farbe, die Tuer hat dann deren Aussehen. Glastueren sind durchsichtig."; en = "Door to place. Tap to open and close. At the crafting table from three planks of one wood, three glass, three coloured glass or three plastic blocks of one colour, the door then looks like them. Glass doors are see-through."; break;
        case MEAT: de = "Von Tieren. Roh heilt es 20 HP, im Ofen gebraten 80 HP."; en = "From animals. Raw it heals 20 HP, cooked in the furnace 80 HP."; break;
        case COOKED_MEAT: de = "Gebratenes Fleisch heilt 80 HP."; en = "Cooked meat heals 80 HP."; break;
        case POISON_BOTTLE: de = "Vom Skorpion. Im Inventar auf ein Schwert ziehen: es ist dann vergiftet, getroffene Tiere verlieren jede Sekunde Leben."; en = "From the scorpion. Drag it onto a sword in the inventory: the sword is poisoned, hit animals then lose health every second."; break;
        case CHITIN: de = "Von Skorpion, Krabbe, Spinne und Spinnenkoenigin. 4 davon ergeben einen Chitinverband."; en = "From scorpion, crab, spider and spider queen. 4 make a chitin bandage."; break;
        case CHITIN_BANDAGE: de = "Heilt alle fehlenden Lebenspunkte. In der Hand erscheint der Knopf VERBINDEN: Die Figur wickelt den Verband etwa zweieinhalb Sekunden lang um, erst dann wirkt er. Wer dabei wechselt, bricht ab und behaelt ihn."; en = "Heals all missing health. Holding it shows the BANDAGE button: the character wraps the bandage on for about two and a half seconds, only then does it work. Switching away cancels and keeps it."; break;
        case LEATHER: de = "Von Wildschwein, Rubinfuchs und Azurluchs. Fuer den Rucksack und die Steinschleuder."; en = "From boar, ruby fox and azure lynx. For the backpack and the slingshot."; break;
        case YARN: de = "Aus reifer Baumwolle. Fuer Ketten, Angel, Stoff und Rucksack."; en = "From ripe cotton. For necklaces, fishing rod, cloth and backpack."; break;
        case COTTON_SEED: de = "Auf Gras oder Erde saeen. Nach 5 Minuten ist die Baumwolle reif und gibt Garn."; en = "Sow on grass or dirt. After 5 minutes the cotton is ripe and gives yarn."; break;
        case BACKPACK: de = "Auf seinen eigenen Platz im Inventar legen: verdoppelt das Inventar. Der Knopf daneben oeffnet ihn."; en = "Put it in its own inventory slot: doubles the inventory. The button next to it opens it."; break;
        case FISHING_ROD: de = "Auf Wasser tippen wirft sie aus. Bringt Fische, selten Bernstein oder ein goldenes Kreuz."; en = "Tap water to cast. Brings fish, rarely amber or a golden cross."; break;
        case AMBER: de = "Selten beim Angeln. Mit Garn wird daraus die Bernsteinkette."; en = "Rarely caught when fishing. With yarn it becomes the amber necklace."; break;
        case FISH: de = "Beim Angeln. Roh heilt er 20 HP, gebraten 80 HP."; en = "Caught when fishing. Raw it heals 20 HP, cooked 80 HP."; break;
        case COOKED_FISH: de = "Gebratener Fisch heilt 80 HP."; en = "Cooked fish heals 80 HP."; break;
        case AMBER_NECKLACE: de = "Als Accessoire getragen: 20 Prozent schneller laufen."; en = "Worn as an accessory: walk 20 percent faster."; break;
        case GOLD_CROSS: de = "Selten beim Angeln. Mit Garn wird daraus die Kreuzkette."; en = "Rarely caught when fishing. With yarn it becomes the cross necklace."; break;
        case CROSS_NECKLACE: de = "Als Accessoire getragen: auf Wasser laufen."; en = "Worn as an accessory: walk on water."; break;
        case FEATHER_NECKLACE: de = "Als Accessoire getragen: kein Fallschaden."; en = "Worn as an accessory: no fall damage."; break;
        case BOLT_NECKLACE: de = "Als Accessoire getragen: Doppelsprung, in der Luft noch einmal springen."; en = "Worn as an accessory: double jump, jump once more in the air."; break;
        case GRASS_SEED: de = "Auf Erde saeen: wird zu Gras."; en = "Sow on dirt: becomes grass."; break;
        case RUBY_GRASS_SEED: de = "Auf Erde saeen: wird zu Rubingras."; en = "Sow on dirt: becomes ruby grass."; break;
        case AZURE_GRASS_SEED: de = "Auf Erde saeen: wird zu Azurgras."; en = "Sow on dirt: becomes azure grass."; break;
        case YELLOW_GRASS_SEED: de = "Auf Erde saeen: wird zu gelbem Gras."; en = "Sow on dirt: becomes yellow grass."; break;
        case WILD_GRASS_SEED: de = "Auf jeden Grasblock saeen: dort waechst Wildgras."; en = "Sow on any grass block: wild grass grows there."; break;
        case ECTOPLASM: de = "Vom Geist. Fuer Phantomfackel und Phantomtruhe. Drei in einer Reihe ergeben 16 Leuchtstaebe."; en = "From the ghost. For phantom torch and phantom chest. Three in a row make 16 glowsticks."; break;
        case FEATHER: de = "Vom Goldadler. Mit Garn wird daraus die Federkette."; en = "From the golden eagle. With yarn it becomes the feather necklace."; break;
        case SLINGSHOT: de = "Schiesst kleine Steine, 40 Schaden, einmal je Sekunde. Die Steine kommen aus dem Inventar."; en = "Shoots small stones, 40 damage, once per second. The stones come from the inventory."; break;
        case PEBBLE: de = "Munition fuer die Steinschleuder."; en = "Ammunition for the slingshot."; break;
        case CLOTH: de = "Aus Garn. Fuer den Heissluftballon."; en = "Made from yarn. For the hot-air balloon."; break;
        case BALLOON: de = "Auf den Boden setzen und einsteigen. Fliegt mit der Hoehenleiste auf und ab."; en = "Place on the ground and get in. Flies up and down with the height control."; break;
        case JELLY_GOO: de = "Von der Qualle. 9 davon ergeben einen Geleeblock, drei in einer Reihe 16 Leuchtstaebe."; en = "From the jellyfish. 9 make a jelly block, three in a row make 16 glowsticks."; break;
        case XITEM: de = "Hoehlenfund aus der Spinnen- oder Pilzhoehle."; en = "A find from the spider or mushroom cave."; break;
        case FIRE_CORE: de = "Aus 9 Feueropal. Zutat fuer den Feuerstab."; en = "Made from 9 fire opal. Ingredient for the fire wand."; break;
        case FROST_CORE: de = "Aus 9 Frostium. Zutat fuer den Froststab."; en = "Made from 9 frostium. Ingredient for the frost wand."; break;
        case BOLT_CORE: de = "Aus 9 Voltarit. Zutat fuer Blitzstab und Blitzkette."; en = "Made from 9 voltarite. Ingredient for the lightning wand and necklace."; break;
        case FIRE_WAND: de = "Schiesst eine Feuerkugel: 70 Schaden, das Ziel brennt 3 Sekunden. Kostet 50 Mana."; en = "Shoots a fireball: 70 damage, the target burns for 3 seconds. Costs 50 mana."; break;
        case FROST_WAND: de = "Schiesst eine Frostkugel: 70 Schaden, das Ziel ist 3 Sekunden langsamer. Kostet 50 Mana."; en = "Shoots a frost ball: 70 damage, the target is slower for 3 seconds. Costs 50 mana."; break;
        case BOLT_WAND: de = "Ein Blitz trifft sofort: 70 Schaden, das Ziel ist 3 Sekunden gelaehmt. Kostet 50 Mana."; en = "A lightning bolt hits instantly: 70 damage, the target is paralyzed for 3 seconds. Costs 50 mana."; break;
        case SULFUR_WAND: de = "Aus dem Schwefelkern des Basaltkoenigs und 2 Stoecken. Schiesst die Nebelkugel des Glimmauges: 140 Schaden, doppelt so viel wie die anderen Staebe, danach Gift: 3 Sekunden lang 20 Schaden je Sekunde. Kostet 50 Mana.";
                          en = "Made from the sulfur core of the basalt king and 2 sticks. Shoots the mist orb of the glimmer eye: 140 damage, twice as much as the other wands, then poison: 20 damage per second for 3 seconds. Costs 50 mana."; break;
        case GLOWSTICK: de = "Antippen wirft ihn ein paar Meter weit. Am Boden leuchtet er 5 Minuten hellblau. Aufheben durch Abbauen."; en = "Tap to throw it a few metres. On the ground it glows light blue for 5 minutes. Pick it up by mining."; break;
        case STONE_BRICKS_ITEM: de = "Aus 4 Stein, 4 Stueck. Daraus werden Steinziegeltreppen und Steinziegelstufen."; en = "Made from 4 stone, 4 pieces. Used for stone brick stairs and stone brick slabs."; break;
        case SNOW_BRICKS_ITEM: de = "Aus 4 Schneebaellen, 4 Stueck. Daraus werden Schneeziegeltreppen und Schneeziegelstufen."; en = "Made from 4 snowballs, 4 pieces. Used for snow brick stairs and snow brick slabs."; break;
        case POLYMERIZER_ITEM: de = "Macht aus einem Erdoeleimer und einer Kohle oder einem Walfett 16 weisses Kunststoffgranulat. Der leere Eimer bleibt im Feld. Aus 8 Eisenbarren."; en = "Turns an oil bucket and a piece of coal or whale fat into 16 white plastic granulate. The empty bucket stays in the slot. Made from 8 iron ingots."; break;
        case PLASTIC: de = "Kommt aus dem Polymerisator. An der Werkbank faerben und mischen, 14 Farben. Daraus Kunststoffbloecke, Moebel, Lampen und mit Glas farbiges Glas."; en = "Comes from the polymerizer. Dye and mix it at the crafting table, 14 colours. Makes plastic blocks, furniture, lamps and with glass coloured glass."; break;
        case SNOWBALL: de = "Faellt aus Schnee-Erde. Auf einen Erdblock gesetzt wird daraus Schnee-Erde. 4 Schneebaelle ergeben einen Schneeblock oder 4 Schneeziegel."; en = "Drops from snowy dirt. Placed on a dirt block it turns it into snowy dirt. 4 snowballs make a snow block or 4 snow bricks."; break;
        case EMPTY_BUCKET: de = "Aus 5 Eisenbarren. Nimmt eine Quelle aus Wasser, Lava oder Erdoel auf."; en = "Made from 5 iron ingots. Picks up a source of water, lava or crude oil."; break;
        case WATER_BUCKET: de = "Antippen giesst eine Wasserquelle aus. Danach ist der Eimer leer."; en = "Tap to pour out a water source. Afterwards the bucket is empty."; break;
        case LAVA_BUCKET: de = "Antippen giesst eine Lavaquelle aus. Vorsicht, sie brennt."; en = "Tap to pour out a lava source. Careful, it burns."; break;
        case OIL_BUCKET: de = "Antippen giesst eine Erdoelquelle aus. Im Ofen reicht er fuer 128 Stueck, denn er brennt nur, solange etwas im Ofen ist. Danach bleibt der leere Eimer zurueck."; en = "Tap to pour out a crude oil source. In the furnace it lasts for 128 pieces, as it only burns while something is in the furnace. Then the empty bucket remains."; break;
        default: return false;
    }
    return true;
}
// ab 1.69: Möbel (Art aus dem Stapel); Kosten stehen im Sägetisch
inline void furnDesc(int kind, const char*& de, const char*& en) {
    switch (kind) {
        case FK_CHAIR: de = "Antippen zum Hinsetzen. Kostet am Saegetisch 3 Bretter und 2 Stoecke. In allen sieben Holzarten."; en = "Tap to sit down. Costs 3 planks and 2 sticks at the saw table. In all seven woods."; break;
        case FK_STOOL: de = "Antippen zum Hinsetzen. Kostet am Saegetisch 2 Bretter und 2 Stoecke. In allen sieben Holzarten."; en = "Tap to sit down. Costs 2 planks and 2 sticks at the saw table. In all seven woods."; break;
        case FK_TABLE: de = "Ein Block mit vier Beinen. Fackeln koennen darauf stehen. Kostet 3 Bretter und 4 Stoecke. In allen sieben Holzarten."; en = "One block with four legs. Torches can stand on it. Costs 3 planks and 4 sticks. In all seven woods."; break;
        case FK_DRESSER: de = "Zwei Bloecke breit mit vier Schubladen. Fackeln koennen darauf stehen. Kostet 6 Bretter. In allen sieben Holzarten."; en = "Two blocks wide with four drawers. Torches can stand on it. Costs 6 planks. In all seven woods."; break;
        case FK_BENCH: de = "Zwei Bloecke breit, zwei Sitzplaetze. Kostet 4 Bretter und 2 Stoecke. In allen sieben Holzarten."; en = "Two blocks wide, two seats. Costs 4 planks and 2 sticks. In all seven woods."; break;
        case FK_COUCH: de = "Zwei Bloecke breit mit Stoffpolster, zwei Sitzplaetze. Kostet 4 Bretter und 3 Stoff. In allen sieben Holzarten."; en = "Two blocks wide with cloth cushions, two seats. Costs 4 planks and 3 cloth. In all seven woods."; break;
        default: de = "Stellt Moebel her. Oben 3 Eisenbarren, darunter 6 Bretter jeder Holzart. Antippen oeffnet ihn."; en = "Makes furniture. 3 iron ingots on top, 6 planks of any wood below. Tap to open it."; break;
    }
}

}  // namespace hb
