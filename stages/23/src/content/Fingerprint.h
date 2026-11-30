// The data's fingerprint, the rules version's second part, which changes
// with any name, number or text the data files hold.
#pragma once
#include <cstdint>   // std::uint64_t, for the fingerprint
#include "Load.h"
#include "rules/Catalog.h"

namespace content
{

// The data's fingerprint, as docs/DATA.md says: rules::fnv1a() of a text
// holding every field of every card, effect, trigger, perk, enemy, move,
// chance, pick, rule and find in the catalog, and from Chapter 16 every
// encounter, discovery, option and outcome, and of the tuning, the run's
// numbers among them. The catalog keeps its entries by id, so the order of
// the files' entries doesn't change it, and nor does anything else the
// loader doesn't keep, such as spaces between JSON's parts, or a field
// written out with the value it has when it's left out
std::uint64_t fingerprintOf(const rules::Catalog& catalog,
                            const Tuning& tuning);

}
