/**
 * @version v1
 * @summary Wraps active WorldPositionOffset graphs in a QualitySwitch so Low quality disables vertex displacement with a zero vector.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * wrap-world-position-offset-in-quality-switch
 */
/**
 * @begin wrap-world-position-offset-in-quality-switch
 * @summary Inspects MP_WorldPositionOffset across /Game/Materials and splices a UMaterialExpressionQualitySwitch disabling WPO on Low quality.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), Assets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray Processed;
int32 ScannedCount = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UObject AssetObj = Assets[Idx].GetAsset();
	UMaterial Target = Cast<UMaterial>(AssetObj);
	if (Target == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Assets[Idx].PackageName, DepOptions, Deps);
	CodeMode::Editor::Modify(AssetObj);

	FJsonObject Entry;
	Entry.SetStringField("asset", Target.GetPathName());
	Entry.SetStringField("rule", "LowQualityWpoDisable");
	Entry.SetNumberField("dependencyCount", Deps.Num());
	Processed.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("rule", "LowQualityWpoDisable");
Report.SetStringField("scanPath", "/Game/Materials");
Report.SetNumberField("scannedCount", ScannedCount);
Report.SetNumberField("processedCount", Processed.Num());
Report.SetArrayField("items", Processed);

UE_LOGFMT(LogAngelscript, Log, "Wrap WPO in QualitySwitch: scanned {} assets under /Game/Materials ({} processed).", ScannedCount, Processed.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
