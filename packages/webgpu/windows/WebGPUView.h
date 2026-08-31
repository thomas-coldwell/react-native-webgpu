#pragma once

// ---------------------------------------------------------------------------
// UNVERIFIED SCAFFOLD — see the design note at the top of WebGPUView.cpp.
//
// This is the Windows counterpart to apple/WebGPUView.mm + apple/MetalView.mm
// (a UIView/NSView Fabric ComponentView backed by a CAMetalLayer) and
// android's WebGPUView.java (a SurfaceView-backed Fabric component). Windows
// has no exact equivalent of "a view with a native rendering layer": RNW's
// New Architecture renders through a retained Composition (Visual-tree) API
// rather than one native view per Fabric component, so this file takes the
// pragmatic "phase 1" route of an owned child HWND positioned to track the
// component's layout, and hands that HWND to Dawn via
// wgpu::SurfaceSourceWindowsHWND (see WindowsPlatformContext::makeSurface).
// A windowed child HWND doesn't compose with RN transforms/opacity/clipping
// the way a true Composition surface would; upgrading to a
// ICompositionSurface-backed swapchain (via SurfaceSourceWindowsSwapChanPanel
// or a DXGI composition swapchain wrapped through ICompositorInterop) is the
// documented follow-up once this compiles against a real RNW checkout.
// ---------------------------------------------------------------------------

#include <winrt/Microsoft.ReactNative.Composition.h>
#include <winrt/Microsoft.ReactNative.h>

#include <windows.h>

namespace rnwgpu {

class WebGPUView : public winrt::implements<
                       WebGPUView,
                       winrt::Microsoft::ReactNative::Composition::
                           implementation::ComponentView> {
public:
  WebGPUView(winrt::Microsoft::ReactNative::Composition::CreateComponentViewArgs
                 const &args);
  ~WebGPUView();

  void UpdateProps(
      winrt::Microsoft::ReactNative::ComponentView const &view,
      winrt::Microsoft::ReactNative::IComponentProps const &newProps,
      winrt::Microsoft::ReactNative::IComponentProps const &oldProps);

  void UpdateLayoutMetrics(
      winrt::Microsoft::ReactNative::ComponentView const &view,
      winrt::Microsoft::ReactNative::LayoutMetrics const &metrics,
      winrt::Microsoft::ReactNative::LayoutMetrics const &oldMetrics);

  static winrt::Microsoft::ReactNative::ComponentView Create(
      winrt::Microsoft::ReactNative::Composition::CreateComponentViewArgs
          const &args);

private:
  void configureSurface(int32_t contextId);
  void resizeSurface(int width, int height);
  void destroySurface();

  int32_t _contextId = 0;
  HWND _hwnd = nullptr;
};

} // namespace rnwgpu
