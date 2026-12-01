#include "../sdk/interfaces/interfaces.h"

#include "../features/hookmanager/hookmanager.hpp"

/*
Honestly I don't even need to hook this
But the warnings are annoying as hell
*/

//xref: DataTable warning: %s

INIT_HOOK_OFFSET(DataTable_Warning, void, (const char* pInMessage, ...), "engine.so", "0F 29 55 90 0F 29 5D A0 0F 29 65 B0 0F 29 6D C0 0F 29 75 D0 0F 29 7D E0 48 8D 9D 40 EF FF FF", -0x3E)
{
	// we will do nothing and be happy
}