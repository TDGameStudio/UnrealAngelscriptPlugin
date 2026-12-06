/**
 * @version v1
 * @summary Fuzz rapid AttachToActor and DetachFromActor hierarchy cycles on spawned test actors to verify finite transforms and zero orphaned attachments.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
	Throw("No active UWorld available for attach/detach hierarchy fuzzing.");
}

AActor RootActor = Actor::SpawnActor(ATargetPoint::StaticClass(), FVector(0.0, 0.0, 200.0), FRotator::ZeroRotator);
AActor MidActor = Actor::SpawnActor(ATargetPoint::StaticClass(), FVector(100.0, 0.0, 200.0), FRotator(0.0, 30.0, 0.0));
AActor LeafActor = Actor::SpawnActor(ATargetPoint::StaticClass(), FVector(200.0, 50.0, 200.0), FRotator(0.0, 60.0, 0.0));

if (RootActor == nullptr || MidActor == nullptr || LeafActor == nullptr)
{
	Throw("Failed to spawn hierarchy actors for attach/detach fuzz test.");
}

const int32 Cycles = 20;
int32 NanFailures = 0;
int32 OrphanFailures = 0;

for (int32 Cycle = 0; Cycle < Cycles; ++Cycle)
{
	EAttachmentRule Rule = (Cycle % 2 == 0) ? EAttachmentRule::KeepWorld : EAttachmentRule::SnapToTarget;
	MidActor.AttachToActor(RootActor, n"None", Rule, Rule, EAttachmentRule::KeepRelative, false);
	LeafActor.AttachToActor(MidActor, n"None", Rule, Rule, EAttachmentRule::KeepRelative, false);

	RootActor.SetActorLocationAndRotation(FVector(double(Cycle) * 15.0, 0.0, 200.0), FRotator(0.0, double(Cycle) * 18.0, 0.0));

	FVector LeafLoc = LeafActor.GetActorLocation();
	if (LeafLoc.ContainsNaN())
	{
		NanFailures += 1;
	}

	LeafActor.DetachFromActor(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld);
	MidActor.DetachFromActor(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld);

	TArray<AActor> AttachedToRoot;
	RootActor.GetAttachedActors(AttachedToRoot, true);
	if (AttachedToRoot.Num() != 0)
	{
		OrphanFailures += 1;
	}
}

LeafActor.DestroyActor();
MidActor.DestroyActor();
RootActor.DestroyActor();

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("cyclesExecuted", Cycles);
Report.SetNumberField("nanFailures", NanFailures);
Report.SetNumberField("orphanFailures", OrphanFailures);
Report.SetBoolField("passed", NanFailures == 0 && OrphanFailures == 0);

Log(f"Attach/detach hierarchy fuzz completed {Cycles} cycles (NaN={NanFailures}, orphans={OrphanFailures}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
