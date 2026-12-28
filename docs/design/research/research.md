---
title: "Research: what studios use and what was checked"
description: "What studios use, what multiplayer would need, and which points of the design were checked against sources."
updatedAt: 2026-12-28
---

# Research: what studios use and what was checked

> **Context**: What studios use, what multiplayer would need, and which points of the design were checked against sources. Up: [start here](../start-here.md).

## The short answer

Large studios mostly use C++, in an engine they own or buy. In multiplayer games the server decides what happened, and each player's machine predicts it until the answer arrives. Much of this rests on search summaries that were not cross-checked, so treat a studio claim without a source as unverified.

The design was then checked against sources. Most points hold. Six were wrong and are fixed: preset sharing, top-project detection, the waiting rule, global exceptions, "builds never download" and one dependency sentence. Nothing was checked on Windows, Linux, Android or iOS hardware, and threads still need a test in a real browser.

## Studio engines

Much of this rests on secondary sources from searches on 2026-12-26.

### Engines

| Game | Engine | Main language | Source |
|---|---|---|---|
| Battlefield, EA Sports FC | Frostbite | C++ | [history](https://www.studiomerkas.com/en/blog/history-of-the-frostbite-engine) |
| Forza Horizon | ForzaTech | C++, not sourced | [Forza Horizon 6](https://en.wikipedia.org/wiki/Forza_Horizon_6) |
| God of War | Santa Monica Studio's own | C++, not sourced | [talk](https://gdcvault.com/play/1026345/The-Future-of-Scene-Description) |
| The Last of Us | Naughty Dog's own | C++ with a script language | [talk](https://www.youtube.com/watch?v=oSmqbnhHp1c) |
| GTA, Red Dead | RAGE | C++ | [article](https://thita.ai/blog/system-design/gta-6-engine-rage-9-system-design) |
| Roblox | Roblox's own | C++, not sourced; [Luau](https://en.wikipedia.org/wiki/Luau_(programming_language)) scripts | |
| Minecraft | Mojang's own | Java and C++ editions | [Minecraft](https://en.wikipedia.org/wiki/Minecraft) |

### Own engine or bought

Studios keep their own for staff knowledge, fit to their games and no royalties; only the first is sourced ([ForzaTech recap](https://www.threads.com/@playslaygame/post/DgNYBNgjR80/playground-games-co-founder-explains-the-choice-of-the-forza-tech-engine-over/)). Counter-trend: CD Projekt Red [moved to Unreal](https://www.videogameschronicle.com/news/cd-projekt-reds-move-from-redengine-to-ue5-for-the-witcher-4-wasnt-because-of-cyberpunks-launch-co-ceo-says/) for The Witcher 4, and EA teams [may now choose](https://www.techradar.com/gaming/ea-changes-up-frostbites-logo-as-its-teams-are-now-free-to-develop-on-any-engine-they-choose).

### Rust

No studio searched has published a reason for avoiding it. A former Frostbite engineer says [some Rust exists there](https://rustacean-station.org/transcript/jake-yoshua-stjepan/) and that it removes whole classes of bugs, but common libraries are not built for games. Large studios also have years of C++ code and console kits centred on C++; that part is inference. A [widely shared article](https://markaicode.com/rust-replacing-cpp-game-engines-2025/) claiming studios moved to Rust has nothing to back it.

## Multiplayer and scale

This research was not cross-checked, and much of it comes from search summaries. Nothing here is built.

### Design now, build later

| Design now | Build when multiplayer starts | Do not build |
|---|---|---|
| fixed, numbered time steps | transport and encryption | your own encryption or reliable protocol |
| all changes come from input commands | prediction and interpolation | peer-to-peer and servers together |
| stable network identities | send only what is relevant | a database engine |
| simulation runs without a window | hit history and rewind | kernel anti-cheat |

### Networking and hit checking

Default to a server that decides, with clients predicting. Browsers cannot open raw UDP, so a C++ engine needs WebSocket or WebTransport for the web beside [GameNetworkingSockets](https://github.com/ValveSoftware/GameNetworkingSockets). Clients send inputs and never "I hit them". The server checks, rewinding hit shapes by a capped amount; start near 200 ms. Fuzz every packet parser.

### Database

Game one: local save files. Later: PostgreSQL behind your own small service, or single-node [Nakama](https://github.com/heroiclabs/nakama) for ready-made accounts and matchmaking. A client never connects to a database. Use an existing login provider.

### Anti-cheat

The server's authority comes first, then sending each player only what they may see. No open-source client anti-cheat was found to be proven, and [Easy Anti-Cheat](https://dev.epicgames.com/docs/epic-online-services/trust-and-safety/anti-cheat-interfaces/using-anti-cheat) does not cover Android or iOS. A [2025 review](https://arxiv.org/html/2512.21377v1) compares the approaches.

### Size and build time

| Target | Aim |
|---|---|
| Web engine code, Brotli | under 3 MB |
| Android engine code | 15 to 30 MB |
| Change to a script or shader | under 1 s |
| Clean build | under 5 min |

Remove unused features first, strip symbols, then use link-time optimisation and measure the compressed file. For speed, keep headers light and move tuning into data and scripts.

## How it was checked

Official docs and source read 2026-12-27; throwaway CMake projects ran on this Mac (CMake 4.5.2, Apple clang, Emscripten 7.0.5, Node). **Tested**: one of those runs. **Inferred**: sources imply it, nothing ran. Preset format was version 8, the newest CMake 3.28 reads; 3.28 is not installed.

## CMake and projects

| Point | Verdict | Finding |
|---|---|---|
| A game's presets include the engine's preset file | **wrong** | An `include` may expand only `$penv{}`.<sup>[1](https://cmake.org/cmake/help/v3.28/manual/cmake-presets.7.html "cmake-presets 3.28")</sup> Tested: without `BFROST_DIR` in the environment, configure fails |
| A tracked preset inherits from a file the untracked user file includes | **wrong** | Not allowed.<sup>[1](https://cmake.org/cmake/help/v3.28/manual/cmake-presets.7.html "cmake-presets 3.28")</sup> Tested: "not reachable". The fix is in [build and ship](../build/build-and-ship.md#how-a-game-uses-the-engine) |
| Warnings are errors when the engine is the top project | **wrong as written** | Tested: inside a game, `PROJECT_IS_TOP_LEVEL` stays true until the engine calls `project()` itself |
| The include comes before the game's targets | confirmed | Tested: a target declared earlier kept `NDEBUG` and lost its assertions |
| `-UNDEBUG` keeps assertions in `RelWithDebInfo` | confirmed for clang | Tested. MSVC was not tried |
| `CMAKE_BUILD_TYPE` picks the build kind | confirmed, with a limit | It serves single-configuration generators.<sup>[2](https://cmake.org/cmake/help/v3.28/variable/CMAKE_BUILD_TYPE.html "CMAKE_BUILD_TYPE")</sup> Xcode and Visual Studio presets must also name a configuration |
| Unit tests run under Node | confirmed, with a limit | Tested, with threads: `ctest` used Node by itself. A thread join that Node allows may still hang a browser |

## Browser, threads and WebGPU

| Point | Verdict | Finding |
|---|---|---|
| The web main thread cannot sleep | confirmed | `Atomics.wait` throws there,<sup>[3](https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/Atomics/wait "MDN Atomics.wait")</sup> so Emscripten busy-waits<sup>[4](https://emscripten.org/docs/porting/pthreads.html "Emscripten pthreads")</sup> |
| "Inside a frame a thread never sleeps" | **wrong** | Jolt's wait sleeps on a semaphore.<sup>[5](https://github.com/jrouwe/JoltPhysics/blob/master/Jolt/Core/semaphore.cpp "Jolt semaphore.cpp")</sup> [Rule 3](../../architecture.md#threading) is rewritten |
| Thread pool made at start, sized from the cores | confirmed | New workers start only after a return to the event loop.<sup>[4](https://emscripten.org/docs/porting/pthreads.html "Emscripten pthreads")</sup> The pool size takes `navigator.hardwareConcurrency`<sup>[6](https://emscripten.org/docs/tools_reference/settings_reference.html "Emscripten settings")</sup> |
| Waiting for a graphics result | confirmed: poll | The web port's timed wait exists only with `ASYNCIFY`, read in its source. The design polls, so it needs none |
| Default limits: 8 storage buffers and 16 sampled textures per stage, 256 array layers | confirmed | Also 4 bind groups, 128 MiB per storage binding and 256 MiB per buffer<sup>[7](https://gpuweb.github.io/gpuweb/#limits "WebGPU limits")</sup> |
| No storage buffers in vertex shaders in compatibility mode | confirmed | The compatibility default is 0<sup>[7](https://gpuweb.github.io/gpuweb/#limits "WebGPU limits")</sup> |
| Browser support table in [stack](stack.md#who-can-run-it) | confirmed | Safari 26; Firefox 141 on Windows; Chrome on Linux only for some chips<sup>[8](https://github.com/gpuweb/gpuweb/wiki/Implementation-Status "Implementation status")</sup> |
| "Closure compiler fails: do not use it" | cause found | Tested: the bundled compiler needs Java 21 and this Mac has Java 17. Emdawnwebgpu asks release builds to use it<sup>[9](https://dawn.googlesource.com/dawn/+/refs/heads/main/src/emdawnwebgpu/pkg/README.md "Emdawnwebgpu README")</sup> |
| "Builds never download" | **wrong for the web** | Emscripten ports fetch on first use.<sup>[9](https://dawn.googlesource.com/dawn/+/refs/heads/main/src/emdawnwebgpu/pkg/README.md "Emdawnwebgpu README")</sup> Its SDL3 port is 3.4.2, not the Mac's 3.4.22 (read in the port file) |

## Libraries

| Point | Verdict | Finding |
|---|---|---|
| Jolt needs counted dependencies and barriers | confirmed | Your adapter gives it job creation with a dependency count, queueing, barriers and a concurrency number<sup>[10](https://github.com/jrouwe/JoltPhysics/blob/master/Jolt/Core/jobSystem.h "Jolt jobSystem.h")</sup> |
| Jolt builds for the web | confirmed | SIMD and threads are both off by default; threads need the two isolation headers<sup>[11](https://github.com/jrouwe/JoltPhysics/blob/master/Build/README.md "Jolt build notes")</sup> |
| Same physics on every platform | possible, opt-in | `CROSS_PLATFORM_DETERMINISTIC`, about 8% slower<sup>[12](https://github.com/jrouwe/JoltPhysics/blob/master/Docs/Architecture.md "Jolt architecture")</sup> |
| Jolt fits the engine's global flags | **not by default** | It defaults to the static Windows runtime, no RTTI and warnings as errors<sup>[13](https://github.com/jrouwe/JoltPhysics/blob/master/Build/CMakeLists.txt "Jolt CMakeLists")</sup> |
| Box2D can use the engine's jobs | confirmed | It takes task callbacks<sup>[14](https://github.com/erincatto/box2d/blob/main/include/box2d/types.h "box2d types.h")</sup> |
| "Exceptions are off everywhere" with Luau | **wrong** | Its virtual machine throws by default, with a `longjmp` switch;<sup>[15](https://github.com/luau-lang/luau/blob/master/VM/include/luaconf.h "luaconf.h")</sup> its parser always throws<sup>[16](https://github.com/luau-lang/luau/blob/master/Ast/src/parser.cpp "parser.cpp")</sup> |
| Exception flags on the web | confirmed global | The flag goes on compile and link<sup>[17](https://emscripten.org/docs/porting/exceptions.html "Emscripten exceptions")</sup> |
| RmlUi licence and web build | confirmed | MIT; its Emscripten sample draws with OpenGL 3, so you write the WebGPU renderer<sup>[18](https://github.com/mikke89/RmlUi#readme "RmlUi README")</sup> |
| Dear ImGui works with Dawn on the web | confirmed | The backend has that path<sup>[19](https://github.com/ocornut/imgui/blob/master/backends/imgui_impl_wgpu.cpp "imgui_impl_wgpu.cpp")</sup> |
| Systems never depend on `scene`, except `script` and `ui` | **wrong** | The design's own table gives `ui` no `scene`; only `script` has it |

## Dawn per platform

Dawn's support page gives the level;<sup>[20](https://github.com/google/dawn/blob/main/docs/support.md "Dawn support")</sup> release `v20261225.195847` gives the packages.<sup>[21](https://github.com/google/dawn/releases/tag/v20261225.195847 "Dawn release")</sup> Package contents come from its build workflow.<sup>[22](https://github.com/google/dawn/blob/main/.github/workflows/ci.yml "Dawn ci.yml")</sup>

| Platform | Support | Package |
|---|---|---|
| macOS | 13 and later | Debug and Release, with a CMake package |
| Windows | Direct3D 12, supported | Debug and Release |
| Linux | Vulkan, supported | Debug and Release, built for glibc 2.28 |
| iOS | 14 and later, best effort | static libraries for device and simulator, headers apart |
| Android | work in progress | static libraries for 4 chip types, Android 8 and later, headers apart |

- The iOS and Android packages hold no CMake package, so `libraries.cmake` must declare the target. **Inferred.**
- On Windows, link Dawn's Debug archive into a debug build and Release into release. Mixed C++ runtimes fail to link.<sup>[23](https://learn.microsoft.com/en-us/cpp/error-messages/tool-errors/linker-tools-error-lnk2038 "LNK2038")</sup> **Inferred.**
- Android also has a Jetpack WebGPU library, but it is for Kotlin, not your C++ engine.<sup>[24](https://developer.android.com/develop/ui/views/graphics/webgpu "Android WebGPU")</sup>

## Shipping and ads

| Point | Verdict | Finding |
|---|---|---|
| Ad scripts may break with isolation headers | confirmed | `require-corp` blocks them unless the ad server opts in; `credentialless` loads them without cookies<sup>[25](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers/Cross-Origin-Embedder-Policy "MDN COEP")</sup> |
| CrazyGames allows no other ad system | confirmed | Only ads through its toolkit<sup>[26](https://docs.crazygames.com/requirements/ads/ "CrazyGames ads")</sup> |
| Poki's default deal is exclusive | still unknown | Its sharing page does not say<sup>[27](https://developers.poki.com/guide/share "Poki share page")</sup> |
| Google H5 Games Ads needs approval | likely | Seen only in a search summary; the pages were not opened |

## Still unknown

| Point | What would settle it |
|---|---|
| Cost of rebuilding `RenderFrame` each frame | measure it once it exists |
| Any build on Windows, Linux, Android or iOS | a test machine or device |
| Dawn with an MSVC debug build | build a clear-screen program on Windows |
| Luau on the web with `longjmp` | a ten-line web program |
| Consoles | the console maker's agreement |
| The design choices marked **(judgement)** | building game one |

## References

| # | Source | Kind | What it backs | Cited in |
|---|---|---|---|---|
| 1 | [CMake presets 3.28](https://cmake.org/cmake/help/v3.28/manual/cmake-presets.7.html) | official doc | include and inherit rules | CMake |
| 2 | [CMAKE_BUILD_TYPE](https://cmake.org/cmake/help/v3.28/variable/CMAKE_BUILD_TYPE.html) | official doc | single-configuration use | CMake |
| 3 | [MDN Atomics.wait](https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/Atomics/wait) | reference | main-thread blocking | Browser |
| 4 | [Emscripten pthreads](https://emscripten.org/docs/porting/pthreads.html) | official doc | busy-wait, pool | Browser |
| 5 | [Jolt Semaphore](https://github.com/jrouwe/JoltPhysics/blob/master/Jolt/Core/semaphore.cpp) | source | sleeping wait | Browser |
| 6 | [Emscripten settings](https://emscripten.org/docs/tools_reference/settings_reference.html) | official doc | pool size | Browser |
| 7 | [WebGPU limits](https://gpuweb.github.io/gpuweb/#limits) | specification | default limits | Browser |
| 8 | [Implementation status](https://github.com/gpuweb/gpuweb/wiki/Implementation-Status) | project wiki | browser support | Browser |
| 9 | [Emdawnwebgpu README](https://dawn.googlesource.com/dawn/+/refs/heads/main/src/emdawnwebgpu/pkg/README.md) | project doc | closure, port downloads | Browser |
| 10 | [Jolt JobSystem](https://github.com/jrouwe/JoltPhysics/blob/master/Jolt/Core/jobSystem.h) | source | job system interface | Libraries |
| 11 | [Jolt build notes](https://github.com/jrouwe/JoltPhysics/blob/master/Build/README.md) | project doc | web build | Libraries |
| 12 | [Jolt architecture](https://github.com/jrouwe/JoltPhysics/blob/master/Docs/Architecture.md) | project doc | determinism | Libraries |
| 13 | [Jolt CMakeLists](https://github.com/jrouwe/JoltPhysics/blob/master/Build/CMakeLists.txt) | source | default options | Libraries |
| 14 | [Box2D types](https://github.com/erincatto/box2d/blob/main/include/box2d/types.h) | source | task callbacks | Libraries |
| 15 | [Luau configuration](https://github.com/luau-lang/luau/blob/master/VM/include/luaconf.h) | source | `longjmp` switch | Libraries |
| 16 | [Luau parser](https://github.com/luau-lang/luau/blob/master/Ast/src/parser.cpp) | source | parser throws | Libraries |
| 17 | [Emscripten exceptions](https://emscripten.org/docs/porting/exceptions.html) | official doc | flags | Libraries |
| 18 | [RmlUi README](https://github.com/mikke89/RmlUi#readme) | project doc | licence, web | Libraries |
| 19 | [ImGui WebGPU backend](https://github.com/ocornut/imgui/blob/master/backends/imgui_impl_wgpu.cpp) | source | web path | Libraries |
| 20 | [Dawn support](https://github.com/google/dawn/blob/main/docs/support.md) | official doc | platform levels | Dawn |
| 21 | [Dawn release](https://github.com/google/dawn/releases/tag/v20261225.195847) | release | packages | Dawn |
| 22 | [Dawn build workflow](https://github.com/google/dawn/blob/main/.github/workflows/ci.yml) | source | package contents | Dawn |
| 23 | [LNK2038](https://learn.microsoft.com/en-us/cpp/error-messages/tool-errors/linker-tools-error-lnk2038) | official doc | runtime mismatch | Dawn |
| 24 | [Android WebGPU](https://developer.android.com/develop/ui/views/graphics/webgpu) | official doc | Jetpack library | Dawn |
| 25 | [MDN COEP](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers/Cross-Origin-Embedder-Policy) | reference | ad loading | Ads |
| 26 | [CrazyGames ads](https://docs.crazygames.com/requirements/ads/) | official doc | ad rule | Ads |
| 27 | [Poki sharing](https://developers.poki.com/guide/share) | official page | nothing on exclusivity | Ads |
