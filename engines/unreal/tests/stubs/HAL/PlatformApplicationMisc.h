#pragma once
#include "CoreMinimal.h"
enum class EScreenPhysicalAccuracy { Unknown, Approximation, Truth };
struct FPlatformApplicationMisc { static EScreenPhysicalAccuracy GetPhysicalScreenDensity(int32&) { return EScreenPhysicalAccuracy::Unknown; } static float GetDPIScaleFactorAtPoint(float, float) { return 1.f; } };
