/**
 * @version v1
 * @summary Audits World Partition descriptors marked non-spatially loaded to catch props and decorative meshes accidentally kept always resident in memory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-non-spatially-loaded-world-partition-outliers
 */
/**
 * @begin audit-non-spatially-loaded-world-partition-outliers
 * @summary Filters non-spatially loaded actor descriptors and flags StaticMeshActor or Blueprint prop outliers while whitelisting lighting, atmosphere, and manager classes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for non-spatially loaded audit.");
}

TArray<FActorDesc> AllDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(AllDescs);

FJsonArray Outliers;
int32 AllowedGlobalActors = 0;

for (int32 Index = 0; Index < AllDescs.Num(); ++Index)
{
	FActorDesc Desc = AllDescs[Index];
	if (Desc.bIsSpatiallyLoaded)
	{
		continue;
	}

	FString ClassName = f"{Desc.Class.AssetName}";
	bool bIsAllowedGlobal = ClassName.Contains("DirectionalLight")
		|| ClassName.Contains("SkyLight")
		|| ClassName.Contains("SkyAtmosphere")
		|| ClassName.Contains("ExponentialHeightFog")
		|| ClassName.Contains("PostProcessVolume")
		|| ClassName.Contains("WorldSettings")
		|| ClassName.Contains("Landscape");

	if (bIsAllowedGlobal)
	{
		AllowedGlobalActors += 1;
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("guid", Desc.Guid.ToString());
	Entry.SetStringField("label", f"{Desc.Label}");
	Entry.SetStringField("className", ClassName);
	Entry.SetStringField("packageName", f"{Desc.ActorPackage}");
	Outliers.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("totalDescriptors", AllDescs.Num());
Report.SetNumberField("allowedGlobalActors", AllowedGlobalActors);
Report.SetNumberField("outlierCount", Outliers.Num());
Report.SetArrayField("outliers", Outliers);

if (Outliers.Num() > 0)
{
	Warning(f"Found {Outliers.Num()} non-spatially loaded World Partition outliers that may inflate always-resident memory.");
}
else
{
	Log(f"All {AllowedGlobalActors} non-spatially loaded actors match approved global world classes.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
