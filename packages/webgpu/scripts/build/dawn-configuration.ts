import { $, checkFileExists, runAsync } from "./util";

export const libs = ["libwebgpu_dawn"] as const;

export const projectRoot = "packages/webgpu";

export const platforms = [
  "arm64",
  "x86_64",
  "x86",
  "armeabi-v7a",
  "arm64-v8a",
  "universal",
  "x64",
] as const;

export type OS = "apple" | "android" | "windows";
export type Platform = (typeof platforms)[number];

const serializeCMakeArgs = (args: Record<string, string>) => {
  return Object.keys(args)
    .map((key) => `-D${key}=${args[key]}`)
    .join(" ");
};

export const build = async (
  label: string,
  args: Record<string, string>,
  debugLabel: string,
) => {
  console.log(`🔨 Building ${label}`);
  $(`mkdir -p externals/dawn/out/${label}`);
  process.chdir(`externals/dawn/out/${label}`);
  const cmd = `cmake ../.. -G Ninja ${serializeCMakeArgs(args)}`;
  await runAsync(cmd, debugLabel);
  await runAsync("ninja", debugLabel);
  process.chdir("../../../..");
};

// MSVC doesn't prefix static libs with "lib" the way the Android/Apple
// toolchains do, so the Windows build produces webgpu_dawn.lib rather than
// libwebgpu_dawn.lib.
const libFileName = (os: OS) => {
  if (os === "windows") {
    return "webgpu_dawn.lib";
  }
  return `libwebgpu_dawn.${os === "android" ? "so" : "a"}`;
};

export const copyLib = (os: OS, platform: Platform, sdk?: string) => {
  const suffix = `${platform}${sdk ? `_${sdk}` : ""}`;
  const out = `${os}_${suffix}`;
  const dstPath = `${projectRoot}/libs/${os}/${suffix}/`;
  $(`mkdir -p ${dstPath}`);
  if (os === "android") {
    console.log("Strip debug symbols from libwebgpu_dawn.so...");
    $(
      `$ANDROID_NDK/toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip externals/dawn/out/${out}/src/dawn/native/libwebgpu_dawn.so`,
    );
  }
  [`externals/dawn/out/${out}/src/dawn/native/${libFileName(os)}`].forEach(
    (lib) => {
      const libPath = lib;
      console.log(`Copying ${libPath} to ${dstPath}`);
      $(`cp ${libPath} ${dstPath}`);
    },
  );
};

// Windows isn't checked by default: install-dawn.ts treats the Windows
// asset as optional (not every published release has it yet), so a missing
// libs/windows shouldn't fail installation for iOS/Android users. Pass
// { windows: true } after building it locally via dawn.ts to verify it.
export const checkBuildArtifacts = (options: { windows?: boolean } = {}) => {
  console.log("Check build artifacts...");
  platforms
    .filter(
      (arch) => arch !== "arm64" && arch !== "universal" && arch !== "x64",
    )
    .forEach((platform) => {
      libs.forEach((lib) => {
        checkFileExists(`libs/android/${platform}/${lib}.so`);
      });
    });
  libs.forEach((lib) => {
    checkFileExists(`libs/apple/${lib}.xcframework`);
  });
  if (options.windows) {
    ["x64", "arm64"].forEach((platform) => {
      checkFileExists(`libs/windows/${platform}/webgpu_dawn.lib`);
    });
  }
  //checkFileExists("libs/dawn.json");
};
