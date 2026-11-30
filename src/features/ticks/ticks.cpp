#include "ticks.h"
#include "../entitylist/entitylist.h"

#include "../aimbot/aimbot.h"
#include "../autostrafe/autostrafe.h"
#include "../backtrack/backtrack.h"
#include "../bhop/bhop.h"
#include "../triggerbot/triggerbot.h"
#include "../visuals/norecoil/norecoil.h"
#include "../warp/warp.h"
#include "../antiafk/antiafk.h"

#include "../../sdk/definitions/con_nprint.h"
#include "../../sdk/definitions/host.h"
#include "../../sdk/definitions/protocol.h"
#include "../../sdk/definitions/cclientstate.h"

#include "../../sdk/signatures/signatures.h"

// Host_ShouldRun(void) 48 8B 15 ? ? ? ? B8 01 00 00 00 8B 72 58
// func to get net_time CReplayServer::GetOnlineTime(CReplayServer*) 48 8D 05 ?
// ? ? ? 66 0F EF C9 F3 0F 5A 8F DC 93 00 00

// host_frametime_unbounded_addr and host_frametime_stddeviation_addr I used the function CBaseClient::SendSnapshot
// xref: NET_Tick (its being called from TraceNetworkData( msg, "NET_Tick" ); )
// it is used in the NET_Tick tickmsg ( pFrame->tickcount, host_frametime_unbounded, host_frametime_stddeviation )
// can probably use the one in CL_Move as well but it is very broken in my ghidra project so i can't see shit with it lmao

ADD_SIG(net_time_addr, "engine.so", "48 8D 05 ? ? ? ? 66 0F EF C9 F3 0F 5A 8F DC 93 00 00")
ADD_SIG_OFF(host_frametime_unbounded_addr, "engine.so", "48 8D 51 10 48 89 55 90", -7)
ADD_SIG_OFF(host_frametime_stddeviation_addr, "engine.so", "48 8D 51 10 48 89 55 90", -23)
ADD_SIG(host_state_addr, "engine.so", "48 8D 05 ? ? ? ? 48 83 38 00 74 ? E9")
//ADD_SIG(Con_NXPrintf, "engine.so", "55 49 89 F2 48 89 E5 41 55 41 54 49 89 FC 48 81 EC D0 10 00 00")
ADD_SIG(Host_ShouldRun, "engine.so", "48 8B 15 ? ? ? ? B8 01 00 00 00 8B 72 58")

using Host_ShouldRunFn = bool (*)(void);

void TickManager::Post_CreateMove(int sequence_number)
{
	CUserCmd *pCmd = &(static_cast<IInput *>(interfaces::CInput))->m_pCommands[sequence_number % 90];
	if (pCmd == nullptr)
		return;

	if (!interfaces::Engine->IsInGame() || !interfaces::Engine->IsConnected() ||
	    interfaces::Engine->IsPlayingDemo() || interfaces::DemoPlayer->IsPlayingBack())
		return;

	features::entities.SetAimbotTarget(nullptr);
	features::backtrack.CleanRecords(pCmd);

	if (m_bSendPacket)
		helper::localplayer::LastAngle = pCmd->viewangles;

	CTFPlayer* pLocal = features::entities.GetLocal();
	if (!pLocal || !pLocal->IsAlive() || pLocal->IsTaunting())
		return;

	features::bhop.Run(pLocal, pCmd);
	features::autostrafe.Run(pLocal, pCmd);
	features::antiafk.OnCreateMove(pCmd);

	CTFWeaponBase* pWeapon = pLocal->GetActiveWeapon().Get();
	if (pWeapon == nullptr)
		return;

	Vector originalAngles = pCmd->viewangles;

	features::norecoil.RunCreateMove(pLocal, pWeapon, pCmd);
	features::backtrack.Run(pLocal, pWeapon, pCmd);
	features::aimbot.Run(pLocal, pWeapon, pCmd);
	features::trigger.Run(pLocal, pWeapon, pCmd);
	features::warp.RunCreateMove(pLocal, pWeapon, pCmd);

	if (reinterpret_cast<CClientState *>(interfaces::ClientState)->chokedcommands >= 21)
		m_bSendPacket = true;

	if (m_bSendPacket)
		helper::localplayer::LastAngle = pCmd->viewangles;

	helper::engine::FixMovement(pCmd, originalAngles, pCmd->viewangles);
}

