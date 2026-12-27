#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "AppDimensDemoGameMode.generated.h"

class ACameraActor;
class AStaticMeshActor;

/** Shows the mouse, so that the buttons of the HUD work. */
UCLASS()
class AAppDimensDemoPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	AAppDimensDemoPlayerController();
};

/** Builds the 3D scene from engine meshes, so that the demo needs no assets. */
UCLASS()
class AAppDimensDemoGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AAppDimensDemoGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	AStaticMeshActor* Box(const FVector& At, const FVector& Size);

	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Towers;
	UPROPERTY() TObjectPtr<ACameraActor> Camera;
};
