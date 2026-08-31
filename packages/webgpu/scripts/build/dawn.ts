/* eslint-disable camelcase */

import { chdir } from "process";

import type { Platform } from "./dawn-configuration";
import { $, checkDuplicateHeaders, mapKeys } from "./util";
import {
  build,
  checkBuildArtifacts,
  copyLib,
  libs,
  projectRoot,
} from "./dawn-configuration";

const commonArgs = {
  CMAKE_BUILD_TYPE: "Release",
  BUILD_SAMPLES: "OFF",
  TINT_BUILD_TESTS: "OFF",
  TINT_BUILD_CMD_TOOLS: "OFF",
  TINT_BUILD_IR_BINARY: "OFF",
  DAWN_BUILD_SAMPLES: "OFF",
  DAWN_USE_GLFW: "OFF",
  DAWN_FETCH_DEPENDENCIES: "ON",
  DAWN_ENABLE_DESKTOP_GL: "OFF",
  DAWN_ENABLE_OPENGLES: "OFF",
  BUILD_SHARED_LIBS: "OFF",
};

const PLATFORM_MAP: Record<string, string> = {
  arm64_iphoneos: "OS64",
  arm64_iphonesimulator: "SIMULATORARM64",
  x86_64_iphonesimulator: "SIMULATOR64",
  arm64_xros: "VISIONOS",
  arm64_xrsimulator: "SIMULATOR_VISIONOS",
  x86_64_xrsimulator: "SIMULATOR64_VISIONOS",
  universal_macosx: "MAC_UNIVERSAL",
};

const android = {
  platforms: ["arm64-v8a", "armeabi-v7a", "x86", "x86_64"] as Platform[],
  args: {
    CMAKE_TOOLCHAIN_FILE: "$ANDROID_NDK/build/cmake/android.toolchain.cmake",
    ANDROID_PLATFORM: "android-26",
    DAWN_BUILD_MONOLITHIC_LIBRARY: "SHARED",
    CMAKE_EXE_LINKER_FLAGS: "-llog",
    CMAKE_SHARED_LINKER_FLAGS: "-llog -Wl,-z,max-page-size=16384",
    ANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES: "ON",
    ...commonArgs,
  },
};

const apple = {
  matrix: {
    arm64: ["iphoneos", "iphonesimulator", "xros", "xrsimulator"],
    x86_64: ["iphonesimulator"],
    universal: ["macosx"],
  },
  args: {
    CMAKE_TOOLCHAIN_FILE: `${__dirname}/apple.toolchain.cmake`,
    DAWN_BUILD_MONOLITHIC_LIBRARY: "STATIC",
    //  -DPLATFORM=OS64 -DDEPLOYMENT_TARGET=13.0 -DENABLE_BITCODE=OFF -DENABLE_ARC=OFF -DENABLE_VISIBILITY=OFF
    ...commonArgs,
  },
};

// Must be run from an MSVC developer shell (e.g. "x64 Native Tools Command
// Prompt for VS", with Git Bash/WSL on PATH for the POSIX utilities this
// script shells out to) so cl.exe/ninja are resolvable. Unlike android/apple,
// this path hasn't been exercised on a real Windows host yet — the windows
// job in .github/workflows/build-dawn.yml is the verified build path.
const windows = {
  platforms: ["x64", "arm64"] as Platform[],
  args: {
    DAWN_BUILD_MONOLITHIC_LIBRARY: "STATIC",
    DAWN_ENABLE_D3D12: "ON",
    DAWN_ENABLE_D3D11: "OFF",
    DAWN_ENABLE_VULKAN: "OFF",
    ...commonArgs,
  },
};

