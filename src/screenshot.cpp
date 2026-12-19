#include "screenshot.h"

#include <rex/filesystem.h>
#include <rex/runtime.h>
#include <rex/system/interfaces/graphics.h>
#include <rex/system/kernel_state.h>
#include <rex/ui/presenter.h>

#ifdef RRXX_NATIVE_HOOKS
#include "gpu/frame.h"
#include "native/ufc_native.h"
#include "native/ufc_resources.h"
#endif

#include <windows.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <cstring>
#include <exception>
#include <filesystem>
#include <future>

namespace rrxx::freecam {
namespace {
using Microsoft::WRL::ComPtr;
using rex::ui::RawImage;
namespace fs = std::filesystem;

#ifdef RRXX_NATIVE_HOOKS
// Read the same pre-HUD resolve as the gallery before the guest downsamples it.
bool ReadNativePhoto(uint32_t texture, RawImage& image) {
  using namespace bd::gpu;
  using namespace plume;
  auto* target = SvrResolveTarget(texture);
  if (!target || !target->texture || target->format != RenderFormat::R8G8B8A8_UNORM) return false;
  auto& s = state();
  std::lock_guard lock(s.mutex);
  if (!s.ready || s.shutting_down || s.occlusion_counting) return false;
  const uint32_t w = target->width, h = target->height;
  const uint32_t pitch = (w * 4 + 255) & ~255u;
  const size_t bytes = size_t(pitch) * h;
  auto buffer = CreateHostBuffer(s.device.get(), RenderBufferDesc::ReadbackBuffer(bytes), "screenshot");
  if (!buffer) return false;
  BeginCommandList(s);
  if (!s.command_list_open) return false;
  s.draw_framebuffer_bound = false;
  s.command_list->barriers(RenderBarrierStage::COPY,
      RenderTextureBarrier(target->texture, RenderTextureLayout::COPY_SOURCE));
  s.command_list->copyTextureRegion(
      RenderTextureCopyLocation::PlacedFootprint(buffer.get(), target->format, w, h, 1, pitch / 4, 0),
      RenderTextureCopyLocation::Subresource(target->texture, 0, 0), 0, 0, 0, nullptr);
  s.command_list->barriers(RenderBarrierStage::GRAPHICS,
      RenderTextureBarrier(target->texture, RenderTextureLayout::SHADER_READ));
  target->layout = RenderTextureLayout::SHADER_READ;
  if (!SvrFlushAndWaitLocked(s)) return false;
  image.data.resize(bytes);
  const auto* pixels = static_cast<const uint8_t*>(buffer->map());
  if (!pixels) return false;
  std::memcpy(image.data.data(), pixels, bytes);
  buffer->unmap();
  image.width = w;
  image.height = h;
  image.stride = pitch;
  return true;
}
#endif

bool EncodePng(IStream* stream, RawImage& image) {
  ComPtr<IWICImagingFactory> factory;
  ComPtr<IWICBitmapEncoder> encoder;
  ComPtr<IWICBitmapFrameEncode> frame;
  WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                              IID_PPV_ARGS(&factory))) ||
      FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) ||
      FAILED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) ||
      FAILED(encoder->CreateNewFrame(&frame, nullptr)) || FAILED(frame->Initialize(nullptr)) ||
      FAILED(frame->SetSize(image.width, image.height)) || FAILED(frame->SetPixelFormat(&format)) ||
      format != GUID_WICPixelFormat24bppBGR) return false;
  // Compact RGBX to opaque BGR in place. Guest alpha is not display opacity.
  auto* out = image.data.data();
  for (uint32_t y = 0; y < image.height; ++y) {
    const auto* in = image.data.data() + y * image.stride;
    for (uint32_t x = 0; x < image.width; ++x, in += 4) {
      const uint8_t r = in[0], g = in[1], b = in[2];
      *out++ = b;
      *out++ = g;
      *out++ = r;
    }
  }
  const UINT stride = image.width * 3;
  return SUCCEEDED(frame->WritePixels(image.height, stride, stride * image.height, image.data.data())) &&
         SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit()) && SUCCEEDED(stream->Commit(STGC_DEFAULT));
}

bool WritePng(const fs::path& path, RawImage& image) {
  std::error_code ec;
  fs::create_directories(path.parent_path(), ec);
  if (ec) return false;
  ComPtr<IStream> stream;
  if (FAILED(SHCreateStreamOnFileEx(path.c_str(), STGM_WRITE | STGM_SHARE_EXCLUSIVE | STGM_FAILIFTHERE,
                                    FILE_ATTRIBUTE_NORMAL, TRUE, nullptr, &stream))) return false;
  const bool saved = EncodePng(stream.Get(), image);
  stream.Reset();
  if (!saved) fs::remove(path, ec);
  return saved;
}
}  // namespace

bool CaptureFromPresenter() {
#ifdef RRXX_NATIVE_HOOKS
  return !g_rrxx_native;
#else
  return true;
#endif
}

void SaveScreenshot(uint32_t texture) try {
  auto* runtime = rex::system::kernel_state()->emulator();
  RawImage image;
  bool captured = false;
#ifdef RRXX_NATIVE_HOOKS
  if (g_rrxx_native) {
    captured = ReadNativePhoto(texture, image);
  } else
#endif
  {
    auto* gpu = runtime->graphics_system();
    auto* presenter = gpu ? gpu->presenter() : nullptr;
    captured = presenter && presenter->CaptureGuestOutput(image);
  }
  if (!captured || !image.width || !image.height) {
    REXLOG_ERROR("Free camera screenshot readback failed");
    return;
  }
  SYSTEMTIME now;
  GetLocalTime(&now);
  const auto name = fmt::format("RRXX_{:04}{:02}{:02}_{:02}{:02}{:02}_{:03}.png",
      now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
  const auto path = rex::filesystem::GetExecutableFolder().parent_path() / "screenshots" / name;
  // Keep at most one encoder running. The worker owns its pixels, never the guest texture.
  static thread_local std::future<void> writer;
  if (writer.valid()) writer.wait();
  writer = std::async(std::launch::async, [path, image = std::move(image)]() mutable {
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool saved = SUCCEEDED(hr) && WritePng(path, image);
    if (SUCCEEDED(hr)) CoUninitialize();
    if (saved) {
      REXLOG_INFO("Screenshot saved: {} ({}x{})", rex::path_to_utf8(path), image.width, image.height);
    } else {
      REXLOG_ERROR("Screenshot save failed: {}", rex::path_to_utf8(path));
    }
  });
} catch (const std::exception& error) {
  // A failed readback or worker launch must not interrupt the gallery save.
  REXLOG_ERROR("Free camera screenshot failed: {}", error.what());
}
}  // namespace rrxx::freecam
