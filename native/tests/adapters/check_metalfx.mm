// Compiles the MetalFX adapters against Apple's SDK, and runs them where the GPU supports MetalFX.
// clang++ -std=c++17 -fobjc-arc -Inative/include check_metalfx.mm -framework Foundation -framework Metal -framework MetalFX
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>
#include <cmath>
#include "appdimens/adapters.h"

static int fails = 0;
static void check(bool ok, const char *what) { if (!ok) { printf("FAIL %s\n", what); fails++; } }

#if defined(__MAC_OS_X_VERSION_MAX_ALLOWED) && __MAC_OS_X_VERSION_MAX_ALLOWED >= 260000
API_AVAILABLE(macos(26.0)) void compile_only(id<MTLFXFrameInterpolator> it, const adg_frame &f) { appdimens::adg_fill_metalfx_interpolator(it, f); }
#define ADG_HAS_INTERPOLATOR 1
#endif

int main() {
    @autoreleasepool {
        adg_frame f;
        adg_frame_default(&f, 960, 540, 1920, 1080);
        f.jitter.px = 0.25f; f.reverse_z = 1;
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (device && [MTLFXTemporalScalerDescriptor supportsDevice:device]) {
            MTLFXTemporalScalerDescriptor *d = [MTLFXTemporalScalerDescriptor new];
            d.inputWidth = 960; d.inputHeight = 540; d.outputWidth = 1920; d.outputHeight = 1080;
            d.colorTextureFormat = MTLPixelFormatRGBA16Float; d.outputTextureFormat = MTLPixelFormatRGBA16Float;
            d.depthTextureFormat = MTLPixelFormatDepth32Float; d.motionTextureFormat = MTLPixelFormatRG16Float;
            id<MTLFXTemporalScaler> scaler = [d newTemporalScalerWithDevice:device];
            if (scaler) {
                appdimens::adg_fill_metalfx_scaler(scaler, f);
                check(std::fabs(scaler.jitterOffsetX - 0.25f) < 1e-6f && std::fabs(scaler.motionVectorScaleX - 960) < 1e-3f, "values");
                check(scaler.isDepthReversed && scaler.inputContentWidth == 960, "flags");
                puts("metalfx: ran on this GPU");
            } else puts("metalfx: compiled; no scaler on this machine");
        } else puts("metalfx: compiled; this GPU has no MetalFX");
#ifdef ADG_HAS_INTERPOLATOR
        puts("metalfx: frame interpolator compiled");
#else
        puts("metalfx: this Xcode has no frame interpolator, not checked");
#endif
        printf("metalfx: %d failures\n", fails);
        return fails != 0;
    }
}
