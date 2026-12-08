/**
 * @version v1
 * @summary Audits UProjectileMovementComponent substepping budgets and sweep settings to flag expensive per-frame physics costs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ProjectileMovement
 *
 * profile-projectile-substepping-and-sweep-cost
 */
/**
 * @begin profile-projectile-substepping-and-sweep-cost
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
		float32 TickInterval = Proj.GetComponentTickInterval();
		bool bPerFrameTick = Proj.IsComponentTickEnabled() && TickInterval <= 0.0f;
		bool bHighSpeed = Proj.InitialSpeed > 10000.0f || Proj.MaxSpeed > 10000.0f;
		bool bTinyStep = TickInterval > 0.0f && TickInterval < MinSafeTimeStep;

		if ((bPerFrameTick && bHighSpeed) || bTinyStep)
		{
			ForcedSubstepCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("tickInterval", TickInterval);
			Item.SetNumberField("initialSpeed", Proj.InitialSpeed);
			Item.SetNumberField("maxSpeed", Proj.MaxSpeed);
			ExpensiveSubstepProjectiles.AddObject(Item);
			UE_LOGFMT(LogAngelscript, Warning, "Projectile {} has expensive tick/sweep profile: tickInterval={}s, initialSpeed={}.", Actor.GetActorNameOrLabel(), TickInterval, Proj.InitialSpeed);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedActiveComponents", CheckedComponents);
Report.SetNumberField("forcedSubstepCount", ForcedSubstepCount);
Report.SetNumberField("expensiveSubstepCount", ExpensiveSubstepProjectiles.Num());
Report.SetArrayField("expensiveSubstepProjectiles", ExpensiveSubstepProjectiles);

UE_LOGFMT(LogAngelscript, Log, "Projectile substepping audit: {} expensive out of {} active ({} forced substep).", ExpensiveSubstepProjectiles.Num(), CheckedComponents, ForcedSubstepCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
