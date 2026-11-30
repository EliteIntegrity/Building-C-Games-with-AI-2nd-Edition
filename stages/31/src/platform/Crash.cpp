// How the platform writes a crash log for an error the game didn't expect,
// and says where it is at the next start, as Crash.h says. From Part 6's
// review, on Windows, the log's text is made ready whenever the game takes
// notes, while it's well; a fault only writes that text out, with Windows'
// own calls, allocating and locking nothing; an exception nothing caught
// writes it on a path of its own; and the log names the error only by
// fixed words, never by what an exception says. In a browser, nothing does.
#include "Crash.h"
#include <atomic>     // std::atomic, for the text made ready, which a crash
                      // reads, and who is writing the log
#include <cctype>     // std::tolower and std::isalpha, for names and drives
#include <cstddef>    // std::size_t, for places in the error's text
#include <cstdio>     // std::snprintf, for the data's fingerprint
#include <cstdlib>    // std::_Exit, to close at once if all else fails
#include <cstring>    // std::strlen, for the length of the fixed words
#include <exception>  // std::set_terminate, for an exception nothing caught
#include <SDL3/SDL.h>
#include "GameError.h"
#include "ProgramFolder.h"
#include "Saves.h"
#ifdef _WIN32
#include <csignal>    // std::signal, for abort()
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace platform
{

namespace
{

// Whether this word is a path, as Crash.h says: one that starts with a
// drive's letter and a colon, or with a slash or a backslash, after any
// quotes or brackets that open it
bool isPath(const std::string& word, std::size_t from)
{
    if (from >= word.size())
    {
        return false;
    }
    const char first = word[from];
    if (first == '/' || first == '\\')
    {
        return true;
    }
    return word.size() - from >= 2 &&
           std::isalpha(static_cast<unsigned char>(first)) != 0 &&
           word[from + 1] == ':';
}

// This word with the user's name, ignoring case, written as <user>
std::string withoutUser(const std::string& word, const std::string& user)
{
    std::string left;
    for (std::size_t at = 0; at < word.size();)
    {
        bool named = !user.empty() && word.size() - at >= user.size();
        for (std::size_t i = 0; named && i < user.size(); ++i)
        {
            named = std::tolower(static_cast<unsigned char>(word[at + i])) ==
                    std::tolower(static_cast<unsigned char>(user[i]));
        }
        if (named)
        {
            left += "<user>";
            at += user.size();
        }
        else
        {
            left += word[at++];
        }
    }
    return left;
}

// What the error says, on one line, as crashLogText() writes it: with the
// program's folder taken out, any other path written as <a path>, and the
// user's name as <user>, or "unknown" if it says nothing. From Part 6's
// review, the game hands it only fixed words, as GameError.h says
std::string errorLine(const std::string& error, const std::string& folder,
                      const std::string& user)
{
    const std::string text = withoutFolder(error, folder);
    std::string line;
    std::string word;
    const auto endWord = [&]()
    {
        if (word.empty())
        {
            return;
        }
        if (!line.empty())
        {
            line += ' ';
        }
        std::size_t from = 0;
        while (from < word.size() &&
               std::string("\"'`([{<").find(word[from]) != std::string::npos)
        {
            ++from;
        }
        if (isPath(word, from))
        {
            // The quotes, brackets and stops around it are kept
            std::size_t to = word.size();
            while (to > from + 1 &&
                   std::string(")]}>\"'`,.;:!?").find(word[to - 1]) !=
                       std::string::npos)
            {
                --to;
            }
            line += word.substr(0, from) + "<a path>" + word.substr(to);
        }
        else
        {
            line += withoutUser(word, user);
        }
        word.clear();
    };
    for (const char c : text)
    {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
        {
            endWord();
        }
        else
        {
            word += c;
        }
    }
    endWord();
    return line.empty() ? "unknown" : line;
}

// From Part 6's review: the crash log's text, made ready from the notes
// while the game is well: all of it before what the error says, and all of
// it after, so a crash has only to write the error's fixed words between
struct Ready
{
    std::string head;   // from "crash" to "error ", as crashLogText() has it
    std::string tail;   // "\nrecord\n" and the record so far
};

// The part of the log these notes make that comes before the error's words
std::string headOf(const CrashNotes& notes)
{
    char data[17] = {};
    std::snprintf(data, sizeof data, "%016llx",
                  static_cast<unsigned long long>(notes.fingerprint));
    return "crash\nversion " + notes.version + "\ndata " + data + "\nseed " +
           std::to_string(notes.seed) + "\nerror ";
}

// The part of the log these notes make that comes after the error's words
std::string tailOf(const CrashNotes& notes)
{
    return "\nrecord\n" + notes.record;
}

#ifdef _WIN32

// From Part 6's review: the code the game closes with after a crash, as
// abort() does
constexpr UINT CRASH_EXIT = 3;

// From Part 6's review: how long, in milliseconds, a thread that crashes
// while another writes the log gives it to finish, before it closes the
// game itself
constexpr DWORD WAIT_FOR_WRITER = 2000;

// The code Visual C++ raises a C++ exception with, which the runtime's own
// filter hands to std::terminate()
constexpr DWORD CPP_EXCEPTION = 0xE06D7363;

// What a crash needs, found as the watch begins, so writing the log asks
// as little as it can of a program in trouble
struct Watch
{
    std::atomic<const Ready*> ready{nullptr};   // the text made ready last
    std::atomic<bool> crashing{false};          // once a crash has begun
    std::atomic<DWORD> writer{0};      // the thread writing the log
    std::string saves;     // the saves folder, as savesFolder() says
    std::wstring folder;   // the saves folder, as Windows names it
    std::wstring log;      // the crash log's path, as Windows names it
    LPTOP_LEVEL_EXCEPTION_FILTER before = nullptr;   // the runtime's own
    bool watching = false;   // whether watchForCrashes() has been called
};

// The one watch, made before anything can crash
Watch& watch()
{
    static Watch kept;
    return kept;
}

// This text, in UTF-8, as Windows names a file, in UTF-16
std::wstring wide(const std::string& text)
{
    const int length = static_cast<int>(text.size());
    const int size =
        MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0);
    if (size <= 0)
    {
        return L"";
    }
    std::wstring made(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), length, made.data(), size);
    return made;
}

