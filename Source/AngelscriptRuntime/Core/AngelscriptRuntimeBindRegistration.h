#pragma once

#include "CoreMinimal.h"

/**
 * Ensures every AngelscriptRuntime translation unit that declares FAngelscriptBind
 * registrations is strongly referenced and linked in both Modular DLL and Monolithic
 * static targets (such as LowLevelTests), without linker hacks or pragmas.
 * Idempotent and safe to call multiple times.
 */
ANGELSCRIPTRUNTIME_API void RegisterAngelscriptRuntimeBinds();
