#include "AngelscriptBinds.h"
#include "Engine/Engine.h"
#include "Math/UnrealMathUtility.h"
#include "UObject/GarbageCollection.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

// Preserve the retained Coverage GC helper behavior in the replacement test module.
static void CoverageGCCollectGarbageNow()
{
	CollectGarbage(RF_NoFlags, true);
}

static void CoverageGCForceGarbageCollectionNow()
{
	if (GEngine == nullptr)
	{
		CoverageGCCollectGarbageNow();
		return;
	}

	GEngine->ForceGarbageCollection(true);

	const uint64 LastGFrameCounter = GFrameCounter;
	do
	{
		GFrameCounter = FMath::Rand();
	} while (GFrameCounter == LastGFrameCounter);

	GEngine->ConditionalCollectGarbage();
	GFrameCounter = LastGFrameCounter;
}

AS_FORCE_LINK const FAngelscriptBind Bind_ReplacementCoverageGcHelpers(
	TEXT("AngelscriptTest.CoverageGC"), EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) return;
		FAngelscriptBinds::FNamespace Namespace(Binds, "CoverageGC");
		Binds.BindGlobalFunctionForTarget("void CollectGarbageNow()", &CoverageGCCollectGarbageNow);
		Binds.BindGlobalFunctionForTarget("void ForceGarbageCollectionNow()", &CoverageGCForceGarbageCollectionNow);
	});

#endif
