#include "ReactPackageProvider.h"

#include "WebGPUModule.h"
#include "WebGPUView.h"

namespace winrt::ReactNativeWebGpu::implementation {

void ReactPackageProvider::CreatePackage(
    winrt::Microsoft::ReactNative::IReactPackageBuilder const
        &packageBuilder) {
  rnwgpu::RegisterWebGPUModulePackage(packageBuilder);

  // TODO(windows-port, needs verification): the exact
  // AddViewComponent/ComponentViewFactory signature for a Composition
  // ComponentView has moved around across RNW releases; adjust to match the
  // target version's Microsoft.ReactNative.Composition headers.
  packageBuilder.AddViewComponent(
      L"WebGPUView",
      [](winrt::Microsoft::ReactNative::IReactViewComponentBuilder const
             &viewComponentBuilder) {
        auto compBuilder =
            viewComponentBuilder
                .as<winrt::Microsoft::ReactNative::Composition::
                        IReactCompositionViewComponentBuilder>();
        compBuilder.SetCreateViewComponentView(
            [](winrt::Microsoft::ReactNative::Composition::
                   CreateComponentViewArgs const &args) {
              return rnwgpu::WebGPUView::Create(args);
            });
      });
}

} // namespace winrt::ReactNativeWebGpu::implementation
