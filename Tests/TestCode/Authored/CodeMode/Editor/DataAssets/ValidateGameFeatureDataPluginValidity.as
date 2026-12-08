/**
 * @version v1
 * @summary Audits UGameFeatureData plugin descriptors and action arrays to flag null action entries and misconfigured plugin states.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameFeaturesInspect
 *
 * validate-game-feature-data-plugin-validity
 */
/**
 * @begin validate-game-feature-data-plugin-validity
 * @summary Scans all UGameFeatureData assets via GetActions and plugin metadata to surface null actions, empty plugins, or invalid initial states.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAllAssets(Assets);

FJsonArray Issues;
int32 ScannedFeatures = 0;
int32 TotalActions = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("GameFeatureData"))
	{
		continue;
	}

	UGameFeatureData FeatureData = Cast<UGameFeatureData>(Asset.GetAsset());
	if (FeatureData == nullptr)
	{
		continue;
	}

	ScannedFeatures += 1;
	TArray<UGameFeatureAction> Actions = FeatureData.GetActions();
	TotalActions += Actions.Num();

	int32 NullActionSlots = 0;
	for (int32 AIdx = 0; AIdx < Actions.Num(); ++AIdx)
	{
		if (Actions[AIdx] == nullptr)
		{
			NullActionSlots += 1;
		}
	}

	bool bHasValidPlugin = GameFeaturesAudit::HasRegisteredPluginDescriptor(FeatureData);
	if (NullActionSlots > 0 || Actions.Num() == 0 || !bHasValidPlugin)
	{
		FJsonObject Entry;
		Entry.SetStringField("featureDataPath", FeatureData.GetPathName());
		Entry.SetNumberField("actionCount", Actions.Num());
		Entry.SetNumberField("nullActionSlots", NullActionSlots);
		Entry.SetBoolField("hasRegisteredPlugin", bHasValidPlugin);
		Issues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedGameFeatures", ScannedFeatures);
Report.SetNumberField("totalActions", TotalActions);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UGameFeatureData assets with null actions or invalid plugin registration across {} features.", Issues.Num(), ScannedFeatures);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UGameFeatureData assets ({} total actions) passed structural validity checks.", ScannedFeatures, TotalActions);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
