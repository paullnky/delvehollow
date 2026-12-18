#pragma once
// Xbox: gemeinsame Hilfen der Anpassungsschicht (nur für xbox/src, nicht für den Spielcode)
#include <string>

namespace uwp {
// beim Start aus UwpApp.cpp gesetzt: LocalState (Spielstände) und Installationsordner des Pakets (Assets/game/...)
void setPaths(const std::string& localState, const std::string& install);
const std::string& localStatePath();
const std::string& assetRoot();
void log(const char* fmt, ...);
}  // namespace uwp
