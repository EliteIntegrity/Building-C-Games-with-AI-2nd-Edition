// How saves are asked for and written, as Saves.h says from Chapter 30: on
// Windows by a thread of the platform's own, off the game's thread, one at
// a time in the order they were asked for, the newest of each file
// winning; and in a browser, as each is asked for.
#include "Saves.h"
#include <cctype>    // std::tolower, for a file's name on Windows
#include <deque>     // std::deque, for the saves waiting, in order
#include <filesystem>  // std::filesystem, for a file's one spelling
#include <map>       // std::map, for what became of each save
#include <mutex>     // std::mutex, which the game's and the writer's share
#include <utility>   // std::move and std::pair, for a save and its file
#include <SDL3/SDL.h>
#include "Browser.h"
#ifndef __EMSCRIPTEN__
#include <condition_variable>  // std::condition_variable, to wake the writer
#include <thread>    // std::thread, the writer
#endif

namespace platform
{

namespace
{

// A file a save is written to: its folder, as it was asked for, and its
// name
using File = std::pair<std::string, std::string>;

// From Part 6's review: the one spelling of the file a save is written to,
// which two saves of the same file share however their folders are
// spelled, as "saves", "saves/" or "saves/.", with either separator, and on
// Windows, whose names ignore case, in any case
std::string keyOf(const File& file)
{
    // The names are UTF-8, as std::filesystem reads a u8string
    const auto named = [](const std::string& text)
    {
        return std::filesystem::path(std::u8string(text.begin(), text.end()));
    };
    const std::u8string spelled = (named(file.first) / named(file.second))
                                      .lexically_normal()
                                      .generic_u8string();
    std::string key(spelled.begin(), spelled.end());
#ifdef _WIN32
    for (char& c : key)
    {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
#endif
    return key;
}

// A save asked for, and not yet written
struct Asked
{
    SaveNumber number = 0;
    File file;
    std::string key;       // from Part 6's review: its file, as keyOf() has it
    std::string text;
    std::string said;      // the line for SDL's log once it's Kept, or ""
    bool inSaves = false;  // asked with saveSoon(), so saveText() writes it
};

// What became of a save that isn't Waiting, and what went wrong with it,
// if it Failed
struct Became
{
    SaveState state = SaveState::Waiting;
    std::string problem;
};

// Writes this save as saveTextIn() writes one, or one in the saves folder
// as saveText() does, which in a browser keeps it in the page's storage,
// and says its line in SDL's log if it's kept. Returns "" if it was kept,
// or what went wrong
std::string write(const Asked& asked)
{
    const std::string problem =
        asked.inSaves
            ? saveText(asked.file.second, asked.text)
            : saveTextIn(asked.file.first, asked.file.second, asked.text);
    if (problem.empty() && !asked.said.empty())
    {
        SDL_Log("%s", asked.said.c_str());
    }
    return problem;
}

// Every save asked for, in the program's whole run: those waiting, in the
// order they were asked for, and what became of the others. On Windows a
// thread of its own writes them, which starts with the first save asked
// for, and which it stops, once every save is written, as the program ends
class Queue
{
public:
    Queue() = default;

    // Lets go of any saves held, waits for every one to be written, and
    // stops the writer, as the program ends
    ~Queue();

    // There's one, which the writer points to
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    // Asks for this save, numbering it, and returns its number at once,
    // any waiting save of the same file being Replaced by it
    SaveNumber ask(Asked asked);

    // Numbers this save, which fails at once, as this says, without
    // waiting, and returns its number
    SaveNumber failNow(const Asked& asked, const std::string& problem);

    // What became of the save with this number
    Became became(SaveNumber number);

    // What went wrong with the newest save of this file that has finished,
    // if it Failed, or ""
    std::string failed(const File& file);

    // Holds every save asked for from now on, or lets them go
    void hold(bool held);

    // Lets go of any saves held, and waits until none is waiting
    void finish();

private:
    // Notes what became of a save written, which the lock is held for
    void finished(const Asked& asked, const std::string& problem);

    // Writes the waiting saves, one at a time, in their order, until they
    // run out, or they're held: in a browser, as they're asked for
    void writeNow();

#ifndef __EMSCRIPTEN__
    // The writer: writes each save waiting, as it comes, until it stops
    void writeAll();
#endif

    std::mutex lock_;   // held to read or change anything below
    std::deque<Asked> waiting_;   // in the order they were asked for
    std::map<SaveNumber, Became> became_;   // those no longer waiting
    std::map<std::string, SaveNumber> newest_;   // each file's newest
                                                 // finished, by keyOf()
    SaveNumber last_ = 0;     // the number of the last save asked for
    bool held_ = false;       // whether the saves asked for wait
#ifndef __EMSCRIPTEN__
    std::condition_variable changed_;   // woken whenever any of it changes
    bool writing_ = false;    // whether one is being written now
    bool stopping_ = false;   // whether the writer is to stop
    std::thread writer_;      // started with the first save asked for
#endif
};

Queue::~Queue()
{
#ifndef __EMSCRIPTEN__
    finish();
    if (writer_.joinable())
    {
        {
            const std::lock_guard<std::mutex> locked(lock_);
            stopping_ = true;
        }
        changed_.notify_all();
        writer_.join();
    }
#endif
}

SaveNumber Queue::ask(Asked asked)
{
    asked.key = keyOf(asked.file);
    std::unique_lock<std::mutex> locked(lock_);
    asked.number = ++last_;

    // The newest save of a file wins over any still waiting, which is never
    // written; one being written isn't waiting, and finishes. From Part 6's
    // review, the same file is the same however its folder is spelled
    for (auto at = waiting_.begin(); at != waiting_.end();)
    {
        if (at->key == asked.key)
        {
            became_[at->number] = Became{SaveState::Replaced, ""};
            at = waiting_.erase(at);
        }
        else
        {
            ++at;
        }
    }
    const SaveNumber number = asked.number;
    waiting_.push_back(std::move(asked));
#ifdef __EMSCRIPTEN__
    // The page's storage answers at once, so nothing waits but held saves
    writeNow();
#else
    if (!writer_.joinable())
    {
        writer_ = std::thread([this] { writeAll(); });
    }
    locked.unlock();
    changed_.notify_all();
#endif
    return number;
}

SaveNumber Queue::failNow(const Asked& asked, const std::string& problem)
{
    Asked failing = asked;
    failing.key = keyOf(failing.file);
    const std::lock_guard<std::mutex> locked(lock_);
    failing.number = ++last_;
    finished(failing, problem);
    return failing.number;
}

Became Queue::became(SaveNumber number)
{
    const std::lock_guard<std::mutex> locked(lock_);
    const auto found = became_.find(number);
    return found == became_.end() ? Became{} : found->second;
}

std::string Queue::failed(const File& file)
{
    const std::string key = keyOf(file);
    const std::lock_guard<std::mutex> locked(lock_);
    const auto newest = newest_.find(key);
    if (newest == newest_.end())
    {
        return "";
    }
    const auto became = became_.find(newest->second);
    return became != became_.end() && became->second.state == SaveState::Failed
               ? became->second.problem
               : "";
}

void Queue::hold(bool held)
{
    {
        const std::lock_guard<std::mutex> locked(lock_);
        held_ = held;
#ifdef __EMSCRIPTEN__
        writeNow();
#endif
    }
#ifndef __EMSCRIPTEN__
    changed_.notify_all();
#endif
}

void Queue::finish()
{
    std::unique_lock<std::mutex> locked(lock_);
    held_ = false;
#ifdef __EMSCRIPTEN__
    writeNow();
#else
    changed_.notify_all();
    changed_.wait(locked, [this] { return waiting_.empty() && !writing_; });
#endif
}

void Queue::finished(const Asked& asked, const std::string& problem)
{
    became_[asked.number] =
        problem.empty() ? Became{SaveState::Kept, ""}
                        : Became{SaveState::Failed, problem};
    newest_[asked.key] = asked.number;
}

void Queue::writeNow()
{
    while (!held_ && !waiting_.empty())
    {
        const Asked asked = std::move(waiting_.front());
        waiting_.pop_front();
        finished(asked, write(asked));
    }
}

#ifndef __EMSCRIPTEN__

void Queue::writeAll()
{
    std::unique_lock<std::mutex> locked(lock_);
    while (true)
    {
        changed_.wait(locked, [this]
                      { return stopping_ || (!held_ && !waiting_.empty()); });
        if (held_ || waiting_.empty())
        {
            return;   // stopping, with nothing left to write
        }

        // The lock is let go while the save is written, so the game can ask
        // for more, and follow what has become of the others, meanwhile
        const Asked asked = std::move(waiting_.front());
        waiting_.pop_front();
        writing_ = true;
        locked.unlock();
        const std::string problem = write(asked);
        locked.lock();
        finished(asked, problem);
        writing_ = false;
        changed_.notify_all();
    }
}

#endif

// The one queue, made with the first save asked for, and ended as the
// program ends
Queue& queue()
{
    static Queue saves;
    return saves;
}

}

SaveNumber saveSoonIn(const std::string& folder, const std::string& name,
                      const std::string& text, const std::string& said)
{
    Asked asked;
    asked.file = File(folder, name);
    asked.text = text;
    asked.said = said;
    return queue().ask(std::move(asked));
}

SaveNumber saveSoon(const std::string& name, const std::string& text,
                    const std::string& said)
{
    Asked asked;
    asked.file = File(savesFolder(), name);
    asked.text = text;
    asked.said = said;
    asked.inSaves = true;

    // One that isn't kept where the game runs Fails at once, as saveText()
    // says, without writing anything, held or not
    if (!keeps(name, inBrowser()))
    {
        return queue().failNow(asked, saveText(name, text));
    }
    return queue().ask(std::move(asked));
}

SaveState saveState(SaveNumber number)
{
    return queue().became(number).state;
}

std::string saveProblem(SaveNumber number)
{
    return queue().became(number).problem;
}

std::string failedSave(const std::string& name)
{
    return queue().failed(File(savesFolder(), name));
}

void holdSaves(bool held)
{
    queue().hold(held);
}

void finishSaves()
{
    queue().finish();
}

}
