/**
 * @version v1
 * @summary Performs a PluginToolset dry-run impact audit before disabling a target plugin by checking reverse plugin dependencies and content references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * plugin-toolset-toggle-dry-run-and-dependency-impact-audit
 */
/**
 * @begin plugin-toolset-toggle-dry-run-and-dependency-impact-audit
 * @summary Evaluates whether a candidate plugin can be safely disabled by inspecting dependent plugins and AssetRegistry referencers to its content root.
 * @topic CodeMode
 */
FString CandidatePlugin = "ModelingToolsEditorMode";

TArray<FString> DependentPlugins;
PluginManager::GetDependentPlugins(CandidatePlugin, DependentPlugins);

FName PluginMountPath = FName(FString::Format("/{}", CandidatePlugin));
TArray<FAssetData> PluginAssets;
IAssetRegistry::GetAssetsByPath(PluginMountPath, PluginAssets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray GameReferencers;
for (int32 i = 0; i < PluginAssets.Num() && GameReferencers.Num() < 50; ++i)
{
	TArray<FName> Refs;
	IAssetRegistry::GetReferencers(PluginAssets[i].PackageName, RefOptions, Refs);
	for (int32 r = 0; r < Refs.Num(); ++r)
	{
		FString RefStr = Refs[r].ToString();
		if (RefStr.StartsWith("/Game/"))
		{
			FJsonObject RefObj;
			RefObj.SetStringField("pluginAsset", PluginAssets[i].PackageName.ToString());
			RefObj.SetStringField("gameReferencer", RefStr);
			GameReferencers.AddObject(RefObj);
		}
	}
}

FJsonArray DependentPluginList;
for (int32 d = 0; d < DependentPlugins.Num(); ++d)
{
	DependentPluginList.AddString(DependentPlugins[d]);
}

bool bSafeToDisable = (DependentPlugins.Num() == 0 && GameReferencers.Num() == 0);

FJsonObject Report;
Report.SetStringField("candidatePlugin", CandidatePlugin);
Report.SetBoolField("safeToDisable", bSafeToDisable);
Report.SetNumberField("dependentPluginCount", DependentPlugins.Num());
Report.SetNumberField("pluginAssetCount", PluginAssets.Num());
Report.SetNumberField("gameReferencerCount", GameReferencers.Num());
Report.SetArrayField("dependentPlugins", DependentPluginList);
Report.SetArrayField("gameReferencers", GameReferencers);

UE_LOGFMT(LogAngelscript, Log, "PluginToolset dry-run for '{}': safeToDisable={}, {} dependent plugins, {} /Game refs.", CandidatePlugin, bSafeToDisable, DependentPlugins.Num(), GameReferencers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
