#pragma once

// Entry point an app's ReactPackageProvider list adds (the Windows
// equivalent of RCT_EXPORT_MODULE's auto-registration on Apple, and
// WebGPUPackage on Android): wires up the WebGPUModule TurboModule and the
// WebGPUView Fabric component together so consuming apps only need to add
// this one provider.
//
// Unverified alongside the rest of windows/*.h/.cpp — see the note at the
// top of WebGPUView.cpp.

#include <winrt/Microsoft.ReactNative.h>

namespace winrt::ReactNativeWebGpu::implementation {

struct ReactPackageProvider
    : winrt::implements<ReactPackageProvider,
                        winrt::Microsoft::ReactNative::IReactPackageProvider> {
  void CreatePackage(
      winrt::Microsoft::ReactNative::IReactPackageBuilder const
          &packageBuilder);
};

} // namespace winrt::ReactNativeWebGpu::implementation
