/**
 * @version v1
 * @summary Inspects world lighting and navigation dirty state and triggers BuildLighting or BuildPaths editor jobs programmatically.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * trigger-lighting-and-navigation-build-jobs
 */
/**
 * @begin trigger-lighting-and-navigation-build-jobs
 * @summary Checks unbuilt lighting and navigation flags on the active editor world and dispatches FEditorBuildUtils build jobs when needed.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world found.");
}

FEditorWorldBuildState BuildState;
EditorBuildUtils::GetWorldBuildState(World, BuildState);

bool bTriggeredPaths = false;
bool bTriggeredLighting = false;

if (BuildState.bNavigationNeedsRebuild)
{
	bTriggeredPaths = EditorBuildUtils::TriggerBuild(World, EEditorBuildType::BuildPaths, false);
}

if (BuildState.UnbuiltLightingObjectCount > 0)
{
	bTriggeredLighting = EditorBuildUtils::TriggerBuild(World, EEditorBuildType::BuildLighting, false);
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName());
Report.SetBoolField("navigationNeedsRebuild", BuildState.bNavigationNeedsRebuild);
Report.SetNumberField("unbuiltLightingObjectCount", BuildState.UnbuiltLightingObjectCount);
Report.SetBoolField("triggeredBuildPaths", bTriggeredPaths);
Report.SetBoolField("triggeredBuildLighting", bTriggeredLighting);

UE_LOGFMT(LogAngelscript, Log, "Build check for '{}': unbuiltLights={}, navDirty={}, triggeredPaths={}, triggeredLighting={}.", World.GetName(), BuildState.UnbuiltLightingObjectCount, BuildState.bNavigationNeedsRebuild, bTriggeredPaths, bTriggeredLighting);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
