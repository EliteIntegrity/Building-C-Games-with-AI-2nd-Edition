// The runner's batch command, from Chapter 26: runs played by the bot with
// no window, one after another from a first seed, as docs/BOT.md says.
#pragma once
#include <string>    // std::string, for the command's words
#include <vector>    // std::vector, for the command's words

namespace runner
{

// From Chapter 26: plays the batch these words, the ones after "batch",
// ask for, as docs/BOT.md says:
//
//     <runs> <first seed> <folder> [--take <card>]... [--never <card>]...
//         [--data <folder>] [--stall]
//
// writing runs.txt, each run's record, summary.txt and, as each run
// starts, playing.txt into the folder, and saying how fast it played.
// From Chapter 27, --stall plays each run stalling, as BotRun.h says. It
// refuses words it can't play, data with problems and a card the catalog
// doesn't have before it plays anything. For the contract's test of a
// crash, --crash-at <seed> stops it dead as that run starts. Returns 1 if
// it refused, or once it's done if any run was stopped, and 0 when every
// run was won or lost
int batch(const std::vector<std::string>& words);

}
