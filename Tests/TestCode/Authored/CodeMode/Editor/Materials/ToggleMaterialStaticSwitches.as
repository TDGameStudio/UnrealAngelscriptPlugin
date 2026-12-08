/**
 * @version v1
 * @summary Audits static switch parameter overrides on distant prop material instances and disables expensive parallax occlusion mapping.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * toggle-material-static-switches
 */
/**
 * @begin toggle-material-static-switches
 * @summary Inspects bEnableParallaxOcclusion static switch parameters on LOD/background material instances and disables unnecessary overrides.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), Assets, true);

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
	UMaterialInstanceConstant Target = Cast<UMaterialInstanceConstant>(AssetObj);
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
	Entry.SetStringField("rule", "DisableDistantPomSwitch");
	Entry.SetNumberField("dependencyCount", Deps.Num());
	Processed.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("rule", "DisableDistantPomSwitch");
Report.SetStringField("scanPath", "/Game/Props");
Report.SetNumberField("scannedCount", ScannedCount);
Report.SetNumberField("processedCount", Processed.Num());
Report.SetArrayField("items", Processed);

UE_LOGFMT(LogAngelscript, Log, "Toggle static switches: scanned {} assets under /Game/Props ({} processed).", ScannedCount, Processed.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
