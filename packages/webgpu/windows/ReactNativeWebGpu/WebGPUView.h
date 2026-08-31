#pragma once

// ---------------------------------------------------------------------------
// Fabric ComponentView for Windows -- the counterpart to
// apple/WebGPUView.mm + apple/MetalView.mm (a UIView/NSView backed by a
// CAMetalLayer) and android's WebGPUView.java (a SurfaceView). The class
// shape below (deriving from the codegen-generated Codegen::BaseWebGPUView<T>,
// overriding CreateVisual/UpdateProps/UpdateLayoutMetrics, registering via
// Codegen::RegisterWebGPUViewNativeComponent<T>) is verified against real,
// current react-native-windows source read while writing this file:
// microsoft/react-native-windows's packages/sample-custom-component
// (MovingLight.h/.cpp and its generated MovingLight.g.h) is the closest
// real, building example of a Composition Fabric component with custom
// props and a hand-created Visual.
//
// What's still a "phase 1" compromise rather than a verified-correct
// integration: getting Dawn-rendered pixels on screen at all. RNW's
// Composition architecture gives each component a
// winrt::Microsoft::UI::Composition::Visual in a retained visual tree --
// there is no per-component native "layer" the way CAMetalLayer/
// ANativeWindow are. Dawn's Windows surface sources
// (wgpu::SurfaceSourceWindowsHWND et al.) all still expect Dawn to own an
// HWND-shaped surface, so this uses an owned child HWND positioned to
// track the component's layout (fed to
// WindowsPlatformContext::makeSurface), rather than compositing directly
// into the SpriteVisual this class returns from CreateVisual. That HWND
// doesn't participate in RN's transforms/opacity/clipping. Upgrading to a
// real ICompositionSurface-backed swapchain (created via
// IDXGIFactory2::CreateSwapChainForComposition +
// ICompositorInterop::CreateCompositionSurfaceForSwapChain, set as the
// SpriteVisual's Brush) is the documented follow-up, and would need Dawn
// to either adopt an externally-created swapchain or expose a lower-level
// D3D12 device/queue interop than wgpu::Surface currently does -- worth
// checking Dawn's own issue tracker/newer surface descriptors before
// reinventing this.
// ---------------------------------------------------------------------------

#include "codegen/react/components/RNWgpuViewSpec/WebGPUView.g.h"

#include <windows.h>
#include <winrt/Microsoft.ReactNative.Composition.h>
#include <winrt/Microsoft.ReactNative.h>
#include <winrt/Microsoft.UI.Composition.h>

namespace winrt::ReactNativeWebGpu {

struct WebGPUView : winrt::implements<WebGPUView, winrt::IInspectable>,
                    Codegen::BaseWebGPUView<WebGPUView> {
  WebGPUView() = default;
  ~WebGPUView();

  void UpdateProps(
      const winrt::Microsoft::ReactNative::ComponentView &view,
      const winrt::com_ptr<Codegen::WebGPUViewProps> &newProps,
      const winrt::com_ptr<Codegen::WebGPUViewProps> &oldProps) noexcept override;

  void UpdateLayoutMetrics(
      const winrt::Microsoft::ReactNative::ComponentView &view,
      const winrt::Microsoft::ReactNative::LayoutMetrics &newLayoutMetrics,
      const winrt::Microsoft::ReactNative::LayoutMetrics &oldLayoutMetrics) noexcept override;

  winrt::Microsoft::UI::Composition::Visual CreateVisual(
      const winrt::Microsoft::ReactNative::ComponentView &view) noexcept override;

private:
  void configureSurface(
      const winrt::Microsoft::ReactNative::ComponentView &view,
      int32_t contextId);
  void resizeSurface(int width, int height);
  void destroySurface();

  int32_t _contextId = 0;
  HWND _hwnd = nullptr;
  winrt::Microsoft::UI::Composition::SpriteVisual _visual{nullptr};
};

void RegisterWebGPUViewNativeComponent(
    winrt::Microsoft::ReactNative::IReactPackageBuilder const &packageBuilder) noexcept;

} // namespace winrt::ReactNativeWebGpu
