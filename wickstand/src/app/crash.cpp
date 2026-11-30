// The crash log in the saves folder: written out from the text kept ready,
// by the operating system's own file calls, to a file of its own and then
// named crash.txt once whole; told of by the next start; and on Windows,
// faults caught as the game ends.
#include "app/crash.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <exception>
#include <optional>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {

// The crash log kept ready for the program as it now stands.
std::atomic<ReadyLog*> ready{nullptr};

// What the game is doing, such as "a frame", for a crash log to say.
std::atomic<const char*> doing{"the start"};

// Returns the path of a file in a folder, whether or not the folder's name
// ends with a separator.
std::string inFolder(const std::string& folder, const std::string& name) {
    if (!folder.empty() && folder.back() != '/' && folder.back() != '\\') {
        return folder + "/" + name;
    }
    return folder + name;
}

// Returns a folder's name with its slashes leaning forward and none at its
// end.
std::string forward(std::string folder) {
    std::replace(folder.begin(), folder.end(), '\\', '/');
    while (!folder.empty() && folder.back() == '/') {
        folder.pop_back();
    }
    return folder;
}

// Says whether text begins with some words, whatever case their letters
// are in.
bool beginsWith(const std::string& text, const std::string& words) {
    if (text.size() < words.size()) {
        return false;
    }
    for (size_t i = 0; i < words.size(); ++i) {
        const auto a = static_cast<unsigned char>(text[i]);
        const auto b = static_cast<unsigned char>(words[i]);
        if (std::tolower(a) != std::tolower(b)) {
            return false;
        }
    }
    return true;
}

// Says whether a path names anything at all.
bool exists(const std::string& path) {
    return SDL_GetPathInfo(path.c_str(), nullptr);
}

#ifdef _WIN32
// The one guard on writing a crash log: the thread writing one, or 0.
std::atomic<DWORD> writer{0};

// The file a crash log is written to, and the name it's given once whole,
// made while the game is well.
std::wstring staged;
std::wstring named;

// Where the game's program and SDL3.dll lie in memory, as the start found
// them, so that a fault can say which it came in without asking Windows.
uintptr_t programAt = 0;
uintptr_t programEnd = 0;
uintptr_t sdlAt = 0;
uintptr_t sdlEnd = 0;

// Returns a path in the wide letters Windows' own calls take.
std::wstring wide(const std::string& path) {
    const int size = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1,
                                         nullptr, 0);
    std::wstring out(size > 0 ? static_cast<size_t>(size) : 1u, L'\0');
    if (size > 0) {
        MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, out.data(), size);
    }
    out.resize(out.size() - 1);
    return out;
}

