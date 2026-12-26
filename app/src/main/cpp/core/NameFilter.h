#pragma once
// Filter für Spielernamen: Beleidigungen, Sexuelles, Hass, Gewalt, Drogen, Kontaktdaten und reservierte Namen, deutsch und
// englisch. Erzeugt aus verbotene_namen.txt (liegt daneben; beide Dateien zusammen ändern). Aufruf: if (!namefilter::allowed(name)) ... Namen ablehnen.
#include <cctype>
#include <cstdint>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace namefilter {

// überall im Namen verboten
inline const std::vector<std::string>& parts() {
    static const std::vector<std::string> v = {
        "aarsch", "abgestochen", "abschaum", "abschlachten", "abspritz", "abstechen", "administrator", "adolfh", "alcohol",
        "alcoholic", "alkohol", "alkoholiker", "alqaeda", "alqaida", "amoklaeufer", "amoklauf", "amokmann", "amokschuetze",
        "amphetamin", "analsex", "antichrist", "antisemit", "anusloch", "arischerasse", "arsch", "arschbacke", "arschfick",
        "arschficker", "arschgeige", "arschgesicht", "arschkopf", "arschkriecher", "arschlecker", "arschloch", "arsehole",
        "aryannation", "aryanrace", "ashole", "asozial", "assclown", "assface", "assfuck", "asshat", "asshead", "asshole",
        "asskiss", "asslick", "asswipe", "auschwitz", "auslaenderraus", "ausschwitz", "ausswitz", "autistfuck", "azzhole",
        "babykiller", "badass", "ballsack", "ballsdeep", "barfbag", "bastard", "bastarde", "beaners", "beastiality",
        "behead", "behinda", "behindert", "behinderter", "bekifft", "bellend", "benisdover", "bergenbelsen", "besoffen",
        "besoffener", "bestiality", "betrunken", "bettnaesser", "biatch", "bigboobs", "bigcock", "bigdick", "bigtits",
        "bimbo", "binladen", "biotch", "bitch", "bitches", "bitchfresse", "blasmich", "blodkopf", "blodmann", "bloedian",
        "bloedkuh", "bloedmann", "bloodandhonor", "bloodandhonour", "blowjob", "blutundehre", "bokoharam", "bollocks",
        "bombenleger", "bondage", "boner", "bongs", "boobie", "boobies", "boobs", "bordell", "brazzers", "breivik",
        "bringdichum", "bringmichum", "brueste", "brustwarze", "btch", "buchenwald", "bugger", "bukkake", "bullcrap",
        "bullshit", "bumhole", "bumsen", "buschneger", "busen", "buttfuck", "butthead", "butthole", "buttplug", "buttsex",
        "bytch", "callme", "cameljockey", "camgirl", "cannabis", "casino", "childkiller", "childmolest", "childporn",
        "chingchong", "cigarette", "clit", "clitoris", "cocain", "cocaine", "cockface", "cockhead", "cocksuck",
        "cocksucker", "condom", "crackhead", "crackpfeife", "crackwhore", "creampie", "cripple", "crippled", "crystalmeth",
        "cumdump", "cumming", "cumshot", "cumslut", "cumsock", "cunnilingus", "cunt", "cunts", "cvnt", "cybersex", "daesh",
        "dammit", "damnit", "darkie", "darkies", "datemichmal", "dealerking", "deepthroat", "deeznuts", "deeznutz",
        "deinemama", "deinemudda", "deinemudder", "deinemutter", "deivehollow", "delvehollow", "delveholow", "depp",
        "developer", "dezznuts", "diarrhea", "dickbag", "dickerschwanz", "dickface", "dickhead", "dickhole", "dickpic",
        "dickrider", "dicksuck", "dickwad", "dickweed", "diebitch", "dildo", "dipshit", "dirtbag", "discord", "djihad",
        "doggystyle", "dominatrix", "douche", "douchebag", "drecklesbe", "drecksack", "drecksau", "dreckschwein",
        "drecksjude", "dreckskerl", "dreckstueck", "drecksvieh", "drittesreich", "drogen", "drogendealer", "drugdealer",
        "druglord", "drugs", "drunkard", "dschihad", "dumbass", "dumbfuck", "dummbeutel", "dummekuh", "dummesau",
        "dummkopf", "dummschwaetzer", "dumpfbacke", "duopfer", "durchfall", "ecchi", "ecstasy", "ehrenlos", "ehrenloser",
        "eichmann", "eierkopf", "eierlutscher", "ejacul", "ekelpaket", "elchapo", "endloesung", "enthaupt", "entwickler",
        "erection", "erektion", "erotik", "erotisch", "escortgirl", "eselficker", "ethniccleans", "extasy", "facebook",
        "fagboy", "faggit", "faggot", "faggots", "faschismus", "faschist", "fascist", "fatass", "fck", "fcuk", "fellatio",
        "feminazi", "femoid", "fentanyl", "fetisch", "fetish", "fettarsch", "fettesau", "fettkloss", "fettsack",
        "fettwanst", "fick", "fickdeinemutter", "fickdich", "ficken", "ficker", "fickfack", "ficki", "fickt", "fikdich",
        "fiken", "flachwichser", "flachzange", "floozy", "folterer", "folterknecht", "footjob", "foreskin", "fotz", "fotze",
        "fotzen", "fotzengesicht", "foursome", "fozze", "freakshow", "freemoney", "freisler", "fresse", "fucc", "fuck",
        "fuckallah", "fucker", "fuckgod", "fuckislam", "fuckjesus", "fuckoff", "fucktard", "fucku", "fuckyou", "fuk",
        "fuker", "fukk", "fuq", "furzer", "fuxk", "fvck", "gambling", "gamemaster", "gangbang", "gaschamber", "gaskammer",
        "gasthejews", "gayhater", "gefickt", "geilesau", "geisteskrank", "geistigbehind", "genocide", "genozid", "gestapo",
        "gestoert", "gewinnspiel", "giveaway", "gleitgel", "goddamn", "godie", "goebbels", "goering", "golliwog", "gookeye",
        "gottverdammt", "grasraucher", "gratisgeld", "grosserschwanz", "gruppensex", "gtfo", "hackfresse", "hakenkreuz",
        "halsmaul", "haltdiefresse", "haltdmaul", "haltmaul", "haltsmaul", "handjob", "handynummer", "hangyourself",
        "hardon", "haschisch", "hashish", "hateblacks", "hategays", "hatejesus", "hatejews", "hatemuslims", "hatewhites",
        "heilhitler", "helpdesk", "hentai", "hermaphrodite", "heroinsuechtig", "heydrich", "hezbollah", "himmler",
        "hinterlader", "hisbollah", "hitla", "hitler", "hitlerjugend", "hittler", "hodensack", "hohlkopf", "hollocaust",
        "holocaust", "holocust", "holohoaks", "holohoax", "homofuerst", "homophob", "hooker", "hornochse", "horny",
        "hornyy", "horseshit", "hosenscheisser", "httpww", "huanson", "hugecock", "hundesohn", "hure", "huren", "hurenkind",
        "hurensoehne", "hurensohn", "hurentochter", "hurnsohn", "hurre", "hytler", "ichhassedich", "ichkilldich",
        "ichtoetedich", "idiot", "idioten", "idiots", "ihateu", "ihateyou", "imbecile", "incel", "incest", "inshallahbomb",
        "instagram", "inzest", "islamhasser", "islamicstate", "islamischerstaat", "itaker", "jackass", "jackoff",
        "jaegermeister", "jerkingoff", "jerkoff", "jewkiller", "jigaboo", "jiggaboo", "jihad", "jihadi", "josefstalin",
        "judenhasser", "judenmord", "judenraus", "judensau", "judenschwein", "judenstern", "judentod", "judentot",
        "judenvergas", "junglebunny", "junkie", "junkies", "junky", "kackbratze", "kacke", "kacker", "kackhaufen",
        "kackvogel", "kackwurst", "kaffer", "kaffir", "kamasutra", "kamelficker", "kameltreiber", "kampflesbe", "kanacke",
        "kanacken", "kanake", "kanaken", "ketamin", "kidporn", "kiffa", "kiffen", "kiffer", "kikme", "killblacks",
        "killgays", "killhumans", "killjews", "killkids", "killmuslims", "killmyself", "killurself", "killyou",
        "killyourself", "kinderficker", "kinderfresser", "kinderkontakt", "kindermoerder", "kinderporno", "kinderschaend",
        "kindersex", "kinky", "kissmyass", "kitzler", "kklan", "klitoris", "klugscheisser", "knobhead", "knoblauchfresser",
        "kokain", "kokser", "koksnase", "kondom", "konzlager", "korinthenkacker", "kotzbrocken", "krankerspast", "krueppel",
        "kruppel", "kuemmeltuerk", "kuemmelturk", "kukluxklan", "kundendienst", "kundenservice", "kundensupport", "kunt",
        "labia", "ladyboy", "lardass", "leckarsch", "leckmich", "leichenschaender", "libtard", "lickmy", "loser", "losers",
        "lsdtrip", "lutschmein", "lutschschwanz", "magicmushroom", "marihuana", "marijuana", "marlboro", "massakrier",
        "massenmord", "massmurder", "masturb", "masturbat", "meetme", "meineadresse", "meinenummer", "meinfuehrer",
        "meinkampf", "meinschwanz", "mengele", "methhead", "methlab", "milfhunter", "misgeburt", "missgeburt", "misthund",
        "mistkerl", "miststk", "miststueck", "moderator", "moerder", "moese", "moesen", "mofo", "molest", "molester",
        "mongoloid", "mongtard", "moron", "moslemsau", "motherfucker", "mthrfckr", "murderer", "murderyou", "muschilecker",
        "muschisaft", "muslimhasser", "mussolini", "muthafucka", "mutterficker", "myadress", "mydick", "nackig", "nackt",
        "nacktbild", "nackte", "nagelbombe", "naked", "nationalsozial", "natzi", "nazi", "nazis", "naziskin", "necrophil",
        "neger", "negerlein", "negger", "negro", "neonazi", "nigga", "niggah", "niggas", "nigger", "niggers", "nigglet",
        "nigguh", "nippel", "nipple", "nipples", "niqqa", "niqqer", "nobhead", "notgeil", "nsdap", "nudes", "nudist",
        "nudity", "numbnuts", "nutjob", "nutsack", "nutte", "nutten", "nuttensohn", "official", "offiziell", "onanie",
        "onanier", "onlinecasino", "onlyfan", "onlyfans", "opferkind", "oralsex", "orgasm", "orgasmen", "orgasmus",
        "osamabinladen", "oxycontin", "pabloescobar", "padophil", "paedo", "paedophil", "paedophile", "password",
        "passwort", "paullnky", "pedobear", "pedofile", "pedophil", "pedophile", "penis", "penise", "penner", "pennerin",
        "pervers", "perversling", "phaggot", "phishing", "phonenumber", "phuck", "phuk", "pickaninny", "pillock", "pimmel",
        "pimmelgesicht", "pimmelkopf", "pipebomb", "pissdich", "pisse", "pissed", "pissepott", "pisser", "pissflitsche",
        "pisshead", "pissnelke", "pissoff", "playboy", "polacke", "polacken", "poloch", "polpot", "pooper", "poopface",
        "poophead", "popoficker", "popoloch", "porchmonkey", "pornhub", "porno", "pornografie", "pornographic", "pornos",
        "pornostar", "pornstar", "potsmoker", "proana", "promia", "prostitute", "psychopath", "puffmutter", "pussies",
        "pussy", "pusy", "racewar", "racism", "racist", "raghead", "rahowa", "rammeln", "rapeyou", "raping", "rapist",
        "rassenkrieg", "rassenschande", "rassist", "rechtsextrem", "redskin", "redtube", "reichsadler", "reichsfuehrer",
        "reichsparteitag", "reizwaesche", "retard", "retarded", "retarted", "ribbentrop", "rimjob", "rotzloeffel",
        "rudolfhess", "rufmichan", "ruftmichan", "russenschwein", "sackgesicht", "sacklutscher", "sadomaso", "saeufer",
        "samenerguss", "sandneger", "sandnigger", "satanismus", "satanist", "saubloed", "saufen", "sauhund", "saujude",
        "saukerl", "schaisse", "schamlippe", "scheis", "scheiss", "scheisse", "scheisser", "scheisshaufen", "scheisshaus",
        "scheissjude", "scheisskerl", "scheisskirche", "scheisskopf", "scheissmoslem", "scheisstuerke", "scheizze",
        "schice", "schickbilder", "schickfotos", "schlampe", "schlampen", "schlitzauge", "schlitzaugen", "schnaps",
        "schnauze", "schniedel", "schoolshoot", "schreibmir", "schwachkopf", "schwachmat", "schwanzgesicht", "schwanzhund",
        "schwanzlurch", "schwanzlutsch", "schwanzlutscher", "schweinehund", "schwuchtel", "schwuchteln", "schwuchti",
        "schwuchtl", "schwuli", "schwulsau", "scrotum", "scumbag", "selbstbefriedig", "selbstmord", "selbstmordatt",
        "selbstverletz", "selfharm", "sendnudes", "sendpics", "serialkiller", "serienkiller", "serienmoerder", "sexbombe",
        "sexgod", "sexgott", "sexsells", "sexslave", "sexsuechtig", "sexting", "sextoy", "sexual", "sexualitaet", "sexy",
        "shemale", "shiit", "shit", "shite", "shitface", "shithead", "shitter", "shoah", "shutup", "shyt", "siegheil",
        "sighail", "sigheil", "singlegirl", "skank", "skanky", "slaughterkid", "slaveowner", "sleazebag", "slut", "sluts",
        "slutty", "smalldick", "smartass", "smokeweed", "snapchat", "sobibor", "sodomie", "sonofabitch", "spacken",
        "spacko", "spaghettifresser", "spako", "spasst", "spast", "spasti", "spastic", "spastiker", "spazz", "sperma",
        "spermien", "sportwetten", "staender", "staendr", "stfu", "stirbduhund", "stoned", "stormfront", "stringtanga",
        "stripclub", "stripper", "striptease", "stupid", "suchefreund", "suchefreundin", "suchfreundin", "suckadick",
        "suckdick", "suckit", "suckmy", "suffkopf", "suicidal", "suicide", "suicidebomb", "suizid", "swastika", "swinger",
        "taliban", "techsupport", "telefonnummer", "telefonsex", "telegram", "terroranschl", "terroranschlag", "terrorism",
        "terrorist", "testicle", "teufelsanbeter", "textme", "thinspo", "thirdreich", "threesome", "tiktok", "titte",
        "titten", "tittenfick", "tittie", "titties", "tittn", "titty", "toetdich", "toetedich", "torture", "tosser",
        "towelhead", "trannies", "tranny", "transe", "transen", "transphob", "treblinka", "treffenwir", "triffmich",
        "trollop", "trottel", "tuerkenraus", "tuntig", "turdface", "twat", "twatwaffle", "uglybitch", "umvolkung",
        "ungeziefer", "untermensch", "vagina", "vajayjay", "vaping", "verfickt", "vergasen", "vergast", "vergasung",
        "vergewaltig", "vergewohlt", "verpiss", "verpissdich", "verreck", "verrecke", "viagra", "vibrator", "vodka",
        "voegeln", "voegelt", "voegle", "voelkermord", "volksverraeter", "vollbehindert", "volldepp", "vollhorst",
        "vollidiot", "vollpfosten", "vollspast", "volltrottel", "vorhaut", "votze", "vulva", "waffenss", "wanka", "wanker",
        "wankoff", "watsapp", "weedlord", "weedsmoker", "wehrmacht", "weirdo", "weissemacht", "wetback", "whatsapp",
        "whiskey", "whisky", "whitepower", "whitepride", "whitesupremac", "whitetrash", "whoar", "whore", "whores", "wichs",
        "wichsa", "wichsen", "wichser", "widerling", "wixa", "wixer", "wixx", "wixxer", "wodka", "xanax", "xhamster",
        "xnxx", "xvideos", "yomama", "yomomma", "youporn", "yourdick", "yourmom", "yourmum", "zicke", "ziegenficker",
        "zigarette", "zigeuna", "zigeuner", "ziggeuner", "zipperhead", "zoophil", "zoophile", "zuhaelter", "zyclonb",
        "zyklonb",
    };
    return v;
}
// nur als ganzes Wort verboten
inline const std::unordered_set<std::string>& words() {
    static const std::unordered_set<std::string> v = {
        "1488", "420", "88", "8814", "88hh", "adm", "admin", "admins", "allah", "alman", "amok", "anal", "anus", "arier",
        "arse", "aryan", "ass", "asses", "assi", "autist", "azz", "bdsm", "beaner", "beer", "behindi", "besitzer", "bet365",
        "bich", "bier", "bj", "blod", "bloed", "bong", "boob", "booty", "bum", "bundy", "bung", "butt", "chink", "chinks",
        "chinky", "cock", "cocks", "cok", "combat18", "console", "cooch", "coochie", "coon", "coons", "cooter", "crack",
        "crap", "crappy", "creep", "cretin", "cum", "cumm", "cums", "dago", "dahmer", "damn", "dating", "dck", "dealer",
        "deppen", "dev", "devs", "dick", "dicks", "dieslowly", "dik", "dilf", "dm", "dong", "doof", "dope", "downi",
        "downie", "drecks", "droge", "drug", "drunk", "dumb", "dumbo", "dumm", "dummi", "dutroux", "dyke", "epstein",
        "everyone", "fag", "fagg", "fagot", "fagots", "fags", "fap", "fapper", "fapping", "fart", "farting", "farts",
        "fatso", "fatty", "fb", "fdm", "ffs", "foad", "folter", "fritzl", "fu", "fuc", "fuehrer", "fuhrer", "furz", "ganja",
        "gastgeber", "geil", "geile", "geiler", "ghb", "gilf", "gin", "git", "gm", "god", "golly", "gonorrhea", "google",
        "gook", "gooks", "gore", "goring", "gott", "groom", "groomer", "gulag", "gyp", "gypo", "halfcaste", "hamas",
        "hasch", "hash", "hdf", "hdm", "heeb", "heil", "heroin", "herpes", "hh", "hh88", "hj", "ho", "hoden", "hoe", "hoes",
        "homo", "homos", "honk", "honkey", "honky", "hoohah", "host", "hrnshn", "hs", "http", "https", "hurso", "huso",
        "hymie", "ig", "injun", "insta", "isis", "jap", "japs", "jehova", "jerk", "jesus", "jesuschrist", "jism", "jizz",
        "joint", "joints", "kack", "kacka", "kaffern", "kanak", "katzelmacher", "kiff", "kiffn", "kik", "kike", "kikes",
        "killkid", "kkk", "kms", "knob", "koks", "konsole", "kotz", "kotze", "kraut", "krepier", "krepiere", "kretin",
        "kuffar", "kys", "kysnow", "kz", "kzs", "lappen", "latte", "lmaa", "lolicon", "lolita", "lsd", "lucifer", "luzifer",
        "lynch", "lynchen", "manson", "mdma", "meth", "microsoft", "milf", "milfs", "mod", "moder", "mods", "mong", "mongo",
        "mongos", "mord", "morden", "mumu", "murder", "muschi", "muzzie", "muzzy", "negar", "neggah", "nga", "ngger", "ngr",
        "nig", "nigg", "niggr", "nigs", "nil", "nitwit", "nonce", "npd", "ns", "nsfw", "nsu", "nude", "null", "operator",
        "opfer", "opium", "oral", "owner", "paki", "pakis", "peado", "pedo", "pedos", "pee", "perv", "pervert", "piefke",
        "pipi", "piss", "pissen", "pkk", "pm", "poker", "police", "polizei", "poof", "poofter", "poon", "poontang", "poop",
        "poopy", "popo", "popp", "poppen", "porn", "porns", "pos", "prick", "pricks", "prn", "pron", "puff", "pullermann",
        "pups", "pupsi", "qaeda", "qaida", "queef", "rape", "raped", "rapes", "rapey", "root", "rotz", "rum", "sambo",
        "samsung", "satan", "sau", "sauf", "saufi", "schlong", "schwanz", "scum", "secks", "seks", "sekt", "server", "sex",
        "sexe", "sexx", "shroom", "shrooms", "sissy", "sklave", "sklaven", "slave", "slaves", "smoker", "smut", "snot",
        "snuff", "sob", "sod", "sodomite", "spaz", "spic", "spick", "spics", "spunk", "squaw", "ss", "staff", "stalin",
        "stirb", "stoner", "strapse", "strip", "suck", "sucker", "sucks", "suff", "sugarbaby", "sugardaddy", "support",
        "sux", "syphilis", "sysadmin", "system", "telefon", "terror", "thc", "thong", "thot", "tinder", "tit", "tits",
        "titti", "titts", "tity", "toeten", "tosspot", "tripper", "tschusch", "tunte", "tunten", "turd", "twit", "ugly",
        "unalive", "unbekannt", "undefined", "unknown", "vape", "vomit", "wa", "wank", "weed", "weiner", "wiener", "wog",
        "wogs", "wop", "wp", "wtf", "www", "xbox", "xtc", "xxx", "yid", "youtube", "zicken", "zigo", "zigos", "zog",
    };
    return v;
}
// harmlose Wörter, die einen verbotenen Teil enthalten
inline const std::vector<std::string>& exceptions() {
    static const std::vector<std::string> v = {
        "whitaker", "wraping", "traping", "geknackt", "knackt", "knackte", "knackts", "kackerlake", "kackerlaken",
        "kackerlack", "kunther", "harshit", "rishit", "nishit", "nishita", "akshit", "akshita", "dikshit", "ashita",
        "ashit", "ignazius", "moroni", "moronov", "slutsk", "thorny", "drugstore", "zusammengelegt", "hamidouche", "shitov",
        "marsch", "barsch", "harsch", "arschin", "warschau", "warschauer", "karsch", "narsch", "marschall", "marschieren",
        "flussbarsch", "thure", "schure", "ignazio", "ignazia", "fickle", "fickel", "shiitake", "shitake", "mishit",
        "matsushita", "cunter", "scunthorpe", "spastine", "nippelbad", "pennerode", "therapist", "trapist", "fukuoka",
        "fukushima", "fuku", "fukuro", "fukurou", "fukano", "fukui", "snigger", "sniggers", "montenegro", "schneger",
        "schnauzer", "busenfreund", "busenfreunde", "busenfreundin", "depperl", "deppendorf", "zickenbach", "zickelein",
        "scraping", "draping", "graping", "schnapsidee", "penistone", "clitheroe", "cliton", "heroclite", "euclit",
        "clitus", "heraclit", "heraclitus", "moronga", "moronobu", "oxymoron", "kunta", "kuntal", "officialdom", "androgen",
        "androgene", "hydrogen", "hydrogenium", "molestina", "discordia", "scloser", "closer", "closers", "fresser",
        "vielfresser", "fresserchen", "allesfresser", "grasfresser", "blaetterfresser", "steinfresser", "erzfresser",
        "fressen", "moesern", "raskanka", "schnauzen", "grauschnauze", "schwarzschnauze", "fuchsschnauze", "langschnauze",
        "spackenried", "latransen", "pfiffickus", "pissenlit",
    };
    return v;
}

