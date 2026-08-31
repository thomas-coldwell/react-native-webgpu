#pragma once

#include <memory>

#include "RNWebGPUManager.h"

#include <ReactCommon/CallInvoker.h>
#include <ReactCommon/TurboModule.h>
#include <windows.h>
#include <winrt/Microsoft.ReactNative.h>

namespace rnwgpu {

// TurboModule entry point on Windows. Mirrors apple/WebGPUModule.mm: the
// single `install()` call builds the shared RNWebGPUManager (the same class
// Apple/Android construct) with a WindowsPlatformContext, wiring it to the
// JS runtime + CallInvoker so the rest of cpp/rnwgpu/** works unchanged.
//
// This derives directly from facebook::react::TurboModule (registering
// `install` by hand in methodMap_) rather than from a react-native-windows
// *codegen*-generated Spec class. RNW's own `modulesWindows` codegen
// generates a `winrt::Microsoft::ReactNative::TurboModuleSpec`-based
// reflection module (REACT_MODULE/REACT_SYNC_METHOD style) that only ever
// hands methods ABI-safe JSValue arguments -- it never exposes a raw
// facebook::jsi::Runtime&, which is exactly what install() needs to build
// RNWebGPUManager the same way every other platform does. The raw-JSI
// TurboModule path used here instead (facebook::react::TurboModule +
// AddTurboModuleProvider from <TurboModuleProvider.h>) is a first-party,
// supported RNW mechanism for exactly this case -- verified against
// react-native-windows' own vnext/Microsoft.ReactNative.Cxx/TurboModuleProvider.h
// and vnext/Microsoft.ReactNative.IntegrationTests/JsiTurboModuleTests.cpp,
// both real Microsoft-authored source read while writing this file.
class WebGPUModule : public facebook::react::TurboModule {
public:
  explicit WebGPUModule(
      std::shared_ptr<facebook::react::CallInvoker> jsInvoker);

  bool install(facebook::jsi::Runtime &rt);

  static std::shared_ptr<RNWebGPUManager> getManager();

  // The top-level app HWND, captured in ReactPackageProvider.cpp's
  // TurboModule registration (the one place in this module's lifecycle
  // that hands us a ReactContext to read it from via
  // ReactCoreInjection::GetTopLevelWindowId). WebGPUView uses it as the
  // parent for its child-HWND Dawn surface -- see the design note at the
  // top of WebGPUView.h.
  static void setTopLevelWindow(HWND hwnd);
  static HWND getTopLevelWindow();
};

} // namespace rnwgpu
