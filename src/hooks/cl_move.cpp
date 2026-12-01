#include "../features/hookmanager/hookmanager.hpp"
#include "../features/ticks/ticks.h"

INIT_HOOK_OFFSET(CL_Move, void, (float accumulated_extra_samples, bool bFinalTick), "engine.so", "F3 0F 11 85 68 FF FF FF 0F 8E", -0x1B)
{
	features::ticks.Run(accumulated_extra_samples, bFinalTick);
}