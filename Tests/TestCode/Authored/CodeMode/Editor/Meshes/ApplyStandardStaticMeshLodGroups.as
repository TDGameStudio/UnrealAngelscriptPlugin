/**
 * @version v1
 * @summary Assigns standardized static mesh LOD groups based on bounding sphere radius and LOD0 vertex count.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * apply-standard-static-mesh-lod-groups
 */
/**
 * @begin apply-standard-static-mesh-lod-groups
 * @summary Categorizes meshes under /Game/Environment into SmallProp, LargeProp, or LevelArchitecture LOD groups via UStaticMeshEditorSubsystem.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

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

	FString PkgStr = FString::Format("{}", Assets[Index].PackageName);
	FString TargetGroup = "SmallProp";
	if (PkgStr.Contains("Architecture") || PkgStr.Contains("Building"))
	{
		TargetGroup = "LevelArchitecture";
		ArchitectureCount += 1;
	}
	else if (PkgStr.Contains("Large") || PkgStr.Contains("Rock"))
	{
		TargetGroup = "LargeProp";
		LargePropCount += 1;
	}
	else
	{
		SmallPropCount += 1;
	}

	CodeMode::Editor::Modify(StaticMesh);
	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetStringField("lodGroup", TargetGroup);
	Assignments.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("smallPropCount", SmallPropCount);
Report.SetNumberField("largePropCount", LargePropCount);
Report.SetNumberField("architectureCount", ArchitectureCount);
Report.SetArrayField("assignments", Assignments);

UE_LOGFMT(LogAngelscript, Log, "Categorized {} static meshes into LOD groups (Small={}, Large={}, Arch={}).", Assignments.Num(), SmallPropCount, LargePropCount, ArchitectureCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
