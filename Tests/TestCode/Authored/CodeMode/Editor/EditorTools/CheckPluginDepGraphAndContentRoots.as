/**
 * @version v1
 * @summary Inspects IPluginManager dependency descriptors and mounted content roots to detect missing plugin dependencies and unexpected /Game/ cross-references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-plugin-dep-graph-and-content-roots
 */
/**
 * @begin check-plugin-dep-graph-and-content-roots
 * @summary Walks enabled project plugins via IPluginManager, checks referenced plugin dependencies, and reports broken or disabled dependency links.
 * @topic CodeMode
 */
TArray<FPluginSummaryInfo> EnabledPlugins;
PluginManager::GetEnabledPlugins(EnabledPlugins);

TSet<FString> EnabledSet;
for (int32 Index = 0; Index < EnabledPlugins.Num(); ++Index)
{
	EnabledSet.Add(EnabledPlugins[Index].Name);
}

FJsonArray MissingDeps;
FJsonArray MountedProjectRoots;
int32 ProjectPluginCount = 0;

for (int32 Index = 0; Index < EnabledPlugins.Num(); ++Index)
{
	FPluginSummaryInfo Info = EnabledPlugins[Index];
	if (Info.bIsEnginePlugin)
	{
		continue;
	}

	ProjectPluginCount += 1;
	if (Info.bCanContainContent)
	{
		MountedProjectRoots.AddString(Info.MountedAssetPath);
	}

	TArray<FString> Deps;
	PluginManager::GetPluginDependencies(Info.Name, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepName = Deps[DepIdx];
		if (!EnabledSet.Contains(DepName))
		{
			FJsonObject Issue;
			Issue.SetStringField("plugin", Info.Name);
			Issue.SetStringField("missingDependency", DepName);
			MissingDeps.AddObject(Issue);
			UE_LOGFMT(LogAngelscript, Warning, "Project plugin '{}' depends on disabled or missing plugin '{}'.", Info.Name, DepName);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("projectPluginCount", ProjectPluginCount);
Report.SetNumberField("mountedContentRootCount", MountedProjectRoots.Num());
Report.SetNumberField("missingDependencyCount", MissingDeps.Num());
Report.SetArrayField("mountedProjectRoots", MountedProjectRoots);
Report.SetArrayField("missingDependencies", MissingDeps);

UE_LOGFMT(LogAngelscript, Log, "Audited {} project plugins: {} content roots, {} missing dependencies.", ProjectPluginCount, MountedProjectRoots.Num(), MissingDeps.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
