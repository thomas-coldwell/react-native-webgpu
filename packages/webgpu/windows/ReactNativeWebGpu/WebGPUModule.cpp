#include "pch.h"

#include "WebGPUModule.h"

#include "WindowsPlatformContext.h"

namespace jsi = facebook::jsi;
namespace react = facebook::react;

namespace rnwgpu {

static std::shared_ptr<RNWebGPUManager> g_webgpuManager;
static HWND g_topLevelWindow = nullptr;

void WebGPUModule::setTopLevelWindow(HWND hwnd) { g_topLevelWindow = hwnd; }

HWND WebGPUModule::getTopLevelWindow() { return g_topLevelWindow; }

WebGPUModule::WebGPUModule(std::shared_ptr<react::CallInvoker> jsInvoker)
    : react::TurboModule("WebGPUModule", std::move(jsInvoker)) {
  methodMap_["install"] = MethodMetadata{
      0, [](jsi::Runtime &rt, react::TurboModule &turboModule,
            const jsi::Value * /*args*/, size_t /*count*/) -> jsi::Value {
        return jsi::Value(static_cast<WebGPUModule &>(turboModule).install(rt));
      }};
}

std::shared_ptr<RNWebGPUManager> WebGPUModule::getManager() {
  return g_webgpuManager;
}

bool WebGPUModule::install(jsi::Runtime &rt) {
  if (g_webgpuManager != nullptr) {
    // Already initialized (e.g. a Fast Refresh reload re-running JS), ignore.
    return true;
  }

  if (!jsInvoker_) {
    throw std::runtime_error(
        "Failed to install react-native-webgpu: CallInvoker was null!");
  }

  std::shared_ptr<PlatformContext> platformContext =
      std::make_shared<WindowsPlatformContext>();
  g_webgpuManager =
      std::make_shared<RNWebGPUManager>(&rt, jsInvoker_, platformContext);
  return true;
}

} // namespace rnwgpu
