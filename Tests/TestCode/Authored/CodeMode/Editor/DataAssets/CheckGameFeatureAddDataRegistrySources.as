/**
 * @version v1
 * @summary Audits UGameFeatureAction_DataRegistry and DataRegistrySource actions for broken registry references and mismatched backing tables.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameFeaturesInspect
 *
 * check-game-feature-add-data-registry-sources
 */
/**
 * @begin check-game-feature-add-data-registry-sources
 * @summary Validates UDataRegistry and UDataTable/UCurveTable soft references registered by GameFeature DataRegistry actions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAllAssets(Assets);

FJsonArray BrokenBindings;
int32 ScannedRegistryActions = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != n"GameFeatureData")
	{
		continue;
	}

	UGameFeatureData FeatureData = Cast<UGameFeatureData>(Assets[Index].GetAsset());
	if (FeatureData == nullptr)
	{
		continue;
	}

	TArray<UGameFeatureAction> Actions = FeatureData.GetActions();
	for (int32 AIdx = 0; AIdx < Actions.Num(); ++AIdx)
	{
		UGameFeatureAction Action = Actions[AIdx];
		if (Action == nullptr)
		{
			continue;
		}

		TArray<FGameFeatureDataRegistryBindingInfo> Bindings;
		if (!GameFeaturesAudit::ExtractDataRegistryBindings(Action, Bindings))
		{
			continue;
		}

		ScannedRegistryActions += 1;
		for (int32 BIdx = 0; BIdx < Bindings.Num(); ++BIdx)
		{
			FGameFeatureDataRegistryBindingInfo Binding = Bindings[BIdx];
			FAssetData TargetAsset = IAssetRegistry::GetAssetByObjectPath(Binding.TargetAssetPath);

			if (Binding.TargetAssetPath.IsEmpty() || !TargetAsset.IsValid() || Binding.bRowStructMismatch)
			{
				FJsonObject Entry;
				Entry.SetStringField("featureDataPath", FeatureData.GetPathName());
				Entry.SetStringField("actionClass", Action.GetClass().GetName());
				Entry.SetStringField("registryType", Binding.RegistryType.ToString());
				Entry.SetStringField("targetAssetPath", Binding.TargetAssetPath);
				Entry.SetBoolField("assetExists", TargetAsset.IsValid());
				Entry.SetBoolField("rowStructMismatch", Binding.bRowStructMismatch);
				BrokenBindings.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedRegistryActions", ScannedRegistryActions);
Report.SetNumberField("brokenBindingCount", BrokenBindings.Num());
Report.SetArrayField("brokenBindings", BrokenBindings);

if (BrokenBindings.Num() > 0)
{
	Warning(f"Detected {BrokenBindings.Num()} broken or mismatched DataRegistry GameFeature action bindings.");
}
else
{
	Log(f"All {ScannedRegistryActions} GameFeature DataRegistry actions reference valid registries and compatible tables.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
