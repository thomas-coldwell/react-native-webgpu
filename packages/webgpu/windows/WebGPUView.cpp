// ---------------------------------------------------------------------------
// UNVERIFIED SCAFFOLD (windows-port, phase 1)
//
// Nothing in this file has been compiled or run against a real
// react-native-windows checkout — there's no Windows/MSVC toolchain in the
// environment this was written in. It mirrors the *shape* of
// apple/WebGPUView.mm + apple/MetalView.mm (attach a native surface on
// mount, resize it on layout, detach it on unmount, all through the shared
// SurfaceRegistry/RNWebGPUManager) using RNW's public Composition
// ComponentView API as best-known from its documented shape. Two specific
// calls are flagged inline as needing verification against the target RNW
// version before this will build:
//   1. The base ComponentView class name/virtual signatures (UpdateProps,
//      UpdateLayoutMetrics) — these have shifted across RNW releases as the
//      Composition/Fabric API has stabilized.
//   2. How to obtain a parent HWND to host this component's child HWND
//      under (see configureSurface below).
// Everything downstream of getting a valid HWND — makeSurface, attach/
// resize/detach through SurfaceRegistry — is the same, already-working
// logic apple/MetalView.mm uses, just retargeted.
// ---------------------------------------------------------------------------

#include "WebGPUView.h"

#include "SurfaceRegistry.h"
#include "WebGPUModule.h"
#include "WindowsPlatformContext.h"

#include <NativeWebGPUModuleSpecJSI.h>

namespace rnwgpu {

namespace {
const wchar_t *kWindowClassName = L"RNWGPUSurfaceHWND";

void ensureWindowClassRegistered() {
  static bool registered = false;
  if (registered) {
    return;
  }
  WNDCLASSW wc = {};
  wc.lpfnWndProc = DefWindowProcW;
  wc.hInstance = GetModuleHandle(nullptr);
  wc.lpszClassName = kWindowClassName;
  RegisterClassW(&wc);
  registered = true;
}
} // namespace

WebGPUView::WebGPUView(
    winrt::Microsoft::ReactNative::Composition::CreateComponentViewArgs const
        &args) {
  ensureWindowClassRegistered();
}

WebGPUView::~WebGPUView() { destroySurface(); }

winrt::Microsoft::ReactNative::ComponentView WebGPUView::Create(
    winrt::Microsoft::ReactNative::Composition::CreateComponentViewArgs const
        &args) {
  return winrt::make<WebGPUView>(args);
}

void WebGPUView::UpdateProps(
    winrt::Microsoft::ReactNative::ComponentView const & /*view*/,
    winrt::Microsoft::ReactNative::IComponentProps const &newProps,
    winrt::Microsoft::ReactNative::IComponentProps const & /*oldProps*/) {
  // The generated WebGPUView props reader gives us `contextId` the same way
  // the codegen'd WebGPUViewProps does on Apple/Android; contextId is set
  // once at mount and never changes (see apple/WebGPUView.mm's identical
  // comment), so re-configuring on every props update is unnecessary once
  // this is wired to the real generated accessor.
  int32_t contextId = 0; // TODO: read from newProps via the generated
                         // WebGPUView codegen accessor once available.
  if (contextId != 0 && contextId != _contextId) {
    configureSurface(contextId);
  }
}

void WebGPUView::UpdateLayoutMetrics(
    winrt::Microsoft::ReactNative::ComponentView const & /*view*/,
    winrt::Microsoft::ReactNative::LayoutMetrics const &metrics,
    winrt::Microsoft::ReactNative::LayoutMetrics const & /*oldMetrics*/) {
  auto frame = metrics.Frame;
  resizeSurface(static_cast<int>(frame.Width), static_cast<int>(frame.Height));
}

void WebGPUView::configureSurface(int32_t contextId) {
  destroySurface();
  _contextId = contextId;

  // TODO(windows-port, needs verification): a child HWND needs a parent
  // HWND to size/z-order/paint correctly, but Composition-based Fabric
  // components don't own one directly the way a XAML SwapChainPanel would.
  // The top-level window is reachable through the hosting
  // CompositionRootView / ReactContext (community JSI-heavy modules such as
  // react-native-skia's Windows backend solve the same problem); plug that
  // lookup in here. Until then this HWND is created but never parented, so
  // nothing renders on screen yet.
  HWND parentHwnd = nullptr;

  _hwnd = CreateWindowExW(0, kWindowClassName, L"", WS_CHILD | WS_VISIBLE, 0,
                          0, 1, 1, parentHwnd, nullptr,
                          GetModuleHandle(nullptr), nullptr);
  if (!_hwnd) {
    return;
  }

  auto manager = WebGPUModule::getManager();
  if (!manager) {
    return;
  }

  RECT rect;
  GetClientRect(_hwnd, &rect);
  auto &registry = SurfaceRegistry::getInstance();
  auto gpu = manager->_gpu;
  auto surface = manager->_platformContext->makeSurface(
      gpu, static_cast<void *>(_hwnd), rect.right - rect.left,
      rect.bottom - rect.top);
  auto info = registry.attachSurface(
      contextId, gpu, rect.right - rect.left, rect.bottom - rect.top, _hwnd,
      surface, [](void *hwnd) { DestroyWindow(static_cast<HWND>(hwnd)); });
  manager->flushPendingSurfaceTransition(info);
}

void WebGPUView::resizeSurface(int width, int height) {
  if (!_hwnd) {
    return;
  }
  SetWindowPos(_hwnd, nullptr, 0, 0, width, height,
              SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  auto &registry = SurfaceRegistry::getInstance();
  if (auto info = registry.getSurfaceInfo(_contextId)) {
    info->resize(width, height);
  }
}

void WebGPUView::destroySurface() {
  if (!_hwnd) {
    return;
  }
  auto &registry = SurfaceRegistry::getInstance();
  if (auto info = registry.getSurfaceInfo(_contextId)) {
    info->detachSurface();
  }
  registry.removeSurfaceInfo(_contextId);
  // The registry's releaser (above) owns destroying _hwnd.
  _hwnd = nullptr;
}

} // namespace rnwgpu
