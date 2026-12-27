#pragma once
#include "GameFramework/Actor.h"
#include "Camera/CameraComponent.h"
class ACameraActor : public AActor { UCameraComponent c; public: UCameraComponent* GetCameraComponent() { return &c; } };