// TODO: should be:
// cmake --install ${{ output_dir }} --prefix dawn-headers
// and the associated postProcess from install-dawn
export const copyHeaders = () => {
  console.log("📗 Copy headers");
  [
    `rm -rf ${projectRoot}/cpp/webgpu`,
    `rm -rf ${projectRoot}/cpp/dawn`,
    `cp -a externals/dawn/out/android_arm64-v8a/gen/include/webgpu ${projectRoot}/cpp`,
    `cp -a externals/dawn/out/android_arm64-v8a/gen/include/dawn ${projectRoot}/cpp`,
    `cp -a externals/dawn/include/webgpu/. ${projectRoot}/cpp/webgpu`,
    `cp -a externals/dawn/include/dawn/. ${projectRoot}/cpp/dawn`,
    `sed -i '' 's/#include "dawn\\/webgpu.h"/#include "webgpu\\/webgpu.h"/' ${projectRoot}/cpp/dawn/dawn_proc_table.h`,
    `cp ${projectRoot}/cpp/dawn/webgpu.h ${projectRoot}/cpp/webgpu/webgpu.h`,
    `cp ${projectRoot}/cpp/dawn/webgpu_cpp.h ${projectRoot}/cpp/webgpu/webgpu_cpp.h`,
    `rm -rf ${projectRoot}/cpp/dawn/webgpu.h`,
    `rm -rf ${projectRoot}/cpp/dawn/webgpu_cpp.h`,
    `rm -rf ${projectRoot}/cpp/dawn/wire`,
    `rm -rf ${projectRoot}/cpp/webgpu/webgpu_cpp_print.h`,
    `cp externals/dawn/src/dawn/dawn.json ${projectRoot}/libs`,
  ].map((cmd) => $(cmd));

  // Check for duplicate header names and issue warnings
  checkDuplicateHeaders(`${projectRoot}/cpp`);
};

(async () => {
  process.chdir("../..");

  // Build Android
  for (const platform of android.platforms) {
    console.log(`Build Android: ${platform}`);
    await build(
      `android_${platform}`,
      {
        ANDROID_ABI: platform,
        ...android.args,
      },
      `🤖 ${platform}`,
    );
    copyLib("android", platform);
  }

  // Build Apple
  for (const platform of mapKeys(apple.matrix)) {
    console.log(`Build Apple: ${platform}`);
    for (const sdk of apple.matrix[platform]) {
      await build(
        `apple_${platform}_${sdk}`,
        {
          PLATFORM: PLATFORM_MAP[`${platform}_${sdk}`],
          ...apple.args,
        },
        `🍏 ${platform} ${sdk}`,
      );
      copyLib("apple", platform, sdk);
    }
  }

  // Build Windows. Unlike the android/apple steps above, this only works
  // when the script itself is invoked on a Windows host (from the matching
  // "x64" / "x64_arm64" Native Tools Command Prompt, so cl.exe resolves for
  // the Ninja generator and picks up the right target arch — there's no
  // arch flag to pass here). Guarded so this script keeps working unchanged
  // for the existing macOS-hosted android+apple build. The verified build
  // path for Windows is the "windows" job in
  // .github/workflows/build-dawn.yml; this local path is unverified.
  if (process.platform === "win32") {
    for (const platform of windows.platforms) {
      console.log(`Build Windows: ${platform}`);
      await build(`windows_${platform}`, windows.args, `🪟 ${platform}`);
      copyLib("windows", platform);
    }
  }

  $(`mkdir -p ${projectRoot}/libs/apple/iphonesimulator`);
  libs.forEach((lib) => {
    console.log(`📱 Building fat binary for iphone simulator: ${lib}`);
    $(
      `lipo -create ${projectRoot}/libs/apple/x86_64_iphonesimulator/${lib}.a ${projectRoot}/libs/apple/arm64_iphonesimulator/${lib}.a -output ${projectRoot}/libs/apple/iphonesimulator/${lib}.a`,
    );
  });

  libs.forEach((lib) => {
    console.log(`📱 Building ${lib} (XCFramework) for iOS, visionOS and macOS`);

    $(`rm -rf ${projectRoot}/libs/apple/${lib}.xcframework`);
    $(
      "xcodebuild -create-xcframework " +
        `-library ${projectRoot}/libs/apple/iphonesimulator/${lib}.a ` +
        `-library ${projectRoot}/libs/apple/arm64_iphoneos/${lib}.a ` +
        `-library ${projectRoot}/libs/apple/arm64_xros/${lib}.a ` +
        `-library ${projectRoot}/libs/apple/arm64_xrsimulator/${lib}.a ` +
        `-library ${projectRoot}/libs/apple/universal_macosx/${lib}.a ` +
        ` -output ${projectRoot}/libs/apple/${lib}.xcframework `,
    );

    // Remove intermediate libraries
    $(
      "rm -rf " +
        `${projectRoot}/libs/apple/iphonesimulator` +
        `${projectRoot}/libs/apple/arm64_iphoneos` +
        `${projectRoot}/libs/apple/arm64_xros` +
        `${projectRoot}/libs/apple/arm64_xrsimulator` +
        `${projectRoot}/libs/apple/universal_macosx`,
    );
  });

  copyHeaders();
  chdir(projectRoot);
  checkBuildArtifacts({ windows: process.platform === "win32" });
})();
