/**
 * @version v1
 * @summary Detects plugin content and script mount points required by a migration closure that are not enabled in the target project.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * detect-migration-missing-plugin-dependencies
 */
/**
 * @begin detect-migration-missing-plugin-dependencies
 * @summary Walks transitive dependencies of migration roots, extracts third-party plugin mount points, and compares them against the target uproject plugin list.
 * @topic CodeMode
 */
FName MigrationRoot = n"/Game/Characters/HeroPack";
TSet<FString> TargetProjectPlugins;
TargetProjectPlugins.Add("EnhancedInput");
TargetProjectPlugins.Add("Niagara");
TargetProjectPlugins.Add("ControlRig");
TargetProjectPlugins.Add("CommonUI");

TArray<FAssetData> RootAssets;
IAssetRegistry::GetAssetsByPath(MigrationRoot, RootAssets, true);

FAssetRegistryDependencyOptions DepOpts;
DepOpts.bIncludeHardPackageReferences = true;
DepOpts.bIncludeSoftPackageReferences = true;
DepOpts.bIncludeSearchableNames = false;
DepOpts.bIncludeSoftManagementReferences = false;
DepOpts.bIncludeHardManagementReferences = false;

TArray<FName> Queue;
TSet<FName> Visited;
for (int32 Idx = 0; Idx < RootAssets.Num(); ++Idx)
{
	if (!Visited.Contains(RootAssets[Idx].PackageName))
	{
		Visited.Add(RootAssets[Idx].PackageName);
		Queue.Add(RootAssets[Idx].PackageName);
	}
}

TMap<FString, int32> MissingPluginRefCounts;
TMap<FString, int32> SatisfiedPluginRefCounts;
int32 Cursor = 0;

while (Cursor < Queue.Num())
{
	FName Current = Queue[Cursor];
	Cursor += 1;

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Current, DepOpts, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = f"{Deps[DepIdx]}";
		if (DepStr.StartsWith("/Game/") || DepStr.StartsWith("/Engine/"))
		{
			if (!Visited.Contains(Deps[DepIdx]))
			{
				Visited.Add(Deps[DepIdx]);
				Queue.Add(Deps[DepIdx]);
			}
			continue;
		}

		FString PluginName = "";
		if (DepStr.StartsWith("/Script/"))
		{
			FString ModuleName = DepStr.Mid(8);
			PluginName = PluginManager::FindPluginNameForModule(ModuleName);
		}
		else if (DepStr.StartsWith("/"))
		{
			TArray<FString> Parts;
			DepStr.ParseIntoArray(Parts, "/", true);
			if (Parts.Num() > 0)
			{
				PluginName = Parts[0];
			}
		}

		if (PluginName.IsEmpty() || PluginName == "Engine" || PluginName == "CoreUObject")
		{
			continue;
		}

		if (TargetProjectPlugins.Contains(PluginName))
		{
			int32 PrevOk = 0;
			SatisfiedPluginRefCounts.Find(PluginName, PrevOk);
			SatisfiedPluginRefCounts.Add(PluginName, PrevOk + 1);
		}
		else
		{
			int32 PrevMiss = 0;
			MissingPluginRefCounts.Find(PluginName, PrevMiss);
			MissingPluginRefCounts.Add(PluginName, PrevMiss + 1);
		}
	}
}

FJsonArray MissingPluginsJson;
for (auto PluginName, auto RefCount : MissingPluginRefCounts)
{
	FJsonObject Entry;
	Entry.SetStringField("pluginName", PluginName);
	Entry.SetNumberField("referenceCount", RefCount);
	MissingPluginsJson.AddObject(Entry);
}

FJsonObject SatisfiedPluginsJson;
for (auto PluginName, auto RefCount : SatisfiedPluginRefCounts)
{
	SatisfiedPluginsJson.SetNumberField(PluginName, RefCount);
}

bool bCompatible = MissingPluginsJson.Num() == 0;
FJsonObject Report;
Report.SetStringField("migrationRoot", f"{MigrationRoot}");
Report.SetBoolField("targetProjectCompatible", bCompatible);
Report.SetNumberField("closurePackageCount", Queue.Num());
Report.SetNumberField("missingPluginCount", MissingPluginsJson.Num());
Report.SetArrayField("missingPlugins", MissingPluginsJson);
Report.SetObjectField("satisfiedPlugins", SatisfiedPluginsJson);

if (!bCompatible)
{
	Warning(f"Migration blocked: {MissingPluginsJson.Num()} required plugins are missing from the target project.");
}
else
{
	Log(f"Migration plugin compatibility check passed across {Queue.Num()} closure packages.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
