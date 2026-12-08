/**
 * @version v1
 * @summary Ensures a named feature DataLayer configuration entry exists in session state and verifies matching DataLayer assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * create-and-configure-feature-data-layer
 */
/**
 * @begin create-and-configure-feature-data-layer
 * @summary Checks AssetRegistry for a target DataLayer asset name, records feature DataLayer visibility config in session state, and reports status.
 * @topic CodeMode
 */
const FString TargetLayerName = "Feature_DynamicEvents";

TArray<FAssetData> DataLayerAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataLayerAsset")), DataLayerAssets);

bool bAssetFound = false;
FString MatchedPath = "";
for (int32 Index = 0; Index < DataLayerAssets.Num(); ++Index)
{
	if (DataLayerAssets[Index].AssetName.ToString() == TargetLayerName)
	{
		bAssetFound = true;
		MatchedPath = DataLayerAssets[Index].GetObjectPathString();
		break;
	}
}

CodeMode::SessionSet("ActiveFeatureDataLayer", TargetLayerName);
CodeMode::SessionSet("ActiveFeatureDataLayerVisible", "true");

FJsonObject Report;
Report.SetStringField("targetLayerName", TargetLayerName);
Report.SetBoolField("assetFound", bAssetFound);
Report.SetStringField("matchedAssetPath", MatchedPath);
Report.SetNumberField("totalDataLayerAssets", DataLayerAssets.Num());
Report.SetBoolField("configuredInSession", CodeMode::SessionHas("ActiveFeatureDataLayer"));

UE_LOGFMT(LogAngelscript, Log, "Configured feature DataLayer '{}' (assetFound={}, totalAssets={}).", TargetLayerName, bAssetFound, DataLayerAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
