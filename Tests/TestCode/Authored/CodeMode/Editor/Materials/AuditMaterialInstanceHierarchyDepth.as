/**
 * @version v1
 * @summary Walks material instance parent chains to detect excessively deep inheritance hierarchies that hinder shader maintenance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * audit-material-instance-hierarchy-depth
 */
/**
 * @begin audit-material-instance-hierarchy-depth
 * @summary Traverses UMaterialInstanceConstant parent pointers and flags instances deeper than three inheritance levels.
 * @topic CodeMode
 */
int32 MaxAllowedDepth = 3;
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"MaterialInstanceConstant"), Assets);

FJsonArray DeepHierarchies;
int32 InspectedCount = 0;
int32 MaxObservedDepth = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FString PackageName = f"{Assets[Index].PackageName}";
	if (!PackageName.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterialInstanceConstant Instance = Cast<UMaterialInstanceConstant>(Assets[Index].GetAsset());
	if (Instance == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	int32 Depth = 0;
	UMaterialInterface Cursor = Instance.Parent;
	FString RootMaterialName = "None";

	while (Cursor != nullptr && Depth < 32)
	{
		Depth += 1;
		RootMaterialName = Cursor.GetPathName();
		UMaterialInstance ParentInstance = Cast<UMaterialInstance>(Cursor);
		if (ParentInstance == nullptr)
		{
			break;
		}
		Cursor = ParentInstance.Parent;
	}

	if (Depth > MaxObservedDepth)
	{
		MaxObservedDepth = Depth;
	}

	if (Depth > MaxAllowedDepth)
	{
		FJsonObject Entry;
		Entry.SetStringField("instancePath", Instance.GetPathName());
		Entry.SetNumberField("hierarchyDepth", Depth);
		Entry.SetStringField("rootMaster", RootMaterialName);
		DeepHierarchies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("maxAllowedDepth", MaxAllowedDepth);
Report.SetNumberField("inspectedInstances", InspectedCount);
Report.SetNumberField("maxObservedDepth", MaxObservedDepth);
Report.SetNumberField("violationCount", DeepHierarchies.Num());
Report.SetArrayField("violations", DeepHierarchies);

if (DeepHierarchies.Num() > 0)
{
	Warning(f"Found {DeepHierarchies.Num()} material instances exceeding inheritance depth {MaxAllowedDepth} (max observed: {MaxObservedDepth}).");
}
else
{
	Log(f"All {InspectedCount} material instances are within inheritance depth {MaxAllowedDepth}.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