// Closes the game at once, with CRASH_EXIT, running nothing more of its own
[[noreturn]] void closeNow() noexcept
{
    TerminateProcess(GetCurrentProcess(), CRASH_EXIT);
    std::_Exit(static_cast<int>(CRASH_EXIT));
}

// Whether this thread is the one to write the crash log: the first to
// crash is; one that crashes while another writes it gives it as long as
// WAIT_FOR_WRITER first; and the writer crashing again isn't, so it closes
bool firstToCrash() noexcept
{
    Watch& kept = watch();
    const DWORD me = GetCurrentThreadId();
    if (!kept.crashing.exchange(true))
    {
        kept.writer.store(me);
        return true;
    }
    if (kept.writer.load() != me)
    {
        Sleep(WAIT_FOR_WRITER);
    }
    return false;
}

// Writes these bytes into the file, as far as Windows will
void writeAll(HANDLE file, const char* bytes, std::size_t size) noexcept
{
    while (size > 0)
    {
        const DWORD asked =
            size > 0x10000000 ? 0x10000000 : static_cast<DWORD>(size);
        DWORD wrote = 0;
        if (!WriteFile(file, bytes, asked, &wrote, nullptr) || wrote == 0)
        {
            return;
        }
        bytes += wrote;
        size -= wrote;
    }
}

// From Part 6's review: a fault's path, which writes the text made ready
// last into the crash log, with these fixed words as what the error says,
// using Windows' own calls and nothing that allocates or locks, so a fault
// in the middle of either can't stop it
void writeReady(const char* words) noexcept
{
    Watch& kept = watch();
    const Ready* text = kept.ready.load();
    if (!kept.watching || text == nullptr || kept.log.empty())
    {
        return;
    }
    CreateDirectoryW(kept.folder.c_str(), nullptr);
    const HANDLE file =
        CreateFileW(kept.log.c_str(), GENERIC_WRITE, 0, nullptr,
                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        return;
    }
    writeAll(file, text->head.data(), text->head.size());
    writeAll(file, words, std::strlen(words));
    writeAll(file, text->tail.data(), text->tail.size());
    FlushFileBuffers(file);
    CloseHandle(file);
}

// From Part 6's review: an exception's path of its own, in a program that
// can still do what any can: the text made ready last, with these fixed
// words as what the error says, saved whole or not at all, as saveTextIn()
// saves a file
void writeLog(const char* words)
{
    Watch& kept = watch();
    const Ready* text = kept.ready.load();
    if (!kept.watching || text == nullptr || kept.saves.empty())
    {
        return;
    }
    saveTextIn(kept.saves, CRASH_LOG, text->head + words + text->tail);
}

// What a fault with this code is named by, in fixed words
const char* faultWords(DWORD code) noexcept
{
    switch (code)
    {
    case EXCEPTION_ACCESS_VIOLATION:
    case EXCEPTION_IN_PAGE_ERROR:
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
    case EXCEPTION_DATATYPE_MISALIGNMENT:
    case EXCEPTION_GUARD_PAGE:
        return "a fault: the game read or wrote memory that isn't there";
    case EXCEPTION_STACK_OVERFLOW:
        return "a fault: the game ran out of room on its stack";
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_INT_OVERFLOW:
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
    case EXCEPTION_FLT_INVALID_OPERATION:
    case EXCEPTION_FLT_OVERFLOW:
    case EXCEPTION_FLT_UNDERFLOW:
    case EXCEPTION_FLT_INEXACT_RESULT:
    case EXCEPTION_FLT_DENORMAL_OPERAND:
    case EXCEPTION_FLT_STACK_CHECK:
        return "a fault in arithmetic, such as a whole number divided by 0";
    case EXCEPTION_ILLEGAL_INSTRUCTION:
    case EXCEPTION_PRIV_INSTRUCTION:
        return "a fault: the processor was given an instruction it hasn't";
    default:
        return "a fault the game didn't expect";
    }
}

