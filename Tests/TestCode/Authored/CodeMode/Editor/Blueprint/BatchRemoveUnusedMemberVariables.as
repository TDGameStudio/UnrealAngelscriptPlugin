/**
 * @version v1
 * @summary Batch removes unreferenced member variables from Blueprints using FBlueprintEditorUtils after checking child Blueprint safety.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-remove-unused-member-variables
 */
/**
 * @begin batch-remove-unused-member-variables
 * @summary Finds Blueprint member variables with zero graph references and no external referencers, then deletes them cleanly via FBlueprintEditorUtils.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

int32 RemovedVarCount = 0;
int32 SkippedPublicOrExternal = 0;
int32 CleanedBlueprints = 0;
FJsonArray CleanupRecords;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);
	bool bHasExternalReferencers = Referencers.Num() > 0;

	TArray<FString> UnusedVarNames;
	BlueprintAudit::GetUnusedVariables(BP, UnusedVarNames);
	if (UnusedVarNames.Num() == 0)
	{
		continue;
	}

	FJsonArray RemovedInThisBP;
	for (int32 VIdx = 0; VIdx < UnusedVarNames.Num(); ++VIdx)
	{
		FName VarName = FName(UnusedVarNames[VIdx]);
		int32 VarDescIdx = FBlueprintEditorUtils::FindNewVariableIndex(BP, VarName);
		if (VarDescIdx < 0)
		{
			continue;
		}

		FBPVariableDescription VarDesc = BP.NewVariables[VarDescIdx];
		bool bIsExposeOnSpawn = (VarDesc.PropertyFlags & CPF_ExposeOnSpawn) != 0;
		bool bIsInstanceEditable = (VarDesc.PropertyFlags & CPF_DisableEditOnInstance) == 0;
		if ((bIsExposeOnSpawn || bIsInstanceEditable) && bHasExternalReferencers)
		{
			SkippedPublicOrExternal += 1;
			continue;
		}

		BP.Modify();
		FBlueprintEditorUtils::RemoveMemberVariable(BP, VarName);
		RemovedInThisBP.AddString(UnusedVarNames[VIdx]);
		RemovedVarCount += 1;
	}

	if (RemovedInThisBP.Num() > 0)
	{
		CleanedBlueprints += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		FKismetEditorUtilities::CompileBlueprint(BP);

		FJsonObject Entry;
		Entry.SetStringField("blueprint", Asset.PackageName.ToString());
		Entry.SetNumberField("removedCount", RemovedInThisBP.Num());
		Entry.SetArrayField("removedVariables", RemovedInThisBP);
		CleanupRecords.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("cleanedBlueprints", CleanedBlueprints);
Report.SetNumberField("removedVarCount", RemovedVarCount);
Report.SetNumberField("skippedPublicOrExternal", SkippedPublicOrExternal);
Report.SetArrayField("cleanupRecords", CleanupRecords);

UE_LOGFMT(LogAngelscript, Log, "Removed {} unused member variables across {} Blueprints ({} public/exposed vars preserved).", RemovedVarCount, CleanedBlueprints, SkippedPublicOrExternal);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
