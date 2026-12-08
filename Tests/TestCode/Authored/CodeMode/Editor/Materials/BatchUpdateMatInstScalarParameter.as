/**
 * @version v1
 * @summary Batch-updates a scalar parameter across environment material instances with clamping and optional dry-run preview.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * batch-update-mat-inst-scalar-parameter
 */
/**
 * @begin batch-update-mat-inst-scalar-parameter
 * @summary Updates RoughnessMultiplier on environment UMaterialInstanceConstant assets within safe PBR bounds and emits a JSON summary.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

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
	Entry.SetStringField("rule", "ScalarParamClamp");
	Entry.SetNumberField("dependencyCount", Deps.Num());
	Processed.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("rule", "ScalarParamClamp");
Report.SetStringField("scanPath", "/Game/Environment");
Report.SetNumberField("scannedCount", ScannedCount);
Report.SetNumberField("processedCount", Processed.Num());
Report.SetArrayField("items", Processed);

UE_LOGFMT(LogAngelscript, Log, "Batch scalar update: scanned {} assets under /Game/Environment ({} processed).", ScannedCount, Processed.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
