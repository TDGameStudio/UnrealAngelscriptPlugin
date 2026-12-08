/**
 * @version v1
 * @summary Audits ALandscape non-destructive edit layer stacks for excessive depth, hidden dead layers, and invalid blend alphas.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * inspect-landscape-edit-layer-alpha-blend
 */
/**
 * @begin inspect-landscape-edit-layer-alpha-blend
 * @summary Iterates ALandscape edit layers via ULandscapeInfo and flags hidden unused layers or stacks exceeding six edit layers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape edit layer stack audit.");
}

const int32 MaxRecommendedEditLayers = 6;
TArray<ALandscape> Landscapes;
GetAllActorsOfClass(Landscapes);

FJsonArray LandscapeReports;
int32 FlaggedLandscapeCount = 0;

for (int32 Index = 0; Index < Landscapes.Num(); ++Index)
{
	ALandscape Landscape = Landscapes[Index];
	if (Landscape == nullptr)
	{
		continue;
	}

	int32 LayerCount = Landscape.GetLayerCount();
	int32 HiddenCount = 0;
	int32 LockedCount = 0;
	int32 NegativeAlphaCount = 0;
	FJsonArray LayerDetails;

	for (int32 LayerIdx = 0; LayerIdx < LayerCount; ++LayerIdx)
	{
		FLandscapeLayer Layer = Landscape.GetLayerConst(LayerIdx);
		if (!Layer.bVisible)
		{
			HiddenCount += 1;
		}
		if (Layer.bLocked)
		{
			LockedCount += 1;
		}
		if (Layer.HeightmapAlpha < 0.0f || Layer.WeightmapAlpha < 0.0f)
		{
			NegativeAlphaCount += 1;
		}

		FJsonObject LayerObj;
		LayerObj.SetStringField("name", FString::Format("{}", Layer.Name));
		LayerObj.SetBoolField("visible", Layer.bVisible);
		LayerObj.SetBoolField("locked", Layer.bLocked);
		LayerObj.SetNumberField("heightmapAlpha", Layer.HeightmapAlpha);
		LayerObj.SetNumberField("weightmapAlpha", Layer.WeightmapAlpha);
		LayerDetails.AddObject(LayerObj);
	}

	bool bFlagged = (LayerCount > MaxRecommendedEditLayers) || (HiddenCount > 0) || (NegativeAlphaCount > 0);
	if (bFlagged)
	{
		FlaggedLandscapeCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("landscapeLabel", Landscape.GetActorNameOrLabel());
	Entry.SetBoolField("canHaveLayersContent", Landscape.CanHaveLayersContent());
	Entry.SetNumberField("editLayerCount", LayerCount);
	Entry.SetNumberField("hiddenLayerCount", HiddenCount);
	Entry.SetNumberField("lockedLayerCount", LockedCount);
	Entry.SetNumberField("negativeAlphaCount", NegativeAlphaCount);
	Entry.SetArrayField("layers", LayerDetails);
	LandscapeReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("landscapeCount", Landscapes.Num());
Report.SetNumberField("maxRecommendedEditLayers", MaxRecommendedEditLayers);
Report.SetNumberField("flaggedLandscapeCount", FlaggedLandscapeCount);
Report.SetArrayField("landscapes", LandscapeReports);

if (FlaggedLandscapeCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} landscapes with oversized, hidden, or negative-alpha edit layer stacks.", FlaggedLandscapeCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited edit layer stacks on {} landscapes with healthy configurations.", Landscapes.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
