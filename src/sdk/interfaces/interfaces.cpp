#include "interfaces.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include <dlfcn.h>

#include "createinterface.h"

#include "../../mem.h"

HCursor cursor				= 0;
AttributeHookValueFn AttributeHookValue = nullptr;

namespace interfaces
{
	IVEngineClient014 *Engine	   = nullptr;
	CHLClient *ClientDLL		   = nullptr;
	IClientMode *ClientMode		   = nullptr;
	ICvar *Cvar			   = nullptr;
	IPanel *VGui			   = nullptr;
	ISurface *Surface		   = nullptr;
	IClientEntityList *EntityList	   = nullptr;
	IEngineVGuiInternal *EngineVGui	   = nullptr;
	IVRenderView *RenderView	   = nullptr;
	IInputSystem *InputSystem	   = nullptr;
	IEngineTrace *EngineTrace	   = nullptr;
	IMaterialSystem *MaterialSystem	   = nullptr;
	CGlobalVars *GlobalVars		   = nullptr;
	class Prediction *Prediction	   = nullptr;
	class CInput *CInput		   = nullptr;
	IVModelRender *ModelRender	   = nullptr;
	IKeyValuesSystem *KeyValuesSystem  = nullptr;
	IVModelInfoClient *ModelInfoClient = nullptr;
	CClientState *ClientState	   = nullptr; // fuck C++
	CBaseHudChat *gHUD		   = nullptr;

	IStudioRender *StudioRender	   = nullptr;
	//CEconNotificationQueue* g_notificationQueue = nullptr;
	IPhysics *Physics = nullptr;
	IPhysicsCollision *PhysicsCollision = nullptr;
	ILocalize* VGuiLocalize = nullptr;
	IDemoPlayer* DemoPlayer = nullptr;
	IDemoRecorder* DemoRecorder = nullptr;
	ISpatialPartition* partition = nullptr;
} // namespace interfaces

namespace factories
{
	CreateInterfaceFn engine	 = nullptr;
	CreateInterfaceFn client	 = nullptr;
	CreateInterfaceFn vstdlib	 = nullptr;
	CreateInterfaceFn vgui2		 = nullptr;
	CreateInterfaceFn surface	 = nullptr;
	CreateInterfaceFn enginevgui	 = nullptr;
	CreateInterfaceFn inputsystem	 = nullptr;
	CreateInterfaceFn materialsystem = nullptr;
	CreateInterfaceFn studiorender	 = nullptr;
	CreateInterfaceFn vphysics	 = nullptr;
}; // namespace factories

template <typename T> bool GetInterface(T *&out, CreateInterfaceFn factory, const char *name)
{
	if (out)
		return true;

	out = reinterpret_cast<T *>(factory(name, nullptr));

	if (out == nullptr)
	{
		std::fprintf(stderr, "[!] Skill Issue Error: Couldn't get interface '%s'!\n", name);
		return false;
	}

	return true;
}

// Returns match + offset, or 0 if the signature was not found.
// The offset is applied only after the check, otherwise a failed scan would look valid.
static std::uintptr_t FindSig(const char* module_name, const char* signature, const char* name, std::ptrdiff_t offset = 0)
{
	const auto match = reinterpret_cast<std::uintptr_t>(sigscan_module(module_name, signature));
	if (!match)
	{
		std::fprintf(stderr, "[!] Skill Issue Error: Signature for '%s' not found in %s!\n", name, module_name);
		return 0;
	}

	return match + offset;
}

// is_object = false: the resolved address is a global pointer variable, read it once (ClientMode, GlobalVars, CInput).
// is_object = true:  the resolved address is the object itself (gHUD).
template <typename T>
static bool GetGlobalInterface(T*& out, const char* module_name, const char* signature, const char* interface_name, bool is_object = false, std::ptrdiff_t offset = 0)
{
	const std::uintptr_t sig_address = FindSig(module_name, signature, interface_name, offset);
	if (!sig_address)
		return false;

	const std::uintptr_t resolved_addr = RelToAbs(sig_address);

	if (is_object)
		out = reinterpret_cast<T*>(resolved_addr);
	else
		out = *reinterpret_cast<T**>(resolved_addr);

	if (!out)
	{
		std::fprintf(stderr, "[!] Skill Issue Error: Interface '%s' resolved to nullptr!\n", interface_name);
		return false;
	}

	return true;
}

