#include "pch.h"

#include "ReactPackageProvider.h"
#if __has_include("ReactPackageProvider.g.cpp")
#include "ReactPackageProvider.g.cpp"
#endif

#include "WebGPUModule.h"
#include "WebGPUView.h"

#include <TurboModuleProvider.h>

using namespace winrt::Microsoft::ReactNative;

namespace winrt::ReactNativeWebGpu::implementation {

namespace {

// Adapted from winrt::Microsoft::ReactNative::AddTurboModuleProvider in
// react-native-windows' vnext/Microsoft.ReactNative.Cxx/TurboModuleProvider.h
// (read directly from the react-native-windows source while writing this
// file). Reimplemented rather than called as-is so we can also capture the
// top-level app HWND from the IReactContext the module initializer is
// handed -- that's the one place in this module's lifecycle a ReactContext
// is available, and WebGPUView needs it as the parent for its child-HWND
// Dawn surface (see the design note at the top of WebGPUView.h).
void AddWebGPUModuleProvider(IReactPackageBuilder const &packageBuilder) {
  packageBuilder.AddTurboModule(
      L"WebGPUModule",
      [](IReactModuleBuilder const &moduleBuilder) noexcept
          -> winrt::Windows::Foundation::IInspectable {
        IJsiHostObject abiTurboModule{nullptr};
        // We expect the initializer to be called immediately for
        // TurboModules.
        moduleBuilder.AddInitializer(
            [&abiTurboModule](IReactContext const &context) mutable {
              auto topLevelWindowId =
                  ReactCoreInjection::GetTopLevelWindowId(context.Properties());
              rnwgpu::WebGPUModule::setTopLevelWindow(
                  reinterpret_cast<HWND>(
                      static_cast<uintptr_t>(topLevelWindowId)));

              auto callInvoker = ReactContext{context}.CallInvoker();
              auto turboModule =
                  std::make_shared<rnwgpu::WebGPUModule>(callInvoker);
              abiTurboModule = winrt::make<JsiHostObjectGetOrCreateWrapper>(
                  context, std::move(turboModule));
            });
        return abiTurboModule.as<winrt::Windows::Foundation::IInspectable>();
      });
}

} // namespace

void ReactPackageProvider::CreatePackage(
    IReactPackageBuilder const &packageBuilder) noexcept {
  AddWebGPUModuleProvider(packageBuilder);
  RegisterWebGPUViewNativeComponent(packageBuilder);
}

} // namespace winrt::ReactNativeWebGpu::implementation
