#pragma once
// ab 1.82: Schwefelblock (nach der Vorlage), einheitliches Ziegelbild für Stein-, Schnee-, Basalt-, Salz- und Schwefelziegel
// (dasselbe Muster wie bei den übrigen Gesteinsziegeln: vier Reihen, versetzt, Lichtkante oben, dunklere Unterkante, tiefe Fuge),
// Salz (ersetzt den weißen Marmor), Schwefelfackel
#include "Textures181.h"

namespace tex182 {
// ab 1.83 neue Vorlagen für Basalt und Salz (RGB)
inline const uint8_t BASALT2[256 * 3] = {36, 38, 38, 39, 41, 41, 40, 42, 42, 37, 39, 39, 33, 35, 35, 31, 33, 33, 34, 36, 36, 37, 39, 39, 37, 39, 39, 34, 36, 36, 31, 33, 33, 33, 35, 35, 37, 39, 39, 40, 42, 42, 39, 41, 41, 36, 38, 38, 39, 41, 41, 36, 38, 38, 37, 39, 39, 36, 38, 38, 34, 36, 36, 34, 36, 36, 33, 35, 35, 36, 38, 38, 37, 39, 39, 35, 37, 37, 31, 33, 33, 32, 34, 34, 37, 39, 39, 37, 39, 39, 36, 38, 38, 39, 41, 41, 40, 42, 42, 37, 39, 39, 37, 39, 39, 38, 40, 40, 37, 39, 39, 35, 37, 37, 32, 34, 34, 33, 35, 35, 38, 40, 40, 38, 40, 40, 34, 36, 36, 33, 35, 35, 37, 39, 39, 37, 39, 39, 37, 39, 39, 40, 42, 42, 37, 39, 39, 37, 39, 39, 39, 41, 41, 37, 39, 39, 38, 40, 40, 35, 37, 37, 34, 36, 36, 32, 34, 34, 35, 37, 37, 37, 39, 39, 37, 39, 39, 39, 41, 41, 40, 42, 42, 39, 41, 41, 38, 40, 40, 37, 39, 39, 33, 35, 35, 34, 36, 36, 38, 40, 40, 36, 38, 38, 36, 38, 38, 34, 36, 36, 32, 34, 34, 31, 33, 33, 31, 33, 33, 33, 35, 35, 38, 40, 40, 38, 40, 40, 37, 39, 39, 38, 40, 40, 36, 38, 38, 33, 35, 35, 31, 33, 33, 35, 37, 37, 38, 40, 40, 37, 39, 39, 36, 38, 38, 35, 37, 37, 33, 35, 35, 34, 36, 36, 31, 33, 33, 33, 35, 35, 36, 38, 38, 35, 37, 37, 35, 37, 37, 35, 37, 37, 33, 35, 35, 31, 33, 33, 34, 36, 36, 38, 40, 40, 40, 42, 42, 39, 41, 41, 35, 37, 37, 34, 36, 36, 38, 40, 40, 39, 41, 41, 35, 37, 37, 34, 36, 36, 32, 34, 34, 33, 35, 35, 37, 39, 39, 35, 37, 37, 34, 36, 36, 34, 36, 36, 37, 39, 39, 40, 42, 42, 38, 40, 40, 34, 36, 36, 31, 33, 33, 34, 36, 36, 36, 38, 38, 38, 40, 40, 38, 40, 40, 37, 39, 39, 35, 37, 37, 40, 42, 42, 41, 43, 43, 39, 41, 41, 38, 40, 40, 37, 39, 39, 37, 39, 39, 40, 42, 42, 38, 40, 40, 35, 37, 37, 32, 34, 34, 34, 36, 36, 38, 40, 40, 36, 38, 38, 37, 39, 39, 38, 40, 40, 39, 41, 41, 40, 42, 42, 41, 43, 43, 40, 42, 42, 40, 42, 42, 37, 39, 39, 34, 36, 36, 39, 41, 41, 39, 41, 41, 37, 39, 39, 35, 37, 37, 35, 37, 37, 39, 41, 41, 38, 40, 40, 39, 41, 41, 39, 41, 41, 35, 37, 37, 35, 37, 37, 35, 37, 37, 38, 40, 40, 38, 40, 40, 34, 36, 36, 31, 33, 33, 37, 39, 39, 36, 38, 38, 34, 36, 36, 37, 39, 39, 40, 42, 42, 38, 40, 40, 38, 40, 40, 37, 39, 39, 39, 41, 41, 37, 39, 39, 35, 37, 37, 32, 34, 34, 35, 37, 37, 36, 38, 38, 31, 33, 33, 33, 35, 35, 36, 38, 38, 37, 39, 39, 34, 36, 36, 37, 39, 39, 41, 43, 43, 42, 44, 44, 39, 41, 41, 37, 39, 39, 40, 42, 42, 40, 42, 42, 35, 37, 37, 34, 36, 36, 37, 39, 39, 35, 37, 37, 33, 35, 35, 37, 39, 39, 37, 39, 39, 39, 41, 41, 39, 41, 41, 35, 37, 37, 36, 38, 38, 39, 41, 41, 37, 39, 39, 35, 37, 37, 38, 40, 40, 38, 40, 40, 34, 36, 36, 35, 37, 37, 38, 40, 40, 37, 39, 39, 37, 39, 39, 40, 42, 42, 36, 38, 38, 36, 38, 38, 37, 39, 39, 35, 37, 37, 33, 35, 35, 33, 35, 35, 32, 34, 34, 35, 37, 37, 37, 39, 39, 36, 38, 38, 35, 37, 37, 35, 37, 37, 38, 40, 40, 37, 39, 39, 40, 42, 42, 39, 41, 41, 37, 39, 39, 37, 39, 39, 35, 37, 37, 33, 35, 35, 33, 35, 35, 33, 35, 35, 34, 36, 36, 35, 37, 37, 37, 39, 39, 35, 37, 37, 34, 36, 36, 36, 38, 38, 38, 40, 40, 36, 38, 38, 39, 41, 41, 36, 38, 38, 39, 41, 41, 40, 42, 42, 37, 39, 39, 33, 35, 35, 31, 33, 33, 34, 36, 36, 37, 39, 39, 37, 39, 39, 34, 36, 36, 31, 33, 33, 33, 35, 35, 37, 39, 39, 40, 42, 42, 39, 41, 41, 36, 38, 38};
inline const uint8_t SALT2[256 * 3] = {184, 187, 157, 189, 192, 162, 192, 195, 165, 186, 189, 159, 176, 179, 149, 173, 176, 146, 179, 182, 152, 185, 188, 158, 185, 188, 158, 179, 182, 152, 173, 176, 146, 176, 179, 149, 186, 189, 159, 192, 195, 165, 189, 192, 162, 184, 187, 157, 189, 192, 162, 188, 191, 161, 188, 191, 161, 183, 186, 156, 178, 181, 151, 173, 176, 146, 175, 178, 148, 185, 188, 158, 188, 191, 161, 180, 183, 153, 173, 176, 146, 179, 182, 152, 186, 189, 159, 191, 194, 164, 192, 195, 165, 189, 192, 162, 192, 195, 165, 190, 193, 163, 186, 189, 159, 189, 192, 162, 188, 191, 161, 175, 178, 148, 175, 178, 148, 184, 187, 157, 186, 189, 159, 182, 185, 155, 172, 175, 145, 177, 180, 150, 186, 189, 159, 188, 191, 161, 191, 194, 164, 192, 195, 165, 186, 189, 159, 185, 188, 158, 185, 188, 158, 192, 195, 165, 193, 196, 166, 183, 186, 156, 185, 188, 158, 190, 193, 163, 191, 194, 164, 189, 192, 162, 178, 181, 151, 176, 179, 149, 181, 184, 154, 181, 184, 154, 183, 186, 156, 186, 189, 159, 176, 179, 149, 181, 184, 154, 186, 189, 159, 185, 188, 158, 188, 191, 161, 180, 183, 153, 180, 183, 153, 189, 192, 162, 189, 192, 162, 186, 189, 159, 187, 190, 160, 186, 189, 159, 181, 184, 154, 179, 182, 152, 177, 180, 150, 176, 179, 149, 173, 176, 146, 180, 183, 153, 188, 191, 161, 185, 188, 158, 186, 189, 159, 181, 184, 154, 181, 184, 154, 184, 187, 157, 181, 184, 154, 177, 180, 150, 182, 185, 155, 189, 192, 162, 188, 191, 161, 185, 188, 158, 180, 183, 153, 173, 176, 146, 179, 182, 152, 181, 184, 154, 185, 188, 158, 184, 187, 157, 181, 184, 154, 184, 187, 157, 180, 183, 153, 184, 187, 157, 181, 184, 154, 178, 181, 151, 182, 185, 155, 193, 196, 166, 197, 200, 170, 191, 194, 164, 183, 186, 156, 179, 182, 152, 185, 188, 158, 186, 189, 159, 184, 187, 157, 186, 189, 159, 182, 185, 155, 176, 179, 149, 175, 178, 148, 178, 181, 151, 178, 181, 151, 178, 181, 151, 186, 189, 159, 196, 199, 169, 198, 201, 171, 190, 193, 163, 183, 186, 156, 185, 188, 158, 185, 188, 158, 186, 189, 159, 191, 194, 164, 192, 195, 165, 178, 181, 151, 175, 178, 148, 182, 185, 155, 177, 180, 150, 175, 178, 148, 185, 188, 158, 190, 193, 163, 191, 194, 164, 191, 194, 164, 187, 190, 160, 181, 184, 154, 185, 188, 158, 179, 182, 152, 182, 185, 155, 186, 189, 159, 190, 193, 163, 180, 183, 153, 181, 184, 154, 185, 188, 158, 178, 181, 151, 176, 179, 149, 187, 190, 160, 183, 186, 156, 175, 178, 148, 179, 182, 152, 185, 188, 158, 184, 187, 157, 179, 182, 152, 173, 176, 146, 174, 177, 147, 178, 181, 151, 181, 184, 154, 186, 189, 159, 189, 192, 162, 190, 193, 163, 178, 181, 151, 177, 180, 150, 179, 182, 152, 179, 182, 152, 168, 171, 141, 172, 175, 145, 187, 190, 160, 183, 186, 156, 173, 176, 146, 176, 179, 149, 178, 181, 151, 179, 182, 152, 175, 178, 148, 181, 184, 154, 193, 196, 166, 194, 197, 167, 185, 188, 158, 177, 180, 150, 180, 183, 153, 183, 186, 156, 173, 176, 146, 175, 178, 148, 184, 187, 157, 181, 184, 154, 176, 179, 149, 186, 189, 159, 186, 189, 159, 182, 185, 155, 181, 184, 154, 187, 190, 160, 189, 192, 162, 188, 191, 161, 181, 184, 154, 174, 177, 147, 182, 185, 155, 185, 188, 158, 175, 178, 148, 181, 184, 154, 185, 188, 158, 183, 186, 156, 186, 189, 159, 192, 195, 165, 189, 192, 162, 188, 191, 161, 185, 188, 158, 186, 189, 159, 180, 183, 153, 179, 182, 152, 177, 180, 150, 176, 179, 149, 181, 184, 154, 182, 185, 155, 178, 181, 151, 186, 189, 159, 191, 194, 164, 190, 193, 163, 192, 195, 165, 189, 192, 162, 185, 188, 158, 189, 192, 162, 186, 189, 159, 178, 181, 151, 178, 181, 151, 181, 184, 154, 182, 185, 155, 181, 184, 154, 180, 183, 153, 181, 184, 154, 181, 184, 154, 187, 190, 160, 190, 193, 163, 189, 192, 162, 189, 192, 162, 184, 187, 157, 189, 192, 162, 192, 195, 165, 186, 189, 159, 176, 179, 149, 173, 176, 146, 179, 182, 152, 185, 188, 158, 185, 188, 158, 179, 182, 152, 173, 176, 146, 176, 179, 149, 186, 189, 159, 192, 195, 165, 189, 192, 162, 184, 187, 157};
inline const uint8_t SULFUR[256 * 3] = {71, 120, 46, 59, 105, 41, 59, 105, 41, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 100, 151, 60, 117, 167, 69, 71, 120, 46, 59, 105, 41, 59, 105, 41, 71, 120, 46, 85, 135, 53, 85, 135, 53, 59, 105, 41, 59, 105, 41, 85, 135, 53, 59, 105, 41, 59, 105, 41, 85, 135, 53, 71, 120, 46, 85, 135, 53, 100, 151, 60, 100, 151, 60, 85, 135, 53, 59, 105, 41, 71, 120, 46, 71, 120, 46, 85, 135, 53, 100, 151, 60, 71, 120, 46, 85, 135, 53, 85, 135, 53, 59, 105, 41, 59, 105, 41, 59, 105, 41, 50, 90, 35, 71, 120, 46, 71, 120, 46, 117, 167, 69, 85, 135, 53, 59, 105, 41, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 71, 120, 46, 59, 105, 41, 50, 90, 35, 50, 90, 35, 50, 90, 35, 59, 105, 41, 85, 135, 53, 100, 151, 60, 85, 135, 53, 59, 105, 41, 71, 120, 46, 100, 151, 60, 71, 120, 46, 59, 105, 41, 59, 105, 41, 85, 135, 53, 71, 120, 46, 50, 90, 35, 50, 90, 35, 71, 120, 46, 71, 120, 46, 71, 120, 46, 59, 105, 41, 59, 105, 41, 59, 105, 41, 100, 151, 60, 117, 167, 69, 100, 151, 60, 85, 135, 53, 59, 105, 41, 59, 105, 41, 71, 120, 46, 59, 105, 41, 59, 105, 41, 59, 105, 41, 59, 105, 41, 59, 105, 41, 59, 105, 41, 71, 120, 46, 59, 105, 41, 71, 120, 46, 100, 151, 60, 85, 135, 53, 85, 135, 53, 71, 120, 46, 71, 120, 46, 59, 105, 41, 71, 120, 46, 85, 135, 53, 59, 105, 41, 59, 105, 41, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 85, 135, 53, 100, 151, 60, 85, 135, 53, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 59, 105, 41, 85, 135, 53, 100, 151, 60, 117, 167, 69, 100, 151, 60, 100, 151, 60, 100, 151, 60, 117, 167, 69, 117, 167, 69, 85, 135, 53, 85, 135, 53, 85, 135, 53, 71, 120, 46, 59, 105, 41, 50, 90, 35, 59, 105, 41, 71, 120, 46, 71, 120, 46, 100, 151, 60, 117, 167, 69, 100, 151, 60, 100, 151, 60, 85, 135, 53, 117, 167, 69, 117, 167, 69, 71, 120, 46, 71, 120, 46, 71, 120, 46, 59, 105, 41, 85, 135, 53, 59, 105, 41, 71, 120, 46, 100, 151, 60, 100, 151, 60, 100, 151, 60, 71, 120, 46, 85, 135, 53, 85, 135, 53, 100, 151, 60, 117, 167, 69, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 85, 135, 53, 85, 135, 53, 100, 151, 60, 85, 135, 53, 85, 135, 53, 85, 135, 53, 71, 120, 46, 100, 151, 60, 100, 151, 60, 85, 135, 53, 71, 120, 46, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 100, 151, 60, 100, 151, 60, 100, 151, 60, 100, 151, 60, 71, 120, 46, 50, 90, 35, 59, 105, 41, 100, 151, 60, 100, 151, 60, 59, 105, 41, 85, 135, 53, 71, 120, 46, 59, 105, 41, 71, 120, 46, 71, 120, 46, 100, 151, 60, 85, 135, 53, 85, 135, 53, 71, 120, 46, 85, 135, 53, 71, 120, 46, 59, 105, 41, 71, 120, 46, 100, 151, 60, 85, 135, 53, 85, 135, 53, 59, 105, 41, 59, 105, 41, 50, 90, 35, 71, 120, 46, 85, 135, 53, 85, 135, 53, 85, 135, 53, 59, 105, 41, 71, 120, 46, 71, 120, 46, 59, 105, 41, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 59, 105, 41, 85, 135, 53, 71, 120, 46, 50, 90, 35, 59, 105, 41, 71, 120, 46, 59, 105, 41, 50, 90, 35, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 71, 120, 46, 59, 105, 41, 100, 151, 60, 100, 151, 60, 59, 105, 41, 71, 120, 46};
// ab 2.34 Rhodochrosit als zusammenhängendes Bild über 4 x 4 Blöcke (64 x 64 Punkte, an allen Rändern nahtlos), im Muster und in
// den sieben Farben der Vorlage. Ein Zeichen je Punkt, A bis G stehen für RHODO_PAL.
inline const uint8_t RHODO_PAL[7][3] = {{248, 210, 198}, {222, 126, 139}, {201, 101, 117}, {178, 81, 101}, {245, 183, 181}, {150, 65, 87}, {235, 151, 157}};
inline const char* const RHODO_WALL[64] = {
    "AABCCCDCBAEBCDDAABDDDCBAEBCDDDBAAGDFDDCCGEGCDFFFFCBAGCDCAABDDGAA",
    "AEBDFFFFCBAGCDCBAGCDCFCBAGCDFDBGEEGDDDCFCAGCBCCDCDDAABDDGEGCCCBE",
    "EECBCCDCDDAABDDDAABDDCDDAAGDFDDBGEAGBCDCCBECBGBBFCCGEGCCCAGCCDBG",
    "BEEBGBBFCCGEGCCCGEGCCFCCGEEGDDDBBCAGAGEDDFGAGECBBCFCAGCCCBECCDCD",
    "BGAGECBBCFCAGCCFCAGCCBCFCAEAGBCDDFDCCEAACDCGGEEGGDCCBECCDFGAGDDD",
    "FCEGEEGGDCCBECCCCBECCGDCCBCAGAGGBDDCDDGEACDDDCGAEEDDFGAGCDCGEADD",
    "DDDDCGAEEDDFGAGDDFGAGEGDFDFDCCEAAGCDDCDCEGCDCDDBGAACDCGAACDDCGEC",
    "GCDCDDBGAACDCGAACDCGAEEGDDDDCDDBGEEGECFDDAEGCDFDCGEACDDCGECDDCAE",
    "AGBDDFDCGEACDDCEACDDCGEAGBCCDDCDBCEGAGBDDDBEGACBDDCEGCDDCAEGCDCA",
    "EEAGCDDDDCEGCDFCAEGCDBCAGAEGGDCCDBGAGDBFCCGEEAGCDDDCAEGCDCAAGFDD",
    "DGGEEGECFDDAEGCDCAAGBDFDCCGAEEDDDBGEEGBBCFCAGGEEGECDCAAGFDDEEBCC",
    "CBBCEGAGBDDDBEEFDDEEABDDCDDBGAACDFCGEAGGDCCBBBCEGAGFDDEEBCCDGACF",
    "CFBBGBEGBDCDCGABCCDGGAGCDDFDCGEACDDBCAAEEDDFFBBGBEEBCCDGACFCBEGC",
    "DCDCCBCAEGBDDBEACFCBBGEEGACBDDCEEGCDFDBGAACDCDCCBCGACFCGEGCCFAAD",
    "CFFFFDBGAEBCFFCEGCCFBBCEGAEGCFDDAAGBDDDCGEACFFFFDBEEGDDDAADDCGAB",
    "AECCDFDCGAAGBDDCGECDDBCDDBGAACDDDGEACDDFDCCEECDDBCGEAGBCDFGAGDCG",
    "GGAGACBDDCEEAGCDCAEGCDCDFDCGEACDDDCEGCBDDCDDAEGCDDBCAGAGCDCGAGDD",
    "DCBGAEGCFDDGGEECDCAAGBGACBDDCEGCCFDDAEAGCDDCCAAGBCDFDCCEACDDCEDF",
    "BDDDGEEGBDCBBCEGFDDEEAGAEGCFDDAEGBDDDBGEEGECDDEEAGBDDCDDEGCDFGAC",
    "BDDFDGAGBDCFBBGEBCCDGGGGEEGBDDDBEBDCDCBCEGAGCCDGGEEGDDDDDAEGCGAG",
    "EBDDDCBAEGDFDDCGACFCBDCCGAGBDCDCAEGCDFBBGBEECFCBCGEAGBCDDDBEECAE",
    "GEADDDBGEEGDDDBCAEGCDDCDDBAEAGCDCAAGBDDCCBCEAGCDDBCAGAGGFDDEEFDC",
    "DCGECDFCGEAGBCDDCAAGBCDDCDDGGAGFDDEEAGCDDCDCAAEGCDFDCCEABCCDGGDC",
    "DDCAECDDBCAGAGGFDDEEAEGECCDBCCEBCCDGGEEECBBCFCAAGBDDCDDBACFCBECC",
    "GCDCAEGCDFDCCEABCCDGGEGAGDCDCCGACFCBBCGEEGGDCCBEEAGCDDCDEGCCFBEG",
    "AGCDCAAGBDDCDDBECFCBBGBEEGCDFCGEGCCFBBDCGAEEDDFGGGEEGECCAADDDBGE",
    "GAGFDDEEAGCDDCDAEGCDFDCGEAGDFDCGEAGBCDCDDBGAACDCGGEEGGDCBECCDFCG",
    "CCEBCCDGGEEGECCCAAGBDBDDCEEGDDDBCAGAGGCDFDCGEACDDCCGAEEDFGAGDDDB",
    "CCGACFCBBCEGAGDDDEEAGGCFDDEAGBCDFDCCEAGACBDDCEGCDFDDBGAADCGAEGCD",
    "CCGEGCCFBBGBEEGCCDGGEEGBDDCAGAGBDDCDDBGAEGCFDDAEGCDFDCGECDDCEAGB",
    "DDBAADDCDCCBCEACFCBBCAGBDCFDCCEAGCDDCDDGEEGBDDDBEEACBDDCGCDFDEEA",
    "CDCGABCFFFFDCGEACDDCBBAEGBDDCDDGEEGECBDDGAGBDCDCGAAEGCFDAEGCDDGG",
    "DDFCGEAGBACBDDCEGCDFDCAGABDDDBGEGGEEGGCFDDAEDDFCGEEEGDDDCAEGCFCA",
    "ECDDBCAGAAEGCFDDAEGCDFDCCEADDFCGBBCEGEGBDDDBECDDBCGEAGBCDCAAGCCB",
    "AEGCDFDCCGEEGBDDDBEEBDDCDDGECDDBFBBGBAGBDCDCAEGCDFBCAGAGFDDEEDDF",
    "CAAGBDDCDDGAGBDCDCGAAGCDDCCAEGCDCDCCBBAEGBDDCAAGBDDFDCCEBCCDGACD",
    "DDEEAGCDDDCBAEGBDDBEAEEGECDCAAGBFFFFCBGAEBCFDDEEAGBDDCDDACFCBEAC",
    "CCDGGEEGEDCBGAEBCFFCACEGAGFDDEEACCDCDDBGAABCCCDGGEAGCDDCAEGCDCEG",
    "GCDFDCCEACDDBCAADDFCGBGAGDCFCAGCGBBFCCCGEGCCFCCGEGEEGECDCAAGBDCA",
    "AGBDDCDDBEGCDFCGECDDBBGEEGDCCBECECBBCFFCAGCCBCFCAGCEGAGFDDEEAFDD",
    "EEAGCDDCDAAGBDDCAEGCDFCGEAEDDFGAEEGGDCCCBECCGDCCBEBGBEEBCCDGGBCC",
    "DGGEEGECCDEEAGCDCAAGBDDBCAAACDCGCGAEEDDDFGAGEEDDFGCCBCGACFCBBADD",
    "CBBCEGAGDCDGGEGFDDEEAGCDFDGEACDDDDBGAAACDCGAGAACDCFFDBGEGCCFBAAC",
    "CFBBGBEEEDDDBCEBCCDGGEEBDDDCEGCCDFDCGEEACDDDCGEACDCDDBGAADDCDGEA",
    "BDDCDDBGAAGCDDCGECDDBCGEACBDDCEGACBDDCAAGBDDDDCEGCCDFDCGAGAGCDCE",
    "AECCDFDCGEAGBDDCAEGCDDDCEGGCFDDAAEGCFDDEEAGCCFDDAEGACBDDDCCEAFDD",
    "GGAGACBDDCEEAGCDCAAGBCFDDAEGBDDDGEEGBDCDGGEEGBDDDBGAEGCFDCDCEBCD",
    "DCBGAEGCFDDGGAGFDDEEAGBDDDAGBDCDDGAGBDFCBBCEGBDCDCDGEEGBCCDCDAGC",
    "BDDDGEEGBDCDBCEBCCDGGGBDCDBAEGBDDCBAEGCCFBBGAEGBDDFDGAGBGBBFCCAE",
    "BDDFDGAGBDDDBGEECFCBBAEGBDCGAEBCDCBGAEDDCDCCGAEBCDFDCBAEECBBCFCA",
    "GECDDBCAEADDFCGEAGBCDFGEBDDFGAGDDFCGEAAGDFDDBGEEGDDDBGEEEEGGDCCB",
    "CAEGCDFDCGECDDBCAGAGGDCGAACDCGAECDDBCAEEGDDDFCGEAGDDFCGECGAEEDDF",
    "DCAAGBDDDCAEGCDFDCCEACDDCEACDDCAEGCDFDGEAGBCDDBCAGECDDBCDDBGAACD",
    "FDDEEAGCCDCAAGBDDCDDBGCDDCEGCDFCAAGBDDBCAGAGGCDFDCAEGCDFDFDCGEAC",
    "BCCDGGEEGFDDEEAGCDDCDAEGCDDAEGCDDEEAGCDFDCCEAGBDDCCAAGBDACBDDCEG",
    "ACFCBBCEEBCCDGGEEGECCDGAGDDDBEEGCDGGEEBDDCDDEEAGCDDDEEAGAEGCFDDA",
    "EADDFCGEAACFCBBCEGAGFCBBCECCDGGEGCFDDAAGBDDCDCEGCDDFDCCEEEDDFDDD",
    "CGECDDBCAEGCCFBBGBEGCCFBBGCFCBBCEGBDDDEEAGCCFDDAEGBDDCDDGAACDDCD",
    "DCAEGCDFDAADDCDCCBAADDCDCCGCCFBBAGBDCDDGGEEGBDDDBEAGCDDCCGEACGBD",
    "CDCAAGBDDGABCFFFFDBABCFFFFADDCDCBAEGBDCBBCEGBDCDCGGEEGECDDCEGGBD",
    "BFDDEEAGCBEABCDCCCBGABCDCCABCFFDBGAEBCCFBBGGEGBDDBBCEGAGCFDDAAEG",
    "BCCDGGEEGCDDAEGCBDDDGEEGCDDGAEGCDDCAAGBDDDBGEEBCFFCDDBEEGBDDDGAE",
    "ACFCBBCEGGDDDBEEBDDFDGAGBDDDGEEGBFDDEEAGDDFCGEAGBCCDFDCAGBDCDCGA",
    "AGCCFBBGBEGCDCGAGBDFDCBAGCDDDGEEBCDFDBGEECDDBCAGAAGEBCDDAGCDCGBG",
};
inline const uint8_t RHODO[256 * 3] = {248, 210, 198, 248, 210, 198, 222, 126, 139, 201, 101, 117, 201, 101, 117, 201, 101, 117, 178, 81, 101, 201, 101, 117, 222, 126, 139, 248, 210, 198, 245, 183, 181, 222, 126, 139, 201, 101, 117, 178, 81, 101, 178, 81, 101, 245, 183, 181, 248, 210, 198, 245, 183, 181, 222, 126, 139, 178, 81, 101, 150, 65, 87, 150, 65, 87, 150, 65, 87, 150, 65, 87, 201, 101, 117, 222, 126, 139, 248, 210, 198, 235, 151, 157, 201, 101, 117, 178, 81, 101, 201, 101, 117, 235, 151, 157, 248, 210, 198, 245, 183, 181, 201, 101, 117, 222, 126, 139, 201, 101, 117, 201, 101, 117, 178, 81, 101, 201, 101, 117, 178, 81, 101, 178, 81, 101, 248, 210, 198, 248, 210, 198, 222, 126, 139, 178, 81, 101, 178, 81, 101, 235, 151, 157, 235, 151, 157, 245, 183, 181, 245, 183, 181, 222, 126, 139, 235, 151, 157, 222, 126, 139, 222, 126, 139, 150, 65, 87, 201, 101, 117, 201, 101, 117, 235, 151, 157, 245, 183, 181, 235, 151, 157, 201, 101, 117, 201, 101, 117, 201, 101, 117, 178, 81, 101, 235, 151, 157, 248, 210, 198, 235, 151, 157, 245, 183, 181, 201, 101, 117, 222, 126, 139, 222, 126, 139, 201, 101, 117, 150, 65, 87, 201, 101, 117, 248, 210, 198, 235, 151, 157, 201, 101, 117, 201, 101, 117, 178, 81, 101, 201, 101, 117, 201, 101, 117, 245, 183, 181, 235, 151, 157, 245, 183, 181, 245, 183, 181, 235, 151, 157, 235, 151, 157, 178, 81, 101, 201, 101, 117, 201, 101, 117, 222, 126, 139, 245, 183, 181, 201, 101, 117, 201, 101, 117, 178, 81, 101, 178, 81, 101, 201, 101, 117, 178, 81, 101, 178, 81, 101, 201, 101, 117, 235, 151, 157, 248, 210, 198, 245, 183, 181, 245, 183, 181, 178, 81, 101, 178, 81, 101, 150, 65, 87, 235, 151, 157, 248, 210, 198, 235, 151, 157, 178, 81, 101, 222, 126, 139, 178, 81, 101, 178, 81, 101, 201, 101, 117, 178, 81, 101, 178, 81, 101, 222, 126, 139, 235, 151, 157, 248, 210, 198, 248, 210, 198, 201, 101, 117, 178, 81, 101, 201, 101, 117, 235, 151, 157, 248, 210, 198, 245, 183, 181, 248, 210, 198, 245, 183, 181, 201, 101, 117, 201, 101, 117, 178, 81, 101, 150, 65, 87, 178, 81, 101, 201, 101, 117, 235, 151, 157, 245, 183, 181, 248, 210, 198, 201, 101, 117, 178, 81, 101, 178, 81, 101, 201, 101, 117, 245, 183, 181, 235, 151, 157, 235, 151, 157, 248, 210, 198, 235, 151, 157, 248, 210, 198, 201, 101, 117, 222, 126, 139, 178, 81, 101, 178, 81, 101, 201, 101, 117, 245, 183, 181, 235, 151, 157, 201, 101, 117, 178, 81, 101, 150, 65, 87, 178, 81, 101, 178, 81, 101, 201, 101, 117, 222, 126, 139, 235, 151, 157, 248, 210, 198, 245, 183, 181, 235, 151, 157, 201, 101, 117, 150, 65, 87, 178, 81, 101, 178, 81, 101, 248, 210, 198, 245, 183, 181, 235, 151, 157, 201, 101, 117, 178, 81, 101, 222, 126, 139, 178, 81, 101, 178, 81, 101, 178, 81, 101, 235, 151, 157, 245, 183, 181, 245, 183, 181, 235, 151, 157, 222, 126, 139, 178, 81, 101, 178, 81, 101, 178, 81, 101, 222, 126, 139, 245, 183, 181, 245, 183, 181, 222, 126, 139, 222, 126, 139, 178, 81, 101, 178, 81, 101, 150, 65, 87, 178, 81, 101, 235, 151, 157, 248, 210, 198, 235, 151, 157, 222, 126, 139, 178, 81, 101, 201, 101, 117, 178, 81, 101, 201, 101, 117, 235, 151, 157, 248, 210, 198, 248, 210, 198, 245, 183, 181, 222, 126, 139, 178, 81, 101, 150, 65, 87, 178, 81, 101, 201, 101, 117, 222, 126, 139, 248, 210, 198, 245, 183, 181, 235, 151, 157, 222, 126, 139, 178, 81, 101, 178, 81, 101, 222, 126, 139, 245, 183, 181, 248, 210, 198, 248, 210, 198, 201, 101, 117, 178, 81, 101, 178, 81, 101, 178, 81, 101, 201, 101, 117, 222, 126, 139, 235, 151, 157, 248, 210, 198, 245, 183, 181, 222, 126, 139, 201, 101, 117, 150, 65, 87, 150, 65, 87, 201, 101, 117, 248, 210, 198, 245, 183, 181, 222, 126, 139, 201, 101, 117, 178, 81, 101, 201, 101, 117, 150, 65, 87, 201, 101, 117, 222, 126, 139, 235, 151, 157, 248, 210, 198, 248, 210, 198, 222, 126, 139, 201, 101, 117, 150, 65, 87, 222, 126, 139, 235, 151, 157};  // ab 2.33 Rhodochrosit
}  // namespace tex182

