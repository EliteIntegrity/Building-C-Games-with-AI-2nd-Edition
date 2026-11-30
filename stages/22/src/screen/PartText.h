// How the screens put numbers into words: statuses, the parts of an
// intention's number, and the log's words for each hit and Guard.
#pragma once
#include <string>    // std::string, for the words
#include <vector>    // std::vector, for someone's statuses
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/Status.h"
#include "rules/View.h"

namespace screen
{

// How the screens put numbers into words: someone's statuses, the parts an
// intention's number is made of, and what the fight's log says of each hit
// and each Guard. The rules work the parts out, once, and send them in the
// Events and the View, so nothing here does the rules' sums again: it only
// names each part. What's printed on a card or a find, or known about an
// enemy, comes from the catalog

// A status's name, as the screens show it, such as "Might"
std::string statusWord(rules::Status status);

// Someone's statuses as they're shown, each with its points, such as
// "Might 2" and "Bleed 3", in the order of rules::STATUSES. None for no
// statuses
std::vector<std::string> statusItems(const rules::StatusPoints& points);

// The parts of an enemy's intention's number, as its box shows them beside
// the number, a piece at a time, to be shown with a space between each and
// never broken across lines: such as "Swoop 3" and "+ Might 2" for an
// Attack 5. The first is the move's own amount, after the move's name, from
// the catalog, where the intention names the move, as it does where the
// lamp shows the move in full. Each other part comes with its sign, as in
// "- Shaken 2", and when a Floor part keeps the hit at 0, "never below 0"
// comes last, after a comma. A move named with no number, such as a Trick,
// is only its name. None where the move isn't named and has no number, and
// none when its number is only its own amount and it isn't named, which
// would only say the number again
std::vector<std::string> intentionParts(const rules::EnemyView& enemy,
                                        const rules::FightView& view,
                                        const rules::Catalog& catalog);

// What the fight's log says of a Damaged or a GuardGained event, its number
// explained from its parts: where it came from, its parts, what they make,
// and then what Guard and health took, or the Guard gained, as in "The
// Drip Bat's Swoop: 3, plus 2 Might, makes 5. Your Guard stops 4, and you
// lose 1." Saved is whether a find kept the hero at 1, as the FindBroke
// just after the event says. The View names everyone
std::string explainedText(const rules::Event& event, bool saved,
                          const rules::FightView& view,
                          const rules::Catalog& catalog);

}
