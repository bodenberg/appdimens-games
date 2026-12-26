#pragma once
#include "CoreMinimal.h"
struct FFileHelper { static bool LoadFileToString(FString& Out, const TCHAR* Path) { FILE* f = std::fopen(FTCHARToUTF8(Path).Get(), "rb"); if (!f) return false; for (int c; (c = std::fgetc(f)) != EOF;) Out.Append((char)c); std::fclose(f); return true; } };