// ab 1.85 weichere Fugen: In allen Ziegelbildern (und damit auch bei ihren Treppen und Stufen) sind die Fugen heller, damit
// die Ziegel nicht mehr so hart voneinander abgesetzt sind. Fuge = deutlich dunkler als die Ziegelflächen; sie wird zu einem
// gedämpften Ton der Ziegelfarbe aufgehellt.
inline void softenBrickMortar(std::vector<uint8_t>& px) {
    using namespace tex181;
    const int tiles[] = {TILE_BASALT_BRICKS, TILE_BLUESCHIST_BRICKS, TILE_FLUORITE_BRICKS, TILE_GNEISS_BRICKS, TILE_LIMONITE_BRICKS, TILE_MARBLE_BRICKS,
                         TILE_RHYOLITE_BRICKS, TILE_SERP_BRICKS, TILE_SNOW_BRICKS, TILE_STONE_BRICKS, TILE_SULFUR_BRICKS, TILE_RHODO_BRICKS};
    for (int t : tiles) {
        float lum[256], sorted[256];
        for (int i = 0; i < 256; ++i) { const uint8_t* q = at(px, t, i % 16, i / 16); lum[i] = sorted[i] = 0.30f * q[0] + 0.59f * q[1] + 0.11f * q[2]; }
        std::sort(sorted, sorted + 256);
        const float med = sorted[160];  // typische Ziegelfläche (die Fugen sind höchstens ein Viertel)
        float mc[3] = {0, 0, 0}; int n = 0;
        for (int i = 0; i < 256; ++i) if (lum[i] >= sorted[96]) { const uint8_t* q = at(px, t, i % 16, i / 16); for (int c = 0; c < 3; ++c) mc[c] += q[c]; ++n; }
        for (float& c : mc) c /= float(std::max(1, n));
        for (int i = 0; i < 256; ++i) {
            if (lum[i] >= med * 0.72f) continue;
            uint8_t* q = at(px, t, i % 16, i / 16);
            const float k = std::min(1.f, (med * 0.72f - lum[i]) / (med * 0.30f + 1.f));  // je dunkler, desto mehr aufhellen
            for (int c = 0; c < 3; ++c) {
                const float target = mc[c] * (med < 60.f ? 0.45f : med < 90.f ? 0.58f : 0.68f);  // dunkle Gesteine: Fuge etwas tiefer, sonst verschwimmt das Muster
                if (target > q[c]) q[c] = uint8_t(std::lround(q[c] + (target - q[c]) * (0.45f + 0.35f * k)));
            }
        }
    }
}

