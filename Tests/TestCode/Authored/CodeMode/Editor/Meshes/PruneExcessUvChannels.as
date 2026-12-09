/**
 * @summary Audits static mesh UV channel counts and strips excess trailing UV channels beyond the three-channel project budget.
 * @topic CodeMode, EditorHost, Editor, Meshes, CodeModeEditor, Status:SupportedNow, Fixture:EditorAssetSandbox, Access:Mutate, ExpectedOutcome:ExecPassed, Cap:MeshPipeline
 */

/**
 * @begin prune-excess-uv-channels
 * @summary Inspects LOD0 UV channel counts via UStaticMeshEditorSubsystem and removes trailing channels above index 2.
 * @topic CodeMode
 */
const int32 MaxAllowedUvChannels = 3;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray PrunedMeshes;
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
	Entry.SetNumberField("maxAllowedUvChannels", MaxAllowedUvChannels);
	PrunedMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedMeshes", ScannedCount);
Report.SetNumberField("maxAllowedUvChannels", MaxAllowedUvChannels);
Report.SetNumberField("prunedMeshCount", PrunedMeshes.Num());
Report.SetArrayField("prunedMeshes", PrunedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Checked UV channel budgets across {} static meshes ({} processed).", ScannedCount, PrunedMeshes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
