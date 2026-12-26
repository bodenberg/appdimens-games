#pragma once
#include "GameFramework/Actor.h"
class APlayerController;
class UWorld : public UObject { public: template <class T> T* SpawnActor(const FVector&, const FRotator&) { static std::vector<std::unique_ptr<T>> all; all.push_back(std::make_unique<T>()); return all.back().get(); } double GetTimeSeconds() const { return 1.5; } APlayerController* GetFirstPlayerController() const { return nullptr; } };
inline UWorld* AActor::GetWorld() const { static UWorld w; return &w; }
