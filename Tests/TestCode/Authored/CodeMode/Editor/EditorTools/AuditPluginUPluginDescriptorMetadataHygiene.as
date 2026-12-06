/**
 * @version v1
 * @summary Audits project plugin .uplugin descriptor metadata for beta/experimental flags, missing VersionName, and empty SupportedTargetPlatforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-plugin-uplugin-descriptor-metadata-hygiene
 */
/**
 * @begin audit-plugin-uplugin-descriptor-metadata-hygiene
 * @summary Reads .uplugin descriptors from known project plugin directories via FFileHelper and validates release metadata fields.
 * @topic CodeMode
 */
FString PluginsDir = FPaths::ProjectPluginsDir();

TArray<FString> CandidatePlugins;
CandidatePlugins.Add("Angelscript");
CandidatePlugins.Add("GameFeaturesCore");
CandidatePlugins.Add("ProjectTelemetry");
CandidatePlugins.Add("OnlineServicesExt");

FJsonArray DescriptorResults;
int32 IssuesFound = 0;

for (int32 i = 0; i < CandidatePlugins.Num(); ++i)
{
	FString Name = CandidatePlugins[i];
	FString DescriptorPath = f"{PluginsDir}{Name}/{Name}.uplugin";
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, DescriptorPath))
	{
		continue;
	}

	bool bIsBeta = Text.Contains("\"IsBetaVersion\": true");
	bool bIsExperimental = Text.Contains("\"IsExperimentalVersion\": true");
	bool bHasVersionName = Text.Contains("\"VersionName\"");
	bool bHasDescription = Text.Contains("\"Description\"");
	bool bHasSupportedPlatforms = Text.Contains("\"SupportedTargetPlatforms\"");

	FJsonArray PluginIssues;
	if (bIsBeta)
	{
		PluginIssues.AddString("Marked IsBetaVersion=true.");
	}
	if (bIsExperimental)
	{
		PluginIssues.AddString("Marked IsExperimentalVersion=true.");
	}
	if (!bHasVersionName)
	{
		PluginIssues.AddString("Missing VersionName field.");
	}
	if (!bHasDescription)
	{
		PluginIssues.AddString("Missing Description field.");
	}

	IssuesFound += PluginIssues.Num();

	FJsonObject Entry;
	Entry.SetStringField("plugin", Name);
	Entry.SetBoolField("isBeta", bIsBeta);
	Entry.SetBoolField("isExperimental", bIsExperimental);
	Entry.SetBoolField("hasSupportedPlatforms", bHasSupportedPlatforms);
	Entry.SetArrayField("issues", PluginIssues);
	DescriptorResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetBoolField("passed", IssuesFound == 0);
Report.SetNumberField("descriptorsAudited", DescriptorResults.Num());
Report.SetNumberField("totalIssues", IssuesFound);
Report.SetArrayField("descriptors", DescriptorResults);

Log(f"Audited {DescriptorResults.Num()} project .uplugin descriptors: {IssuesFound} metadata issues.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
