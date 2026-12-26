#pragma once
#include <memory>
#include "CoreMinimal.h"
class UWorld; class UClass : public UObject {};
struct EEndPlayReason { enum Type { Destroyed, Quit }; };
struct EComponentMobility { enum Type { Static, Stationary, Movable }; };
template <class T> struct TSubclassOf { UClass* c = nullptr; TSubclassOf& operator=(UClass* k) { c = k; return *this; } TSubclassOf& operator=(std::nullptr_t) { c = nullptr; return *this; } };
struct FActorTickFunction { bool bCanEverTick = false; };
class AActor : public UObject {
public:
  FActorTickFunction PrimaryActorTick;
  virtual void BeginPlay() {} virtual void Tick(float) {} virtual void EndPlay(const EEndPlayReason::Type) {}
  UWorld* GetWorld() const;
  bool SetActorLocation(const FVector&) { return true; } bool SetActorLocationAndRotation(FVector, FRotator) { return true; } void SetActorScale3D(FVector) {}
  static UClass* StaticClass() { static UClass c; return &c; }
};
template <class T> T* LoadObject(UObject*, const TCHAR*) { static T t; return &t; }
