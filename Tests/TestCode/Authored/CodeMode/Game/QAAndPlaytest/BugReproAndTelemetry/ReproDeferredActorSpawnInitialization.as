/**
 * @version v1
 * @summary Repro deferred actor spawn initialization by configuring tags, scale, and tick settings before FinishSpawningActor and asserting post-finish state.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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

FVector SpawnLoc(150.0, 250.0, 120.0);
FRotator SpawnRot(0.0, 45.0, 0.0);
FVector ExpectedScale(1.5, 1.5, 2.0);
FTransform SpawnTransform(SpawnRot, SpawnLoc, ExpectedScale);

AStaticMeshActor DeferredActor = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), SpawnLoc, SpawnRot, n"None", true));
if (DeferredActor == nullptr)
{
	Throw("Failed to create deferred AStaticMeshActor during repro setup.");
}

DeferredActor.Tags.Add(n"DeferredReproVerified");
DeferredActor.SetActorTickEnabled(false);
DeferredActor.SetActorScale3D(ExpectedScale);
DeferredActor.FinishSpawningActor(SpawnTransform);

bool bHasTag = DeferredActor.ActorHasTag(n"DeferredReproVerified");
bool bTickDisabled = !DeferredActor.IsActorTickEnabled();
FVector ActualScale = DeferredActor.GetActorScale3D();
bool bScaleMatches = ActualScale.Equals(ExpectedScale, 0.01);
bool bHasRoot = DeferredActor.GetRootComponent() != nullptr;

DeferredActor.DestroyActor();

bool bPassed = bHasTag && bTickDisabled && bScaleMatches && bHasRoot;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("hasExpectedTag", bHasTag);
Report.SetBoolField("tickDisabled", bTickDisabled);
Report.SetBoolField("scaleMatches", bScaleMatches);
Report.SetBoolField("hasRootComponent", bHasRoot);
Report.SetBoolField("passed", bPassed);

Log(f"Deferred actor spawn repro completed (passed={bPassed}, tag={bHasTag}, scaleMatches={bScaleMatches}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
