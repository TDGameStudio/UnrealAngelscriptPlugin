/**
 * @version v1
 * @summary Detect per-frame Virtual Shadow Map cache invalidation hotspot actors thrashing static and dynamic shadow pages.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-vsm-invalidation-hotspots
 */
/**
 * @begin check-vsm-invalidation-hotspots
 * @summary Aggregates VSMDebug per-primitive page invalidations to pinpoint moving, bounds-changing, or WPO actors invalidating shadow caches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for VSM invalidation hotspot detection.");
}

auto Hotspots = VSMDebug::GetInvalidationHotspots(World);
int32 TotalStaticInvalidations = 0;
int32 TotalDynamicInvalidations = 0;
TMap<FString, int32> ReasonHistogram;
FJsonArray TopOffenders;

for (int32 Idx = 0; Idx < Hotspots.Num(); ++Idx)
{
	auto Entry = Hotspots[Idx];
	TotalStaticInvalidations += Entry.StaticPagesInvalidated;
	TotalDynamicInvalidations += Entry.DynamicPagesInvalidated;

	int32 PrevReason = ReasonHistogram.Contains(Entry.InvalidationReason) ? ReasonHistogram[Entry.InvalidationReason] : 0;
	ReasonHistogram.Add(Entry.InvalidationReason, PrevReason + Entry.StaticPagesInvalidated + Entry.DynamicPagesInvalidated);

	if ((Entry.StaticPagesInvalidated >= 8 || Entry.DynamicPagesInvalidated >= 24) && TopOffenders.Num() < 30)
	{
		FJsonObject Item;
		Item.SetStringField("actorName", Entry.ActorName);
		Item.SetStringField("componentName", Entry.ComponentName);
		Item.SetStringField("invalidationReason", Entry.InvalidationReason);
		Item.SetNumberField("staticPagesInvalidated", Entry.StaticPagesInvalidated);
		Item.SetNumberField("dynamicPagesInvalidated", Entry.DynamicPagesInvalidated);
		Item.SetNumberField("boundsRadiusCm", Entry.BoundsRadiusCm);
		TopOffenders.AddObject(Item);
	}
}

FJsonObject ReasonJson;
for (auto& __Pair : ReasonHistogram)
{
	auto Reason = __Pair.Key;
	auto Pages = __Pair.Value;
	ReasonJson.SetNumberField(Reason, Pages);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("invalidatingPrimitiveCount", Hotspots.Num());
Report.SetNumberField("totalStaticPagesInvalidated", TotalStaticInvalidations);
Report.SetNumberField("totalDynamicPagesInvalidated", TotalDynamicInvalidations);
Report.SetObjectField("invalidationsByReason", ReasonJson);
Report.SetArrayField("topInvalidationHotspots", TopOffenders);

UE_LOGFMT(LogAngelscript, Log, "VSM invalidation audit: {} static and {} dynamic pages invalidated across {} primitives.", TotalStaticInvalidations, TotalDynamicInvalidations, Hotspots.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
