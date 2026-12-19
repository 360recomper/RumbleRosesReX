# Credits

- **YucaGuapo**: project lead, testing, fixes, modding research
- **wowjinxy**: original [RumbleRosesReX](https://github.com/wowjinxy/RumbleRosesReX) recompilation setup, which this project is based on
- **ReXGlue SDK** (Tom Clay and contributors): the static recompilation toolkit and runtime
- **Xenia** (Ben Vanik and the Xenia contributors): the emulator the ReXGlue runtime is derived from
- **xenia-canary game-patches contributors**: the original bloom and blur patches, ported here as settings
- **AMD FidelityFX SDK** (Advanced Micro Devices, MIT): the CAS sharpening shader behind F4 > Sharpening (licence: `licenses\AMD-FidelityFX-SDK-MIT.txt`)
- **mariokart64n**: research on the DLC costume format
- **Vholf** ([fjdiazt](https://github.com/fjdiazt/RumbleRosesReX)): free camera and photos, Title Update 2 and Japanese disc support, team cheats, F4 game options, F4 scaling and controller fixes, settings fixes, wrestler subdivision, D3D12 DLAA/DLSS 5, faster loading, build and test tooling
- **shengsi0928**: [loading optimizations and guest function research](https://github.com/shengsi0928/RumbleRosesReX/commit/c4a10924a5a130538d4a0cd0807ff366c26a8662)

## Third-party licences (`licenses\`)
ReXGlue SDK (+ Xenia notice) `ReXGlue-SDK-LICENSE.txt`; AMD FidelityFX (MIT); Dear ImGui (MIT); SDL3 (zlib); FFmpeg (LGPL v2.1+, see `FFmpeg-LICENSE.md`);
fmt, spdlog, tomlplusplus, CLI11, inja, utfcpp, xxHash, simde, o1heap, aes_128, Catch2 (tests only), glslang, SPIRV-Headers/Tools,
Vulkan-Headers/Loader, VulkanMemoryAllocator, MoltenVK (macOS only), Tracy (dev builds only, not shipped).
Not found as separate licence files in the SDK checkout (check upstream before release): libmspack (LGPL), crypto, disasm, disruptorplus, dxbc, dxc, pe, renderdoc, stb, tiny-aes-c.

## Optional native graphics

The optional client uses Patrick Mours’ ReShade API headers under MIT. The modified DLSS5-Feeder 1.19.0 host is based on Jean-Laurent ROUZIES’ MIT work. The optional archive includes the Feeder and ReShade notices. This software contains source code provided by NVIDIA Corporation. See the NVIDIA RTX SDKs license supplied with the SDK.

Setup retrieves pinned ReShade 6.8.0 Addon, Feeder shaders, LumeniteFX, OptiScaler-NR 0.8.92 and DLSS 310.9.16. Their respective licenses apply. Users supply their own neural runtime.
