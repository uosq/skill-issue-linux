#include "../sdk/definitions/ivmodelrender.h"
#include "../sdk/interfaces/interfaces.h"

#include "../features/backtrack/backtrack.h"
#include "../features/chams/chams.h"
#include "../features/glow/glow.h"

#include "../features/hookmanager/hookmanager.hpp"

using DrawModelExecuteFn = void(*)(IVModelRender *thisptr,
                                   const DrawModelState_t &state,
                                   const ModelRenderInfo_t &pInfo,
                                   matrix3x4 *pCustomBoneToWorld);


INIT_VTABLE_HOOK(DrawModelExecute, void, (IVModelRender* thisptr, const DrawModelState_t &state, const ModelRenderInfo_t &pInfo, matrix3x4* pCustomBoneToWorld), interfaces::ModelRender, 19)
{
	if (interfaces::Engine->IsTakingScreenshot())
		return original_DrawModelExecute(thisptr, state, pInfo, pCustomBoneToWorld);

	if (features::backtrack.IsDrawing())
		return original_DrawModelExecute(thisptr, state, pInfo, features::backtrack.GetDrawingRecord()->m_Bones);

	if (!features::chams.IsDrawing() && !features::glow.IsRunning())
	{
		float color[3] = {1, 1, 1};
		interfaces::RenderView->SetColorModulation(color);
		interfaces::RenderView->SetBlend(1.0f);
		interfaces::ModelRender->ForcedMaterialOverride(nullptr);
	}

	if (features::chams.IsDrawing() || features::glow.IsRunning())
		return original_DrawModelExecute(thisptr, state, pInfo, pCustomBoneToWorld);

	if (pInfo.entity_index > 0 && (features::chams.ShouldHide(pInfo.entity_index) || features::glow.ShouldHide(pInfo.entity_index)))
		return;

	original_DrawModelExecute(thisptr, state, pInfo, pCustomBoneToWorld);
}