// From Part 6's review: what the game does with the run's last save as it
// closes as the player asked, on Windows: waits for it, and if it failed,
// says so, and lets the player try it again or leave, which the game asks
// once, and the tests ask as the game does.
#pragma once
#include <functional>  // std::function, to ask the player and save again
#include <string>      // std::string, for what went wrong and what's said
#include <vector>      // std::vector, for the lines said in SDL's log
#include "platform/Saves.h"

namespace screen::run
{

// From Part 6's review: what the player answers the box that says the
// run's last save failed
enum class LastSaveAnswer
{
    TryAgain,   // write it once more
    Leave,      // close the game without it
};

// From Part 6's review: the box's title, and its two buttons' words
constexpr const char* LAST_SAVE_TITLE = "Wickdown couldn't save";
constexpr const char* TRY_AGAIN = "Try Again";
constexpr const char* LEAVE = "Leave";

// From Part 6's review: what the box says of the run's last save, which
// failed as saveTextIn() says this: that the last choice wasn't saved, and
// why, in the system's words at the end of what went wrong, naming no
// folder or file; or, where those words name one, or there are none, that
// the file couldn't be written; and what each button does
std::string lastSaveWords(const std::string& problem);

// From Part 6's review: what became of the run's last save as the game
// closed: whether it was kept in the end, and every line said in SDL's log
struct LastSaveSettled
{
    bool kept = false;
    std::vector<std::string> said;
};

// From Part 6's review: waits for every save asked for, as finishSaves()
// does, so none is Waiting, held or not; then, while the run's last save,
// this one, has Failed, says what went wrong in SDL's log, as "Couldn't
// save the run as the game closed: " and what saveProblem() says, and asks
// the player, with lastSaveWords(), as ask() shows them; at Try Again,
// asks again() for the save once more, and waits for it, and at Leave,
// stops. A save that was Kept, or Replaced by a newer one that was, or no
// save at all, 0, asks nothing
LastSaveSettled settleLastSave(
    platform::SaveNumber last,
    const std::function<platform::SaveNumber()>& again,
    const std::function<LastSaveAnswer(const std::string&)>& ask);

}
