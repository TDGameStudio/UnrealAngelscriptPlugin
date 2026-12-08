/**
 * @version v1
 * @summary Batch reparents ActorComponent Blueprints to an AngelScript component base class and recompiles all dependent Actor Blueprints.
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
 * batch-reparent-component-blueprints-to-as-base
 */
/**
 * @begin batch-reparent-component-blueprints-to-as-base
 * @summary Reparents component Blueprints under /Game/Components onto an AngelScript base, preserves replication defaults, and recompiles referencers.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Components"), Assets, true);

UClass TargetASCompClass = FindObject<UClass>(nullptr, "/Script/AngelscriptCode.ASGameplayComponentBase");
FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

int32 ReparentedComponents = 0;
int32 RecompiledReferencers = 0;
TSet<FName> ReferencersToRecompile;
FJsonArray MigratedCompList;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.ParentClass == nullptr || TargetASCompClass == nullptr)
	{
		continue;
	}

	if (!BP.ParentClass.IsChildOf(UActorComponent::StaticClass()) || BP.ParentClass.IsChildOf(TargetASCompClass))
	{
		continue;
	}

	UActorComponent OldCompCDO = BP.GeneratedClass != nullptr ? Cast<UActorComponent>(BP.GeneratedClass.GetDefaultObject(false)) : nullptr;
	bool bWasReplicated = OldCompCDO != nullptr && OldCompCDO.GetIsReplicated();
	bool bWasAutoActivate = OldCompCDO != nullptr && OldCompCDO.bAutoActivate;

	BP.Modify();
	BP.ParentClass = TargetASCompClass;
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	FKismetEditorUtilities::CompileBlueprint(BP);

	UActorComponent NewCompCDO = BP.GeneratedClass != nullptr ? Cast<UActorComponent>(BP.GeneratedClass.GetDefaultObject(false)) : nullptr;
	if (NewCompCDO != nullptr)
	{
		NewCompCDO.Modify();
		NewCompCDO.SetIsReplicated(bWasReplicated);
		NewCompCDO.bAutoActivate = bWasAutoActivate;
	}

	TArray<FName> Refs;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Refs);
	for (int32 RIdx = 0; RIdx < Refs.Num(); ++RIdx)
	{
		ReferencersToRecompile.Add(Refs[RIdx]);
	}

	ReparentedComponents += 1;
	FJsonObject Item;
	Item.SetStringField("componentBlueprint", Asset.PackageName.ToString());
	Item.SetBoolField("preservedReplication", bWasReplicated);
	Item.SetNumberField("dependentPackageCount", Refs.Num());
	MigratedCompList.AddObject(Item);
}

for (FName RefPkg : ReferencersToRecompile)
{
	TArray<FAssetData> RefAssets;
	IAssetRegistry::GetAssetsByPackageName(RefPkg, RefAssets);
	for (int32 AIdx = 0; AIdx < RefAssets.Num(); ++AIdx)
	{
		UBlueprint RefBP = Cast<UBlueprint>(RefAssets[AIdx].GetAsset());
		if (RefBP != nullptr)
		{
			FKismetEditorUtilities::CompileBlueprint(RefBP);
			RecompiledReferencers += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("reparentedComponents", ReparentedComponents);
Report.SetNumberField("recompiledReferencers", RecompiledReferencers);
Report.SetArrayField("migratedComponents", MigratedCompList);

UE_LOGFMT(LogAngelscript, Log, "Reparented {} ActorComponent Blueprints to ASGameplayComponentBase and recompiled {} dependent Blueprints.", ReparentedComponents, RecompiledReferencers);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
