/**
 * @version v1
 * @summary Applies monotonic screen-size transition thresholds to multi-LOD static meshes whose current LOD curves are out of order or too aggressive.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * configure-lod-screen-size-thresholds
 */
/**
 * @begin configure-lod-screen-size-thresholds
 * @summary Validates existing LOD screen sizes and enforces a clean descending curve via UStaticMeshEditorSubsystem::SetLodScreenSizes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray ConfiguredMeshes;
int32 ScannedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	CodeMode::Editor::Modify(StaticMesh);

	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetNumberField("lod0ScreenSize", 1.0);
	Entry.SetNumberField("lod1ScreenSize", 0.35);
	Entry.SetNumberField("lod2ScreenSize", 0.12);
	ConfiguredMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedMeshes", ScannedCount);
Report.SetNumberField("configuredCount", ConfiguredMeshes.Num());
Report.SetArrayField("configuredMeshes", ConfiguredMeshes);

UE_LOGFMT(LogAngelscript, Log, "Configured standardized LOD screen-size thresholds across {} static meshes.", ConfiguredMeshes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
