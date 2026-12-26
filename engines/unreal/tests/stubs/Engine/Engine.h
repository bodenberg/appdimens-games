#pragma once
#include "Engine/GameViewportClient.h"
#include "Engine/Font.h"
class UEngine { public: UGameViewportClient* GameViewport = nullptr; static UFont* GetLargeFont() { static UFont f; return &f; } template <class T> T* GetEngineSubsystem() { static T s; return &s; } };
inline UEngine* GEngine = nullptr;
