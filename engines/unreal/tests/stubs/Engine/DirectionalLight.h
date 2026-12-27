#pragma once
#include "GameFramework/Actor.h"
#include "Components/LightComponent.h"
class ADirectionalLight : public AActor { ULightComponent c; public: ULightComponent* GetLightComponent() { return &c; } };
