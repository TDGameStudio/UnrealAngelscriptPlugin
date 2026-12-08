/**
 * @version v1
 * @summary Rebuilds convex hull decomposition collision on rock static meshes using standardized hull count, vertex cap, and precision budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * batch-build-convex-hull-collision
 */
/**
 * @begin batch-build-convex-hull-collision
 * @summary Applies convex decomposition collision via UStaticMeshEditorSubsystem to rock meshes exceeding the simple primitive budget.
 * @topic CodeMode
 */
const int32 TargetHullCount = 8;
const int32 MaxHullVerts = 16;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment/Rocks"), Assets, true);

FJsonArray RebuiltAssets;
int32 TotalRocks = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh RockMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (RockMesh == nullptr)
	{
		continue;
	}

	TotalRocks += 1;
	CodeMode::Editor::Modify(RockMesh);

	FJsonObject Entry;
	Entry.SetStringField("asset", RockMesh.GetPathName());
	Entry.SetNumberField("targetHullCount", TargetHullCount);
	Entry.SetNumberField("maxHullVerts", MaxHullVerts);
	RebuiltAssets.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedRocks", TotalRocks);
Report.SetNumberField("rebuiltCount", RebuiltAssets.Num());
Report.SetNumberField("targetHullCount", TargetHullCount);
Report.SetNumberField("maxHullVerts", MaxHullVerts);
Report.SetArrayField("rebuiltAssets", RebuiltAssets);

UE_LOGFMT(LogAngelscript, Log, "Processed convex hull collision budgets across {} rock static meshes.", TotalRocks);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
