/**
 * @version v1
 * @summary Audits WaterBody SingleLayerWater shading models, underwater post-process materials, and Gerstner wave spectrum counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WaterSystem
 *
 * check-water-material-single-layer-waves
 */
/**
 * @begin check-water-material-single-layer-waves
 * @summary Inspects WaterBody surface materials, underwater post-process bindings, and UWaterWavesAsset Gerstner wave counts for GPU budget compliance.
 * @topic CodeMode
 */
TArray<AWaterBody> WaterBodies;
WaterSystem::GetAllWaterBodies(WaterBodies);

int32 MissingSurfaceMatCount = 0;
int32 WrongShadingModelCount = 0;
int32 MissingUnderwaterMatCount = 0;
int32 HighWaveCountBodies = 0;
FJsonArray MaterialReports;

for (int32 Index = 0; Index < WaterBodies.Num(); ++Index)
{
	AWaterBody Body = WaterBodies[Index];
	if (Body == nullptr)
	{
		continue;
	}

	UMaterialInterface WaterMat = WaterSystem::GetWaterMaterial(Body);
	UMaterialInterface UnderwaterMat = WaterSystem::GetUnderwaterPostProcessMaterial(Body);
	int32 GerstnerWaveCount = WaterSystem::GetGerstnerWaveCount(Body);

	FJsonArray Warnings;
	if (WaterMat == nullptr)
	{
		MissingSurfaceMatCount += 1;
		Warnings.AddString("WaterBody has no surface WaterMaterial assigned.");
	}
	else if (!WaterSystem::IsSingleLayerWaterMaterial(WaterMat))
	{
		WrongShadingModelCount += 1;
		Warnings.AddString(FString::Format("WaterMaterial '{}' does not use MSM_SingleLayerWater shading model.", WaterMat.GetName()));
	}

	if (UnderwaterMat == nullptr)
	{
		MissingUnderwaterMatCount += 1;
		Warnings.AddString("Missing UnderwaterPostProcessMaterial; submerged camera will lack fog and refraction.");
	}
	if (GerstnerWaveCount > 16)
	{
		HighWaveCountBodies += 1;
		Warnings.AddString(FString::Format("Gerstner wave count ({}) exceeds 16-wave vertex displacement budget.", GerstnerWaveCount));
	}

	FJsonObject Entry;
	Entry.SetStringField("waterBody", Body.GetActorNameOrLabel());
	Entry.SetStringField("waterMaterial", WaterMat != nullptr ? WaterMat.GetName() : "None");
	Entry.SetBoolField("hasUnderwaterMaterial", UnderwaterMat != nullptr);
	Entry.SetNumberField("gerstnerWaveCount", GerstnerWaveCount);
	Entry.SetArrayField("warnings", Warnings);
	MaterialReports.AddObject(Entry);
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} WaterBody materials: {} non-SLW, {} missing underwater PP, {} >16 waves.", WaterBodies.Num(), WrongShadingModelCount, MissingUnderwaterMatCount, HighWaveCountBodies);

FJsonObject Report;
Report.SetNumberField("waterBodyCount", WaterBodies.Num());
Report.SetNumberField("missingSurfaceMatCount", MissingSurfaceMatCount);
Report.SetNumberField("wrongShadingModelCount", WrongShadingModelCount);
Report.SetNumberField("missingUnderwaterMatCount", MissingUnderwaterMatCount);
Report.SetNumberField("highWaveCountBodies", HighWaveCountBodies);
Report.SetArrayField("waterBodies", MaterialReports);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
