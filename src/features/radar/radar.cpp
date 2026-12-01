#include "radar.h"

#include "../esp/esp_utils.h"

void Radar::Run()
{
	if (!config::radar::enabled.Get())
		return;

	int size   = config::radar::size.Get();

	m_iRange   = config::radar::range.Get();
	m_flRadius = size * 0.5f;

	// Shouldn't be possible without Lua
	// but just in case a smart ass tries it anyway
	if (size == 0)
		return;

	int flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
	if (!menu_open.Get())
		flags |= ImGuiWindowFlags_NoMove;

	if (ImGui::Begin("Radar", nullptr, flags))
	{
		DrawContents();
		ImGui::Dummy(ImVec2(size, size));
	}

	ImGui::End();
}

Vec2 Radar::WorldToRadar(const Vector &localPos, const Vector &enemyPos, float viewAnglesYaw)
{
	Vec2 delta = {enemyPos.x - localPos.x, enemyPos.y - localPos.y};

	// rotate by -yaw
	float yaw    = DEG2RAD(-viewAnglesYaw);
	float cosYaw = std::cos(yaw);
	float sinYaw = std::sin(yaw);

	float rx     = delta.x * cosYaw - delta.y * sinYaw;
	float ry     = delta.y * cosYaw + delta.x * sinYaw;

	// scale to radar
	float dist = std::sqrt(rx * rx + ry * ry);
	if (dist > m_iRange)
	{
		float s = m_iRange / dist;
		rx *= s;
		ry *= s;
	}

	rx = (rx / m_iRange) * m_flRadius;
	ry = (ry / m_iRange) * m_flRadius;

	return {rx, ry};
}

float Radar::GetRadius()
{
	return m_flRadius;
}

int Radar::GetRange()
{
	return m_iRange;
}

void Radar::DrawContents()
{
	int size	 = config::radar::size.Get();
	ImVec2 pos	 = ImGui::GetCursorScreenPos();
	ImVec2 center	 = {pos.x + m_flRadius, pos.y + m_flRadius};
	ImDrawList *draw = ImGui::GetWindowDrawList();

	draw->AddLine({center.x, pos.y}, {center.x, pos.y + size}, IM_COL32(255, 255, 255, 40));
	draw->AddLine({pos.x, center.y}, {pos.x + size, center.y}, IM_COL32(255, 255, 255, 40));

	if (*CEntities::pPlayerResource == nullptr)
		return;

	if (!interfaces::Engine->IsInGame() || !interfaces::Engine->IsConnected())
		return;

	CTFPlayer *pLocal = helper::engine::GetLocalPlayer();
	if (pLocal == nullptr || !pLocal->IsAlive())
		return;

	Vector localPos = pLocal->GetAbsOrigin();
	Vector viewAngles;
	interfaces::Engine->GetViewAngles(viewAngles);
	float viewYaw = viewAngles.y - 90.0f;

	int iconSize = config::radar::icon_size.Get();

	int nPlayerCount = 0;
	auto players = CEntities::GetPlayers(&nPlayerCount);

	for (int i = 0; i < nPlayerCount; i++)
	{
		CBaseEntity* entry = players[i];

		if (entry == nullptr)
			continue;

		// invalid entity
		if (entry->GetIndex() == -1)
			continue;

		if (entry == CEntities::pLocalPlayer)
			continue;

		if (entry->IsBuilding() && !config::radar::buildings.Get())
			continue;

		if (entry->IsPlayer() &&
		    (!config::radar::players.Get() || !static_cast<CTFPlayer *>(entry)->IsAlive()))
			continue;

		//if (entry.flags & EntityFlags::IsProjectile && !config::radar::projectiles.Get())
			//continue;

		Vec2 p	    = WorldToRadar(localPos, entry->GetAbsOrigin(), viewYaw);
		Color color = ESP_Utils::GetEntityColor(entry);

		draw->AddCircleFilled({center.x + p.x, center.y - p.y}, iconSize,
				      IM_COL32(color.r(), color.g(), color.b(), color.a()));
	}
}

void Radar::DrawHealthbar(ImDrawList *draw, ImVec2 pos, int health, int maxhealth, int iconSize)
{
	constexpr int barOffset = 3;
	draw->AddRectFilled(ImVec2(pos.x - iconSize, pos.y + barOffset),
			    ImVec2(pos.x + iconSize, pos.y + (barOffset * 2.0f)), IM_COL32(255, 255, 255, 255));
}

void Radar::Init()
{
	m_iRange   = 0;
	m_flRadius = 0;
}