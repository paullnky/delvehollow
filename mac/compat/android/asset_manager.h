#pragma once
// Mac: die Dateien des Spiels liegen im Programmpaket unter Contents/Resources/assets/ (statt im APK); MacPlatform.cpp liest
// sie ganz ein
#include <cstddef>
#include <cstdint>
typedef long dvh_off_t;
struct AAssetManager;
struct AAsset;
enum { AASSET_MODE_UNKNOWN = 0, AASSET_MODE_RANDOM = 1, AASSET_MODE_STREAMING = 2, AASSET_MODE_BUFFER = 3 };
AAsset* AAssetManager_open(AAssetManager* mgr, const char* filename, int mode);
void AAsset_close(AAsset* a);
const void* AAsset_getBuffer(AAsset* a);
dvh_off_t AAsset_getLength(AAsset* a);
int AAsset_read(AAsset* a, void* buf, size_t count);
