#pragma once

#include "CoreMinimal.h"
#include "RuntimeJIT/AngelscriptRuntimeJITBackend.h"

namespace FAngelscriptRuntimeJITHelpers
{
	ANGELSCRIPTRUNTIME_API const FAngelscriptRuntimeJITHelperTable* GetHelperTable();
}
