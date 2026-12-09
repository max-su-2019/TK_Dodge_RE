# Building for Skyrim SE/AE 1.7.x

Skyrim 1.7.x (e.g. 1.7.104) ships both a new Address Library format **and** a
`RE::PlayerInputHandler` vtable layout change introduced in **1.7.99**
(`ProcessMotionGesture` and `ProcessSixaxis` were inserted at slots `0x02`/`0x03`,
shifting `ProcessButton` from `0x04` to `0x06`).

Simply recompiling the original source without updating the hook index breaks
`SprintHandler::ProcessButton` on 1.7.99+. This branch rebuilds against
**CommonLibSSE-NG 13.1.0** and adjusts the vtable slot dynamically at runtime so the
same DLL works on SE, AE 1.6.x, and AE 1.7.x.

Changes on this branch:

- `src/Hooks.h`: add `RE::PlayerInputHandler::kAE1799AddedVFuncCount` (+2) to the
  `SprintHandler::ProcessButton` vtable index when `REL::Module::IsAtLeast(SKSE::RUNTIME_SSE_1_7_99)`.
- `src/Hooks.cpp`, `src/TKRE.cpp`: migrate to CommonLibSSE-NG runtime-safe accessors
  (`GetPlayerRuntimeData().playerFlags.isSprinting`, `ButtonEvent::GetRuntimeData().heldDownSecs`,
  `IsInputEventHandlingEnabled()`, `AsActorState()`, `AsActorValueOwner()->ModActorValue(...)`).
- `src/TKRE.h`: drop removed MSVC-internal `<xstddef>` include.
- `src/PCH.h`, `src/main.cpp`, `CMakeLists.txt`: optional `TKDODGE_COMMONLIB_ROOT`
  build path using `add_commonlibsse_plugin`, `SKSEPluginLoad`, and a minimal `spdlog`
  file logger (no external `DKUtil` or Windows PowerShell `!Update.ps1` required).
  Without `TKDODGE_COMMONLIB_ROOT`, the original build is unchanged.
- `cmake/cross/directxtkConfig.cmake`: header-only stand-in for `Microsoft::DirectXTK`.

## Cross-compiling on macOS/Linux (clang-cl + xwin), as used for the release DLL

Tools: LLVM (`clang-cl`, `lld-link`, `llvm-rc`, `llvm-mt`), CMake, Ninja, [xwin](https://github.com/Jake-Shadle/xwin) 0.10.

```bash
xwin --accept-license --arch x86_64 splat --output ./xwin-out \
     --use-winsysroot-style --preserve-ms-arch-notation

git clone https://github.com/alandtse/CommonLibSSE-NG.git
git -C CommonLibSSE-NG checkout --detach 12d61f3c39f7d4ba1b1ab543df2bca0e613dc747
TC=$PWD/CommonLibSSE-NG/cmake/toolchain-linux-clangcl.cmake

# deps
git clone --depth 1 -b v1.17.0 https://github.com/gabime/spdlog
git clone --depth 1 -b v8.92  https://github.com/d99kris/rapidcsv
git clone --depth 1 -b v7.28  https://github.com/herumi/xbyak
git clone --depth 1 -b v4.22  https://github.com/brofield/simpleini
git clone --depth 1 https://github.com/microsoft/DirectXTK

cmake -S spdlog -B spdlog/build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE=$TC -DXWIN_SYSROOT=$PWD/xwin-out \
      -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL -DSPDLOG_BUILD_EXAMPLE=OFF \
      -DCMAKE_INSTALL_PREFIX=$PWD/deps-install
cmake --build spdlog/build && cmake --install spdlog/build

cmake -S TK-Dodge-RE -B tkdodge-build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE=$TC -DXWIN_SYSROOT=$PWD/xwin-out \
      -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL \
      -DTKDODGE_COMMONLIB_ROOT=$PWD/CommonLibSSE-NG \
      -Dspdlog_DIR=$PWD/deps-install/lib/cmake/spdlog \
      -Ddirectxtk_DIR=$PWD/TK-Dodge-RE/cmake/cross \
      -DDIRECTXTK_INCLUDE_DIR=$PWD/DirectXTK/Inc \
      -DRAPIDCSV_INCLUDE_DIRS=$PWD/rapidcsv/src \
      -DSIMPLEINI_INCLUDE_DIRS=$PWD/simpleini \
      "-DCMAKE_CXX_FLAGS=-I$PWD/xbyak"
cmake --build tkdodge-build
# -> tkdodge-build/TK_Dodge_RE.dll
```

Tested on Skyrim 1.7.104 with SKSE 2.3.1: loads (`loaded correctly`), registers input and
animation event sinks, and hooks `SprintHandler::ProcessButton` at the 1.7.99+ vtable slot.
As the CommonLib docs note, a clean clang-cl build proves the toolchain, not full runtime
correctness; report in-game issues.