inline void makeAtlas182(std::vector<uint8_t>& px) {
    using namespace tex181;
    // Ziegelbild aus der Vorlage der Gesteinsziegel: Helligkeit je Pixel relativ zum mittleren Ziegel
    float K[256];
    {
        const uint8_t* t = itemtex::MARBLE_BRICKS_TEX;
        float sum = 0.f; int n = 0;
        for (int i = 0; i < 256; ++i) { const float l = 0.30f * t[i * 3] + 0.59f * t[i * 3 + 1] + 0.11f * t[i * 3 + 2]; if (l > 120.f) { sum += l; ++n; } }
        const float mean = sum / float(std::max(1, n));
        for (int i = 0; i < 256; ++i) K[i] = (0.30f * t[i * 3] + 0.59f * t[i * 3 + 1] + 0.11f * t[i * 3 + 2]) / mean;
    }
    auto copyTile = [&](int src, std::vector<uint8_t>& out) { out.resize(256 * 3); for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = at(px, src, x, y); for (int c = 0; c < 3; ++c) out[size_t((y * 16 + x) * 3 + c)] = q[c]; } };
    // Ziegel aus einem Grundbild: Gestein leicht geglättet, mal Ziegelbild; dunkle Gesteine bekommen etwas mehr Kontrast
    auto brickify = [&](const uint8_t* base, int dst) {
        float mean[3] = {0, 0, 0};
        for (int i = 0; i < 256; ++i) for (int c = 0; c < 3; ++c) mean[c] += base[i * 3 + c] / 256.f;
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const int i = y * 16 + x;
                float col[3];
                for (int c = 0; c < 3; ++c) {
                    const float b = 0.6f * base[i * 3 + c] + 0.4f * mean[c];
                    col[c] = b * K[i] + (K[i] - 1.f) * 40.f;
                }
                put(px, dst, x, y, col[0], col[1], col[2]);
            }
    };
    std::vector<uint8_t> b;
    // Salz: das frühere Bleichsalz (Vorlage) auf dem Platz des weißen Marmors
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = &tex182::SALT2[(y * 16 + x) * 3]; put(px, TILE_MARBLE, x, y, q[0], q[1], q[2]); put(px, TILE_BLEACH_SALT, x, y, q[0], q[1], q[2]); }
    brickify(tex182::SALT2, TILE_MARBLE_BRICKS);
    // ab 1.85 Salzkrabbe: die Kacheln der Krabbe in den Farben des Salzes (Helligkeit der Krabbe mal Salzbild); die Stielaugen
    // bleiben dunkel, die Beinspitzen werden grau statt orange
    {
        const int SRC[8] = {TILE_CB_TOP, TILE_CB_FRONT, TILE_CB_EYE, TILE_CB_CLAW, TILE_CB_ARM, TILE_CB_LEG, TILE_CB_SIDE, TILE_CB_UNDER};
        for (int k = 0; k < 8; ++k)
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const uint8_t* q = at(px, SRC[k], x, y);
                    const float l = (0.30f * q[0] + 0.59f * q[1] + 0.11f * q[2]) / 255.f;
                    const uint8_t* sl = &tex182::SALT2[(y * 16 + x) * 3];
                    float r, g2, b2;
                    if (k == 2 && l < 0.25f) { r = 34; g2 = 32; b2 = 30; }  // Pupille
                    else { const float f = 0.55f + 0.80f * std::min(1.f, l * 1.7f); r = sl[0] * f; g2 = sl[1] * f; b2 = sl[2] * f; }
                    put(px, TILE_SALC_TOP + k, x, y, std::min(255.f, r), std::min(255.f, g2), std::min(255.f, b2), q[3]);
                }
    }
    // ab 1.85 unzerstörbare Rüstung an der Figur: Stoff der Stufe violett getönt, darüber ein diagonaler Glanzstreifen (4 Bilder)
    for (int tier = 0; tier < 9; ++tier)
        for (int f = 0; f < 4; ++f)
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const uint8_t* q = at(px, TILE_ITEM0 + 131 + tier, x, y);
                    float r = q[0] * 0.70f + 0.30f * 190.f, g2 = q[1] * 0.70f + 0.30f * 120.f, b2 = q[2] * 0.70f + 0.30f * 255.f;
                    const int band = (x + y + f * 4) & 15;
                    if (band < 3) { const float k = band == 1 ? 0.85f : 0.45f; r += (240.f - r) * k; g2 += (215.f - g2) * k; b2 += (255.f - b2) * k; }
                    put(px, TILE_ENCH0 + tier * 4 + f, x, y, r, g2, b2, q[3]);
                }
    // ab 1.85 Basaltkoloss: weiße Schultern aus Salz (das Bild des Salzblocks)
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = &tex182::SALT2[(y * 16 + x) * 3]; put(px, TILE_WALKER0 + 6, x, y, q[0], q[1], q[2]); }
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = &tex182::BASALT2[(y * 16 + x) * 3]; put(px, TILE_BASALT, x, y, q[0], q[1], q[2]); }
    copyTile(TILE_STONE, b); brickify(b.data(), TILE_STONE_BRICKS);
    copyTile(TILE_SNOW, b); brickify(b.data(), TILE_SNOW_BRICKS);
    brickify(tex182::BASALT2, TILE_BASALT_BRICKS);  // ab 1.83 aus der neuen Basaltvorlage
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = &tex182::SULFUR[(y * 16 + x) * 3]; put(px, TILE_SULFUR_BLOCK, x, y, q[0], q[1], q[2]); }
    brickify(tex182::SULFUR, TILE_SULFUR_BRICKS);
    // ab 2.33 Rhodochrosit nach der Vorlage, Ziegel mit demselben Ziegelbild wie bei den anderen Gesteinen
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = &tex182::RHODO[(y * 16 + x) * 3]; put(px, TILE_RHODO, x, y, q[0], q[1], q[2]); }
    brickify(tex182::RHODO, TILE_RHODO_BRICKS);
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = reftex::pixels(reftex::STONE) + (y * 16 + x) * 4; put(px, TILE_WALL_STONE, x, y, q[0], q[1], q[2]); }
    for (int y = 0; y < 64; ++y)  // ab 2.34 Blöcke in der Welt: 16 Ausschnitte des großen Bildes (rhodoTile in Mesher.h)
        for (int x = 0; x < 64; ++x) {
            const uint8_t* q = tex182::RHODO_PAL[tex182::RHODO_WALL[y][x] - 'A'];
            put(px, TILE_RHODO_W0 + (y / 16) * 4 + x / 16, x & 15, y & 15, q[0], q[1], q[2]);
        }
    // ab 1.84 Grille (von oben: länglicher brauner Körper mit dunklen Sprungbeinen), Libelle (Körper türkis gegliedert; Flügel
    // fast weiß mit feinen Adern, außen durchsichtig)
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const float cx = (x + 0.5f - 8.f) / 3.2f, cy = (y + 0.5f - 8.f) / 7.f;
            const bool body = cx * cx + cy * cy < 1.f;
            const bool leg = (std::abs(x - 3) <= 0 || std::abs(x - 12) <= 0) && y >= 7 && y <= 14;
            if (body) { const float l = 0.8f + 0.25f * hf(x, y, 191) - 0.15f * (std::fabs(cx)); put(px, TILE_CRICKET, x, y, 92 * l, 74 * l, 34 * l); }
            else if (leg) put(px, TILE_CRICKET, x, y, 52, 40, 20);
            else put(px, TILE_CRICKET, x, y, 0, 0, 0, 0);
            const bool seg = (y % 3) == 0;
            put(px, TILE_DFLY_BODY, x, y, seg ? 20.f : 40.f + 20.f * hf(x, y, 192), seg ? 70.f : 150.f, seg ? 80.f : 170.f);
            const float wx = (x + 0.5f) / 16.f, wy = (y + 0.5f - 8.f) / 8.f;
            const bool wing = wy * wy < 0.55f * (1.f - (wx - 0.55f) * (wx - 0.55f) / 0.3025f) && wx > 0.04f;
            const bool vein = x % 4 == 1 || y == 8;
            if (wing) put(px, TILE_DFLY_WING, x, y, vein ? 150.f : 215.f, vein ? 175.f : 232.f, vein ? 185.f : 240.f);
            else put(px, TILE_DFLY_WING, x, y, 0, 0, 0, 0);
        }
    // Schwefelfackel: Stab wie die Fackel, Flamme hellgrün
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const uint8_t* q = at(px, TILE_TORCH, x, y);
            put(px, TILE_SULFUR_TORCH, x, y, q[0], q[1], q[2], q[3]);
            if ((x == 7 || x == 8) && y == 7) put(px, TILE_SULFUR_TORCH, x, y, 120, 220, 40);
            if ((x == 7 || x == 8) && y == 6) put(px, TILE_SULFUR_TORCH, x, y, 215, 255, 140);
        }
    // ab 1.87 Metallgitter: Eisenstäbe (2 senkrecht, 2 waagerecht, je 2 Pixel breit mit heller und dunkler Kante), dazwischen Lücken
    {
        static const uint32_t BARS[256] = {
        0x00000000, 0x00000000, 0x00000000, 0x64646eff, 0x313138ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x64646eff, 0x2e2e35ff, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x64646eff, 0x393940ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x61616bff, 0x2e2e35ff, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x5e5e68ff, 0x2e2e35ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x4a4a52ff, 0x222227ff, 0x00000000, 0x00000000, 0x00000000,
        0x676771ff, 0x64646eff, 0x4a4a52ff, 0x8c8c96ff, 0x44444cff, 0x25252aff, 0x5e5e68ff, 0x64646eff, 0x64646eff, 0x696973ff, 0x64646eff, 0x8c8c96ff, 0x8c8c96ff, 0x61616bff, 0x61616bff, 0x64646eff,
        0x34343bff, 0x34343bff, 0x1f1f24ff, 0x8c8c96ff, 0x4a4a52ff, 0x1c1c21ff, 0x37373eff, 0x37373eff, 0x34343bff, 0x34343bff, 0x37373eff, 0x47474fff, 0x4a4a52ff, 0x34343bff, 0x34343bff, 0x2e2e35ff,
        0x00000000, 0x00000000, 0x00000000, 0x5e5e68ff, 0x37373eff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x1c1c21ff, 0x1f1f24ff, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x61616bff, 0x2e2e35ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x64646eff, 0x37373eff, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x5e5e68ff, 0x34343bff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x696973ff, 0x313138ff, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x64646eff, 0x2e2e35ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x5e5e68ff, 0x37373eff, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x61616bff, 0x2e2e35ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x676771ff, 0x393940ff, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x47474fff, 0x222227ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x61616bff, 0x34343bff, 0x00000000, 0x00000000, 0x00000000,
        0x696973ff, 0x676771ff, 0x64646eff, 0x8c8c96ff, 0x8c8c96ff, 0x676771ff, 0x5e5e68ff, 0x64646eff, 0x696973ff, 0x5e5e68ff, 0x4d4d55ff, 0x8c8c96ff, 0x4a4a52ff, 0x1f1f24ff, 0x696973ff, 0x696973ff,
        0x2e2e35ff, 0x37373eff, 0x34343bff, 0x4a4a52ff, 0x44444cff, 0x34343bff, 0x2e2e35ff, 0x34343bff, 0x393940ff, 0x2e2e35ff, 0x222227ff, 0x8c8c96ff, 0x4a4a52ff, 0x222227ff, 0x34343bff, 0x34343bff,
        0x00000000, 0x00000000, 0x00000000, 0x1f1f24ff, 0x27272cff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x676771ff, 0x2e2e35ff, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x676771ff, 0x2e2e35ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x676771ff, 0x313138ff, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x676771ff, 0x37373eff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x64646eff, 0x393940ff, 0x00000000, 0x00000000, 0x00000000,
        };
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const uint32_t c = BARS[y * 16 + x];
                put(px, TILE_BARS, x, y, float((c >> 24) & 255), float((c >> 16) & 255), float((c >> 8) & 255), float(c & 255));
                // ab 1.88 Seiten der Stäbe: ganz undurchsichtig, die Schattierung des senkrechten Stabs (Spalte 3 hell, 4 dunkel)
                const uint32_t sc = BARS[y * 16 + 3 + (x & 1)];
                put(px, TILE_BARS_SIDE, x, y, float((sc >> 24) & 255), float((sc >> 16) & 255), float((sc >> 8) & 255), 255.f);
            }
    }
    // ab 1.87 Schwefelkern (Beute des Basaltkönigs) und Schwefelstab
    {
        static const uint32_t CORE[256] = {
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0xdef884ff, 0x70c82aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000, 0xa8e64000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0xdef884ff, 0xa8e640ff, 0x70c82aff, 0x70c82aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000, 0x70c82a00, 0x00000000,
            0x00000000, 0x00000000, 0xdef88400, 0x00000000, 0x163e12ff, 0xa8e640ff, 0xdef884ff, 0xa8e640ff, 0xa8e640ff, 0x70c82aff, 0x409a20ff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x70c82aff, 0xa8e640ff, 0xa8e640ff, 0x70c82aff, 0x70c82aff, 0x409a20ff, 0x409a20ff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x70c82aff, 0xa8e640ff, 0xa8e640ff, 0x70c82aff, 0x70c82aff, 0x409a20ff, 0x409a20ff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x70c82aff, 0xa8e640ff, 0xa8e640ff, 0xf6ffd6ff, 0xf6ffd6ff, 0x409a20ff, 0x409a20ff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x70c82aff, 0xa8e640ff, 0xa8e640ff, 0xf6ffd6ff, 0xf6ffd6ff, 0x409a20ff, 0x409a20ff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x70c82aff, 0xa8e640ff, 0xa8e640ff, 0x70c82aff, 0x70c82aff, 0x409a20ff, 0x409a20ff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x70c82aff, 0xa8e640ff, 0xa8e640ff, 0x70c82aff, 0x70c82aff, 0x409a20ff, 0x409a20ff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x409a20ff, 0x70c82aff, 0x409a20ff, 0x409a20ff, 0x24681aff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x70c82a00, 0x00000000, 0x00000000, 0x163e12ff, 0x70c82aff, 0x409a20ff, 0x24681aff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x70c82aff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000, 0xa8e64000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
        };
        static const uint32_t WAND[256] = {
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xa8e640ff,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x163e12ff, 0x163e12ff, 0x163e12ff, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0xa8e640ff, 0xdef884ff, 0xa8e640ff, 0x163e12ff, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0xa8e640ff, 0xa8e640ff, 0x70c82aff, 0x70c82aff, 0x163e12ff, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0xa8e640ff, 0xf6ffd6ff, 0x409a20ff, 0x24681aff, 0x163e12ff, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x70c82aff, 0x70c82aff, 0x409a20ff, 0x24681aff, 0x163e12ff, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x163e12ff, 0x409a20ff, 0x24681aff, 0x163e12ff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x3c3c44ff, 0x2c2c32ff, 0x163e12ff, 0x163e12ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x301d13ff, 0x2c2c32ff, 0x222226ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x301e13ff, 0x653d21ff, 0x321e13ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x301d13ff, 0x774626ff, 0x321f14ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x2f1c11ff, 0x794926ff, 0x311d12ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x00000000, 0x301d13ff, 0x52321dff, 0x301d12ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x00000000, 0x311f14ff, 0x663d22ff, 0x3b2314ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x00000000, 0x301d12ff, 0x663e23ff, 0x3b2315ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
            0x321f14ff, 0x683e23ff, 0x3c2415ff, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
        };
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const uint32_t c = CORE[y * 16 + x], w = WAND[y * 16 + x];
                put(px, TILE_SULFUR_CORE, x, y, float((c >> 24) & 255), float((c >> 16) & 255), float((c >> 8) & 255), float(c & 255));
                put(px, TILE_SULFUR_WAND, x, y, float((w >> 24) & 255), float((w >> 16) & 255), float((w >> 8) & 255), float(w & 255));
            }
    }
    softenBrickMortar(px);  // ab 1.85 hellere Fugen in allen Ziegelbildern
}