void TickManager::CL_SendMove(void)
{
	CClientState *cl = static_cast<CClientState *>(interfaces::ClientState);

	byte data[4000];

	int nextcommandnr = cl->lastoutgoingcommand + m_iChokedCommands + 1;

	// send the client update packet

	CLC_Move moveMsg;
	moveMsg.m_DataOut.StartWriting(data, sizeof(data));

	// How many real new commands have queued up
	moveMsg.m_nNewCommands = 1 + m_iChokedCommands;
	moveMsg.m_nNewCommands = std::clamp(moveMsg.m_nNewCommands, 0, MAX_NEW_COMMANDS);

	// Determine number of backup commands to send along
	int extracmds		  = m_iChokedCommands + 1 - moveMsg.m_nNewCommands;
	int backupcmds		  = std::max(2, extracmds);
	moveMsg.m_nBackupCommands = std::clamp(0, backupcmds, MAX_BACKUP_COMMANDS);

	int numcmds		  = moveMsg.m_nNewCommands + moveMsg.m_nBackupCommands;
	int from		  = -1; // first command is deltaed against zeros

	bool bOK		  = true;

	for (int to = nextcommandnr - numcmds + 1; to <= nextcommandnr; to++)
	{
		bool isnewcmd = to >= (nextcommandnr - moveMsg.m_nNewCommands + 1);

		// first valid command number is 1
		bOK  = bOK && interfaces::ClientDLL->WriteUsercmdDeltaToBuffer(&moveMsg.m_DataOut, from, to, isnewcmd);
		from = to;
	}

	if (bOK)
	{
		if (extracmds)
			static_cast<CNetChannel *>(cl->m_NetChannel)->m_nChokedPackets -= extracmds;

		// only write message if all usercmds were written correctly,
		// otherwise parsing would fail
		cl->m_NetChannel->SendNetMsg(moveMsg);
	}
}

