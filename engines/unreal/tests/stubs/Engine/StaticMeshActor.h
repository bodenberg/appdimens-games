#pragma once
#include "GameFramework/Actor.h"
#include "Components/StaticMeshComponent.h"
class AStaticMeshActor : public AActor { UStaticMeshComponent c; public: void SetMobility(EComponentMobility::Type) {} UStaticMeshComponent* GetStaticMeshComponent() { return &c; } };
