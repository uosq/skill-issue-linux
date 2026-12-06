#include "../sdk/definitions/imaterial.h"

#include "../features/hookmanager/hookmanager.hpp"
#include "../features/MaterialManager/materialmanager.h"

INIT_HOOK(CMaterial_Uncache, void, (IMaterial* mat, bool bPreserveVars), "materialsystem.so", "55 48 89 E5 41 56 41 55 41 89 F5 41 54 53")
{
	const char* name = mat->GetName();

	if (name == nullptr) return;

	if (features::materials.DoesMaterialExist(name))
		return;

	original_CMaterial_Uncache(mat, bPreserveVars);
}
