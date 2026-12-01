#include "esp_utils.h"

#include "../colors/colors.h"

#include "esp.h"

Color ESP_Utils::GetEntityColor(CBaseEntity *entity)
{
	if (entity == CEntities::pAimbotTarget)
		return config::colors::aimbot_target.Get();

	switch(entity->GetClassID())
	{
		case ETFClassID::CBaseAnimating:
		{
			CBaseAnimating* animating = static_cast<CBaseAnimating*>(entity);

			if (animating->IsMedkit())
				return config::colors::healthkit.Get();
			else if (animating->IsAmmoPack())
				return config::colors::ammopack.Get();

			break;
		}

		default:
		break;
	}

	switch (entity->m_iTeamNum())
	{
	case ETeam::TEAM_RED:
		return config::colors::red_team.Get();
	case ETeam::TEAM_BLU:
		return config::colors::blu_team.Get();
	default:
		break;
	}

	Color defaultColor = {255, 255, 255, 255};
	return defaultColor;
}

bool ESP_Utils::IsValidPlayer(CTFPlayer *pLocal, CBaseEntity *entity)
{
	if (entity == nullptr)
		return false;

	if (!entity->IsPlayer())
		return false;

	if (!interfaces::CInput->CAM_IsThirdPerson() && entity->GetIndex() == pLocal->GetIndex())
		return false;

	CTFPlayer *player = static_cast<CTFPlayer *>(entity);

	if (!player->IsPlayerAlive())
		return false;

	if (player->InCond(TF_COND_CLOAKED) && config::esp::ignore_cloaked.Get())
		return false;

	const ESPTeamSelectionMode mode = static_cast<ESPTeamSelectionMode>(config::esp::team_selected.Get());

	bool bIsEnemy			= pLocal->m_iTeamNum() != entity->m_iTeamNum();

	if (bIsEnemy && mode == ESPTeamSelectionMode::TEAMMATES)
		return false;

	if (!bIsEnemy && mode == ESPTeamSelectionMode::ENEMIES)
		return false;

	return true;
}

bool ESP_Utils::IsValidBuilding(CTFPlayer *pLocal, CBaseObject *entity)
{
	if (entity == nullptr)
		return false;

	if (entity->IsDormant())
		return false;

	const ESPTeamSelectionMode mode = static_cast<ESPTeamSelectionMode>(config::esp::team_selected.Get());

	if (mode >= ESPTeamSelectionMode::MAX || mode <= ESPTeamSelectionMode::INVALID)
		return false;

	bool bIsEnemy = pLocal->m_iTeamNum() != entity->m_iTeamNum();

	if (bIsEnemy && mode == ESPTeamSelectionMode::TEAMMATES)
		return false;

	if (!bIsEnemy && mode == ESPTeamSelectionMode::ENEMIES)
		return false;

	return true;
}

bool ESP_Utils::IsValidEntity(CTFPlayer *pLocal, CBaseEntity* entry)
{
	if (!entry)
		return false;

	if (entry->IsPlayer())
		return IsValidPlayer(pLocal, static_cast<CTFPlayer *>(entry));

	if (entry->IsBuilding())
		return IsValidBuilding(pLocal, static_cast<CBaseObject *>(entry));

	return false;
}