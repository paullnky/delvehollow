#pragma once
// Mac: gemeinsame Hilfen der Anpassungsschicht (nur für mac/src, nicht für den Spielcode)
#include <string>

namespace mac {
// beim Start aus MacApp.mm gesetzt: Datenordner (Spielstände, Einstellungen, Protokoll) und Ordner mit den Spieldateien
void setPaths(const std::string& dataDir, const std::string& assetDir);
const std::string& dataDir();
const std::string& assetRoot();
void log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
}  // namespace mac
