/**
 * @version v1
 * @summary Batch reparents AnimBlueprint assets onto a shared AngelScript UAnimInstance base class and verifies AnimGraph Fast-Path health.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-reparent-anim-b-ps-to-as-anim-instance
 */
/**
 * @begin batch-reparent-anim-b-ps-to-as-anim-instance
 * @summary Reparents locomotion AnimBlueprints to an AngelScript UAnimInstance subclass, recompiles, and checks for AnimGraph Fast-Path regressions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animation/Locomotion"), Assets, true);

UClass TargetASAnimClass = FindObject<UClass>(nullptr, "/Script/AngelscriptCode.ASLocomotionAnimInstance");

int32 ReparentedAnimBPs = 0;
int32 FastPathWarningsTotal = 0;
int32 CompileErrorCount = 0;
FJsonArray AnimMigrationReport;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("AnimBlueprint"))
	{
		continue;
	}

	UAnimBlueprint AnimBP = Cast<UAnimBlueprint>(Asset.GetAsset());
	if (AnimBP == nullptr || TargetASAnimClass == nullptr)
	{
		continue;
	}

	if (AnimBP.ParentClass != nullptr && AnimBP.ParentClass.IsChildOf(TargetASAnimClass))
	{
		continue;
	}

	int32 PreNonFastPath = AnimAudit::CheckAnimGraphFastPath(AnimBP);

	AnimBP.Modify();
	AnimBP.ParentClass = TargetASAnimClass;
	FBlueprintEditorUtils::RefreshAllNodes(AnimBP);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(AnimBP);
	FKismetEditorUtilities::CompileBlueprint(AnimBP);

	int32 PostNonFastPath = AnimAudit::CheckAnimGraphFastPath(AnimBP);
	bool bCompiledOk = AnimBP.Status != BS_Error;
	if (!bCompiledOk)
	{
		CompileErrorCount += 1;
	}
	else
	{
		ReparentedAnimBPs += 1;
	}

	FastPathWarningsTotal += PostNonFastPath;

	FJsonObject Entry;
	Entry.SetStringField("animBlueprint", Asset.PackageName.ToString());
	Entry.SetBoolField("compiledClean", bCompiledOk);
	Entry.SetNumberField("preNonFastPathNodes", PreNonFastPath);
	Entry.SetNumberField("postNonFastPathNodes", PostNonFastPath);
	AnimMigrationReport.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("reparentedAnimBPs", ReparentedAnimBPs);
Report.SetNumberField("compileErrorCount", CompileErrorCount);
Report.SetNumberField("postMigrationFastPathWarnings", FastPathWarningsTotal);
Report.SetArrayField("details", AnimMigrationReport);

UE_LOGFMT(LogAngelscript, Log, "Reparented {} AnimBlueprints to ASLocomotionAnimInstance ({} errors, {} Fast-Path warnings).", ReparentedAnimBPs, CompileErrorCount, FastPathWarningsTotal);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
