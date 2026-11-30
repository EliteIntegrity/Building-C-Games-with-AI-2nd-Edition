// A crash log's text, made ready from a run's record after each finished
// call, and handed out in pieces for an error to write, and the record
// read back from it, only once it's whole.
#include "flow/crash.h"

#include <algorithm>
#include <cstring>

namespace {

// The words between a crash log's own lines and its record.
constexpr char kRecordNote[] =
    "\n\nThe run's record, to its last finished call, which the replay\n"
    "tool replays as it does any record, as in: replay crash-1.txt\n\n";

// The line a crash log's record begins with, as every record's does.
constexpr std::string_view kRecordHeading = "wickstand record";

// The line that ends a whole crash log, with its line end.
constexpr char kWholeLine[] = "the crash log is whole\n";
static_assert(std::string_view(kWholeLine).starts_with(kCrashWhole));

// Copies text into a line of fixed room, cut to fit, and returns its size.
template <size_t Room>
size_t copied(std::string_view text, char (&line)[Room]) {
    const size_t size = std::min(text.size(), Room);
    std::memcpy(line, text.data(), size);
    return size;
}

// Returns a record's text with no call: its heading, version and seed.
std::string headingOf(const Record& record) {
    return writeRecord(Record{record.version, record.seed, {}});
}

// Returns the line a call takes in a record's text, with its line end.
std::string lineOf(const Record& record, const Call& call) {
    return writeRecord(Record{record.version, record.seed, {call}})
        .substr(headingOf(record).size());
}

// Returns how many steps a call holds.
int64_t stepsOf(const Call& call) {
    return call.kind == CallKind::Step ? call.count : 0;
}

// Returns the number written on a line of text that begins with a word,
// such as "steps 18001", or nothing if there's no such line.
std::optional<std::string_view> lineAfter(std::string_view text,
                                          std::string_view word) {
    const std::string key = "\n" + std::string(word) + " ";
    const size_t at = text.find(key);
    if (at == std::string_view::npos) {
        return std::nullopt;
    }
    const size_t from = at + key.size();
    return text.substr(from, text.find('\n', from) - from);
}

} // namespace

// Starts with no run to follow.
ReadyLog::ReadyLog() = default;

// Frees what it holds.
ReadyLog::~ReadyLog() = default;

// Begins a new run's text, in a new buffer of its own, since a handed-out
// copy may still read the old one.
void ReadyLog::begin(const Record& record) {
    retired_ = std::move(body_);
    bodySize_ = 0;
    bodyRoom_ = 0;
    begun_ = true;
    seed_ = record.seed;
    known_ = 0;
    knownSteps_ = 0;
    add(headingOf(record));
}

// Adds text to the end of the record's text.
void ReadyLog::add(std::string_view text) {
    if (bodySize_ + text.size() > bodyRoom_) {
        const size_t room = std::max(bodyRoom_ * 2, bodySize_ + text.size());
        auto bigger = std::make_unique<char[]>(room);
        if (bodySize_ > 0) {
            std::memcpy(bigger.get(), body_.get(), bodySize_);
        }
        // Only the buffer the copy shown reads must wait to be freed.
        const int shown = shown_.load();
        if (shown >= 0 && copies_[shown].body == body_.get()) {
            retired_ = std::move(body_);
        }
        body_ = std::move(bigger);
        bodyRoom_ = room;
    }
    std::memcpy(body_.get() + bodySize_, text.data(), text.size());
    bodySize_ += text.size();
}

