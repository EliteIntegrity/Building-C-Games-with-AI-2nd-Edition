// Which cue an event plays, from Chapter 20, said once for every screen.
#pragma once
#include <optional>  // std::optional, for an event that plays nothing
#include <string>    // std::string, for the enemies' ids
#include <vector>    // std::vector, for the enemies
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "sound/Cues.h"

namespace screen
{

// From Chapter 20: what an event's cue depends on, beyond the event and the
// catalog, for the two kinds whose cue the event alone can't say: an
// EnemyMoved, which plays the cue of its move's kind, as the catalog has it
// under the enemy's id; and a LightChanged, which plays LampOut in place of
// LampDown when the Light falls to 0. A run's own events need neither
struct CueFacts
{
    // The ids of the fight's enemies, by their places, the dead and the
    // arrived among them, as the View at the end of the events has them
    std::vector<std::string> enemies;

    // The Light once the event has happened
    int light = 0;
};

// The cue an event plays, as src/sound/Cues.h says beside each cue, or none
// for an event that no cue names, such as StaminaChanged or Discovered.
// Every screen that plays an event's cue asks this, the card table for a
// fight's events and the run's screens for the run's own, so each event
// plays the same cue wherever it shows. A card, an enemy or a move the
// catalog doesn't have plays nothing
std::optional<sound::Cue> eventCue(const rules::Event& event,
                                   const rules::Catalog& catalog,
                                   const CueFacts& facts = {});

}
