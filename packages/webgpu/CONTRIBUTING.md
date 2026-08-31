# Contributing

## Development workflow

```sh
git submodule update --init
yarn
cd packages/webgpu && yarn install-dawn   # prebuilt Dawn binaries
# or: yarn build-dawn                     # build Dawn from source
```

Example app (from `apps/example/`): `yarn start` · `yarn ios` · `yarn android`

From the repo root: `yarn lint` · `yarn tsc` · `yarn build:docs`

Tests (from `packages/webgpu/`): `yarn test:ref` (Chrome reference) · `yarn test` (E2E — open the example app on the E2E screen) · `yarn test:plugin` (Expo config plugin unit tests)

Other `packages/webgpu` scripts: `yarn clean-dawn` · `yarn build-dawn`

## Expo config plugin

The Expo config plugin lives in `plugin/src` and is compiled to `plugin/build` by `yarn build:plugin` (also part of `yarn build`, so releases always ship it). `app.plugin.js` at the package root is the entry point Expo resolves when apps list `"react-native-webgpu"` in their `plugins`. The plugin disables Metal API validation in the generated iOS Xcode scheme (required on the iOS Simulator); it is released together with the package by the regular release workflow, so plugin and package versions are always aligned.

## Upgrading Dawn

The Dawn version tracks the one shipped by `@shopify/react-native-skia` Graphite builds: the pin is the exact Dawn commit from the Skia milestone's DEPS file (`third_party/externals/dawn` in Skia's DEPS). It is recorded in two places that must stay in sync:

- the `externals/dawn` submodule gitlink (the commit the submodule points at)
- `packages/webgpu/package.json` → `"dawn"` (a human-readable label, e.g. `chrome-m152`; Skia milestones mirror Chrome milestones) and `"dawnCommit"` (the exact commit hash)

The **Build Dawn** workflow verifies the gitlink matches `dawnCommit` and fails otherwise.

`yarn install-dawn` downloads **prebuilt** binaries from a GitHub release on this repo tagged `dawn-<version-slug>` (e.g. `dawn-chrome-m152`). `yarn build-dawn` builds the same binaries from the submodule source instead.

Steps to bump to a new Dawn version (new Skia milestone `m<N>`):

1. **Find the Dawn commit** in the Skia milestone's `DEPS` file (`third_party/externals/dawn` entry).

2. **Point the submodule at that commit** and update `package.json` (`"dawn": "chrome-m<N>"`, `"dawnCommit": "<hash>"`):

   ```sh
   cd externals/dawn && git fetch origin && git checkout <hash> && cd ../..
   ```

3. **Publish prebuilt binaries.** Trigger the **Build Dawn** workflow (`.github/workflows/build-dawn.yml`, `workflow_dispatch`). It builds Android + Apple from the submodule and creates the `dawn-chrome-m<N>` release with the headers, the Android `.so`s, and the Apple `.xcframework`. (To build locally instead, run `yarn build-dawn`; this requires the Android NDK and Xcode toolchains.)

4. **Pull the new binaries** once the release exists:

   ```sh
   cd packages/webgpu && yarn install-dawn
   ```

5. **Map the new feature names.** A milestone usually adds `wgpu::FeatureName` values. Add them to `RNWGPU_FOR_EACH_FEATURE_NAME` in `cpp/rnwgpu/api/GPUFeatures.h`, which is the single list both conversion directions are generated from; `src/__tests__/FeatureNames.spec.ts` diffs it against the installed `webgpu_cpp.h` and fails when one is missing.

6. **Update the compatibility table** in `apps/docs/content/docs/integrations/react-native-skia.mdx` with the new milestone row, so users can pair react-native-webgpu and `@shopify/react-native-skia` versions.

7. **Verify and commit.** Build and run the example app, then commit the submodule bump together with the updated `package.json`.

## Windows support (work in progress)

react-native-windows support follows the same shape as iOS/macOS/Android:
Dawn already builds for Win32 (D3D12 backend) and the platform-specific
surface is behind the same `PlatformContext` interface Apple/Android
implement (`cpp/rnwgpu/PlatformContext.h`), so none of `cpp/rnwgpu/**` needed
to change.

**Nothing here has actually been compiled** — there's no Windows/MSVC
toolchain in the environment this was written in. What follows is meant to
save whoever picks this up on a real Windows machine from redoing the
research: the native-code shape (base classes, registration calls, codegen
config) was corrected against real, current react-native-windows source —
specifically `microsoft/react-native-windows`'
`packages/sample-custom-component` (a real, building library project with a
custom Fabric component) and
`vnext/Microsoft.ReactNative.IntegrationTests/JsiTurboModuleTests.cpp` (a
real raw-JSI C++ TurboModule) — cloned and read directly rather than
guessed from general RN knowledge, after an earlier pass at this same
scaffold turned out to be structurally wrong in several places (see below).
It should be much closer to compiling than a first attempt, but "closer" is
not "verified" — treat every file here as needing a real build to confirm.

