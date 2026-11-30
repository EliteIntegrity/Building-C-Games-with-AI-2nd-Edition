#pragma once
#include "rules/Catalog.h"
#include "rules/Fight.h"

// The starting catalog, plus a dummy with 20 health that never moves
rules::Catalog testCatalog();

// The last event of this kind, or nullptr if there hasn't been one
const rules::Event* lastEvent(const rules::Fight& fight,
                              rules::EventKind kind);
