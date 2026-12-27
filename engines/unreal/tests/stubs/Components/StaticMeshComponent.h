#pragma once
#include "Engine/StaticMesh.h"
class UStaticMeshComponent : public UObject { public: bool SetStaticMesh(UStaticMesh*) { return true; } };
