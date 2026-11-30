# SDL 3.4.4's Notices, Confirmed

30 November 2026. Both games' Part 6 reviews by Codex found that `SDL3.dll`, SDL 3.4.4, shipped with notices read from SDL 3.4.2's source, Emscripten's port in its cache, the only SDL source on this computer. John said yes (decision 23 of `REWORK PLAN.md`) to downloading 3.4.4's source only to confirm them. The lead downloaded `SDL3-3.4.4.tar.gz`, 15,585,523 bytes, SHA-256 `ee712dbe6a89bb140bbfc2ce72358fb5ee5cc2240abeabd54855012db30b3864`, from libsdl-org's GitHub release page for `release-3.4.4`, into a scratch folder of its own, unpacked it there, and ran nothing from it.

What the lead found:

- **The DLL is that source's build.** The source's `REVISION.txt` says `release-3.4.4-0-g5848e584a`, and both games' `SDL3.dll`, in `third_party\SDL3\lib\x64`, carry `SDL-release-3.4.4-0-g5848e584a`.
- **Every notice the releases read is the same in 3.4.4, byte for byte:** `LICENSE.txt`, `src/hidapi/LICENSE.txt` and `LICENSE-bsd.txt`, `src/video/yuv2rgb/LICENSE`, `src/video/khronos/KHR/khrplatform.h`, `src/libm/e_sqrt.c`, `src/video/directx/d3d12.h`, and the whole `src/video/khronos` folder, the Vulkan headers with it.
- **Nothing else changed its terms.** Between the two, 82 files in `src` and 26 in `include` differ, and no file is in one and not the other. In the changed lines, only `SDL_revision.h` and its CMake template touch the words of a license, and only in their indentation: SDL's own zlib license, word for word the same. `stb_image.h` changed, but its license at the end of the file didn't.

So the notices read from 3.4.2 are the notices 3.4.4 asks for, and each game's inventory can say they were read from 3.4.2 and confirmed against 3.4.4's source.
