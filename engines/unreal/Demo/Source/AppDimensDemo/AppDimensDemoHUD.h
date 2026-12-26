#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AppDimensTypes.h"
THIRD_PARTY_INCLUDES_START
#include "appdimens/graphics.h"
#include "appdimens/appdimens_custom.h"
THIRD_PARTY_INCLUDES_END
#include "AppDimensDemoHUD.generated.h"

/** Every strategy, custom strategies (code, formula, JSON), resize, physical units, text, the window, and upscaling. */
UCLASS()
class AAppDimensDemoHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void DrawHUD() override;
	/** Buttons are hit boxes; their name says what they do. */
	virtual void NotifyHitBoxClick(FName BoxName) override;

private:
	const ad_metrics& Metrics() const;
	float Px(float DesignPx, EAppDimensStrategy Strategy = EAppDimensStrategy::Auto) const;
	float TextPx(float DesignPx) const;

	FVector2D Text(const FString& String, float AtX, float AtY, float SizePx, const FLinearColor& Color);
	FVector2D TextSize(const FString& String, float SizePx) const;
	void Line(const FString& String, const FLinearColor& Color, float DesignPx = 20.f);
	void Bar(const FString& Name, const FString& Code, float SizePx);
	void Button(const FString& Label, bool bSelected);
	void NextRow();
	void Outline(float AtX, float AtY, float W, float H, const FLinearColor& Color);

	void Strategies();
	void Custom();
	void Resize();
	void Units();
	void Texts();
	void Window();
	void Upscaling();
	void ApplyQuality(EAppDimensQuality NewQuality);

	FString Page = TEXT("Strategies");
	EAppDimensQuality Quality = EAppDimensQuality::Quality;
	bool bGovernor = false;
	adg_governor Governor{};
	adc_strategy* Arcade = nullptr;
	float X = 0.f, Y = 0.f, Margin = 0.f, TextScale = 1.f;
};
