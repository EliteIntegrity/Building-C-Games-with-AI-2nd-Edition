# The release's inventory of notices, from Part 6's review, as docs/SHIP.md
# says: kept apart from release-notices.ps1, which gathers the notices, so
# the release can check each folder's LICENSES.txt, as it was written, in
# the folder and in its copy, against this list rather than against itself.
# For each folder, windows and web, every notice it must carry: its heading,
# as LICENSES.txt has it; what it was read from, which version, in plain
# words, as the report says too; the files whose whole text it must hold,
# read again here, if any; and words it must hold, which the end of each
# license has, so a file cut short or emptied fails. {third} is the
# project's third_party, {sdl} SDL 3.4.2's source in Emscripten's ports,
# {ports} those ports, and {emscripten} Emscripten's own folder.
#
# SDL3.dll is SDL 3.4.4, as its package says, and the only SDL source on
# this computer is Emscripten's port of SDL 3.4.2, so the notices of the
# code of others SDL carries are read from 3.4.2's source for both
# folders, as the owner decided. The lead confirmed them against 3.4.4's
# own source, release-3.4.4-0-g5848e584a, the revision SDL3.dll carries:
# each file they're read from is the same there, byte for byte, as its
# record, evidence\ch31\sdl-3.4.4-notices.md beside the project, shows.
#
# Only the owner changes what a folder must carry; a part added to or taken
# from a build changes this list in the same change.
@{
    windows = @(
        @{
            Heading = "SDL 3.4.4, the Simple DirectMedia Layer, in SDL3.dll"
            ReadFrom = "SDL 3.4.4's own package, third_party\SDL3"
            Whole = @("{third}\SDL3\LICENSE.txt")
            Holds = @("Sam Lantinga",
                "This notice may not be removed or altered")
        }
        @{
            Heading = "HIDAPI, SDL's code for game controllers, under the BSD-style license, the second of the three it offers: its choice"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Whole = @("{sdl}\src\hidapi\LICENSE.txt")
            Holds = @("HIDAPI can be used under one of three licenses")
        }
        @{
            Heading = "HIDAPI's BSD-style license"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Whole = @("{sdl}\src\hidapi\LICENSE-bsd.txt")
            Holds = @("Alan Ott", "POSSIBILITY OF SUCH DAMAGE")
        }
        @{
            Heading = "yuv2rgb, SDL's code for turning YUV pictures into RGB"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Whole = @("{sdl}\src\video\yuv2rgb\LICENSE")
            Holds = @("Adrien Descamps", "POSSIBILITY OF SUCH DAMAGE")
        }
        @{
            Heading = "stb_image, SDL's code for reading PNG and JPEG pictures, under the MIT license, the first of the two it offers"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Holds = @("This software is available under 2 licenses",
                "ALTERNATIVE A - MIT License", "Permission is hereby granted",
                "ALTERNATIVE B - Public Domain")
        }
        @{
            Heading = "Khronos's khrplatform.h, which SDL's OpenGL ES and EGL headers share"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Holds = @("Copyright (c) 2008-2018 The Khronos Group Inc.",
                "Permission is hereby granted",
                "MATERIALS OR THE USE OR OTHER DEALINGS IN THE MATERIALS")
        }
        @{
            Heading = "Khronos's OpenGL ES headers, for SDL's OpenGL ES and WebGL, under the MIT license"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Whole = @("{third}\notices\MIT-License.txt")
            Holds = @("SPDX-License-Identifier: MIT",
                "Copyright 2013-2020 The Khronos Group Inc.")
        }
        @{
            Heading = "Khronos's EGL headers, and its OpenGL ES platform headers, under the Apache License 2.0"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Whole = @("{third}\RobotoMono\RobotoMono-LICENSE.txt")
            Holds = @("SPDX-License-Identifier: Apache-2.0",
                "Copyright 2013-2020 The Khronos Group Inc.",
                "Copyright 2007-2020 The Khronos Group Inc.",
                "Copyright 2017-2020 The Khronos Group Inc.",
                "END OF TERMS AND CONDITIONS")
        }
        @{
            Heading = "Khronos's Vulkan headers, for SDL's Vulkan, under the Apache License 2.0"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Whole = @("{third}\RobotoMono\RobotoMono-LICENSE.txt")
            Holds = @("SPDX-License-Identifier: Apache-2.0",
                "Copyright 2015-2024 The Khronos Group Inc.",
                "Copyright 2014-2024 The Khronos Group Inc.",
                "Copyright 2015-2023 Valve Corporation",
                "Copyright 2015-2023 LunarG, Inc.",
                "END OF TERMS AND CONDITIONS")
        }
        @{
            Heading = "SDL's math library, from Sun Microsystems' fdlibm"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Holds = @("Sun Microsystems",
                "Permission to use, copy, modify, and distribute")
        }
        @{
            Heading = "Microsoft's DirectX headers, for SDL's Direct3D 12, under the MIT license"
            ReadFrom = "SDL 3.4.2's source, confirmed against SDL 3.4.4's, which SDL3.dll is"
            Whole = @("{third}\notices\MIT-License.txt")
            Holds = @("Copyright (c) Microsoft Corporation")
        }
        @{
            Heading = "Code in SDL in the public domain"
            ReadFrom = "the release's own words, from SDL 3.4.2's source, confirmed against 3.4.4's"
            Holds = @("public domain")
        }
        @{
            Heading = "SDL_ttf 3.2.2, SDL's library for TrueType fonts, in SDL3_ttf.dll"
            ReadFrom = "SDL_ttf 3.2.2's own package, third_party\SDL3_ttf"
            Whole = @("{third}\SDL3_ttf\LICENSE.txt")
            Holds = @("Sam Lantinga",
                "This notice may not be removed or altered")
        }
        @{
            Heading = "FreeType 2.13.2, SDL_ttf's font engine, in SDL3_ttf.dll, under the FreeType License, the first of the two it offers"
            ReadFrom = "FreeType 2.13.2's, the first build's copy, third_party\notices"
            Whole = @("{third}\notices\FreeType-2.13.2-FTL.txt")
            Holds = @("The FreeType Project LICENSE", "end of FTL.TXT")
        }
        @{
            Heading = "zlib, which FreeType uses to read compressed fonts"
            ReadFrom = "zlib 1.3.2's Emscripten port"
            Whole = @("{ports}\zlib\zlib-1.3.2\LICENSE")
            Holds = @("Jean-loup Gailly", "Mark Adler")
        }
        @{
            Heading = "HarfBuzz 8.5.0, SDL_ttf's text shaping, in SDL3_ttf.dll"
            ReadFrom = "HarfBuzz 8.5.0's, the first build's copy, third_party\notices"
            Whole = @("{third}\notices\HarfBuzz-8.5.0-COPYING.txt")
            Holds = @("Old MIT", "UPDATES, ENHANCEMENTS, OR MODIFICATIONS")
        }
        @{
            Heading = "PlutoSVG 0.0.6, SDL_ttf's code for SVG glyphs, in SDL3_ttf.dll"
            ReadFrom = "PlutoSVG's, the first build's copy, as its release named 0.0.6, third_party\notices"
            Whole = @("{third}\notices\PlutoSVG-LICENSE.txt")
            Holds = @("MIT License", "Permission is hereby granted")
        }
        @{
            Heading = "PlutoVG 0.0.12, SDL_ttf's code for vector graphics, in SDL3_ttf.dll"
            ReadFrom = "PlutoVG's, the first build's copy, as its release named 0.0.12, third_party\notices"
            Whole = @("{third}\notices\PlutoVG-LICENSE.txt")
            Holds = @("MIT License", "Permission is hereby granted")
        }
        @{
            Heading = "SDL3_mixer 3.2.4, SDL's library for sound and music"
            ReadFrom = "SDL3_mixer 3.2.4's source, third_party\SDL3_mixer"
            Whole = @("{third}\SDL3_mixer\LICENSE.txt")
            Holds = @("Sam Lantinga",
                "This notice may not be removed or altered")
        }
        @{
            Heading = "stb_vorbis, SDL3_mixer's reader of Ogg Vorbis, under the MIT license, the first of the two it offers"
            ReadFrom = "SDL3_mixer 3.2.4's source, third_party\SDL3_mixer"
            Holds = @("This software is available under 2 licenses",
                "ALTERNATIVE A - MIT License", "Permission is hereby granted")
        }
        @{
            Heading = "JSON for Modern C++ 3.12.0, by Niels Lohmann"
            ReadFrom = "JSON for Modern C++ 3.12.0's own files, third_party\nlohmann"
            Whole = @("{third}\nlohmann\LICENSE.MIT")
            Holds = @("Copyright (c) 2013-2025 Niels Lohmann",
                "Permission is hereby granted")
        }
        @{
            Heading = "Roboto Mono Light, the typeface, under the Apache License 2.0"
            ReadFrom = "the project's copy, third_party\RobotoMono"
            Whole = @("{third}\RobotoMono\RobotoMono-LICENSE.txt")
            Holds = @("Apache License", "END OF TERMS AND CONDITIONS")
        }
        @{
            Heading = "Roboto Mono SemiBold, the typeface, under the SIL Open Font License 1.1"
            ReadFrom = "the project's copy, third_party\RobotoMono"
            Whole = @("{third}\RobotoMono\RobotoMono-SemiBold-OFL.txt")
            Holds = @("SIL OPEN FONT LICENSE",
                "OTHER DEALINGS IN THE FONT SOFTWARE")
        }
        @{
            Heading = "Microsoft's Visual C++ runtime, in Wickdown.exe"
            ReadFrom = "the release's own words"
            Holds = @("asks for no notice")
        }
    )
    web = @(
        @{
            Heading = "SDL 3.4.2, the Simple DirectMedia Layer, built into the page"
            ReadFrom = "SDL 3.4.2's source, Emscripten's port"
            Whole = @("{sdl}\LICENSE.txt")
            Holds = @("Sam Lantinga",
                "This notice may not be removed or altered")
        }
        @{
            Heading = "HIDAPI, SDL's code for game controllers, under the BSD-style license, the second of the three it offers: its choice"
            ReadFrom = "SDL 3.4.2's source, Emscripten's port"
            Whole = @("{sdl}\src\hidapi\LICENSE.txt")
            Holds = @("HIDAPI can be used under one of three licenses")
        }
        @{
            Heading = "HIDAPI's BSD-style license"
            ReadFrom = "SDL 3.4.2's source, Emscripten's port"
            Whole = @("{sdl}\src\hidapi\LICENSE-bsd.txt")
            Holds = @("Alan Ott", "POSSIBILITY OF SUCH DAMAGE")
        }
        @{
            Heading = "yuv2rgb, SDL's code for turning YUV pictures into RGB"
            ReadFrom = "SDL 3.4.2's source, Emscripten's port"
            Whole = @("{sdl}\src\video\yuv2rgb\LICENSE")
            Holds = @("Adrien Descamps", "POSSIBILITY OF SUCH DAMAGE")
        }
        @{
            Heading = "stb_image, SDL's code for reading PNG and JPEG pictures, under the MIT license, the first of the two it offers"
            ReadFrom = "SDL 3.4.2's source, Emscripten's port"
            Holds = @("This software is available under 2 licenses",
                "ALTERNATIVE A - MIT License", "Permission is hereby granted",
                "ALTERNATIVE B - Public Domain")
        }
        @{
            Heading = "Khronos's khrplatform.h, which SDL's OpenGL ES and EGL headers share"
            ReadFrom = "SDL 3.4.2's source, Emscripten's port"
            Holds = @("Copyright (c) 2008-2018 The Khronos Group Inc.",
                "Permission is hereby granted",
                "MATERIALS OR THE USE OR OTHER DEALINGS IN THE MATERIALS")
        }
        @{
            Heading = "Khronos's OpenGL ES headers, for SDL's OpenGL ES and WebGL, under the MIT license"
            ReadFrom = "SDL 3.4.2's source, Emscripten's port"
            Whole = @("{third}\notices\MIT-License.txt")
            Holds = @("SPDX-License-Identifier: MIT",
                "Copyright 2013-2020 The Khronos Group Inc.")
        }
        @{
            Heading = "Khronos's EGL headers, and its OpenGL ES platform headers, under the Apache License 2.0"
            ReadFrom = "SDL 3.4.2's source, Emscripten's port"
            Whole = @("{third}\RobotoMono\RobotoMono-LICENSE.txt")
            Holds = @("SPDX-License-Identifier: Apache-2.0",
                "Copyright 2013-2020 The Khronos Group Inc.",
                "Copyright 2007-2020 The Khronos Group Inc.",
                "Copyright 2017-2020 The Khronos Group Inc.",
                "END OF TERMS AND CONDITIONS")
        }
        @{
            Heading = "Code in SDL in the public domain"
            ReadFrom = "the release's own words, from SDL 3.4.2's source"
            Holds = @("public domain")
        }
        @{
            Heading = "SDL_ttf 3.2.2, SDL's library for TrueType fonts"
            ReadFrom = "SDL_ttf 3.2.2's Emscripten port"
            Whole = @("{ports}\sdl3_ttf\SDL_ttf-release-3.2.2\LICENSE.txt")
            Holds = @("Sam Lantinga",
                "This notice may not be removed or altered")
        }
        @{
            Heading = "FreeType 2.14.3, SDL_ttf's font engine, under the FreeType License, the first of the two it offers"
            ReadFrom = "FreeType 2.14.3's Emscripten port"
            Whole = @("{ports}\freetype\freetype-VER-2-14-3\docs\FTL.TXT")
            Holds = @("The FreeType Project LICENSE", "end of FTL.TXT")
        }
        @{
            Heading = "zlib, which FreeType uses to read compressed fonts"
            ReadFrom = "zlib 1.3.2's Emscripten port"
            Whole = @("{ports}\zlib\zlib-1.3.2\LICENSE")
            Holds = @("Jean-loup Gailly", "Mark Adler")
        }
        @{
            Heading = "HarfBuzz 3.2.0, SDL_ttf's text shaping"
            ReadFrom = "HarfBuzz 3.2.0's Emscripten port"
            Whole = @("{ports}\harfbuzz\harfbuzz-3.2.0\COPYING")
            Holds = @("Old MIT", "UPDATES, ENHANCEMENTS, OR MODIFICATIONS")
        }
        @{
            Heading = "SDL3_mixer 3.2.4, SDL's library for sound and music"
            ReadFrom = "SDL3_mixer 3.2.4's source, third_party\SDL3_mixer"
            Whole = @("{third}\SDL3_mixer\LICENSE.txt")
            Holds = @("Sam Lantinga",
                "This notice may not be removed or altered")
        }
        @{
            Heading = "stb_vorbis, SDL3_mixer's reader of Ogg Vorbis, under the MIT license, the first of the two it offers"
            ReadFrom = "SDL3_mixer 3.2.4's source, third_party\SDL3_mixer"
            Holds = @("This software is available under 2 licenses",
                "ALTERNATIVE A - MIT License", "Permission is hereby granted")
        }
        @{
            Heading = "JSON for Modern C++ 3.12.0, by Niels Lohmann"
            ReadFrom = "JSON for Modern C++ 3.12.0's own files, third_party\nlohmann"
            Whole = @("{third}\nlohmann\LICENSE.MIT")
            Holds = @("Copyright (c) 2013-2025 Niels Lohmann",
                "Permission is hereby granted")
        }
        @{
            Heading = "Roboto Mono Light, the typeface, under the Apache License 2.0"
            ReadFrom = "the project's copy, third_party\RobotoMono"
            Whole = @("{third}\RobotoMono\RobotoMono-LICENSE.txt")
            Holds = @("Apache License", "END OF TERMS AND CONDITIONS")
        }
        @{
            Heading = "Roboto Mono SemiBold, the typeface, under the SIL Open Font License 1.1"
            ReadFrom = "the project's copy, third_party\RobotoMono"
            Whole = @("{third}\RobotoMono\RobotoMono-SemiBold-OFL.txt")
            Holds = @("SIL OPEN FONT LICENSE",
                "OTHER DEALINGS IN THE FONT SOFTWARE")
        }
        @{
            Heading = "Emscripten, its JavaScript and its libraries"
            ReadFrom = "Emscripten's own folder, the version that builds the page"
            Whole = @("{emscripten}\LICENSE")
            Holds = @("Emscripten is available under 2 licenses")
        }
        @{
            Heading = "musl, Emscripten's C library"
            ReadFrom = "Emscripten's own folder, the version that builds the page"
            Whole = @("{emscripten}\system\lib\libc\musl\COPYRIGHT")
            Holds = @("musl as a whole is licensed under the following standard MIT license")
        }
        @{
            Heading = "libc++, LLVM's C++ library"
            ReadFrom = "Emscripten's own folder, the version that builds the page"
            Whole = @("{emscripten}\system\lib\libcxx\LICENSE.TXT")
            Holds = @("Apache License", "LLVM Exceptions")
        }
        @{
            Heading = "libc++abi, LLVM's support for C++"
            ReadFrom = "Emscripten's own folder, the version that builds the page"
            Whole = @("{emscripten}\system\lib\libcxxabi\LICENSE.TXT")
            Holds = @("Apache License", "LLVM Exceptions")
        }
        @{
            Heading = "compiler-rt, LLVM's compiler's own library"
            ReadFrom = "Emscripten's own folder, the version that builds the page"
            Whole = @("{emscripten}\system\lib\compiler-rt\LICENSE.TXT")
            Holds = @("Apache License", "LLVM Exceptions")
        }
    )
}
