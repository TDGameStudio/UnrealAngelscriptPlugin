/**
 * @version v1
 * @summary Batch-switches USD VariantSet selections across matching prim paths on AUsdStageActor instances and records updated versus unsupported prims.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * batch-switch-usd-prim-variant-sets-by-tag
 */
/**
 * @begin batch-switch-usd-prim-variant-sets-by-tag
 * @summary Queries prims under /World/Props on each AUsdStageActor and switches the LOD VariantSet to GameReady when available.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for USD VariantSet switching.");
}

const FString TargetPrimPrefix = "/World/Props/";
const FString TargetVariantSet = "LOD";
const FString DesiredVariant = "GameReady";

TArray<AActor> StageActors;
GetAllActorsOfClass(AUsdStageActor::StaticClass(), StageActors);

int32 PrimsScanned = 0;
int32 SwitchedCount = 0;
int32 AlreadyMatchedCount = 0;
int32 MissingVariantCount = 0;
FJsonArray SwitchLog;

for (int32 StageIdx = 0; StageIdx < StageActors.Num(); ++StageIdx)
{
	AUsdStageActor StageActor = Cast<AUsdStageActor>(StageActors[StageIdx]);
	if (StageActor == nullptr)
	{
		continue;
	}

	TArray<FString> PrimPaths;
	UsdStageAudit::GetPrimPathsUnderPrefix(StageActor, TargetPrimPrefix, PrimPaths);
	bool bModifiedStage = false;

	for (int32 PrimIdx = 0; PrimIdx < PrimPaths.Num(); ++PrimIdx)
	{
		FString PrimPath = PrimPaths[PrimIdx];
		PrimsScanned += 1;

		TArray<FString> AvailableVariants;
		if (!UsdStageAudit::GetVariantSetNames(StageActor, PrimPath, TargetVariantSet, AvailableVariants))
		{
			continue;
		}

		FString CurrentSelection = UsdStageAudit::GetVariantSelection(StageActor, PrimPath, TargetVariantSet);
		if (CurrentSelection == DesiredVariant)
		{
			AlreadyMatchedCount += 1;
			continue;
		}

		if (!AvailableVariants.Contains(DesiredVariant))
		{
			MissingVariantCount += 1;
			FJsonObject Miss;
			Miss.SetStringField("stage", StageActor.GetActorNameOrLabel());
			Miss.SetStringField("primPath", PrimPath);
			Miss.SetStringField("currentVariant", CurrentSelection);
			Miss.SetStringField("status", "missing_target_variant");
			SwitchLog.AddObject(Miss);
			continue;
		}

		if (!bModifiedStage)
		{
			StageActor.Modify();
			bModifiedStage = true;
		}

		bool bApplied = UsdStageAudit::SetVariantSelection(StageActor, PrimPath, TargetVariantSet, DesiredVariant);
		if (bApplied)
		{
			SwitchedCount += 1;
			FJsonObject Entry;
			Entry.SetStringField("stage", StageActor.GetActorNameOrLabel());
			Entry.SetStringField("primPath", PrimPath);
			Entry.SetStringField("previousVariant", CurrentSelection);
			Entry.SetStringField("newVariant", DesiredVariant);
			Entry.SetStringField("status", "switched");
			SwitchLog.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("primPrefix", TargetPrimPrefix);
Report.SetStringField("variantSet", TargetVariantSet);
Report.SetStringField("desiredVariant", DesiredVariant);
Report.SetNumberField("primsScanned", PrimsScanned);
Report.SetNumberField("switchedCount", SwitchedCount);
Report.SetNumberField("alreadyMatchedCount", AlreadyMatchedCount);
Report.SetNumberField("missingVariantCount", MissingVariantCount);
Report.SetArrayField("entries", SwitchLog);

if (MissingVariantCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Switched {} USD prims to '{}', but {} prims lack that variant.", SwitchedCount, DesiredVariant, MissingVariantCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "USD VariantSet batch update complete: {} switched, {} already '{}'.", SwitchedCount, AlreadyMatchedCount, DesiredVariant);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