// Notes where a module lies in memory, from its own header.
void noteModule(HMODULE module, uintptr_t& at, uintptr_t& end) {
    at = reinterpret_cast<uintptr_t>(module);
    end = at;
    if (!module) {
        return;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(
        reinterpret_cast<const char*>(module) + dos->e_lfanew);
    end = at + nt->OptionalHeader.SizeOfImage;
}

// Takes the one guard on writing a crash log: 1 if this thread took it, 0
// if it holds it already, and -1 if another thread does.
int takeGuard() noexcept {
    const DWORD me = GetCurrentThreadId();
    DWORD none = 0;
    if (writer.compare_exchange_strong(none, me)) {
        return 1;
    }
    return none == me ? 0 : -1;
}

// Gives the guard back, once an error the game caught has written its log.
void giveGuardBack() noexcept { writer.store(0); }

// Writes a crash log's pieces out to the file of its own, and once it's
// whole, gives it its name, which it never takes from another. Returns
// whether it's whole.
bool writeOut(const LogPiece* pieces, size_t count) noexcept {
    if (staged.empty()) {
        return false;
    }
    HANDLE file = CreateFileW(staged.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    bool whole = true;
    for (size_t i = 0; i < count && whole; ++i) {
        const char* at = pieces[i].text;
        size_t left = pieces[i].size;
        while (whole && left > 0) {
            const auto chunk = static_cast<DWORD>(std::min<size_t>(
                left, 1u << 20));
            DWORD wrote = 0;
            whole = WriteFile(file, at, chunk, &wrote, nullptr) && wrote > 0;
            at += wrote;
            left -= wrote;
        }
    }
    whole = FlushFileBuffers(file) && whole;
    CloseHandle(file);
    if (!whole) {
        DeleteFileW(staged.c_str());
        return false;
    }
    MoveFileExW(staged.c_str(), named.c_str(), MOVEFILE_WRITE_THROUGH);
    return true;
}

// Renames a file, but never in place of another.
bool renameFresh(const std::string& from, const std::string& to) {
    return MoveFileExW(wide(from).c_str(), wide(to).c_str(),
                       MOVEFILE_WRITE_THROUGH) != 0;
}
#else
// The one guard on writing a crash log, where there's no fault to share it.
std::atomic<bool> guarded{false};

// The file a crash log is written to, and the name it's given once whole.
std::string staged;
std::string named;
std::string folderOfLogs;

// Takes the one guard on writing a crash log: 1 if it was free, else 0.
int takeGuard() noexcept {
    bool none = false;
    return guarded.compare_exchange_strong(none, true) ? 1 : 0;
}

// Gives the guard back, once an error has written its log.
void giveGuardBack() noexcept { guarded.store(false); }

// Writes a crash log's pieces out to the file of its own, and once it's
// whole, gives it its name, unless another has it.
bool writeOut(const LogPiece* pieces, size_t count) noexcept {
    std::FILE* file = staged.empty() ? nullptr
                                     : std::fopen(staged.c_str(), "wb");
    if (!file) {
        return false;
    }
    bool whole = true;
    for (size_t i = 0; i < count; ++i) {
        whole = whole && std::fwrite(pieces[i].text, 1, pieces[i].size,
                                     file) == pieces[i].size;
    }
    whole = std::fclose(file) == 0 && whole;
    if (!whole) {
        std::remove(staged.c_str());
        return false;
    }
    if (!SDL_GetPathInfo(named.c_str(), nullptr)) {
        std::rename(staged.c_str(), named.c_str());
    }
    try {
        keepFolder(folderOfLogs, browserStore());
    } catch (...) {
        // The log is whole in the folder, if not yet in the store.
    }
    return true;
}

// Renames a file, but never in place of another.
bool renameFresh(const std::string& from, const std::string& to) {
    return !exists(to) && SDL_RenamePath(from.c_str(), to.c_str());
}
#endif

// Writes the crash log out, from the text kept ready, for an error.
bool writeLog(const char* error, const char* detail) noexcept {
    ReadyLog* log = ready.load();
    if (!log) {
        return false;
    }
    LogPiece pieces[kLogPieces];
    const size_t count = log->handOut(doing.load(), error, detail, pieces);
    return count > 0 && writeOut(pieces, count);
}

// Renames a crash log beside the others under the first free name, or
// when all are taken, the oldest's, which goes to make room. Returns the
// name it has now, or nothing if it couldn't be renamed.
std::optional<std::string> keepBeside(const std::string& folder,
                                      const std::string& path) {
    const auto nameOf = [](int number) {
        return "crash-" + std::to_string(number) + ".txt";
    };
    for (int number = 1; number <= kMostCrashLogs; ++number) {
        const std::string to = inFolder(folder, nameOf(number));
        if (!exists(to) && renameFresh(path, to)) {
            return nameOf(number);
        }
    }
    int oldest = 0;
    SDL_Time oldestTime = 0;
    for (int number = 1; number <= kMostCrashLogs; ++number) {
        SDL_PathInfo info{};
        const std::string at = inFolder(folder, nameOf(number));
        if (SDL_GetPathInfo(at.c_str(), &info) &&
            (oldest == 0 || info.modify_time < oldestTime)) {
            oldest = number;
            oldestTime = info.modify_time;
        }
    }
    const std::string to = inFolder(folder, nameOf(oldest));
    if (oldest > 0 && SDL_RemovePath(to.c_str()) && renameFresh(path, to)) {
        return nameOf(oldest);
    }
    return std::nullopt;
}

#ifdef _WIN32
// Writes a number into text as hexadecimal, such as 0x1a2b, and returns
// where the text goes on, with nothing allocated.
char* hexInto(char* at, unsigned long long number) {
    char digits[16];
    int count = 0;
    do {
        digits[count++] = "0123456789abcdef"[number % 16];
        number /= 16;
    } while (number > 0);
    *at++ = '0';
    *at++ = 'x';
    while (count > 0) {
        *at++ = digits[--count];
    }
    return at;
}

// Copies words into text, and returns where the text goes on.
char* wordsInto(char* at, const char* words) {
    while (*words) {
        *at++ = *words++;
    }
    return at;
}

// Writes out the crash log for a fault, once, and ends the game at once,
// as Windows would, but with no dialog. A fault on the thread writing ends
// it at once, and one on another waits for the writing to end it.
[[noreturn]] void endOnFault(const char* error, const char* detail,
                             UINT code) noexcept {
    const int guard = takeGuard();
    if (guard < 0) {
        for (;;) {
            Sleep(INFINITE);
        }
    }
    if (guard > 0) {
        writeLog(error, detail);
    }
    TerminateProcess(GetCurrentProcess(), code);
    for (;;) {
        Sleep(INFINITE);
    }
}

// Writes out a crash log for a structured exception that nothing handled,
// naming its code and how far into the game's program or SDL3.dll it
// came, in numbers, and ends the game.
LONG WINAPI onUnhandled(EXCEPTION_POINTERS* fault) {
    const DWORD code = fault->ExceptionRecord->ExceptionCode;
    const auto at = reinterpret_cast<uintptr_t>(
        fault->ExceptionRecord->ExceptionAddress);
    char detail[128];
    char* end = wordsInto(detail, ", code ");
    end = hexInto(end, code);
    if (at >= programAt && at < programEnd) {
        end = wordsInto(end, ", ");
        end = hexInto(end, at - programAt);
        end = wordsInto(end, " into the game's program");
    } else if (at >= sdlAt && at < sdlEnd) {
        end = wordsInto(end, ", ");
        end = hexInto(end, at - sdlAt);
        end = wordsInto(end, " into SDL3.dll");
    } else {
        end = wordsInto(end, ", outside the game's program and SDL3.dll");
    }
    *end = '\0';
    endOnFault(kFaultError, detail, code);
}

// Writes out a crash log when std::terminate ends the game, and ends it.
[[noreturn]] void onTerminate() { endOnFault(kTerminateError, "", 3); }
#endif

} // namespace

// Begins the crash log afresh for a new start of the program.
ReadyLog& crashLogFor(const std::string& folder) {
    doing.store("the start");
    ReadyLog* fresh = new ReadyLog;
    // The last start's log goes, as no error can be writing it now.
    delete ready.exchange(fresh);
#ifdef _WIN32
    const std::string own = std::to_string(GetCurrentProcessId());
    staged = folder.empty() ? L""
                            : wide(inFolder(folder, "crash-" + own + ".part"));
    named = folder.empty() ? L"" : wide(inFolder(folder, kCrashFile));
    noteModule(GetModuleHandleW(nullptr), programAt, programEnd);
    noteModule(GetModuleHandleW(L"SDL3.dll"), sdlAt, sdlEnd);
#else
    const std::string own = std::to_string(SDL_GetCurrentThreadID());
    staged = folder.empty() ? ""
                            : inFolder(folder, "crash-" + own + ".part");
    named = folder.empty() ? "" : inFolder(folder, kCrashFile);
    folderOfLogs = folder;
#endif
    return *fresh;
}

// Notes what the game is doing, for a crash log to say.
void crashDuring(const char* what) { doing.store(what); }

// Writes the crash log out for an error the game caught.
bool leaveCrashLog(const char* error) noexcept {
    if (takeGuard() <= 0) {
        return false;
    }
    const bool left = writeLog(error, "");
    giveGuardBack();
    return left;
}

// Renames the crash logs the last sessions left under names of their own.
std::string crashToTell(const std::string& folder, Store* store) {
    if (folder.empty()) {
        return {};
    }
    std::string told;
    const std::string path = inFolder(folder, kCrashFile);
    SDL_PathInfo info{};
    if (SDL_GetPathInfo(path.c_str(), &info) &&
        info.type == SDL_PATHTYPE_FILE) {
        told = keepBeside(folder, path).value_or(kCrashFile);
    }
    // Logs left whole under a name of their own, as when crash.txt was
    // taken, are kept beside the others too. One cut short is left be.
    int count = 0;
    char** parts = SDL_GlobDirectory(folder.c_str(), "crash-*.part", 0,
                                     &count);
    for (int i = 0; parts && i < count; ++i) {
        const std::string part = inFolder(folder, parts[i]);
        size_t size = 0;
        char* text = static_cast<char*>(SDL_LoadFile(part.c_str(), &size));
        const bool whole =
            text && crashLogWhole(std::string_view(text, size));
        SDL_free(text);
        if (whole) {
            const std::optional<std::string> kept = keepBeside(folder, part);
            if (kept && told.empty()) {
                told = *kept;
            }
        }
    }
    SDL_free(parts);
    if (!told.empty()) {
        keepFolder(folder, store);
    }
    return told;
}

// Returns how the title names a folder.
std::string folderShown(const std::string& folder,
                        const std::string& appData) {
    std::string shown = forward(folder) + "/";
    const std::string root = forward(appData);
    if (!root.empty() && beginsWith(shown, root + "/")) {
        shown = "%APPDATA%" + shown.substr(root.size());
    }
    return shown;
}

// Returns the folder that %APPDATA% names.
std::string appDataFolder() {
    const char* folder = SDL_getenv("APPDATA");
    return folder ? folder : "";
}

// Has a crash log written out when a fault that no code can catch ends the
// game.
void catchFaults() {
#ifdef _WIN32
    SetUnhandledExceptionFilter(&onUnhandled);
    std::set_terminate(&onTerminate);
#endif
}
