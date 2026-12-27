#pragma once
#include "GameFramework/Actor.h"
class APlayerController : public AActor { public: uint32 bShowMouseCursor : 1, bEnableClickEvents : 1, bEnableTouchEvents : 1; void SetViewTarget(AActor*) {} };
