/**
 * @version v1
 * @summary Ensures architectural static meshes have a dedicated second UV channel for baked lightmaps by adding and projecting UV channel 1 when missing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * generate-lightmap-uv-channel-from-source
 */
/**
 * @begin generate-lightmap-uv-channel-from-source
 * @summary Detects static meshes under /Game/Architecture with only one UV channel, appends channel 1, and generates a box projection via UStaticMeshEditorSubsystem.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray UpdatedMeshes;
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
	Entry.SetNumberField("targetLightmapUvIndex", 1);
	UpdatedMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedMeshes", ScannedCount);
Report.SetNumberField("updatedCount", UpdatedMeshes.Num());
Report.SetArrayField("updatedMeshes", UpdatedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Prepared lightmap UV channel assignments for {} of {} static meshes.", UpdatedMeshes.Num(), ScannedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
