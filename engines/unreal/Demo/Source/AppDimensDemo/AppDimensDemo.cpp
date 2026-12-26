#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

// Custom strategies (code, formulas, JSON) have an implementation part, which goes in exactly one file of your module.
THIRD_PARTY_INCLUDES_START
#define ADC_IMPLEMENTATION
#include "appdimens/appdimens_custom.h"
THIRD_PARTY_INCLUDES_END

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, AppDimensDemo, "AppDimensDemo");
