// react-native-windows autolinking metadata (the Windows counterpart to
// react-native-webgpu.podspec for Apple and android/build.gradle for
// Android). iOS/Android don't need this file — their config lives in the
// podspec / gradle files themselves and RN's autolinking finds them there.
//
// STATUS: windows/ReactNativeWebGpu/ReactNativeWebGpu.vcxproj now exists,
// structurally adapted from a real react-native-windows library project
// (microsoft/react-native-windows' packages/sample-custom-component), but
// it has never actually been opened or built in Visual Studio — there's no
// Windows/MSVC toolchain available in the environment this was written in.
// See the Windows section of ../CONTRIBUTING.md for exact status.
module.exports = {
  dependency: {
    platforms: {
      windows: {
        sourceDir: "windows",
        solutionFile: "ReactNativeWebGpu.sln",
        projects: [
          {
            projectFile: "ReactNativeWebGpu/ReactNativeWebGpu.vcxproj",
            directDependency: true,
          },
        ],
      },
    },
  },
};
