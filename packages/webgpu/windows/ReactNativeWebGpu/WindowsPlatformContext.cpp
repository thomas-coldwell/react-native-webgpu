#include "pch.h"

#include "WindowsPlatformContext.h"

#include <algorithm>
#include <thread>

#include <shlwapi.h>
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "windowscodecs.lib")

namespace rnwgpu {

wgpu::Surface WindowsPlatformContext::makeSurface(wgpu::Instance instance,
                                                  void *surface, int /*width*/,
                                                  int /*height*/) {
  // `surface` is an HWND: the child window WebGPUView creates and resizes to
  // track the Fabric component's layout (see windows/WebGPUView.cpp). Dawn
  // owns the swapchain attached to it; SurfaceInfo::resize (driven by
  // WebGPUView) tells Dawn to reconfigure when the HWND's size changes.
  wgpu::SurfaceSourceWindowsHWND hwndSurfaceDesc;
  hwndSurfaceDesc.hinstance = GetModuleHandle(nullptr);
  hwndSurfaceDesc.hwnd = surface;
  wgpu::SurfaceDescriptor surfaceDescriptor;
  surfaceDescriptor.nextInChain = &hwndSurfaceDesc;
  return instance.CreateSurface(&surfaceDescriptor);
}

// RAII COM apartment for the current thread. WIC decoding can happen either
// on the JS thread (sync createImageBitmap) or a detached background thread
// (the *Async variants); both need COM initialized. Tolerates a thread that
// already has COM initialized in a different apartment (RPC_E_CHANGED_MODE):
// in that case we don't own it, so we don't uninitialize it either.
namespace {
class ComApartment {
public:
  ComApartment() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    _owns = SUCCEEDED(hr) && hr != RPC_E_CHANGED_MODE;
  }
  ~ComApartment() {
    if (_owns) {
      CoUninitialize();
    }
  }

private:
  bool _owns = false;
};
} // namespace

ImageData
WindowsPlatformContext::createImageBitmapFromData(std::span<const uint8_t> data) {
  ComApartment com;

  ComPtr<IStream> stream(
      SHCreateMemStream(data.data(), static_cast<UINT>(data.size())));
  if (!stream) {
    throw std::runtime_error("Couldn't create memory stream for image data");
  }

  ComPtr<IWICImagingFactory> factory;
  HRESULT hr =
      CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                       IID_PPV_ARGS(&factory));
  if (FAILED(hr)) {
    throw std::runtime_error("Couldn't create WIC imaging factory");
  }

  ComPtr<IWICBitmapDecoder> decoder;
  hr = factory->CreateDecoderFromStream(
      stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder);
  if (FAILED(hr)) {
    throw std::runtime_error("Couldn't decode image (unsupported format?)");
  }

  ComPtr<IWICBitmapFrameDecode> frame;
  hr = decoder->GetFrame(0, &frame);
  if (FAILED(hr)) {
    throw std::runtime_error("Couldn't read image frame");
  }

  // Premultiplied RGBA so the result lines up byte-for-byte with
  // wgpu::TextureFormat::RGBA8Unorm and with the premultiplied convention
  // ApplePlatformContext/AndroidPlatformContext already use.
  ComPtr<IWICFormatConverter> converter;
  hr = factory->CreateFormatConverter(&converter);
  if (FAILED(hr)) {
    throw std::runtime_error("Couldn't create WIC format converter");
  }
  hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPRGBA,
                             WICBitmapDitherTypeNone, nullptr, 0.0,
                             WICBitmapPaletteTypeCustom);
  if (FAILED(hr)) {
    throw std::runtime_error("Couldn't convert image to RGBA");
  }

  UINT width = 0;
  UINT height = 0;
  converter->GetSize(&width, &height);

  ImageData result;
  result.width = width;
  result.height = height;
  result.format = wgpu::TextureFormat::RGBA8Unorm;
  result.premultiplied = true;

  const UINT stride = width * 4;
  result.data.resize(static_cast<size_t>(stride) * height);
  hr = converter->CopyPixels(nullptr, stride,
                             static_cast<UINT>(result.data.size()),
                             result.data.data());
  if (FAILED(hr)) {
    throw std::runtime_error("Couldn't copy decoded pixels");
  }

  return result;
}

void WindowsPlatformContext::createImageBitmapFromDataAsync(
    std::span<const uint8_t> data, std::function<void(ImageData)> onSuccess,
    std::function<void(std::string)> onError) {
  std::thread([this,
               ownedData = std::vector<uint8_t>(data.begin(), data.end()),
               onSuccess = std::move(onSuccess),
               onError = std::move(onError)]() mutable {
    try {
      auto result = createImageBitmapFromData(ownedData);
      onSuccess(std::move(result));
    } catch (const std::exception &e) {
      onError(e.what());
    }
  }).detach();
}

ImageData WindowsPlatformContext::createImageBitmap(std::string /*blobId*/,
                                                     double /*offset*/,
                                                     double /*size*/) {
  // TODO: resolve the blob through react-native-windows' Blob module (the
  // Windows analog of RCTBlobManager on Apple / the JNI BlobModule bridge on
  // Android), then decode via createImageBitmapFromData. Not yet wired up.
  throw std::runtime_error(
      "createImageBitmap(Blob) is not yet implemented on Windows. Use "
      "createImageBitmap with raw encoded bytes (ArrayBuffer) instead, which "
      "goes through createImageBitmapFromData.");
}

void WindowsPlatformContext::createImageBitmapAsync(
    std::string /*blobId*/, double /*offset*/, double /*size*/,
    std::function<void(ImageData)> /*onSuccess*/,
    std::function<void(std::string)> onError) {
  onError("createImageBitmap(Blob) is not yet implemented on Windows.");
}

VideoFrameHandle
WindowsPlatformContext::loadVideoFrame(const std::string & /*path*/) {
  // TODO: implement using Media Foundation (IMFSourceReader) to decode the
  // first frame into a GPU-shareable surface (e.g. an ID3D11Texture2D with a
  // shared handle, imported the same way IOSurface/AHardwareBuffer are on
  // the other platforms).
  throw std::runtime_error("loadVideoFrame is not yet implemented on Windows.");
}

VideoFrameHandle WindowsPlatformContext::createTestVideoFrame(
    uint32_t /*width*/, uint32_t /*height*/) {
  throw std::runtime_error(
      "createTestVideoFrame is not yet implemented on Windows.");
}

std::unique_ptr<IVideoPlayer>
WindowsPlatformContext::createVideoPlayer(const std::string & /*path*/,
                                          VideoPixelFormat /*format*/) {
  // TODO: implement using Media Foundation's IMFSourceReader / IMFMediaEngine
  // to hand out ID3D11Texture2D-backed frames as playback advances.
  throw std::runtime_error(
      "createVideoPlayer is not yet implemented on Windows.");
}

std::string WindowsPlatformContext::writeTestVideoFile() {
  throw std::runtime_error(
      "writeTestVideoFile is not yet implemented on Windows.");
}

VideoFrameHandle WindowsPlatformContext::wrapNativeBuffer(void * /*pointer*/) {
  throw std::runtime_error(
      "wrapNativeBuffer is not yet implemented on Windows.");
}

} // namespace rnwgpu