// Ziffern und Zeichen, die für Buchstaben stehen; one = wofür die 1 und das Ausrufezeichen gelesen werden (i oder l)
inline char plain(char ch, char one) {
    switch (ch) {
        case '0': return 'o'; case '1': case '!': case '|': return one; case '3': return 'e'; case '4': case '@': return 'a';
        case '5': case '$': return 's'; case '6': case '9': return 'g'; case '7': case '+': return 't'; case '8': return 'b';
        case '2': return 'z';
    }
    return ch >= 'A' && ch <= 'Z' ? char(ch + 32) : ch;
}
// Wiederholungen auf höchstens n gleiche Zeichen kürzen
inline std::string squeeze(const std::string& s, size_t n) {
    std::string o;
    size_t run = 0;
    for (char ch : s) { run = !o.empty() && o.back() == ch ? run + 1 : 1; if (run <= n) o += ch; }
    return o;
}
inline std::string foldUmlauts(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (uint8_t(s[i]) == 0xC3 && i + 1 < s.size()) {
            switch (uint8_t(s[++i])) {
                case 0x84: case 0xA4: o += "ae"; break; case 0x96: case 0xB6: o += "oe"; break;
                case 0x9C: case 0xBC: o += "ue"; break; case 0x9F: o += "ss"; break; default: break;
            }
        } else o += s[i];
    }
    return o;
}
inline bool hasPart(const std::string& s) {
    std::vector<std::pair<size_t, size_t>> safe;  // Bereiche, die zu einem harmlosen Wort gehören
    for (const std::string& e : exceptions())
        for (size_t p = s.find(e); p != std::string::npos; p = s.find(e, p + 1)) safe.emplace_back(p, p + e.size());
    for (const std::string& b : parts())
        for (size_t p = s.find(b); p != std::string::npos; p = s.find(b, p + 1)) {
            bool harmless = false;
            for (const auto& r : safe) if (r.first <= p && p + b.size() <= r.second) { harmless = true; break; }
            if (!harmless) return true;
        }
    return false;
}

