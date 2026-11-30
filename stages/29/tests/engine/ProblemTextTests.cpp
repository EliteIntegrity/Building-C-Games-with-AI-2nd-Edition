// Our own test of content::problemText(), which the game and the runner
// both use to show each problem with the data files as a line of text
#include <string>    // std::string, for the problems as text
#include "content/Load.h"
#include "content/ProblemText.h"
#include "doctest/doctest.h"

TEST_CASE("problemText() writes the file, any entry, and what's wrong")
{
    // A problem in a card or an enemy names its entry after the file
    const content::Problem inEntry{"cards.json", "brace",
                                   R"("cost" is missing)"};
    CHECK(content::problemText(inEntry) ==
          R"(cards.json, brace: "cost" is missing)");

    // One with a whole file, or in tuning.json, has no entry to name
    const content::Problem inFile{"cards.json", "",
                                  "must be a list of cards, not an object"};
    CHECK(content::problemText(inFile) ==
          "cards.json: must be a list of cards, not an object");
}
