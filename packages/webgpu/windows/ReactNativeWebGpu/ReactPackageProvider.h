#pragma once

#include "ReactPackageProvider.g.h"

namespace winrt::ReactNativeWebGpu::implementation {

struct ReactPackageProvider : ReactPackageProviderT<ReactPackageProvider> {
  ReactPackageProvider() = default;

  void CreatePackage(
      winrt::Microsoft::ReactNative::IReactPackageBuilder const
          &packageBuilder) noexcept;
};

} // namespace winrt::ReactNativeWebGpu::implementation

namespace winrt::ReactNativeWebGpu::factory_implementation {

struct ReactPackageProvider
    : ReactPackageProviderT<ReactPackageProvider, implementation::ReactPackageProvider> {};

} // namespace winrt::ReactNativeWebGpu::factory_implementation
