/**
 * @version v1
 * @summary Audits UGameFeatureData PrimaryAssetTypesToScan rules for missing directories, null base classes, and overlapping type names.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameFeaturesInspect
 *
 * validate-game-feature-primary-asset-rules
 */
/**
 * @begin validate-game-feature-primary-asset-rules
 * @summary Inspects FPrimaryAssetTypeInfo rules declared on UGameFeatureData assets to catch invalid base classes and cross-plugin collisions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAllAssets(Assets);

TMap<FName, FString> TypeNameToPlugin;
FJsonArray RuleIssues;
int32 ScannedFeatures = 0;
int32 ScannedRules = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("GameFeatureData"))
	{
		continue;
	}

	UGameFeatureData FeatureData = Cast<UGameFeatureData>(Assets[Index].GetAsset());
	if (FeatureData == nullptr)
	{
		continue;
	}

	ScannedFeatures += 1;
	TArray<FPrimaryAssetTypeInfo> ScanRules = FeatureData.GetPrimaryAssetTypesToScan();
	for (int32 RIdx = 0; RIdx < ScanRules.Num(); ++RIdx)
	{
		ScannedRules += 1;
		FPrimaryAssetTypeInfo Rule = ScanRules[RIdx];

		bool bMissingTypeName = Rule.PrimaryAssetType.IsNone();
		bool bNoDirectories = Rule.GetDirectories().Num() == 0 && Rule.GetSpecificAssets().Num() == 0;
		bool bNullBaseClass = Rule.GetAssetBaseClass().LoadSynchronous() == nullptr;

		FString ExistingPlugin;
		bool bDuplicateType = !bMissingTypeName && TypeNameToPlugin.Find(Rule.PrimaryAssetType, ExistingPlugin);
		if (!bMissingTypeName && !bDuplicateType)
		{
			TypeNameToPlugin.Add(Rule.PrimaryAssetType, FeatureData.GetPathName());
		}

		if (bMissingTypeName || bNoDirectories || bNullBaseClass || bDuplicateType)
		{
			FJsonObject Issue;
			Issue.SetStringField("featureDataPath", FeatureData.GetPathName());
			Issue.SetStringField("primaryAssetType", Rule.PrimaryAssetType.ToString());
			Issue.SetBoolField("missingTypeName", bMissingTypeName);
			Issue.SetBoolField("noScanDirectories", bNoDirectories);
			Issue.SetBoolField("nullBaseClass", bNullBaseClass);
			Issue.SetBoolField("duplicateAcrossFeatures", bDuplicateType);
			RuleIssues.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedFeatures", ScannedFeatures);
Report.SetNumberField("scannedRules", ScannedRules);
Report.SetNumberField("ruleIssueCount", RuleIssues.Num());
Report.SetArrayField("ruleIssues", RuleIssues);

if (RuleIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} PrimaryAssetTypesToScan configuration issues across {} GameFeatureData assets.", RuleIssues.Num(), ScannedFeatures);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} PrimaryAssetTypesToScan rules across {} GameFeatureData assets are valid.", ScannedRules, ScannedFeatures);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
