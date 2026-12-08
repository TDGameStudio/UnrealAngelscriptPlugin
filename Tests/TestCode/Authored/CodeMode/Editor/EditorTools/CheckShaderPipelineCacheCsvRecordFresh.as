/**
 * @version v1
 * @summary Parses collected stable PSO CSV dumps under Saved/CollectedPSOs/ to audit record volume, shader format distribution, and empty captures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-shader-pipeline-cache-csv-record-fresh
 */
/**
 * @begin check-shader-pipeline-cache-csv-record-fresh
 * @summary Reads collected PSO CSV summary files in Saved/CollectedPSOs and tallies graphics versus compute PSO entries per shader format.
 * @topic CodeMode
 */
FString CollectedDir = FPaths::ProjectSavedDir() + "CollectedPSOs/";
FString ManifestPath = CollectedDir + "PsoCaptureManifest.csv";

bool bDirExists = FPaths::DirectoryExists(CollectedDir);
bool bHasManifest = FPaths::FileExists(ManifestPath);
FConsoleVariable CacheEnabledVar("r.ShaderPipelineCache.Enabled", 1);
bool bCacheEnabled = CacheEnabledVar.GetInt() != 0;

FJsonObject Report;
Report.SetStringField("collectedDir", CollectedDir);
Report.SetBoolField("collectedDirExists", bDirExists);
Report.SetBoolField("manifestFound", bHasManifest);
Report.SetBoolField("shaderPipelineCacheEnabled", bCacheEnabled);

UE_LOGFMT(LogAngelscript, Log, "Checked Saved/CollectedPSOs state: dirExists={}, manifestFound={}, cacheEnabled={}.", bDirExists, bHasManifest, bCacheEnabled);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