void TickManager::CL_Move(float accumulated_extra_samples, bool bFinalTick)
{
	CClientState *cl	       = static_cast<CClientState *>(interfaces::ClientState);

	static ConVar *host_limitlocal = interfaces::Cvar->FindVar("host_limitlocal");
	static ConVar *cl_cmdrate      = interfaces::Cvar->FindVar("cl_cmdrate");

	double net_time = *reinterpret_cast<double *>(RelToAbs(uintptr_t(Sigs::net_time_addr.GetPointer())));
	float host_frametime_unbounded = *reinterpret_cast<float *>(RelToAbs(uintptr_t(Sigs::host_frametime_unbounded_addr.GetPointer())));
	float host_frametime_stddeviation = *reinterpret_cast<float *>(RelToAbs(uintptr_t(Sigs::host_frametime_stddeviation_addr.GetPointer())));
	CCommonHostState *host_state = reinterpret_cast<CCommonHostState *>(RelToAbs(uintptr_t(Sigs::host_state_addr.GetPointer())));

	// interfaces::Cvar->ConsolePrintf("net_time: %f\n", net_time);

	if (!(cl->m_nSignonState >= SIGNONSTATE_CONNECTED))
		return;

	if (!reinterpret_cast<Host_ShouldRunFn>(Sigs::Host_ShouldRun.GetPointer())())
		return;

	m_bSendPacket = true;

	if (interfaces::Engine->IsPlayingDemo())
	{
		if (interfaces::Engine->IsHLTV())
		{
			m_bSendPacket = false;
		}
		else
		{
			return;
		}
	}

	// printf("net_time: %f, unbounded: %f, stddeviation: %f\n", net_time,
	// host_frametime_unbounded, host_frametime_stddeviation);

	if ((!cl->m_NetChannel->IsLoopback() || host_limitlocal->GetInt()) &&
	    ((net_time < cl->m_flNextCmdTime) || !cl->m_NetChannel->CanPacket() || !bFinalTick))
	{
		m_bSendPacket = false;
	}

	if (cl->m_nSignonState == SIGNONSTATE_FULL)
	{
		int nextcommandnr = cl->lastoutgoingcommand + m_iChokedCommands + 1;

		interfaces::ClientDLL->CreateMove(nextcommandnr, host_state->interval_per_tick - accumulated_extra_samples, !cl->m_bPaused);

		if (interfaces::DemoRecorder->IsRecording())
			interfaces::DemoRecorder->RecordUserInput(nextcommandnr);

		// doesn't matter if its after or before, somehow demorecorder sees the flicks
		// TODO: fix it later somehow!
		Post_CreateMove(nextcommandnr);

		if (m_bSendPacket)
		{
			CL_SendMove();
		}
		else
		{
			cl->m_NetChannel->SetChoked();
			cl->chokedcommands++;
			m_iChokedCommands++;
		}
	}

	if (!m_bSendPacket)
		return;

	bool hasProblem = cl->m_NetChannel->IsTimingOut() && !interfaces::DemoPlayer->IsPlayingBack() && cl->m_nSignonState == SIGNONSTATE_FULL;
	if (hasProblem && cl->m_nDeltaTick != -1)
	{
		using Con_NXPrintf   = void (*)(const con_nprint_t *, const char *fmt, ...);
		//static auto original = reinterpret_cast<Con_NXPrintf>(Sigs::Con_NXPrintf.GetPointer());
		static auto original = reinterpret_cast<Con_NXPrintf>(RelToAbs(reinterpret_cast<uintptr_t>(sigscan_module("engine.so", "8B 10 B8 01 00 00 00 E8")), 0x8, 0xC));

		con_nprint_t np;
		np.time_to_live	    = 1.0;
		np.index	    = 2;
		np.fixed_width_font = false;
		np.color[0]	    = 1.0;
		np.color[1]	    = 0.2;
		np.color[2]	    = 0.2;

		float flTimeOut	    = cl->m_NetChannel->GetTimeoutSeconds();
		assert(flTimeOut != -1.0f);
		float flRemainingTime = flTimeOut - cl->m_NetChannel->GetTimeSinceLastReceived();

		original(&np, "WARNING:  Connection Problem");

		np.index = 3;
		original(&np, "Auto-disconnect in %.1f seconds", flRemainingTime);

		cl->m_nDeltaTick = -1;
	}

	if (cl->m_nSignonState == SIGNONSTATE_FULL)
	{
		// interfaces::Cvar->ConsolePrintf("CL_Move - delta tick: %i,
		// unbounded: %f, deviation: %f\n", cl->m_nDeltaTick,
		// host_frametime_unbounded, host_frametime_stddeviation);
		NET_Tick mymsg(cl->m_nDeltaTick, host_frametime_unbounded, host_frametime_stddeviation);
		cl->m_NetChannel->SendNetMsg(mymsg);
	}

	cl->lastoutgoingcommand = cl->m_NetChannel->SendDatagram(NULL);
	cl->chokedcommands	= 0;
	m_iChokedCommands	= 0;

	if (cl->m_nSignonState == SIGNONSTATE_FULL)
	{
		const float commandInterval = 1.0f / cl_cmdrate->GetFloat();
		const float maxDelta	    = std::min(host_state->interval_per_tick, commandInterval);
		const float delta   = std::clamp(static_cast<float>(net_time - cl->m_flNextCmdTime), 0.0f, maxDelta);
		cl->m_flNextCmdTime = net_time + commandInterval - delta;
	}
	else
	{
		cl->m_flNextCmdTime = net_time + (1.0f / 5.0f);
	}
}

void TickManager::Init()
{
	m_bSendPacket	  = true; // just in case yk
	m_iChokedCommands = 0;
}

void TickManager::Run(float accumulated_extra_samples, bool bFinalTick)
{
	features::warp.m_bRecharging = false;

	if (features::warp.m_iDesiredState == WarpState::RECHARGING && features::warp.m_iStoredTicks < features::warp.GetMaxTicks())
	{
		features::warp.m_iStoredTicks++;
		features::warp.m_bRecharging = true;
		return;
	}

	CL_Move(accumulated_extra_samples, bFinalTick);

	if (features::warp.m_iDesiredState == WarpState::RUNNING && features::warp.m_iStoredTicks > 0)
	{
		features::warp.m_iShiftAmount = 0;
		features::warp.m_bShifting = true;

		for (int n = 0; n < config::warp::speed.Get(); n++)
		{
			if (features::warp.m_iStoredTicks <= 0)
				break;

			bool isFinalTick = (n == config::warp::speed.Get() - 1) || (features::warp.m_iStoredTicks == 1);
			CL_Move(accumulated_extra_samples, isFinalTick);
			features::warp.m_iStoredTicks--;
			features::warp.m_iShiftAmount++;
		}

		features::warp.m_iShiftAmount = 0;
		features::warp.m_iDesiredState = WarpState::WAITING;
		features::warp.m_bShifting     = false;
		return;
	}
}

uint8_t TickManager::GetChokedCommands()
{
	return m_iChokedCommands;
}

bool& TickManager::GetSendPacket()
{
	return m_bSendPacket;
}