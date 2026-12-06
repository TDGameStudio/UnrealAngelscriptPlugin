/**
 * @version v1
 * @summary Audits UProjectileMovementComponent substepping budgets and sweep settings to flag expensive per-frame physics costs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ProjectileMovement
 *
 * audit-projectile-substepping-and-sweep-cost
 */
/**
 * @begin audit-projectile-substepping-and-sweep-cost
 * @summary Inspects bForceSubStepping, MaxSimulationTimeStep, and MaxSimulationIterations across live projectile components.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for projectile substepping cost audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const float32 MinSafeTimeStep = 0.01f;
const int32 MaxSafeIterations = 8;

int32 CheckedComponents = 0;
int32 ForcedSubstepCount = 0;
FJsonArray ExpensiveSubstepProjectiles;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UProjectileMovementComponent> ProjComps;
	Actor.GetComponentsByClass(ProjComps);
	for (int32 CompIdx = 0; CompIdx < ProjComps.Num(); ++CompIdx)
	{
		UProjectileMovementComponent Proj = ProjComps[CompIdx];
		if (Proj == nullptr || !Proj.IsActive())
		{
			continue;
		}

		CheckedComponents += 1;
		if (Proj.bForceSubStepping)
		{
			ForcedSubstepCount += 1;
		}

		bool bTinyStep = Proj.MaxSimulationTimeStep > 0.0f && Proj.MaxSimulationTimeStep < MinSafeTimeStep;
		bool bExcessiveIters = Proj.MaxSimulationIterations > MaxSafeIterations;

		if (Proj.bForceSubStepping && (bTinyStep || bExcessiveIters))
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetBoolField("forceSubStepping", Proj.bForceSubStepping);
			Item.SetNumberField("maxSimTimeStep", Proj.MaxSimulationTimeStep);
			Item.SetNumberField("maxSimIterations", Proj.MaxSimulationIterations);
			Item.SetBoolField("sweepCollision", Proj.bSweepCollision);
			ExpensiveSubstepProjectiles.AddObject(Item);
			Warning(f"Projectile {Actor.GetActorNameOrLabel()} has expensive substepping: step={Proj.MaxSimulationTimeStep}s, iters={Proj.MaxSimulationIterations}.");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedActiveComponents", CheckedComponents);
Report.SetNumberField("forcedSubstepCount", ForcedSubstepCount);
Report.SetNumberField("expensiveSubstepCount", ExpensiveSubstepProjectiles.Num());
Report.SetArrayField("expensiveSubstepProjectiles", ExpensiveSubstepProjectiles);

Log(f"Projectile substepping audit: {ExpensiveSubstepProjectiles.Num()} expensive out of {CheckedComponents} active ({ForcedSubstepCount} forced substep).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
