# The book's own tests' program, from Chapter 31 in a file of its own,
# which tests/CMakeLists.txt includes, so each keeps to 500 lines.
# Included, it's read as if it were there, in tests/.

# The book's own Chapter 6, 7, 8, 11, 12, 14, 16, 20, 23, 24, 25 and 26
# tests, from its repository, as a second check on the game. Our contract was
# written apart from the book's, so the copies in book/ are changed only
# where the two name things differently or chose different conventions.
# They use the helpers in contracts/, and book/ has the ones of the book's
# they lack, and from Chapter 16, the ones that put the book's front of a
# run, of the sound, from Chapter 23 of the title and the card table, and
# from Chapter 25 of the dev screen, into our words. From Chapter 16, they
# read the expedition log from the run's end screen, so they link the
# screen part, and from Chapter 20, they ask the sound part's moods, so they
# link the sound part. From Chapter 23, they draw the title and the card
# table, and from Chapter 25 the dev screen, on the recording canvas, with
# the recording sound, as ours do. From Chapter 26, they play runs with the
# bot, so they link the bot part. Nothing plays, but SDL3.dll goes next to
# them too, as it does next to tests.exe
add_executable(book_tests
    contracts/TestMain.cpp
    contracts/TestHelpers.h
    contracts/TestHelpers.cpp
    contracts/EventCheck.cpp
    contracts/PartCheck.h
    contracts/PartCheck.cpp
    contracts/DataHelpers.h
    contracts/DataHelpers.cpp
    contracts/RecordingCanvas.h
    contracts/RecordingCanvas.cpp
    contracts/RecordingWrap.cpp
    contracts/CallText.cpp
    contracts/RecordingSound.h
    contracts/RecordingSound.cpp
    book/TestHelpers.h
    book/TestHelpers.cpp
    book/SoundHelpers.h
    book/SoundHelpers.cpp
    book/ScreenHelpers.h
    book/ScreenHelpers.cpp
    book/Chapter06Tests.cpp
    book/Chapter07Tests.cpp
    book/Chapter08Tests.cpp
    book/Chapter11Tests.cpp
    book/Chapter11DataTests.cpp
    book/Chapter12Tests.cpp
    book/Chapter12DataTests.cpp
    book/Chapter12UndoTests.cpp
    book/Chapter14Tests.cpp
    book/Chapter16DataTests.cpp
    book/Chapter16MapTests.cpp
    book/Chapter16PlaceTests.cpp
    book/Chapter16RunTests.cpp
    book/Chapter20SoundTests.cpp
    book/Chapter23Tests.cpp
    book/Chapter24Tests.cpp
    book/Chapter25Tests.cpp
    book/Chapter26Tests.cpp)
target_link_libraries(book_tests PRIVATE
    rules content bot screen sound doctest)
add_dependencies(book_tests runtime_dlls)
add_test(NAME book_tests COMMAND book_tests)

# The book's golden record, which its Chapter 7 test makes the first time it
# runs, and replays every time after. It's kept in book/records, apart from
# ours. Its starting catalog and deck come from the real data files, as ours
# do
target_compile_definitions(book_tests PRIVATE
    RECORDS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/book/records"
    DATA_DIR="${PROJECT_SOURCE_DIR}/data")