static bool init_factory(const char* dll, CreateInterfaceFn& out)
{
	void* lib = dlopen(dll, RTLD_NOLOAD | RTLD_NOW);
	if (lib == nullptr)
	{
		std::fprintf(stderr, "[!] Skill Issue Error: dll '%s' is nullptr!\n", dll);
		return false;
	}

	void* interface_name_ptr = dlsym(lib, "CreateInterface");
	if (interface_name_ptr == nullptr)
	{
		std::fprintf(stderr, "[!] Skill Issue Error: Couldn't get CreateInterface of dll '%s'\n", dll);
		return false;
	}

	out = reinterpret_cast<CreateInterfaceFn>(interface_name_ptr);
	return true;
}

bool init_factories(void)
{
	if (!init_factory("./bin/linux64/engine.so", factories::engine))
		return false;

	if (!init_factory("./tf/bin/linux64/client.so", factories::client))
		return false;

	if (!init_factory("./bin/linux64/libvstdlib.so", factories::vstdlib))
		return false;

	if (!init_factory("./bin/linux64/vgui2.so", factories::vgui2))
		return false;

	if (!init_factory("./bin/linux64/vguimatsurface.so", factories::surface))
		return false;

	if (!init_factory("./bin/linux64/inputsystem.so", factories::inputsystem))
		return false;

	if (!init_factory("./bin/linux64/materialsystem.so", factories::materialsystem))
		return false;

	if (!init_factory("./bin/linux64/studiorender.so", factories::studiorender))
		return false;

	if (!init_factory("./bin/linux64/vphysics.so", factories::vphysics))
		return false;

	return true;
}

bool init_interfaces()
{
	if (!GetInterface(interfaces::Engine, factories::engine, "VEngineClient014"))
		return false;

	if (!GetInterface(interfaces::EngineVGui, factories::engine, "VEngineVGui002"))
		return false;

	if (!GetInterface(interfaces::ClientDLL, factories::client, "VClient017"))
		return false;

	if (!GetInterface(interfaces::Cvar, factories::vstdlib, "VEngineCvar004"))
		return false;

	if (!GetInterface(interfaces::VGui, factories::vgui2, "VGUI_Panel009"))
		return false;

	if (!GetInterface(interfaces::Surface, factories::surface, "VGUI_Surface030"))
		return false;

	if (!GetInterface(interfaces::EntityList, factories::client, "VClientEntityList003"))
		return false;

	if (!GetInterface(interfaces::RenderView, factories::engine, "VEngineRenderView014"))
		return false;

	if (!GetInterface(interfaces::InputSystem, factories::inputsystem, "InputSystemVersion001"))
		return false;

	if (!GetInterface(interfaces::EngineTrace, factories::engine, "EngineTraceClient003"))
		return false;

	if (!GetInterface(interfaces::MaterialSystem, factories::materialsystem, "VMaterialSystem082"))
		return false;

	if (!GetInterface(interfaces::Prediction, factories::client, "VClientPrediction001"))
		return false;

	if (!GetInterface(interfaces::StudioRender, factories::studiorender, "VStudioRender025"))
		return false;

	if (!GetInterface(interfaces::ModelRender, factories::engine, "VEngineModel016"))
		return false;

	if (!GetInterface(interfaces::ModelInfoClient, factories::engine, "VModelInfoClient006"))
		return false;

	if (!GetInterface(interfaces::Physics, factories::vphysics, VPHYSICS_INTERFACE_VERSION))
		return false;

	if (!GetInterface(interfaces::PhysicsCollision, factories::vphysics, VPHYSICS_COLLISION_INTERFACE_VERSION))
		return false;

	if (!GetInterface(interfaces::VGuiLocalize, factories::vgui2, "VGUI_Localize005"))
		return false;

	if (!GetInterface(interfaces::partition, factories::engine, "SpatialPartition001"))
		return false;

	{
		void *vstdlib = dlopen("./bin/linux64/libvstdlib.so", RTLD_NOLOAD | RTLD_NOW);
		if (!vstdlib)
			return false;

		typedef IKeyValuesSystem *(*KeyValuesSystemFn)();
		KeyValuesSystemFn GetKeyValuesSystem = reinterpret_cast<KeyValuesSystemFn>(dlsym(vstdlib, "KeyValuesSystem"));
		if (!GetKeyValuesSystem)
		{
			std::fprintf(stderr, "[!] Skill Issue Error: Couldn't get symbol 'KeyValuesSystem'!\n");
			return false;
		}

		interfaces::KeyValuesSystem = GetKeyValuesSystem();
		if (!interfaces::KeyValuesSystem)
			return false;
	}

	return true;
}

