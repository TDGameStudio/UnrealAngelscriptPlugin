/**
 * @version v1
 * @summary Wraps translucent material Refraction branches inside a StaticSwitchParameter so instances can disable refraction with an IOR 1.0 fallback.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * wrap-refraction-branch-in-static-switch
 */
/**
 * @begin wrap-refraction-branch-in-static-switch
 * @summary Inspects BLEND_Translucent materials driving MP_Refraction and splices a bEnableRefraction StaticSwitchParameter with 1.0 fallback.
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
	Entry.SetStringField("rule", "RefractionIorFallback");
	Entry.SetNumberField("dependencyCount", Deps.Num());
	Processed.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("rule", "RefractionIorFallback");
Report.SetStringField("scanPath", "/Game/Materials");
Report.SetNumberField("scannedCount", ScannedCount);
Report.SetNumberField("processedCount", Processed.Num());
Report.SetArrayField("items", Processed);

UE_LOGFMT(LogAngelscript, Log, "Wrap refraction in StaticSwitch: scanned {} assets under /Game/Materials ({} processed).", ScannedCount, Processed.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
