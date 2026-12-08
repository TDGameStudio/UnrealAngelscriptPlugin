/**
 * @version v1
 * @summary Detect Nanite visbuffer overdraw spikes and small-triangle density hotspots from runtime GPU telemetry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-nanite-overdraw-hotspots
 */
/**
 * @begin check-nanite-overdraw-hotspots
 * @summary Reads Nanite overdraw histogram buckets and sub-pixel triangle ratios to flag runtime camera views exceeding overdraw budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Nanite overdraw hotspot detection.");
}

auto OverdrawStats = NaniteDebug::GetOverdrawStats(World);
float64 AvgOverdraw = OverdrawStats.TotalScreenPixels > 0
	? float64(OverdrawStats.TotalRasterizedPixels) / float64(OverdrawStats.TotalScreenPixels)
	: 0.0;
float64 SubPixelTriPct = OverdrawStats.TotalRasterizedTriangles > 0
	? (float64(OverdrawStats.SubPixelTriangles) / float64(OverdrawStats.TotalRasterizedTriangles)) * 100.0
	: 0.0;

FJsonArray HotspotInstances;
int32 HighOverdrawCount = 0;
for (int32 Idx = 0; Idx < OverdrawStats.InstanceHotspots.Num(); ++Idx)
{
	auto Entry = OverdrawStats.InstanceHotspots[Idx];
	if (Entry.PeakOverdrawLayers >= 6 || Entry.AvgPixelsPerCluster < 64.0)
	{
		HighOverdrawCount += 1;
		if (HotspotInstances.Num() < 25)
		{
			FJsonObject Item;
			Item.SetStringField("actorName", Entry.ActorName);
			Item.SetStringField("meshPath", Entry.StaticMeshPath);
			Item.SetNumberField("peakOverdrawLayers", Entry.PeakOverdrawLayers);
			Item.SetNumberField("avgPixelsPerCluster", Entry.AvgPixelsPerCluster);
			Item.SetNumberField("maskedOverlapPixels", Entry.MaskedOverlapPixels);
			HotspotInstances.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("averageOverdraw", AvgOverdraw);
Report.SetNumberField("maxOverdrawLayers", OverdrawStats.MaxOverdrawLayers);
Report.SetNumberField("pixelsAbove4xOverdrawPct", OverdrawStats.PixelsAbove4xPct);
Report.SetNumberField("subPixelTrianglePct", SubPixelTriPct);
Report.SetNumberField("hotspotInstanceCount", HighOverdrawCount);
Report.SetBoolField("overdrawBudgetExceeded", AvgOverdraw > 2.5 || OverdrawStats.PixelsAbove4xPct > 12.0);
Report.SetArrayField("hotspotInstances", HotspotInstances);

UE_LOGFMT(LogAngelscript, Log, "Nanite overdraw audit: avg={}x, max={}x, sub-pixel tris={}%, hotspots={}.", AvgOverdraw, OverdrawStats.MaxOverdrawLayers, SubPixelTriPct, HighOverdrawCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
