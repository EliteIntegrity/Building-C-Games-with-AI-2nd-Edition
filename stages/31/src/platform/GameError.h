// From Part 6's review: an error the game raises itself, which a crash log
// names by fixed words of its own, never by anything an exception says.
#pragma once
#include <exception>   // std::exception, which a GameError is

namespace platform
{

// From Part 6's review: every error the game raises itself, each of which
// a crash log names by its own fixed words, as raisedWords() gives them,
// as docs/SHIP.md says. Any other error a crash log names only as
// UNEXPECTED_ERROR
enum class Raised
{
    CrashCheck,   // the release check's, at the title's first frame
};

// From Part 6's review: what a crash log names any error by that the game
// didn't raise itself, so it never carries an exception's own words
constexpr const char* UNEXPECTED_ERROR = "an unexpected error";

// From Part 6's review: the fixed words a crash log names this error by
constexpr const char* raisedWords(Raised raised)
{
    switch (raised)
    {
    case Raised::CrashCheck:
        return "the crash check's error, at the title's first frame";
    }
    return UNEXPECTED_ERROR;
}

// From Part 6's review: an error the game raises itself, which says only
// its fixed words, so a crash log can name it
class GameError : public std::exception
{
public:
    // An error of this kind
    explicit GameError(Raised raised) : raised_(raised)
    {
    }

    // Its fixed words, as raisedWords() gives them
    const char* what() const noexcept override
    {
        return raisedWords(raised_);
    }

private:
    Raised raised_;
};

}