Done and CI-verified (this part doesn't need a Windows machine to check):

- **Dawn's Windows build.** `windows` job in `.github/workflows/build-dawn.yml`
  builds `webgpu_dawn.lib` for x64 and arm64 (D3D12 backend) and publishes it
  as `dawn-windows-<tag>.tar.gz` on the same `dawn-chrome-m<N>` release as the
  Android/Apple assets. `yarn install-dawn` fetches it into `libs/windows/`
  automatically, but treats it as optional (a release published before this
  landed won't have the asset, and that shouldn't break iOS/Android installs).
  The local `yarn build-dawn` path also has a Windows branch (see `windows` in
  `scripts/build/dawn.ts`), but — unlike the existing macOS-hosted
  android+apple build — it's only exercised when that script itself runs on a
  Windows host with an MSVC dev shell active, and hasn't been.

Scaffolded, corrected against real RNW source, but still unbuilt:

- `windows/ReactNativeWebGpu/WindowsPlatformContext.h/.cpp` — implements
  `PlatformContext`. `makeSurface` and image decoding (via WIC) should be
  algorithmically solid; every video method throws "not yet implemented"
  (same precedent `AndroidPlatformContext` sets for its own unfinished video
  path), as does the blob-backed `createImageBitmap` overload — it needs
  react-native-windows' Blob module equivalent, which isn't wired up yet.
- `windows/ReactNativeWebGpu/WebGPUModule.h/.cpp` — the TurboModule that
  constructs `RNWebGPUManager`, mirroring `apple/WebGPUModule.mm`. Derives
  directly from `facebook::react::TurboModule`, registering `install` by
  hand in `methodMap_`, and is registered via a small hand-adapted copy of
  RNW's own `AddTurboModuleProvider` (see `ReactPackageProvider.cpp`) rather
  than RNW's `modulesWindows` codegen output — that codegen path only
  produces ABI-safe `REACT_MODULE`/`REACT_SYNC_METHOD`-style reflection
  modules (`winrt::Microsoft::ReactNative::TurboModuleSpec`, confirmed by
  reading `@react-native-windows/codegen`'s `GenerateNM2.ts`), which never
  hands a method a raw `facebook::jsi::Runtime&` the way `install()` needs.
  The raw-JSI path used instead is a real, first-party-supported mechanism
  (`vnext/Microsoft.ReactNative.Cxx/TurboModuleProvider.h`), just not the
  one RNW's own per-library codegen produces automatically.
- `windows/ReactNativeWebGpu/WebGPUView.h/.cpp` — the Fabric ComponentView,
  mirroring `apple/WebGPUView.mm` + `apple/MetalView.mm`. Derives from the
  codegen-generated `Codegen::BaseWebGPUView<T>` (from `WebGPUView.g.h`,
  produced by RNW's `componentsWindows` generator from
  `src/WebGPUViewNativeComponent.ts` — the same spec Apple/Android already
  consume), overriding `CreateVisual`/`UpdateProps`/`UpdateLayoutMetrics`
  the way `packages/sample-custom-component`'s `MovingLight.cpp` does for
  its own custom props. What's still a deliberate "phase 1" compromise
  rather than a verified-correct integration is getting Dawn-rendered
  pixels on screen at all: RNW's Composition architecture gives each
  component a `Microsoft::UI::Composition::Visual` in a retained visual
  tree, not a native "layer" the way CAMetalLayer/ANativeWindow are, and
  Dawn's Windows surface sources all still expect to own an HWND-shaped
  surface. This uses an owned child HWND positioned to track layout (fed to
  `WindowsPlatformContext::makeSurface` via `wgpu::SurfaceSourceWindowsHWND`)
  rather than compositing into the returned `SpriteVisual` directly, so it
  won't participate in RN's transforms/opacity/clipping. A real
  `ICompositionSurface`-backed swapchain (via
  `IDXGIFactory2::CreateSwapChainForComposition` +
  `ICompositorInterop::CreateCompositionSurfaceForSwapChain`, set as the
  SpriteVisual's brush) is the documented follow-up — worth checking
  whether Dawn exposes (or could expose) a way to render into an
  externally-created swapchain before assuming this needs reinventing.
- `windows/ReactNativeWebGpu/ReactPackageProvider.h/.cpp/.idl` — ties the
  module and view together, following `packages/sample-custom-component`'s
  real `ReactPackageProvider` shape (an IDL-declared WinRT runtimeclass, not
  a bare `winrt::implements<..., IReactPackageProvider>`).
- `windows/ReactNativeWebGpu/ReactNativeWebGpu.vcxproj` (+ `.filters`,
  `.def`, `.rc`, `pch.h/.cpp`, `targetver.h`, `resource.h`) and
  `windows/ReactNativeWebGpu.sln` now exist, structurally adapted from
  `packages/sample-custom-component`'s real vcxproj (same
  `Microsoft.ReactNative.CppLib` PropertySheets, same
  node_modules-relative `ReactNativeWindowsDir` resolution), extended with
  our own `cpp/rnwgpu/**` source list (mirrored from
  `android/CMakeLists.txt`) and a link against `libs/windows/<arch>/webgpu_dawn.lib`.
  Never opened in Visual Studio — expect GUID collisions, missing
  toolset/SDK version mismatches, or an outright wrong PropertySheet
  import to be among the first build errors.
- `package.json`'s `codegenConfig.windows` block (generators, namespace,
  output directory) matches `packages/sample-custom-component/package.json`'s
  real shape.

Next steps for whoever picks this up, roughly in order:

1. `yarn install-dawn` (once a Dawn release actually has the Windows asset —
   trigger the `Build Dawn` GitHub Action first if not) or `yarn build-dawn`
   from an MSVC dev shell, and confirm `libs/windows/<arch>/webgpu_dawn.lib`
   actually links.
2. Open `windows/ReactNativeWebGpu.sln` in Visual Studio against a real
   react-native-windows app (with this package installed via
   `node_modules`) and work through compile errors in
   `WindowsPlatformContext`/`WebGPUModule`/`WebGPUView`/`ReactPackageProvider`
   — the codegen'd `WebGPUView.g.h`/module spec headers only exist once
   `react-native codegen-windows` has run against a consuming app, so that's
   the first thing to get producing output.
3. Prototype the Composition surface, starting from the child-HWND approach
   here or going straight for a compositor-surface integration if step 2
   makes clear that's tractable, before finishing the ComponentView for
   real.