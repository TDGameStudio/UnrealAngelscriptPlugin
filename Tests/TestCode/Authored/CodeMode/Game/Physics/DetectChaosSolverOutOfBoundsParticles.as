/**
 * @version v1
 * @summary Iterates Chaos solver particle handles directly to detect out-of-bounds or denormalized particles orphaned from actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * detect-chaos-solver-out-of-bounds-particles
 */
/**
 * @begin detect-chaos-solver-out-of-bounds-particles
 * @summary Scans active dynamic Chaos particle handles for coordinates beyond 20 km world bounds or non-finite linear momentum.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos particle bounds scan.");
}

Chaos::FPBDRigidsSolver Solver = World.GetPhysicsScene().GetSolver();
TArray<FChaosParticleSnapshot> Snapshots;
ChaosDebug::CollectActiveDynamicParticles(Solver, Snapshots);

float64 MaxWorldExtentCm = 2000000.0;
int32 OutOfBoundsCount = 0;
int32 NonFiniteCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < Snapshots.Num(); ++Idx)
{
	FChaosParticleSnapshot P = Snapshots[Idx];
	bool bFinite = FMath::IsFinite(P.Position.X) && FMath::IsFinite(P.Position.Y) && FMath::IsFinite(P.Position.Z)
		&& FMath::IsFinite(P.LinearVelocity.X) && FMath::IsFinite(P.LinearVelocity.Y) && FMath::IsFinite(P.LinearVelocity.Z);
	bool bOutOfBounds = !bFinite || P.Position.GetAbsMax() > MaxWorldExtentCm;

	if (!bFinite)
	{
		NonFiniteCount++;
	}
	if (bOutOfBounds)
	{
		OutOfBoundsCount++;
		if (Anomalies.Num() < 32)
		{
			FJsonObject Item;
			Item.SetNumberField("particleUniqueIdx", P.UniqueIdx);
			Item.SetStringField("debugName", P.DebugName);
			Item.SetBoolField("isFinite", bFinite);
			Item.SetNumberField("absMaxCoordCm", P.Position.GetAbsMax());
			Anomalies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("scannedActiveParticles", Snapshots.Num());
Report.SetNumberField("outOfBoundsCount", OutOfBoundsCount);
Report.SetNumberField("nonFiniteCount", NonFiniteCount);
Report.SetArrayField("anomalies", Anomalies);

if (OutOfBoundsCount > 0 || NonFiniteCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Chaos solver has {} out-of-bounds and {} non-finite active particles.", OutOfBoundsCount, NonFiniteCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} active Chaos particles are finite and within world extents.", Snapshots.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
