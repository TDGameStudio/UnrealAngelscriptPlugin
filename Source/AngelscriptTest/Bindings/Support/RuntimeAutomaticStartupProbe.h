#pragma once
#include "CoreMinimal.h"
class FAngelscriptRuntime;
class asIScriptEngine;
namespace AngelscriptTest
{
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
	struct FRuntimeStartupObservation
	{
		bool bInstalled = false;
		bool bWaitedForHost = false;
		bool bHostSucceeded = false;
		bool bPublishedAtPostDefault = false;
		bool bPublishedBeforeEngineInit = false;
		bool bExpectedClassAvailable = false;
		const FAngelscriptRuntime* Runtime = nullptr;
		asIScriptEngine* ScriptEngine = nullptr;
	};
	FRuntimeStartupObservation GetRuntimeStartupObservation();
	bool MarkRuntimeAutomaticPIEComplete(const FAngelscriptRuntime* Runtime);
	void InstallRuntimeStartupProbe();
	void ShutdownRuntimeStartupProbe();
#else
	inline void InstallRuntimeStartupProbe() {}
	inline void ShutdownRuntimeStartupProbe() {}
#endif
}
