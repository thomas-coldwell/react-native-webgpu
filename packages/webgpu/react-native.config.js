// react-native-windows autolinking metadata (the Windows counterpart to
// react-native-webgpu.podspec for Apple and android/build.gradle for
// Android). iOS/Android don't need this file — their config lives in the
// podspec / gradle files themselves and RN's autolinking finds them there.
//
// STATUS: windows/ContextManagerPackage.vcxproj below does not exist yet.
// The C++/WinRT sources it needs to build (ReactPackageProvider,
// WebGPUModule, WebGPUView — see windows/*.h/.cpp) are written, but the
// MSBuild project/solution files that compile and register them with an app
// are not: generating those needs `npx react-native-windows-init` (or the
// equivalent VS "React Native Windows" project template) run against a real
// react-native-windows checkout, which isn't something that can be produced
// correctly by hand. Once that project exists, point projectFile below at
// its real relative path — the rest of this config should already be right.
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
