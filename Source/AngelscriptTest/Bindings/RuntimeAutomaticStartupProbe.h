#pragma once
#include "CoreMinimal.h"
namespace AngelscriptTest
{
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
	void InstallRuntimeStartupProbe();
	void ShutdownRuntimeStartupProbe();
#else
	inline void InstallRuntimeStartupProbe() {}
	inline void ShutdownRuntimeStartupProbe() {}
#endif
}