// Makes the log ready for a record after a finished call. The copy not
// shown is filled and then shown; a copy is written to only after a check
// that the log wasn't handed out since the last was shown, so that a
// fault on another thread never reads a copy as it's written.
void ReadyLog::follow(const Record& record) {
    if (handedOut_.load()) {
        return;
    }
    const size_t calls = record.calls.size();
    if (!begun_ || record.seed != seed_ || calls < known_ ||
        (known_ > 0 && record.calls[known_ - 1] != lastKnown_)) {
        begin(record);
    }
    while (known_ + 1 < calls) {
        const Call& call = record.calls[known_];
        add(lineOf(record, call));
        knownSteps_ += stepsOf(call);
        lastKnown_ = call;
        ++known_;
    }
    const int shown = shown_.load();
    Copy& copy = copies_[shown == 0 ? 1 : 0];
    copy.headSize = copied(std::string(kCrashHeading) + "\nversion " +
                               record.version + "\nseed " +
                               std::to_string(record.seed) + "\n",
                           copy.head);
    const int64_t steps =
        knownSteps_ + (calls > known_ ? stepsOf(record.calls.back()) : 0);
    copy.countsSize = copied("steps " + std::to_string(steps) + "\ncalls " +
                                 std::to_string(calls) + "\n",
                             copy.counts);
    copy.body = body_.get();
    copy.bodySize = bodySize_;
    copy.lastSize = calls > known_
                        ? copied(lineOf(record, record.calls.back()),
                                 copy.last)
                        : 0;
    shown_.store(shown == 0 ? 1 : 0);
    if (!handedOut_.load()) {
        retired_.reset();
    }
}

// Hands out the log, in pieces, for one error.
size_t ReadyLog::handOut(const char* during, const char* error,
                         const char* detail,
                         LogPiece (&pieces)[kLogPieces]) noexcept {
    handedOut_.store(true);
    const int shown = shown_.load();
    if (shown < 0) {
        return 0;
    }
    const Copy& copy = copies_[shown];
    size_t count = 0;
    const auto put = [&](const char* text, size_t size) {
        pieces[count++] = LogPiece{text, size};
    };
    const auto say = [&](const char* text) { put(text, std::strlen(text)); };
    put(copy.head, copy.headSize);
    put(copy.counts, copy.countsSize);
    say("during ");
    say(during);
    say("\nerror ");
    say(error);
    say(detail);
    say(kRecordNote);
    put(copy.body, copy.bodySize);
    put(copy.last, copy.lastSize);
    say(kWholeLine);
    return count;
}

// Writes a crash log for an error, from a run's record.
std::string writeCrashLog(const Record& record, const char* during,
                          const char* error, const char* detail) {
    ReadyLog log;
    log.follow(record);
    LogPiece pieces[kLogPieces];
    const size_t count = log.handOut(during, error, detail, pieces);
    std::string text;
    for (size_t i = 0; i < count; ++i) {
        text.append(pieces[i].text, pieces[i].size);
    }
    return text;
}

// Says whether a crash log's text is whole.
bool crashLogWhole(std::string_view text) {
    while (text.ends_with('\n') || text.ends_with('\r')) {
        text.remove_suffix(1);
    }
    return text.ends_with(std::string("\n") + kCrashWhole);
}

// Returns the record a crash log holds, once it's whole.
std::optional<Record> recordInCrashLog(std::string_view text) {
    const std::string_view heading = kCrashHeading;
    if (!text.starts_with(heading) ||
        (text.size() > heading.size() && text[heading.size()] != '\n' &&
         text[heading.size()] != '\r') ||
        !crashLogWhole(text)) {
        return std::nullopt;
    }
    size_t at = text.find(kRecordHeading);
    while (at != std::string_view::npos && text[at - 1] != '\n') {
        at = text.find(kRecordHeading, at + 1);
    }
    const size_t end = text.rfind(std::string("\n") + kCrashWhole);
    if (at == std::string_view::npos || end < at) {
        return std::nullopt;
    }
    std::optional<Record> record = readRecord(text.substr(at, end + 1 - at));
    if (!record) {
        return std::nullopt;
    }
    // Its own lines must agree with the record it holds.
    int64_t steps = 0;
    for (const Call& call : record->calls) {
        steps += stepsOf(call);
    }
    const std::string_view head = text.substr(0, at);
    if (lineAfter(head, "seed") != std::to_string(record->seed) ||
        lineAfter(head, "steps") != std::to_string(steps) ||
        lineAfter(head, "calls") != std::to_string(record->calls.size())) {
        return std::nullopt;
    }
    return record;
}
