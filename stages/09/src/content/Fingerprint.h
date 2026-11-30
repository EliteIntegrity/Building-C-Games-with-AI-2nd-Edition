#pragma once
#include <cstdint>   // std::uint64_t, for the fingerprint
#include "Load.h"
#include "rules/Catalog.h"

namespace content
{

// The data's fingerprint, as docs/DATA.md says: rules::fnv1a() of a text
// holding every field of every card, effect, enemy and move in the catalog,
// and of the tuning. The catalog keeps its entries by id, so the order of
// the files' entries doesn't change it, and nor does anything else the
// loader doesn't keep, such as spaces between JSON's parts
std::uint64_t fingerprintOf(const rules::Catalog& catalog,
                            const Tuning& tuning);

}
