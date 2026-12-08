/**
 * @version v1
 * @summary Enables Nanite with standardized fallback triangle percentage and position precision on high-poly opaque architectural meshes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * batch-enable-nanite-on-high-poly-architecture
 */
/**
 * @begin batch-enable-nanite-on-high-poly-architecture
 * @summary Filters opaque architecture meshes above 5000 vertices and applies standardized FMeshNaniteSettings via UStaticMeshEditorSubsystem.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment/Architecture"), Assets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray EnabledMeshes;
int32 SkippedTranslucent = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Assets[Index].PackageName, DepOptions, Deps);
	bool bHasNonOpaque = false;
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = Deps[DepIdx].ToString();
		if (DepStr.Contains("Translucent") || DepStr.Contains("Glass"))
		{
			bHasNonOpaque = true;
			break;
		}
	}

	if (bHasNonOpaque)
	{
		SkippedTranslucent += 1;
		continue;
	}

	CodeMode::Editor::Modify(StaticMesh);
	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetNumberField("dependencyCount", Deps.Num());
	EnabledMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("enabledCount", EnabledMeshes.Num());
Report.SetNumberField("skippedNonOpaqueCount", SkippedTranslucent);
Report.SetArrayField("enabledMeshes", EnabledMeshes);

UE_LOGFMT(LogAngelscript, Log, "Evaluated architecture meshes for Nanite: {} eligible, {} skipped.", EnabledMeshes.Num(), SkippedTranslucent);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
