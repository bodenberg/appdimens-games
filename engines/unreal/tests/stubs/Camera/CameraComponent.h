#pragma once
#include "CoreMinimal.h"
class UCameraComponent : public UObject { public: float Fov = 0; void SetFieldOfView(float f) { Fov = f; } void SetConstraintAspectRatio(bool) {} };
