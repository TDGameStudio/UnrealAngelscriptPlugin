/**
 * @version v1
 * @summary Batch reparents Actor Blueprints onto an AngelScript base class with CDO property snapshot preservation and compile verification.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * batch-reparent-actor-blueprints-to-as-base
 */
/**
 * @begin batch-reparent-actor-blueprints-to-as-base
 * @summary Snapshots CDO overrides, reparents eligible Actor Blueprints to an AngelScript base class, restores overrides, and validates compilation.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Interactables"), Assets, true);

UClass TargetASBase = FindObject<UClass>(nullptr, "/Script/AngelscriptCode.ASInteractableActorBase");
TArray<FString> PropertiesToPreserve;
PropertiesToPreserve.Add("InteractionRadius");
PropertiesToPreserve.Add("InteractionPromptText");
PropertiesToPreserve.Add("bRequiresLineOfSight");

int32 ReparentedCount = 0;
int32 SkippedAlreadyDerived = 0;
int32 FailedCompileCount = 0;
FJsonArray MigrationResults;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.ParentClass == nullptr || TargetASBase == nullptr)
	{
		continue;
	}

	if (BP.ParentClass.IsChildOf(TargetASBase))
	{
		SkippedAlreadyDerived += 1;
		continue;
	}

	UObject OldCDO = BP.GeneratedClass != nullptr ? BP.GeneratedClass.GetDefaultObject(false) : nullptr;
	TMap<FString, FString> SavedPropText;
	if (OldCDO != nullptr)
	{
		for (int32 PIdx = 0; PIdx < PropertiesToPreserve.Num(); ++PIdx)
		{
			FString PropName = PropertiesToPreserve[PIdx];
			FString ValText;
			if (CodeMode::Reflection::GetPropertyText(OldCDO, PropName, ValText))
			{
				SavedPropText.Add(PropName, ValText);
			}
		}
	}

	BP.Modify();
	BP.ParentClass = TargetASBase;
	FBlueprintEditorUtils::RefreshAllNodes(BP);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	FKismetEditorUtilities::CompileBlueprint(BP);

	UObject NewCDO = BP.GeneratedClass != nullptr ? BP.GeneratedClass.GetDefaultObject(false) : nullptr;
	int32 RestoredProps = 0;
	if (NewCDO != nullptr)
	{
		for (auto& __Pair : SavedPropText)
		{
			auto PropName = __Pair.Key;
			auto PropVal = __Pair.Value;
			if (CodeMode::Reflection::SetPropertyText(NewCDO, PropName, PropVal))
			{
				RestoredProps += 1;
			}
		}
	}

	bool bCompileClean = BP.Status != BS_Error;
	if (bCompileClean)
	{
		ReparentedCount += 1;
	}
	else
	{
		FailedCompileCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("blueprint", Asset.PackageName.ToString());
	Entry.SetBoolField("compileClean", bCompileClean);
	Entry.SetNumberField("restoredProperties", RestoredProps);
	MigrationResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("reparentedCount", ReparentedCount);
Report.SetNumberField("skippedAlreadyDerived", SkippedAlreadyDerived);
Report.SetNumberField("failedCompileCount", FailedCompileCount);
Report.SetArrayField("results", MigrationResults);

UE_LOGFMT(LogAngelscript, Log, "Reparented {} Actor Blueprints to ASInteractableActorBase ({} compile failures, {} already migrated).", ReparentedCount, FailedCompileCount, SkippedAlreadyDerived);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
