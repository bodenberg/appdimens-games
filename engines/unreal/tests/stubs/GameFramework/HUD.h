#pragma once
#include "GameFramework/Actor.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
class UFont;
// Checks what the example draws: everything has a size, and starts inside of the window.
class AHUD : public AActor {
public:
  using Super = AHUD;
  UCanvas* Canvas = nullptr;
  int32 Rects = 0, Written = 0, Bad = 0; std::vector<FString> Boxes;
  virtual void DrawHUD() { Rects = Written = Bad = 0; Boxes.clear(); }
  virtual void NotifyHitBoxClick(FName) {}
  void DrawRect(FLinearColor, float x, float y, float w, float h) { Rects++; if (!(w > 0 && h > 0 && std::isfinite(x + y + w + h) && x < (float)Canvas->SizeX && y < (float)Canvas->SizeY)) Bad++; }
  void DrawText(const FString& t, FLinearColor, float x, float y, UFont* = nullptr, float scale = 1, bool = false) { Written++; if (t.Len() == 0 || !(scale > 0) || x < 0 || y < 0 || y > (float)Canvas->SizeY) Bad++; }
  void GetTextSize(const FString& t, float& w, float& h, UFont* = nullptr, float scale = 1) const { w = (float)t.Len() * 12.f * scale; h = 24.f * scale; }
  void AddHitBox(FVector2D, FVector2D, FName n, bool, int32 = 0) { Boxes.push_back(n.ToString()); }
};
