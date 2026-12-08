/**
 * @version v1
 * @summary Audits FBodyInstance per-body solver iteration overrides that silently multiply Chaos island solve cost.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * check-body-instance-solver-overrides
 */
/**
 * @begin check-body-instance-solver-overrides
 * @summary Inspects PositionSolverIterationCount, VelocitySolverIterationCount, and ProjectionSolverIterationCount on simulating FBodyInstance structs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FBodyInstance solver iteration audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedBodies = 0;
int32 HighOverrideCount = 0;
FJsonArray HighOverrides;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		AuditedBodies++;
		FBodyInstance Body = Prim.GetBodyInstance();
		int32 PosIters = Body.PositionSolverIterationCount;
		int32 VelIters = Body.VelocitySolverIterationCount;
		int32 ProjIters = Body.ProjectionSolverIterationCount;

		if (PosIters > 12 || VelIters > 4 || ProjIters > 4)
		{
			HighOverrideCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetNumberField("positionIterations", PosIters);
			Item.SetNumberField("velocityIterations", VelIters);
			Item.SetNumberField("projectionIterations", ProjIters);
			HighOverrides.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedBodies", AuditedBodies);
Report.SetNumberField("highOverrideCount", HighOverrideCount);
Report.SetArrayField("highOverrides", HighOverrides);

if (HighOverrideCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} rigid bodies with inflated per-body Chaos solver iteration counts.", HighOverrideCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} simulating bodies; all solver iteration overrides are within budget.", AuditedBodies);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
