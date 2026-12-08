#include "as_unreal_runtime_hooks.h"

BEGIN_AS_NAMESPACE

namespace
{
	asSUnrealRuntimeHooks GUnrealRuntimeHooks;
}

void asRegisterUnrealRuntimeHooks(const asSUnrealRuntimeHooks& Hooks)
{
	GUnrealRuntimeHooks = Hooks;
}

const asSUnrealRuntimeHooks& asGetUnrealRuntimeHooks()
{
	return GUnrealRuntimeHooks;
}

END_AS_NAMESPACE
