#include "AppDimensDemoGameMode.h"
#include "AppDimensDemoHUD.h"
#include "AppDimensLibrary.h"
#include "AppDimensSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"

AAppDimensDemoPlayerController::AAppDimensDemoPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableTouchEvents = true;
}

AAppDimensDemoGameMode::AAppDimensDemoGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	HUDClass = AAppDimensDemoHUD::StaticClass();
	PlayerControllerClass = AAppDimensDemoPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
}

AStaticMeshActor* AAppDimensDemoGameMode::Box(const FVector& At, const FVector& Size)
{
	AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(At, FRotator::ZeroRotator);
	Actor->SetMobility(EComponentMobility::Movable);
	Actor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Actor->SetActorScale3D(Size); // the cube of the engine measures 1 m
	return Actor;
}

void AAppDimensDemoGameMode::BeginPlay()
{
	Super::BeginPlay();
	ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-50.f, 30.f, 0.f));
	Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	Box(FVector(0.f, 0.f, -5.f), FVector(60.f, 60.f, 0.1f));
	for (int32 I = -15; I <= 15; I++) // thin lines show what an upscaler does
	{
		Box(FVector(I * 100.f, 0.f, 1.f), FVector(0.03f, 30.f, 0.02f));
		Box(FVector(0.f, I * 100.f, 1.f), FVector(30.f, 0.03f, 0.02f));
	}
	for (int32 I = 0; I < 49; I++) Towers.Add(Box(FVector::ZeroVector, FVector(1.f, 1.f, 1.f)));
	Camera = GetWorld()->SpawnActor<ACameraActor>(FVector(1300.f, 0.f, 600.f), FRotator::ZeroRotator);
	if (APlayerController* Player = GetWorld()->GetFirstPlayerController()) Player->SetViewTarget(Camera);
}

void AAppDimensDemoGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float T = GetWorld()->GetTimeSeconds();
	for (int32 I = 0; I < Towers.Num(); I++)
	{
		const float H = 2.f + 1.2f * FMath::Sin(T * 1.5f + I);
		Towers[I]->SetActorScale3D(FVector(0.9f, 0.9f, H));
		Towers[I]->SetActorLocation(FVector((I % 7 - 3) * 170.f, (I / 7 - 3) * 170.f, H * 50.f));
	}
	const FVector Eye(1300.f * FMath::Cos(T * 0.2f), 1300.f * FMath::Sin(T * 0.2f), 600.f);
	Camera->SetActorLocationAndRotation(Eye, (FVector(0.f, 0.f, 120.f) - Eye).Rotation());

	// 80 degrees at 16:9; a tall window keeps that width, an ultrawide one shows more, up to 120.
	if (const UAppDimensSubsystem* AppDimens = UAppDimensSubsystem::Get())
	{
		const FIntPoint Size = AppDimens->GetViewportSize();
		Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
		Camera->GetCameraComponent()->SetFieldOfView(UAppDimensLibrary::HorizontalFovForAspect(EAppDimensFovPolicy::Hybrid, 80.f, 16.f / 9.f, static_cast<float>(Size.X) / static_cast<float>(Size.Y), 120.f));
	}
}
