#pragma once

#include "PlatformContext.h"
#include <string>

namespace rnwgpu {

// Windows implementation of PlatformContext. Mirrors ApplePlatformContext /
// AndroidPlatformContext: everything the shared cpp/rnwgpu core needs from
// the platform (a WebGPU surface, image decoding, video frames) lives here.
//
// Status: makeSurface() and the image-bitmap-from-data path are implemented
// (WIC for decoding, matching Apple's ImageIO / Android's BitmapFactory
// role). The blob-backed createImageBitmap overload and every video method
// are not yet implemented — see the .cpp for what each needs (an RNW blob
// module equivalent, and a Media Foundation-based player), following the
// same "throw with a clear TODO" precedent AndroidPlatformContext uses for
// its own unfinished video path.
class WindowsPlatformContext : public PlatformContext {
public:
  WindowsPlatformContext() = default;
  ~WindowsPlatformContext() = default;

  wgpu::Surface makeSurface(wgpu::Instance instance, void *surface, int width,
                            int height) override;

  ImageData createImageBitmap(std::string blobId, double offset,
                              double size) override;

  void
  createImageBitmapAsync(std::string blobId, double offset, double size,
                         std::function<void(ImageData)> onSuccess,
                         std::function<void(std::string)> onError) override;

  ImageData createImageBitmapFromData(std::span<const uint8_t> data) override;

  void createImageBitmapFromDataAsync(
      std::span<const uint8_t> data, std::function<void(ImageData)> onSuccess,
      std::function<void(std::string)> onError) override;

  VideoFrameHandle loadVideoFrame(const std::string &path) override;

  VideoFrameHandle createTestVideoFrame(uint32_t width,
                                        uint32_t height) override;

  std::unique_ptr<IVideoPlayer>
  createVideoPlayer(const std::string &path,
                    VideoPixelFormat format) override;

  std::string writeTestVideoFile() override;

  VideoFrameHandle wrapNativeBuffer(void *pointer) override;
};

} // namespace rnwgpu
