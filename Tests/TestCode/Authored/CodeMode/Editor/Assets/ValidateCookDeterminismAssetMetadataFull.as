/**
 * @version v1
 * @summary Verifies that Blueprints and MaterialInstances under /Game/Shipping/ contain required AssetRegistry cook metadata tags before nightly cook starts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * validate-cook-determinism-asset-metadata-full
 */
/**
 * @begin validate-cook-determinism-asset-metadata-full
 * @summary Checks GeneratedClass and ParentClass tags on Blueprints and Parent tag on MaterialInstanceConstants to detect stale or unresaved packages before cooking.
 * @topic CodeMode
 */
TArray<FAssetData> ShippingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Shipping"), ShippingAssets, true);

int32 BlueprintsChecked = 0;
int32 MaterialInstancesChecked = 0;
FJsonArray IncompleteMetadataAssets;

for (int32 Index = 0; Index < ShippingAssets.Num(); ++Index)
{
	FAssetData Asset = ShippingAssets[Index];
	FName ClassName = Asset.AssetClassPath.AssetName;

	if (ClassName == FName("Blueprint") || ClassName == FName("WidgetBlueprint"))
	{
		BlueprintsChecked += 1;
		FString GeneratedClass;
		FString ParentClass;
		bool bHasGen = IAssetRegistry::GetAssetTagValue(Asset, FName("GeneratedClass"), GeneratedClass) && !GeneratedClass.IsEmpty();
		bool bHasParent = IAssetRegistry::GetAssetTagValue(Asset, FName("ParentClass"), ParentClass) && !ParentClass.IsEmpty();
		if (!bHasGen || !bHasParent)
		{
			FJsonObject Issue;
			Issue.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
			Issue.SetStringField("assetClass", FString::Format("{}", ClassName));
			Issue.SetBoolField("missingGeneratedClass", !bHasGen);
			Issue.SetBoolField("missingParentClass", !bHasParent);
			IncompleteMetadataAssets.AddObject(Issue);
		}
	}
	else if (ClassName == FName("MaterialInstanceConstant"))
	{
		MaterialInstancesChecked += 1;
		FString ParentMat;
		bool bHasMatParent = IAssetRegistry::GetAssetTagValue(Asset, FName("Parent"), ParentMat) && !ParentMat.IsEmpty() && ParentMat != "None";
		if (!bHasMatParent)
		{
			FJsonObject Issue;
			Issue.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
			Issue.SetStringField("assetClass", FString::Format("{}", ClassName));
			Issue.SetBoolField("missingMaterialParent", true);
			IncompleteMetadataAssets.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("blueprintsChecked", BlueprintsChecked);
Report.SetNumberField("materialInstancesChecked", MaterialInstancesChecked);
Report.SetNumberField("incompleteMetadataCount", IncompleteMetadataAssets.Num());
Report.SetArrayField("incompleteAssets", IncompleteMetadataAssets);

if (IncompleteMetadataAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Pre-cook metadata gate found {} shipping assets missing required registry tags.", IncompleteMetadataAssets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} Blueprints and {} MaterialInstances have complete cook metadata tags.", BlueprintsChecked, MaterialInstancesChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
