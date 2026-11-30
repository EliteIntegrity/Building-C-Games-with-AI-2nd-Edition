#include "TestHelpers.h"

using namespace rules;

FightSetup setupWith(const std::vector<std::string>& deck)
{
    return setupWith(deck, {"dummy"});
}
