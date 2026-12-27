#pragma once
#include "CoreMinimal.h"
struct FDynamicRHI { const TCHAR* Name = TEXT("D3D12"); const TCHAR* GetName() { return Name; } };
inline FDynamicRHI GStubRHI;
inline FDynamicRHI* GDynamicRHI = &GStubRHI;
inline uint32 GRHIVendorId = 0x10DE;
inline FString GRHIAdapterName;
inline uint32 RHIGetGPUFrameCycles(uint32 = 0) { return 30000; } // 30 ms
