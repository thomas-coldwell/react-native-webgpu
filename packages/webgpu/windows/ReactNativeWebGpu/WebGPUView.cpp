#include "pch.h"

#include "WebGPUView.h"

#include "SurfaceRegistry.h"
#include "WebGPUModule.h"
#include "WindowsPlatformContext.h"

namespace winrt::ReactNativeWebGpu {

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

WebGPUView::~WebGPUView() { destroySurface(); }

void WebGPUView::UpdateProps(
    const winrt::Microsoft::ReactNative::ComponentView &view,
    const winrt::com_ptr<Codegen::WebGPUViewProps> &newProps,
    const winrt::com_ptr<Codegen::WebGPUViewProps> &oldProps) noexcept {
  // contextId is set once at mount and never changes -- it isn't available
  // for users to modify (same comment as apple/WebGPUView.mm's
  // updateProps:).
  if (newProps->contextId != 0 &&
      (!oldProps || newProps->contextId != oldProps->contextId)) {
    configureSurface(view, newProps->contextId);
  }

  Codegen::BaseWebGPUView<WebGPUView>::UpdateProps(view, newProps, oldProps);
}

void WebGPUView::UpdateLayoutMetrics(
    const winrt::Microsoft::ReactNative::ComponentView & /*view*/,
    const winrt::Microsoft::ReactNative::LayoutMetrics &newLayoutMetrics,
    const winrt::Microsoft::ReactNative::LayoutMetrics & /*oldLayoutMetrics*/) noexcept {
  auto scale = newLayoutMetrics.PointScaleFactor;
  auto width = static_cast<int>(newLayoutMetrics.Frame.Width * scale);
  auto height = static_cast<int>(newLayoutMetrics.Frame.Height * scale);
  if (_visual) {
    _visual.Size({static_cast<float>(width), static_cast<float>(height)});
  }
  resizeSurface(width, height);
}

winrt::Microsoft::UI::Composition::Visual WebGPUView::CreateVisual(
    const winrt::Microsoft::ReactNative::ComponentView &view) noexcept {
  auto compositor =
      view.as<winrt::Microsoft::ReactNative::Composition::ComponentView>()
          .Compositor();
  _visual = compositor.CreateSpriteVisual();
  // The actual Dawn-rendered pixels come from the overlaid child HWND (see
  // the design note in WebGPUView.h), not this Visual's brush -- it exists
  // so RN's layout system has something to size/position.
  return _visual;
}

void WebGPUView::configureSurface(
    const winrt::Microsoft::ReactNative::ComponentView & /*view*/,
    int32_t contextId) {
  destroySurface();
  _contextId = contextId;
  ensureWindowClassRegistered();

  HWND parentHwnd = WebGPUModule::getTopLevelWindow();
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
  auto &registry = rnwgpu::SurfaceRegistry::getInstance();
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
  if (!_hwnd || width <= 0 || height <= 0) {
    return;
  }
  SetWindowPos(_hwnd, nullptr, 0, 0, width, height,
              SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  auto &registry = rnwgpu::SurfaceRegistry::getInstance();
  if (auto info = registry.getSurfaceInfo(_contextId)) {
    info->resize(width, height);
  }
}

void WebGPUView::destroySurface() {
  if (!_hwnd) {
    return;
  }
  auto &registry = rnwgpu::SurfaceRegistry::getInstance();
  if (auto info = registry.getSurfaceInfo(_contextId)) {
    info->detachSurface();
  }
  registry.removeSurfaceInfo(_contextId);
  // The registry's releaser (above) owns destroying _hwnd.
  _hwnd = nullptr;
}

void RegisterWebGPUViewNativeComponent(
    winrt::Microsoft::ReactNative::IReactPackageBuilder const
        &packageBuilder) noexcept {
  Codegen::RegisterWebGPUViewNativeComponent<WebGPUView>(packageBuilder, {});
}

} // namespace winrt::ReactNativeWebGpu
