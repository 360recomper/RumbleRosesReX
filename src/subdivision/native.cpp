#include "native.h"
#include "cache.h"
#include "selection.h"

#include "core/memory_helpers.h"
#include "gpu/constant_buffers.h"
#include "gpu/d3d.h"
#include "gpu/device.h"
#include "gpu/pipeline/pipeline_cache.h"
#include "gpu/shaders/shader_cache.h"
#include "src/gpu/shaders/hlsl/split2_ps.hlsl.dxil.h"
#include "src/gpu/shaders/hlsl/split3_ps.hlsl.dxil.h"
#include "src/gpu/shaders/hlsl/split4_ps.hlsl.dxil.h"
#include "src/gpu/shaders/hlsl/wire_ps.hlsl.dxil.h"
#include "ufc_geometry.h"
#include "ufc_resources.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <mutex>
#include <rex/cvar.h>
#include <xxhash.h>

namespace rrxx::subdivision {
using namespace bd::gpu;

static std::mutex totalsLock;
static Totals published;
Totals lastTotals() {
  std::lock_guard lock(totalsLock);
  return published;
}

static Frame &currentFrame() {
  thread_local Frame frame;
  frame.begin(SvrFrameIndex(), [] {
    {
      std::lock_guard lock(totalsLock);
      published = frame.counts;
    }
    return Settings{.enabled = REXCVAR_QUERY(bool, rrxx_subdivision),
                    .body = REXCVAR_QUERY(bool, rrxx_body_subdivision),
                    .clothing = REXCVAR_QUERY(bool, rrxx_clothing_subdivision),
                    .divisions = effectiveLevel(
                        REXCVAR_QUERY(int32_t, rrxx_subdivision_level)),
                    .mode = REXCVAR_QUERY(int32_t, rrxx_wireframe),
                    .scene = REXCVAR_QUERY(int32_t, rrxx_wireframe_scope) == 1,
                    .stats = Stats(REXCVAR_QUERY(int32_t, rrxx_stats))};
  });
  return frame;
}

static uint64_t shaderHash(const GuestShader *shader) {
  return shader && shader->shaderCacheEntry ? shader->shaderCacheEntry->hash
                                            : 0;
}

int wireMode(Geometry geometry, uint32_t primitive, uint32_t count) {
  auto &frame = currentFrame();
  const auto &s = state();
  const bool wrestler =
      s.vertex_declaration &&
      wrestlerDraw(shaderHash(s.vertex_shader), s.vertex_declaration->hash,
                   s.vertex_views[0].size, count);
  if (!frame.settings.mode && !frame.settings.triangles())
    return 0;
  // Exclude shadow maps, offscreen effects, UI and fullscreen composites.
  const auto &p = s.pipelineState;
  const auto *rt = s.render_target;
  const bool scene =
      rt &&
      sceneTarget(rt->width, rt->height,
                  [rt](int size) { return SvrScalePx(size, rt); }) &&
      s.depth_stencil && p.zEnable && p.colorWriteEnable &&
      !p.occlusionCounting &&
      (primitive == 4 || primitive == 6 || primitive == 13);
  if (scene && wrestler && frame.settings.triangles())
    frame.note(geometry);
  return frame.wire(wrestler, scene);
}

plume::RenderPipeline *wirePipeline(bool subdivided, bool overlay) {
  // Called with the draw lock. Keep the guest vertex shader and all its
  // bindings.
  struct Variant {
    const unsigned char *bytes;
    size_t length;
    GuestShader ps{ResourceType::PixelShader};
  };
  static Variant variants[] = {
      {g_wire_ps_dxil, sizeof(g_wire_ps_dxil)},
      {g_split2_ps_dxil, sizeof(g_split2_ps_dxil)},
      {g_split3_ps_dxil, sizeof(g_split3_ps_dxil)},
      {g_split4_ps_dxil, sizeof(g_split4_ps_dxil)},
  };
  const auto level = currentFrame().settings.divisions;
  auto &variant = variants[subdivided ? level - 1 : 0];
  auto &ps = variant.ps;
  if (!ps.shader) {
    ps.shader = Video::HostDevice()->createShader(
        variant.bytes, variant.length, "main", plume::RenderShaderFormat::DXIL);
    if (!ps.shader)
      return nullptr;
  }
  PipelineState p = state().pipelineState;
  p.pixelShader = &ps;
  p.fillMode = plume::RenderFillMode::WIREFRAME;
  p.alphaBlendEnable = p.enableAlphaToCoverage = false;
  p.colorWriteEnable = 7; // Keep the scene alpha channel.
  if (overlay) {
    p.zWriteEnable = false;
    p.stencilWriteMask = 0;
  }
  using Compare = plume::RenderComparisonFunction;
  if (p.zFunc == Compare::LESS || p.zFunc == Compare::LESS_EQUAL) {
    p.zFunc = Compare::LESS_EQUAL;
    if (overlay)
      p.depthBias = -2;
  } else if (p.zFunc == Compare::GREATER || p.zFunc == Compare::GREATER_EQUAL) {
    p.zFunc = Compare::GREATER_EQUAL;
    if (overlay)
      p.depthBias = 2;
  }
  SanitizePipelineState(p);
  return GetOrCreatePipeline(p);
}

Geometry trySubdivide(uint32_t device, uint32_t primitive, uint32_t base,
                      uint32_t start, uint32_t count) {
  Geometry result;
  if (primitive != 6 || base || start)
    return result;
  const auto &options = currentFrame().settings;
  if (!options.active() && !options.triangles())
    return result;
  const auto &s = state();
  auto vs = shaderHash(s.vertex_shader), ps = shaderHash(s.pixel_shader);
  if ((vs != shadowVS && vs != matchVS && vs != previewVS) ||
      !s.vertex_declaration || s.vertex_declaration->hash != weightedLayout ||
      count < 3 || count > 16000 || (vs == shadowVS && !options.active()))
    return result;

  auto dev = bd::mem::at<const D3DDevice>(device);
  if (!dev || StreamOffset(*dev, 0))
    return result;
  auto ib = bd::mem::try_at<const D3DIndexBuffer>(uint32_t(dev->indexBuffer));
  auto vb = bd::mem::try_at<const D3DVertexBuffer>(StreamVertexBuffer(*dev, 0));
  if (!ib || !vb || !supportedIndices(ib->resource.Common) ||
      uint32_t(ib->FetchHi) != count * 2)
    return result;
  const auto bytes = uint32_t(vb->FetchHi) & 0x03fffffcu;
  if (bytes % sizeof(Vertex))
    return result;
  auto surface = resolveSurface(dev->indexBuffer, StreamVertexBuffer(*dev, 0),
                                uint32_t(bytes / sizeof(Vertex)));
  if (surface.role == Layer::Unknown)
    return result;

  thread_local std::vector<uint8_t> stream;
  thread_local std::vector<uint32_t> raw;
  thread_local std::vector<uint16_t> strip;
  uint32_t stride = 0;
  if (!SvrReadWholeStream0(device, 512 * sizeof(Vertex), stream, stride) ||
      stride != sizeof(Vertex) || stream.size() != bytes ||
      !SvrReadDeviceIndices(device, start, count, raw) || raw.size() != count)
    return result;
  // RR binds 8in16, while the generic read helper returns raw big-endian words
  // here.
  strip.resize(count);
  std::transform(raw.begin(), raw.end(), strip.begin(),
                 [](uint32_t i) { return std::byteswap(uint16_t(i)); });
  Fingerprint key{XXH3_64bits(stream.data(), stream.size()),
                  XXH3_64bits(strip.data(), count * 2),
                  uint32_t(stream.size() / sizeof(Vertex)), count};
  result.layer = classify({vs, ps, primitive, base, 2, stride, true, key}, surface);
  if (result.layer == Layer::Unknown)
    return result;
  struct Upload {
    ConstantAllocation vb, ib;
  };
  using Palette = std::array<Bone, 60>;
  thread_local TopologyCache<Upload, Palette, 512> cache;
  auto *entry = cache.acquire(key, options.divisions, currentFrame().number);
  if (!entry)
    return result;
  Mesh &mesh = entry->mesh;
  if (mesh.divisions != options.divisions) {
    std::vector<Vertex> vertices(key.vertexCount);
    std::memcpy(vertices.data(), stream.data(), stream.size());
    if (!buildTopology(vertices, strip, mesh, options.divisions))
      return result;
  }
  result.original = uint32_t(mesh.faces.size());
  if (!options.selected(result.layer))
    return result;

  Palette palette;
  for (int i = 0; i < 60; ++i)
    for (int j = 0; j < 3; ++j)
      for (int c = 0; c < 4; ++c)
        palette[i][j][c] = float(dev->vsFloatConstants[74 + 3 * i + j][c]);

  const auto &data =
      entry->uploads.get(currentFrame().number, UploadEpoch(), palette, [&] {
        thread_local std::vector<Vertex> posed;
        if (!pose(mesh, palette, posed))
          return Upload{};
        return Upload{UploadHostBytes(posed.data(),
                                      uint32_t(posed.size() * sizeof(Vertex)),
                                      4),
                      UploadHostBytes(mesh.indices.data(),
                                      uint32_t(mesh.indices.size() * 2), 4)};
      });
  bool ok = bindReplacement(data.vb, data.ib, [](const auto &v, const auto &i) {
    Video::SetVertexStream(0, v.ref, v.size, sizeof(Vertex));
    Video::SetIndexBufferRef(i.ref, i.size, plume::RenderFormat::R16_UINT);
  });
  if (ok)
    result.indices = uint32_t(mesh.indices.size());
  return result;
}
} // namespace rrxx::subdivision
