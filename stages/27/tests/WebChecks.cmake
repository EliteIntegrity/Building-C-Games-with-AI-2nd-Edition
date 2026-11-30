# The tests' settings and checks in the browser's build, from Chapter 24,
# which from Part 4's review are a file of their own, included by the tests'
# CMakeLists.txt, which grew past 500 lines. Nothing here is read by a
# Windows build.
#
# From Chapter 24, the browser's build, as docs/WEB.md says. The two test
# programs, the real canvas's harness and the runner are each a program for
# Node, a .js file and a .wasm file at the top of the build folder, which
# reads and writes the computer's own files, as on Windows, and ends with
# the code its main returns, so a failure fails what ran it. Their memory
# grows as they need, and their stack is a megabyte, as on Windows. The
# tests catch what doctest throws, as Visual C++'s do, with Emscripten's own
# exceptions, which its cache has every library built for, where
# WebAssembly's would need ports it hasn't. CTest runs the three test
# programs in Node, from Chapter 25 all three, as docs/SAME.md says, by the
# emulator the toolchain names, and the runner check, through a launcher
# beside the runner. It runs the measuring script on the page, as the check
# named download, from Chapter 25 the no-decoder check on the page's code,
# and makes the pictures' copies again, as the check named web_pictures,
# which must be the copies in assets/web/pictures, byte for byte
if(EMSCRIPTEN)
    foreach(program tests book_tests canvas_tests runner)
        target_link_options(${program} PRIVATE
            -sENVIRONMENT=node -sNODERAWFS=1 -sEXIT_RUNTIME=1
            -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576)
    endforeach()

    # From Chapter 25, the programs that reach the assets, through the
    # drawing layer, the sound or the platform, are given Windows' side of
    # them, since Node has no page, as "The Pictures in Node" in
    # docs/SAME.md says: every asset is ready, and a picture is read from
    # its PNG. The runner reaches none
    foreach(program tests book_tests canvas_tests)
        target_compile_options(${program} PRIVATE -fexceptions)
        target_link_options(${program} PRIVATE -fexceptions)
        target_link_libraries(${program} PRIVATE platform_file_assets)
    endforeach()

    # The runner's launcher, which runs it in Node with what it's given
    list(JOIN CMAKE_CROSSCOMPILING_EMULATOR "\" \"" node)
    if(CMAKE_HOST_WIN32)
        set(launcher "@\"${node}\" \"%~dp0runner.js\" %*\r\n")
    else()
        set(launcher "#!/bin/sh\nexec \"${node}\" ")
        string(APPEND launcher "\"$(dirname \"$0\")/runner.js\" \"$@\"\n")
    endif()
    file(GENERATE OUTPUT "${runner_program}" CONTENT "${launcher}"
        FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)

    add_test(NAME download
        COMMAND "${CMAKE_COMMAND}" "-DPAGE=${CMAKE_BINARY_DIR}/Wickdown"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckDownload.cmake")

    # From Part 4's review, that the page carries the font's licenses, in
    # later/licenses, as docs/WEB.md says, and lists none of them to fetch
    add_test(NAME page_licenses
        COMMAND "${CMAKE_COMMAND}" "-DPAGE=${CMAKE_BINARY_DIR}/Wickdown"
            "-DFONT=${PROJECT_SOURCE_DIR}/third_party/RobotoMono"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckPageLicenses.cmake")

    # From Chapter 25, that the page's own code carries no reader of a
    # picture's file, SDL_LoadPNG() or SDL_LoadBMP(), as docs/SAME.md says
    add_test(NAME no_decoder
        COMMAND "${CMAKE_COMMAND}"
            "-DWASM=${CMAKE_BINARY_DIR}/Wickdown/Wickdown.wasm"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckNoDecoder.cmake")

    # From Part 4's review, the no-decoder check's control: it must find
    # both readers in the tests' .wasm, which is given Windows' side of the
    # assets, so a change of the words it looks for can't pass unseen
    add_test(NAME no_decoder_seen
        COMMAND "${CMAKE_COMMAND}"
            "-DCHECK=${CMAKE_CURRENT_SOURCE_DIR}/CheckNoDecoder.cmake"
            "-DWASM=${CMAKE_BINARY_DIR}/tests.wasm"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckDecoderSeen.cmake")

    # The pictures' script needs Python with Pillow, which the check looks
    # for, and says so if it can't find
    find_program(WICKDOWN_PYTHON NAMES python python3
        DOC "The Python, with Pillow, that makes the pictures' copies")
    add_test(NAME web_pictures
        COMMAND "${CMAKE_COMMAND}" "-DPYTHON=${WICKDOWN_PYTHON}"
            "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/web_pictures"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckWebPictures.cmake")
endif()
