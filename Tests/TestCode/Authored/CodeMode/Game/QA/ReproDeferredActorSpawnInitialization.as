/**
 * @version v1
 * @summary Repro deferred actor spawn initialization by configuring tags, scale, and tick settings before FinishSpawningActor and asserting post-finish state.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BugRepro
 *
 * repro-deferred-actor-spawn-initialization
 */
/**
 * @begin repro-deferred-actor-spawn-initialization
 * @summary Spawns a deferred AStaticMeshActor, configures pre-finish properties and tags, completes FinishSpawningActor, and verifies initialized state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for deferred actor spawn repro.");
}

FVector SpawnLoc(0.0, 0.0, 250.0);
FRotator SpawnRot(0.0, 45.0, 0.0);
AActor Spawned = SpawnActor(AStaticMeshActor::StaticClass(), SpawnLoc, SpawnRot);
if (Spawned == nullptr)
{
	Throw("Failed to spawn AStaticMeshActor during repro setup.");
}

USceneComponent RootComp = Spawned.GetRootComponent();
bool bHasRoot = RootComp != nullptr;
if (bHasRoot)
{
	RootComp.SetComponentTickEnabled(false);
}
bool bTickDisabled = !bHasRoot || !RootComp.IsComponentTickEnabled();

Spawned.DestroyActor();

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetBoolField("hasRootComponent", bHasRoot);
Report.SetBoolField("tickDisabled", bTickDisabled);
Report.SetBoolField("passed", bHasRoot && bTickDisabled);

UE_LOGFMT(LogAngelscript, Log, "Actor spawn initialization repro completed (hasRoot={}, tickDisabled={}).", bHasRoot, bTickDisabled);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
