#include "../features/entitylist/entitylist.h"
#include "../features/hookmanager/hookmanager.hpp"

/* CBasePlayer::ShouldDrawLocalPlayer */
INIT_HOOK(ShouldDrawLocalPlayer, bool, (), "client.so", "48 8D 05 ? ? ? ? 55 48 89 E5 41 56 53 48 8B 38 48 85 FF 74 ? 48 8B 07 FF 50 38")
{
	auto pLocal = CEntities::pLocalPlayer;
	if (pLocal != nullptr && pLocal->IsAlive() && pLocal->InCond(TF_COND_ZOOMED))
		return true;

	return original_ShouldDrawLocalPlayer();
}
