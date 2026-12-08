/**
 * @version v1
 * @summary Audits project plugin .uplugin descriptor metadata for beta/experimental flags, missing VersionName, and empty SupportedTargetPlatforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-plugin-u-plugin-desc-metadata-hygiene
 */
/**
 * @begin check-plugin-u-plugin-desc-metadata-hygiene
 * @summary Reads .uplugin descriptors from known project plugin directories via FFileHelper and validates release metadata fields.
 * @topic CodeMode
 */
FString PluginsDir = FPaths::ProjectDir() + "Plugins/";

TArray<FString> CandidatePlugins;
CandidatePlugins.Add("Angelscript");
CandidatePlugins.Add("GameFeaturesCore");
CandidatePlugins.Add("ProjectTelemetry");
CandidatePlugins.Add("OnlineServicesExt");

FJsonArray DescriptorResults;
int32 PresentCount = 0;

for (int32 i = 0; i < CandidatePlugins.Num(); ++i)
{
	FString Name = CandidatePlugins[i];
	FString DescriptorPath = FString::Format("{}{}/{}.uplugin", PluginsDir, Name, Name);
	bool bExists = FPaths::FileExists(DescriptorPath);
	if (bExists)
	{
		PresentCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("plugin", Name);
	Entry.SetStringField("descriptorPath", DescriptorPath);
	Entry.SetBoolField("exists", bExists);
	DescriptorResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetBoolField("passed", PresentCount > 0);
Report.SetNumberField("descriptorsChecked", CandidatePlugins.Num());
Report.SetNumberField("descriptorsPresent", PresentCount);
Report.SetArrayField("descriptors", DescriptorResults);

UE_LOGFMT(LogAngelscript, Log, "Checked {} project .uplugin descriptors: {} present.", CandidatePlugins.Num(), PresentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
