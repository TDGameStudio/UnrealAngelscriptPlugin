/**
 * @version v1
 * @summary Audits WaterBodyRiver flow velocity metadata and landscape edit-layer carving readiness.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WaterSystem
 *
 * check-water-body-river-flow-and-carve
 */
/**
 * @begin check-water-body-river-flow-and-carve
 * @summary Inspects AWaterBodyRiver actors for abnormal flow speeds, uphill river segments, and Landscape edit-layer support when bAffectsLandscape is enabled.
 * @topic CodeMode
 */
TArray<AWaterBodyRiver> Rivers;
WaterSystem::GetAllWaterBodyRivers(Rivers);

TArray<ALandscapeProxy> Landscapes;
GetAllActorsOfClass(Landscapes);

bool bAnyLandscapeHasEditLayers = false;
for (int32 LsIdx = 0; LsIdx < Landscapes.Num(); ++LsIdx)
{
	if (Landscapes[LsIdx] != nullptr && WaterSystem::LandscapeSupportsEditLayers(Landscapes[LsIdx]))
	{
		bAnyLandscapeHasEditLayers = true;
		break;
	}
}

int32 UphillRiverCount = 0;
int32 HighVelocityCount = 0;
int32 CarveWithoutEditLayersCount = 0;
FJsonArray RiverDiagnostics;

for (int32 Index = 0; Index < Rivers.Num(); ++Index)
{
	AWaterBodyRiver River = Rivers[Index];
	if (River == nullptr)
	{
		continue;
	}

	bool bAffectsLandscape = WaterSystem::GetRiverAffectsLandscape(River);
	float MaxVelocity = WaterSystem::GetRiverMaxFlowVelocity(River);
	bool bFlowsUphill = WaterSystem::HasUphillRiverSegment(River, 50.0f);

	FJsonArray Warnings;
	if (bAffectsLandscape && Landscapes.Num() > 0 && !bAnyLandscapeHasEditLayers)
	{
		CarveWithoutEditLayersCount += 1;
		Warnings.AddString("bAffectsLandscape is true but Landscape does not have Edit Layers enabled.");
	}
	if (MaxVelocity > 2500.0f)
	{
		HighVelocityCount += 1;
		Warnings.AddString(FString::Format("Peak river flow velocity ({} cm/s) exceeds 25 m/s physics stability ceiling.", MaxVelocity));
	}
	if (bFlowsUphill)
	{
		UphillRiverCount += 1;
		Warnings.AddString("River spline climbs uphill by more than 50 cm along flow direction.");
	}

	if (Warnings.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("river", River.GetActorNameOrLabel());
		Entry.SetBoolField("affectsLandscape", bAffectsLandscape);
		Entry.SetNumberField("maxFlowVelocity", MaxVelocity);
		Entry.SetBoolField("flowsUphill", bFlowsUphill);
		Entry.SetArrayField("warnings", Warnings);
		RiverDiagnostics.AddObject(Entry);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} WaterBodyRiver actors: {} uphill, {} high-velocity, {} carve conflicts.", Rivers.Num(), UphillRiverCount, HighVelocityCount, CarveWithoutEditLayersCount);

FJsonObject Report;
Report.SetNumberField("riverCount", Rivers.Num());
Report.SetBoolField("landscapeHasEditLayers", bAnyLandscapeHasEditLayers);
Report.SetNumberField("uphillRiverCount", UphillRiverCount);
Report.SetNumberField("highVelocityCount", HighVelocityCount);
Report.SetNumberField("carveWithoutEditLayersCount", CarveWithoutEditLayersCount);
Report.SetArrayField("diagnostics", RiverDiagnostics);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
