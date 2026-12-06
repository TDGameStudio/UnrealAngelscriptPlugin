/**
 * @version v1
 * @summary Rebuilds convex hull decomposition collision on rock static meshes using standardized hull count, vertex cap, and precision budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * batch-build-convex-hull-collision
 */
/**
 * @begin batch-build-convex-hull-collision
 * @summary Applies convex decomposition collision via UStaticMeshEditorSubsystem to rock meshes exceeding the simple primitive budget.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

int32 TargetHullCount = 6;
int32 MaxHullVerts = 16;
int32 HullPrecision = 100000;

TArray<FAssetData> RockAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Environment/Rocks", RockAssets, true);

FJsonArray RebuiltAssets;
int32 TotalRocks = 0;

for (int32 Index = 0; Index < RockAssets.Num(); ++Index)
{
	UStaticMesh RockMesh = Cast<UStaticMesh>(RockAssets[Index].GetAsset());
	if (RockMesh == nullptr)
	{
		continue;
	}

	TotalRocks += 1;
	int32 BeforeCount = MeshSubsystem.GetConvexCollisionCount(RockMesh);
	if (BeforeCount > 0 && BeforeCount <= TargetHullCount)
	{
		continue;
	}

	RockMesh.Modify();
	bool bBuilt = MeshSubsystem.SetConvexDecompositionCollisions(RockMesh, TargetHullCount, MaxHullVerts, HullPrecision);
	int32 AfterCount = MeshSubsystem.GetConvexCollisionCount(RockMesh);

	FJsonObject Item;
	Item.SetStringField("asset", RockMesh.GetPathName());
	Item.SetNumberField("convexBefore", BeforeCount);
	Item.SetNumberField("convexAfter", AfterCount);
	Item.SetBoolField("succeeded", bBuilt);
	RebuiltAssets.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("scannedRocks", TotalRocks);
Report.SetNumberField("rebuiltCount", RebuiltAssets.Num());
Report.SetNumberField("targetHullCount", TargetHullCount);
Report.SetNumberField("maxHullVerts", MaxHullVerts);
Report.SetArrayField("rebuiltAssets", RebuiltAssets);

Log(f"Rebuilt convex decomposition collision on {RebuiltAssets.Num()} of {TotalRocks} rock meshes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
