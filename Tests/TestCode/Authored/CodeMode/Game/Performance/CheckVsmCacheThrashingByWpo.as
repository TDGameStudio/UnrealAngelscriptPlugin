/**
 * @version v1
 * @summary Audit Virtual Shadow Map cache thrashing caused by World Position Offset primitives lacking WPO shadow distance cutoffs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-vsm-cache-thrashing-by-wpo
 */
/**
 * @begin check-vsm-cache-thrashing-by-wpo
 * @summary Cross-references VSMDebug WPO invalidation counters with component WPO disable distances to quantify shadow cache thrashing.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for VSM WPO cache thrashing audit.");
}

auto WpoShadowStats = VSMDebug::GetWpoInvalidationStats(World);
int32 GlobalWpoShadowCutoff = Console::FindCVar("r.Shadow.Virtual.Cache.InvalidateUseHZB").GetInt();

int32 UncappedWpoPrimCount = 0;
int32 TotalWpoInvalidatedPages = 0;
FJsonArray WorstWpoPrims;

for (int32 Idx = 0; Idx < WpoShadowStats.Primitives.Num(); ++Idx)
{
	auto Prim = WpoShadowStats.Primitives[Idx];
	TotalWpoInvalidatedPages += Prim.InvalidatedPagesThisFrame;

	if (Prim.WpoDisableDistance <= 0.0f)
	{
		UncappedWpoPrimCount += 1;
	}

	if (Prim.InvalidatedPagesThisFrame >= 4 && WorstWpoPrims.Num() < 25)
	{
		FJsonObject Item;
		Item.SetStringField("actorName", Prim.ActorName);
		Item.SetStringField("meshPath", Prim.MeshAssetPath);
		Item.SetNumberField("invalidatedPagesThisFrame", Prim.InvalidatedPagesThisFrame);
		Item.SetNumberField("wpoDisableDistanceCm", Prim.WpoDisableDistance);
		Item.SetNumberField("distanceToCameraCm", Prim.DistanceToCameraCm);
		WorstWpoPrims.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("wpoShadowPrimitiveCount", WpoShadowStats.Primitives.Num());
Report.SetNumberField("uncappedWpoPrimitives", UncappedWpoPrimCount);
Report.SetNumberField("totalWpoInvalidatedPages", TotalWpoInvalidatedPages);
Report.SetNumberField("invalidateUseHzbCvar", GlobalWpoShadowCutoff);
Report.SetArrayField("worstWpoShadowPrimSamples", WorstWpoPrims);

UE_LOGFMT(LogAngelscript, Log, "VSM WPO thrashing audit: {} pages invalidated across {} WPO primitives ({} uncapped).", TotalWpoInvalidatedPages, WpoShadowStats.Primitives.Num(), UncappedWpoPrimCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
