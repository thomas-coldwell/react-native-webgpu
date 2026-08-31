#include "WebGPUModule.h"

#include "WindowsPlatformContext.h"

namespace rnwgpu {

static std::shared_ptr<RNWebGPUManager> g_webgpuManager;

WebGPUModule::WebGPUModule(
    winrt::Microsoft::ReactNative::ReactContext const &reactContext,
    std::shared_ptr<facebook::react::CallInvoker> jsInvoker)
    : facebook::react::NativeWebGPUModuleSpecJSI(jsInvoker),
      _reactContext(reactContext) {}

std::shared_ptr<RNWebGPUManager> WebGPUModule::getManager() {
  return g_webgpuManager;
}

bool WebGPUModule::install(facebook::jsi::Runtime &rt) {
  if (g_webgpuManager != nullptr) {
    // Already initialized (e.g. a Fast Refresh reload re-running JS), ignore.
    return true;
  }

  // NOTE(windows-port): this is the one piece of this module that most
  // needs verifying against the actual react-native-windows version this
  // ships against. `rt` is handed to us directly by the JSI TurboModule
  // infrastructure (same as Apple's `self.bridge.runtime` / Android's JNI
  // runtime pointer), so no extra lookup is needed for it. What differs per
  // RNW version is how a TurboModule obtains the `react::CallInvoker` it
  // needs to hop back onto the JS thread from background work (async image
  // decode, etc.) — some RNW releases inject it through the constructor
  // (as assumed above, mirroring the JSI Spec base class other platforms
  // use), others expose it via `Microsoft::ReactNative::ReactContext`. If
  // the constructor-injected invoker above doesn't come through non-null in
  // practice, pull it from `_reactContext` instead.
  std::shared_ptr<facebook::react::CallInvoker> jsInvoker = jsInvoker_;
  if (!jsInvoker) {
    throw std::runtime_error(
        "Failed to install react-native-webgpu: CallInvoker was null!");
  }

  std::shared_ptr<PlatformContext> platformContext =
      std::make_shared<WindowsPlatformContext>();
  g_webgpuManager =
      std::make_shared<RNWebGPUManager>(&rt, jsInvoker, platformContext);
  return true;
}

void RegisterWebGPUModulePackage(
    winrt::Microsoft::ReactNative::IReactPackageBuilder const &packageBuilder) {
  // AddTurboModule registers a raw JSI TurboModule (as opposed to a
  // REACT_MODULE-annotated reflection module) — the same approach other
  // JSI-heavy libraries (Reanimated, react-native-skia) use for their
  // Windows ports, since WebGPUModule implements the generated
  // NativeWebGPUModuleSpecJSI directly rather than going through RNW's
  // reflection layer.
  packageBuilder.AddTurboModule(
      L"WebGPUModule",
      winrt::Microsoft::ReactNative::MakeTurboModuleProvider(
          [](winrt::Microsoft::ReactNative::ReactContext const &reactContext,
             std::shared_ptr<facebook::react::CallInvoker> const &jsInvoker)
              -> std::shared_ptr<facebook::react::TurboModule> {
            return std::make_shared<WebGPUModule>(reactContext, jsInvoker);
          }));
}

} // namespace rnwgpu