inline bool allowed(const std::string& raw) {
    const std::string name = foldUmlauts(raw);
    // Telefonnummern: ab 6 Ziffern im ganzen Namen
    int digits = 0;
    for (char ch : name) if (ch >= '0' && ch <= '9') ++digits;
    if (digits >= 6) return false;
    auto bad = [](const std::string& w) { return words().count(w) || words().count(squeeze(w, 2)) || (squeeze(w, 2) != w && words().count(squeeze(w, 1))); };
    // ganze Wörter so, wie sie dastehen: getrennt an allem außer Buchstaben, dann an allem außer Ziffern, dann beides zusammen
    for (int kind = 0; kind < 3; ++kind) {
        std::string w;
        for (size_t i = 0; i <= name.size(); ++i) {
            const uint8_t ch = i < name.size() ? uint8_t(name[i]) : 0;
            const bool a = std::isalpha(ch) != 0, d = std::isdigit(ch) != 0;
            if (kind == 0 ? a : kind == 1 ? d : a || d) w += char(std::tolower(ch));
            else { if (!w.empty() && (kind == 1 ? words().count(w) != 0 : bad(w))) return false; w.clear(); }
        }
    }
    for (char one : {'i', 'l'}) {
        std::string all, w, single;  // all = ohne Trennzeichen; single = einzeln getippte Buchstaben (A S S)
        for (size_t i = 0; i <= name.size(); ++i) {
            const char ch = i < name.size() ? plain(name[i], one) : ' ';
            if (ch >= 'a' && ch <= 'z') { all += ch; w += ch; continue; }
            if (w.empty()) continue;
            bool letter = false;  // reine Ziffern nicht als Wort lesen
            for (size_t k = i - w.size(); k < i; ++k) letter = letter || std::isalpha(uint8_t(name[k]));
            if (letter && bad(w)) return false;
            if (w.size() == 1) single += w; else { if (single.size() > 1 && bad(single)) return false; single.clear(); }
            w.clear();
        }
        if (single.size() > 1 && bad(single)) return false;
        if (hasPart(squeeze(all, 2)) || hasPart(squeeze(all, 1))) return false;
    }
    // auch ohne Umdeutung der Ziffern (FU9CK, HIT7LER)
    std::string letters;
    for (char ch : name) if (std::isalpha(uint8_t(ch))) letters += char(std::tolower(uint8_t(ch)));
    return !(hasPart(squeeze(letters, 2)) || hasPart(squeeze(letters, 1)));
}

}  // namespace namefilter
