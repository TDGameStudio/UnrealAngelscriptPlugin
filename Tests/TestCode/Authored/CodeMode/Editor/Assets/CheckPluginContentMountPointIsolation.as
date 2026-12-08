/**
 * @version v1
 * @summary Audits all non-Engine plugin content mount points to detect plugins that illegally depend on host project /Game/ assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-plugin-content-mount-point-isolation
 */
/**
 * @begin check-plugin-content-mount-point-isolation
 * @summary Scans all registered assets outside /Game/, /Engine/, and /Script/ and flags any plugin package referencing a /Game/ package.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> AllAssets;
IAssetRegistry::GetAllAssets(AllAssets);

TSet<FName> CheckedPluginPkgs;
TMap<FString, int32> PluginPackageCounts;
FJsonArray PluginToGameViolations;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FName PkgName = AllAssets[Index].PackageName;
	if (CheckedPluginPkgs.Contains(PkgName))
	{
		continue;
	}

	FString PkgStr = FString::Format("{}", PkgName);
	if (PkgStr.StartsWith("/Game/") || PkgStr.StartsWith("/Engine/") || PkgStr.StartsWith("/Script/") || PkgStr.StartsWith("/Temp/"))
	{
		continue;
	}

	CheckedPluginPkgs.Add(PkgName);
	FString WithoutSlash = PkgStr.RightChop(1);
	int32 SlashIdx = WithoutSlash.Find("/");
	FString MountPoint = SlashIdx > 0 ? WithoutSlash.Left(SlashIdx) : WithoutSlash;

	int32 PrevCount = 0;
	if (PluginPackageCounts.Find(MountPoint, PrevCount))
	{
		PluginPackageCounts[MountPoint] = PrevCount + 1;
	}
	else
	{
		PluginPackageCounts.Add(MountPoint, 1);
	}

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(PkgName, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", DirectDeps[DepIdx]);
		if (DepStr.StartsWith("/Game/"))
		{
			FJsonObject Violation;
			Violation.SetStringField("pluginMount", MountPoint);
			Violation.SetStringField("pluginPackage", PkgStr);
			Violation.SetStringField("illegalGameDependency", DepStr);
			PluginToGameViolations.AddObject(Violation);
		}
	}
}

FJsonObject MountCensus;
TArray<FString> PluginPackageCounts_Keys;
PluginPackageCounts.GetKeys(PluginPackageCounts_Keys);
for (int32 PluginPackageCounts_Idx = 0; PluginPackageCounts_Idx < PluginPackageCounts_Keys.Num(); ++PluginPackageCounts_Idx)
{
	FString MapKey = PluginPackageCounts_Keys[PluginPackageCounts_Idx];
	int32 MapValue = 0;
	PluginPackageCounts.Find(MapKey, MapValue);
	MountCensus.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("pluginMountsDiscovered", PluginPackageCounts.Num());
Report.SetNumberField("pluginPackagesAudited", CheckedPluginPkgs.Num());
Report.SetNumberField("pluginToGameViolationCount", PluginToGameViolations.Num());
Report.SetObjectField("mountPackageCounts", MountCensus);
Report.SetArrayField("violations", PluginToGameViolations);

if (PluginToGameViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Plugin isolation audit detected {} illegal references from plugin mounts into /Game/.", PluginToGameViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} packages across {} plugin mounts have zero /Game/ dependencies.", CheckedPluginPkgs.Num(), PluginPackageCounts.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
