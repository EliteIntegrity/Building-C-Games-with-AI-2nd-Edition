// How the game tells a run that's over, as RunSave.h says.
#include "RunSave.h"

namespace game
{

bool isOver(const rules::Run& run)
{
    const rules::RunPhase phase = run.view().phase;
    return phase == rules::RunPhase::Won || phase == rules::RunPhase::Lost;
}

}
