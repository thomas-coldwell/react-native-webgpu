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

Done and CI-verified:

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

Scaffolded but **not yet built or run against a real react-native-windows
project** (there's no Windows/MSVC toolchain available in the environment
this was written in, so none of it has compiled):

- `windows/WindowsPlatformContext.h/.cpp` — implements `PlatformContext`.
  `makeSurface` and image decoding (via WIC) should be algorithmically
  solid; every video method throws "not yet implemented" (same precedent
  `AndroidPlatformContext` sets for its own unfinished video path), as does
  the blob-backed `createImageBitmap` overload — it needs react-native-windows'
  Blob module equivalent, which isn't wired up yet.
- `windows/WebGPUModule.h/.cpp` — the TurboModule that constructs
  `RNWebGPUManager`, mirroring `apple/WebGPUModule.mm`. The exact API for
  pulling a `CallInvoker`/registering a raw JSI TurboModule (as opposed to a
  `REACT_MODULE`-reflection one) varies across RNW releases; the riskiest
  spot is flagged inline.
- `windows/WebGPUView.h/.cpp` — the Fabric ComponentView, mirroring
  `apple/WebGPUView.mm` + `apple/MetalView.mm`. RNW's New Architecture
  renders through a retained Composition (Visual-tree) API rather than one
  native view per component, which has no exact analog of "a view with a
  CAMetalLayer" — this takes the pragmatic route of an owned child HWND fed
  to Dawn via `wgpu::SurfaceSourceWindowsHWND`, positioned to track layout.
  That doesn't compose with RN transforms/opacity/clipping the way a true
  `ICompositionSurface`-backed swapchain would; that upgrade is follow-up
  work once this compiles. **`@shopify/react-native-skia`'s Windows backend
  is the best reference** for both this and the TurboModule wiring above —
  Dawn is already pinned to Skia's own Graphite milestones (see "Upgrading
  Dawn" above), and Skia solves the same "own a Composition ComponentView,
  get GPU content into it" problem.
- `windows/ReactPackageProvider.h/.cpp` — ties the module and view together
  for an app's package provider list. Same caveats as `WebGPUView` for the
  view-component registration API.
- Autolinking metadata (`react-native.config.js`, `package.json`'s
  `windows`-related fields) is in place, but points at a
  `windows/ReactNativeWebGpu.vcxproj` / `.sln` that doesn't exist yet.
  Generating a correct MSBuild project isn't something to hand-write; run
  `npx react-native-windows-init` (or the VS "React Native Windows" project
  template) against a real checkout to produce it, then wire it to build the
  `windows/*.cpp` files above plus the shared `cpp/rnwgpu/**` sources (the
  same source list `android/CMakeLists.txt` uses is the reference for which
  files are needed).

Next steps for whoever picks this up, roughly in order: get Dawn's Windows
D3D12 backend building and confirm the CI job actually produces a usable
`.lib` end to end; generate the real `windows/` MSBuild project against a
scratch RNW app and get `WindowsPlatformContext`/`WebGPUModule` compiling;
then prototype the Composition surface (starting from the child-HWND
approach here, or going straight for the compositor-surface approach if
Skia's backend makes that tractable) before wiring it into the ComponentView
for real.