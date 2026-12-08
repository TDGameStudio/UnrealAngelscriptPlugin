/**
 * @version v1
 * @summary Detect close-range primitive components requesting excessive texture VRAM relative to their screen-size contribution.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-over-budget-near-textures
 */
/**
 * @begin check-over-budget-near-textures
 * @summary Evaluates per-component streamed texture memory loads near the active camera to catch oversized 4K materials on small props.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for near-camera texture load audit.");
}

auto CompLoads = StreamingDebug::GetComponentTextureLoads(World);
int32 HeavySmallPropCount = 0;
float64 TotalFlaggedMB = 0.0;
FJsonArray Offenders;

for (int32 Idx = 0; Idx < CompLoads.Num(); ++Idx)
{
	auto Load = CompLoads[Idx];
	if (Load.DistanceToCameraCm > 3000.0f)
	{
		continue;
	}

	bool bSmallButHeavy = Load.ScreenSizeRatio < 0.08f && Load.WantedTextureMemoryMB > 24.0;
	bool bExtremeTexelDensity = Load.WantedTextureMemoryMB > 64.0 && Load.BoundsRadiusCm < 120.0f;

	if (bSmallButHeavy || bExtremeTexelDensity)
	{
		HeavySmallPropCount += 1;
		TotalFlaggedMB += Load.WantedTextureMemoryMB;
		if (Offenders.Num() < 25)
		{
			FJsonObject Item;
			Item.SetStringField("actorName", Load.ActorName);
			Item.SetStringField("componentName", Load.ComponentName);
			Item.SetNumberField("distanceToCameraCm", Load.DistanceToCameraCm);
			Item.SetNumberField("screenSizeRatio", Load.ScreenSizeRatio);
			Item.SetNumberField("boundsRadiusCm", Load.BoundsRadiusCm);
			Item.SetNumberField("wantedTextureMemoryMB", Load.WantedTextureMemoryMB);
			Item.SetNumberField("uniqueTextureCount", Load.UniqueTextureCount);
			Offenders.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("evaluatedComponents", CompLoads.Num());
Report.SetNumberField("heavySmallPropCount", HeavySmallPropCount);
Report.SetNumberField("totalFlaggedWantedMB", TotalFlaggedMB);
Report.SetArrayField("offenderComponents", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Near-camera texture load audit: {} small props requesting {} MB wanted VRAM.", HeavySmallPropCount, TotalFlaggedMB);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
