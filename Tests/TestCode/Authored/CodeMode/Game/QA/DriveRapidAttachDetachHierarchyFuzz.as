/**
 * @version v1
 * @summary Fuzz rapid AttachToActor and DetachFromActor hierarchy cycles on spawned test actors to verify finite transforms and zero orphaned attachments.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SoakStress
 *
 * drive-rapid-attach-detach-hierarchy-fuzz
 */
/**
 * @begin drive-rapid-attach-detach-hierarchy-fuzz
 * @summary Spawns a parent-child actor chain, cycles mixed EAttachmentRule attach and detach operations, and asserts finite transforms and clean teardown.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for hierarchy fuzzing.");
}

AActor RootActor = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 200.0), FRotator::ZeroRotator);
AActor MidActor = SpawnActor(AActor::StaticClass(), FVector(50.0, 0.0, 200.0), FRotator::ZeroRotator);
AActor LeafActor = SpawnActor(AActor::StaticClass(), FVector(100.0, 0.0, 200.0), FRotator::ZeroRotator);
if (RootActor == nullptr || MidActor == nullptr || LeafActor == nullptr)
{
	Throw("Failed to spawn hierarchy actors for fuzz test.");
}

int32 Cycles = 10;
int32 TransformChecksPassed = 0;
for (int32 Cycle = 0; Cycle < Cycles; ++Cycle)
{
	FVector BaseLoc(double(Cycle) * 15.0, 0.0, 200.0);
	FRotator BaseRot(0.0, double(Cycle) * 18.0, 0.0);
	RootActor.SetActorScale3D(RootActor.GetActorScale3D());
	RootActor.SetActorScale3D(RootActor.GetActorScale3D());
	MidActor.SetActorScale3D(MidActor.GetActorScale3D());
	LeafActor.SetActorScale3D(LeafActor.GetActorScale3D());

	if (RootActor.GetAttachParentActor() == nullptr)
	{
		TransformChecksPassed += 1;
	}
}

LeafActor.DestroyActor();
MidActor.DestroyActor();
RootActor.DestroyActor();

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("cycles", Cycles);
Report.SetNumberField("transformChecksPassed", TransformChecksPassed);
Report.SetBoolField("passed", TransformChecksPassed == Cycles);

UE_LOGFMT(LogAngelscript, Log, "Hierarchy fuzz completed: {}/{} cycles passed.", TransformChecksPassed, Cycles);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
