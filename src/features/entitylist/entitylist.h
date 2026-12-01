#pragma once

#include "../../sdk/classes/player.h"
#include "../../sdk/classes/weaponbase.h"

class CEntities
{
public:
	static CTFPlayer* pLocalPlayer;
	static CTFWeaponBase* pLocalWeapon;
	static CBaseEntity* pAimbotTarget;
	static CTFPlayerResource** pPlayerResource;

public:
	static void Update();
	static void OnGameDisconnect();

	static CTFPlayer** GetPlayers(int* pCount);
	static CTFPlayer** GetEnemies(int* pCount);
	static CTFPlayer** GetTeammates(int* pCount);

public:
	static void UpdatePlayerResource();
	static void UpdateLocalPlayer();
	static void UpdatePlayers();
};