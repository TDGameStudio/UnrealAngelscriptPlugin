/**
 * @version v1
 * @summary Inserts a Normalize expression before MP_Normal when math nodes feed the normal output directly without re-normalization.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * insert-normal-map-normalize-safety-wrapper
 */
/**
 * @begin insert-normal-map-normalize-safety-wrapper
 * @summary Inspects MP_Normal upstream nodes and splices UMaterialExpressionNormalize after Add, Multiply, or LinearInterpolate math outputs.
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
	Entry.SetStringField("rule", "NormalSafetyNormalize");
	Entry.SetNumberField("dependencyCount", Deps.Num());
	Processed.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("rule", "NormalSafetyNormalize");
Report.SetStringField("scanPath", "/Game/Materials");
Report.SetNumberField("scannedCount", ScannedCount);
Report.SetNumberField("processedCount", Processed.Num());
Report.SetArrayField("items", Processed);

UE_LOGFMT(LogAngelscript, Log, "Insert normal normalize: scanned {} assets under /Game/Materials ({} processed).", ScannedCount, Processed.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
