#pragma once
#include "CoreMinimal.h"
struct FPlatformTime { static float ToMilliseconds(uint32 c) { return (float)c / 1000.f; } };
