# The browser's page, from Chapter 24, as docs/WEB.md says: where the game
# finds its files in the page's own, and wickdown_page(), which makes the
# game the page. Only the browser's build includes this.
#
# The page's folder is out/build/web/Wickdown, everything a web server
# sends and nothing else: index.html, made from Page.html; the program,
# Wickdown.js and Wickdown.wasm; and the files the game opens, as
# MakePage.cmake copies them there, each build: what the title needs, the
# data, the font and the title's picture, at the top, and in its folder
# named later, what comes as it's needed, the other pictures' copies, the
# sounds and the music. In the page's own files, which the program sees,
# its data is in /wickdown/data, its font in /wickdown/font and its assets
# in /wickdown/assets, its pictures in /wickdown/assets/pictures, where the
# page puts each file as it arrives, by the name it has on Windows.

# Makes this program, the game, the page: its files are found where the page
# puts them, it runs in a browser, and the page's folder is made around it,
# as above, each time it's built
function(wickdown_page program)
    # The folders the game reads its files from in the page's own files, which
    # the game's CMakeLists.txt names as DATA_DIR, FONT_DIR, PICTURES_DIR and
    # ASSETS_DIR on Windows
    set(WEB_FILES "/wickdown")
    set(WEB_DATA_DIR "${WEB_FILES}/data")
    set(WEB_FONT_DIR "${WEB_FILES}/font")
    set(WEB_ASSETS_DIR "${WEB_FILES}/assets")
    set(WEB_PICTURES_DIR "${WEB_ASSETS_DIR}/pictures")

    # The pictures the title draws, by their names in screen::PICTURES, which
    # come before the title shows: its painting, screen::TITLE_PICTURE. Every
    # other picture comes later
    set(WEB_TITLE_PICTURES "title")

    # The music the page fetches as soon as the title has shown, before it's
    # asked for, since the first click, which starts the sound, needs it: the
    # title's, in the assets folder. Every other file is fetched as the game
    # asks for it
    set(WEB_SOON "music/title")

    set(page "${CMAKE_BINARY_DIR}/Wickdown")

    # From Chapter 25, the page alone is given the browser's side of the
    # assets, which reads no picture's file itself, as docs/SAME.md says
    target_link_libraries(${program} PRIVATE platform_page_assets)
    target_compile_definitions(${program} PRIVATE
        DATA_DIR="${WEB_DATA_DIR}"
        FONT_DIR="${WEB_FONT_DIR}"
        PICTURES_DIR="${WEB_PICTURES_DIR}"
        ASSETS_DIR="${WEB_ASSETS_DIR}")

    # The program is Wickdown.js and Wickdown.wasm, in the page's folder,
    # which index.html loads. Its memory grows as it needs, its stack is a
    # megabyte, as on Windows, and the page's script may write the files it
    # fetches into the program's own and hold it back until the title's are
    # there
    set_target_properties(${program} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${page}"
        SUFFIX ".js")
    target_link_options(${program} PRIVATE
        -sENVIRONMENT=web
        -sALLOW_MEMORY_GROWTH=1
        -sSTACK_SIZE=1048576
        "-sEXPORTED_RUNTIME_METHODS=FS,addRunDependency,removeRunDependency")

    # The page's folder, made around the program once it's linked, and again
    # at every build, so a change to any file it copies shows
    set(here "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    add_custom_target(${program}_page ALL
        COMMAND "${CMAKE_COMMAND}"
            "-DPAGE=${page}"
            "-DPROGRAM=${program}"
            "-DHTML=${here}/Page.html"
            "-DSCRIPT=${here}/Page.js"
            "-DDATA=${PROJECT_SOURCE_DIR}/data"
            "-DFONT=${PROJECT_SOURCE_DIR}/third_party/RobotoMono"
            "-DASSETS=${PROJECT_SOURCE_DIR}/assets"
            "-DCOPIES=${PROJECT_SOURCE_DIR}/assets/web/pictures"
            "-DFILES=${WEB_FILES}"
            "-DTITLE_PICTURES=${WEB_TITLE_PICTURES}"
            "-DSOON=${WEB_SOON}"
            -P "${here}/MakePage.cmake"
        COMMENT "Making the page in ${page}"
        VERBATIM)
    add_dependencies(${program}_page ${program})
endfunction()