// From Part 6's review: what Windows calls for a fault nothing handled, on
// any thread: it writes the log, as writeReady() does, and closes the game.
// A C++ exception nothing caught goes on to the runtime's own filter,
// which hands it to std::terminate(), and so to onTerminate()
LONG WINAPI onFault(EXCEPTION_POINTERS* fault)
{
    if (fault->ExceptionRecord->ExceptionCode == CPP_EXCEPTION)
    {
        const LPTOP_LEVEL_EXCEPTION_FILTER before = watch().before;
        return before != nullptr ? before(fault) : EXCEPTION_CONTINUE_SEARCH;
    }
    if (firstToCrash())
    {
        writeReady(faultWords(fault->ExceptionRecord->ExceptionCode));
    }
    closeNow();
}

// What abort() calls, from anywhere, as a fault's path does
void onAbort(int)
{
    if (firstToCrash())
    {
        writeReady("the game was aborted");
    }
    closeNow();
}

// What std::terminate() calls, for an exception nothing caught: the log
// names an error the game raised itself by its fixed words, as
// GameError.h says, and any other as an unexpected error, never by its own
void onTerminate()
{
    const char* words = "the game stopped, with no error to name";
    if (const std::exception_ptr thrown = std::current_exception())
    {
        words = UNEXPECTED_ERROR;
        try
        {
            std::rethrow_exception(thrown);
        }
        catch (const GameError& error)
        {
            words = error.what();
        }
        catch (...)
        {
        }
    }
    if (firstToCrash())
    {
        writeLog(words);
    }
    closeNow();
}

#endif

}

std::string crashLogText(const CrashNotes& notes, const std::string& error,
                         const std::string& programFolder,
                         const std::string& userName)
{
    return headOf(notes) + errorLine(error, programFolder, userName) +
           tailOf(notes);
}

void noteForCrash(const CrashNotes& notes)
{
#ifdef _WIN32
    // From Part 6's review, the log's text is made ready now, while the game
    // is well, and takes the place of the last at once, which is let go
    // unless a crash has begun, which may be writing it
    Watch& kept = watch();
    const Ready* made = new Ready{headOf(notes), tailOf(notes)};
    const Ready* was = kept.ready.exchange(made);
    if (!kept.crashing.load())
    {
        delete was;
    }
#else
    static_cast<void>(notes);
#endif
}

void watchForCrashes()
{
#ifdef _WIN32
    // Everything the log needs that may be hard to find in trouble is found
    // now: the saves folder and the log's path, as Windows names them, and
    // the text of a log with nothing in play, until the game's first notes
    Watch& kept = watch();
    kept.saves = savesFolder();
    const char separator =
        kept.saves.find('\\') != std::string::npos ? '\\' : '/';
    kept.folder = wide(kept.saves);
    kept.log = kept.saves.empty()
                   ? L""
                   : wide(kept.saves + separator + CRASH_LOG);
    if (kept.ready.load() == nullptr)
    {
        kept.ready.store(new Ready{headOf(CrashNotes{}),
                                   tailOf(CrashNotes{})});
    }
    kept.watching = true;
    std::set_terminate(onTerminate);
    std::signal(SIGABRT, onAbort);
    kept.before = SetUnhandledExceptionFilter(onFault);
#endif
}

std::string crashLeft()
{
#ifdef __EMSCRIPTEN__
    return "";
#else
    const std::string folder = savesFolder();
    if (folder.empty() || !loadTextIn(folder, CRASH_LOG).has_value())
    {
        return "";
    }

    // Renamed, the log is kept beside the next crash's, and said once; if
    // it can't be, it's said where it is. From Part 6's review, what went
    // wrong names the log from the program's folder, as renameIn() does
    const std::string problem = renameIn(folder, CRASH_LOG, LAST_CRASH);
    if (!problem.empty())
    {
        SDL_Log("%s", problem.c_str());
    }
    const char separator =
        folder.find('\\') != std::string::npos ? '\\' : '/';
    return std::string("The game stopped at an error last time. Its crash "
                       "log is ") +
           SAVES_FOLDER + separator +
           (problem.empty() ? LAST_CRASH : CRASH_LOG) +
           ", which runner crash replays.";
#endif
}

}
