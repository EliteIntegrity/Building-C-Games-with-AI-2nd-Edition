// The lamp: how far its light reaches, as the creatures know it, in each
// stage of a run.
#include <cstdint>

#include "base/easing.h"
#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// Returns how many lost cavers' lamps the caver has taken the oil of.
int32_t oilsTaken(const World& world) {
    int32_t taken = 0;
    for (const LostCaver& lost : world.chamber.lostCavers) {
        taken += lost.oilTaken ? 1 : 0;
    }
    return taken;
}

// Returns the lamp's steady reach: its even fall over the run, the Bright
// Lamps taken and the lost cavers' oil, without the flare, the dip or a
// stage's changes.
float steadyReach(const World& world, const Tuning& tuning) {
    float share = progress(world.clock, stepsIn(tuning.runSeconds));
    return lerpf(tuning.lampStartReach, tuning.lampEndReach, share) +
           tuning.brightLampReach *
               static_cast<float>(levelIn(world, Upgrade::bright_lamp)) +
           tuning.oilLight * static_cast<float>(oilsTaken(world));
}

// Returns how much of a countdown is left, from 1 when it's just begun to
// 0 when it's over, or 0 for one that takes no steps.
float leftOf(int32_t steps, int32_t whole) {
    return steps > 0 ? progress(steps, whole) : 0.0f;
}

} // namespace

// Returns how far the lamp's light reaches, phaseSteps into a stage.
float lampReach(const World& world, const Tuning& tuning, Phase phase,
                int32_t phaseSteps) {
    float steady = steadyReach(world, tuning);
    switch (phase) {
    case Phase::Title:
        return tuning.lampTitleReach;
    case Phase::Lighting: {
        float lit = progress(phaseSteps, stepsIn(tuning.lightingSeconds));
        return lerpf(tuning.lampTitleReach, steady, easeOutBack(lit));
    }
    case Phase::Playing: {
        const Lamp& lamp = world.lamp;
        float flare = leftOf(lamp.flare, stepsIn(tuning.flareSeconds));
        float dip = leftOf(lamp.dip, stepsIn(tuning.dipSeconds));
        return (steady + tuning.flareReach * flare) *
               (1.0f - tuning.dipShare * dip);
    }
    case Phase::Falling: {
        float left =
            1.0f - progress(phaseSteps, stepsIn(tuning.lampOutSeconds));
        return steady * left * left;
    }
    case Phase::Won: {
        float swelled = progress(phaseSteps, stepsIn(tuning.winSwellSeconds));
        return steady + tuning.winSwellReach * smoothstep(0.0f, 1.0f, swelled);
    }
    case Phase::Over:
        return 0.0f;
    }
    return 0.0f;
}