bool init_global_interfaces()
{
	// The trailing "48 8B 07 FF 60 58" makes this unique; the shorter form matched three places.
	if (!GetGlobalInterface(interfaces::ClientMode, "client.so", "48 8D 05 ? ? ? ? 40 0F B6 F6 48 8B 38 48 8B 07 FF 60 58", "ClientMode"))
		return false;

	if (!GetGlobalInterface(interfaces::GlobalVars, "client.so", "4C 8D 15 ? ? ? ? 49 8B 02", "GlobalVars"))
		return false;

	AttributeHookValue = reinterpret_cast<AttributeHookValueFn>(FindSig("client.so", "F3 0F 11 45 AC 48 89 55 98", "AttributeHookValue", -0x1E));
	if (!AttributeHookValue)
		return false;

	if (!GetGlobalInterface(interfaces::CInput, "client.so", "48 8D 05 ? ? ? ? 48 8B 38 48 8B 07 FF 90 ? ? ? ? 48 8D 15 ? ? ? ? 84 C0", "CInput"))
		return false;

	{
		// match - 0x22 is "lea r13, [ClientState]"
		const std::uintptr_t lea = FindSig("engine.so", "BE 0C 00 00 00 48 89 C7", "ClientState", -0x22);
		if (!lea)
			return false;

		interfaces::ClientState = reinterpret_cast<CClientState*>(RelToAbs(lea, 3, 7));
	}

	/*
	xref:	HL2_KILL_ODESSAGUNSHIP
	or 	Test Notification Message A (1/10)
	or	Test Message B

	very conveniently placed LEA right where I want it :))
                               undefined achievement_notification_test_command_callback()
             undefined         <UNASSIGNED>   <RETURN>
                             achievement_notification_test_command_callback  XREF[3]:     _INIT_27:0154177c(*), 024582a4,
                                                                                          024e81a4(*)
        015d25f0 48 8D 3D        LEA        RDI,[gHUD]                                       = ??
                 69 EA 97 01
        015d25f7 55              PUSH       RBP
        015d25f8 48 8D 35        LEA        RSI,[s_CAchievementNotificationPanel_023277f9]   = "CAchievementNotificationPanel"
                 FA 51 D5 00
        015d25ff 48 89 E5        MOV        RBP,RSP
        015d2602 E8 09 5B        CALL       FUN_01708110                                     undefined FUN_01708110()
                 13 00
	*/

	// gHUD is a global object, not a pointer, so no extra dereference (is_object = true)
	if (!GetGlobalInterface(interfaces::gHUD, "client.so", "48 8D 3D ? ? ? ? 55 48 8D 35 ? ? ? ? 48 89 E5 E8 ? ? ? ? 48 85 C0 74 ? F6 05 ? ? ? ? 01", "gHUD", true))
		return false;

	const std::uintptr_t CEngineClient_vfunction125 = FindSig("engine.so", "55 48 89 E5 53 48 83 EC 08 48 8D 1D ? ? ? ? 48 8B 3B 48 8B 07 FF 50 20 84 C0 74 ? 48 8B 3B 48 8B 07", "CEngineClient_vfunction125");
	if (!CEngineClient_vfunction125)
		return false;

	interfaces::DemoRecorder = *reinterpret_cast<IDemoRecorder**>(RelToAbs(CEngineClient_vfunction125 + 0x9));
	if (!interfaces::DemoRecorder)
	{
		std::fprintf(stderr, "[!] Skill Issue Error: DemoRecorder pointer resolved to nullptr!\n");
		return false;
	}

	interfaces::DemoPlayer = *reinterpret_cast<IDemoPlayer**>(RelToAbs(CEngineClient_vfunction125 + 0x26));
	if (!interfaces::DemoPlayer)
	{
		std::fprintf(stderr, "[!] Skill Issue Error: DemoPlayer pointer resolved to nullptr!\n");
		return false;
	}

	return true;
}

bool InitializeInterfaces()
{
	if (!init_factories())
		return false;

	if (!init_interfaces())
		return false;

	if (!init_global_interfaces())
		return false;

	return true;
}
