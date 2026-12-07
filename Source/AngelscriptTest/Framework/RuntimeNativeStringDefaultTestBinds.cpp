#include "AngelscriptBinds.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

static int32 CoverageMutableNativeStringDefault(FString Value)
{
	const bool bExpected = Value == TEXT("default\n\"\\\u5C3E\u5DF4");
	Value.Append(TEXT(" changed in native value parameter"));
	return bExpected ? 1 : 0;
}

AS_FORCE_LINK const FAngelscriptBind Bind_ReplacementNativeStringDefaults(
	TEXT("AngelscriptTest.NativeStringDefaults"), EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) return;
		FAngelscriptBinds::FNamespace Namespace(Binds, "CoverageNativeDefaults");
		Binds.BindGlobalFunctionForTarget(
			"int MutableValue(FString Value = \"default\\n\\\"\\\\\\u5C3E\\u5DF4\")",
			&CoverageMutableNativeStringDefault);
	});

#endif
