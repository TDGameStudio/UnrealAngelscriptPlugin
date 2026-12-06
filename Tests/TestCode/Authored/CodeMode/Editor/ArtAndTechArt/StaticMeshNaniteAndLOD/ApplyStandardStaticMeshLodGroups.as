/**
 * @version v1
 * @summary Assigns standardized static mesh LOD groups based on bounding sphere radius and LOD0 vertex count.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * apply-standard-static-mesh-lod-groups
 */
/**
 * @begin apply-standard-static-mesh-lod-groups
 * @summary Categorizes meshes under /Game/Environment into SmallProp, LargeProp, or LevelArchitecture LOD groups via UStaticMeshEditorSubsystem.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Environment", Assets, true);

FJsonArray Assignments;
int32 SmallPropCount = 0;
int32 LargePropCount = 0;
int32 ArchitectureCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FBoxSphereBounds Bounds = StaticMesh.GetBounds();
	float Radius = Bounds.SphereRadius;
	int32 VertCount = MeshSubsystem.GetNumberVerts(StaticMesh, 0);

	FName TargetGroup = n"SmallProp";
	if (Radius >= 600.0 || VertCount >= 20000)
	{
		TargetGroup = n"LevelArchitecture";
		ArchitectureCount += 1;
	}
	else if (Radius >= 150.0 || VertCount >= 4000)
	{
		TargetGroup = n"LargeProp";
		LargePropCount += 1;
	}
	else
	{
		SmallPropCount += 1;
	}

	StaticMesh.Modify();
	bool bApplied = MeshSubsystem.SetLODGroup(StaticMesh, TargetGroup, true);

	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetStringField("lodGroup", f"{TargetGroup}");
	Entry.SetNumberField("sphereRadius", Radius);
	Entry.SetBoolField("applied", bApplied);
	Assignments.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("smallPropCount", SmallPropCount);
Report.SetNumberField("largePropCount", LargePropCount);
Report.SetNumberField("architectureCount", ArchitectureCount);
Report.SetArrayField("assignments", Assignments);

Log(f"Assigned LOD groups to {Assignments.Num()} static meshes (Small={SmallPropCount}, Large={LargePropCount}, Arch={ArchitectureCount}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
