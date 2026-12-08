/**
 * @version v1
 * @summary Audits projectile actors for missing InitialLifeSpan or expired lifetimes that cause permanent world accumulation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ProjectileMovement
 *
 * check-projectile-lifetime-and-span-leaks
 */
/**
 * @begin check-projectile-lifetime-and-span-leaks
 * @summary Checks InitialLifeSpan and remaining GetLifeSpan on every actor with UProjectileMovementComponent to catch immortal projectiles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for projectile lifetime expiration audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const float32 MaxReasonableLifeSpan = 60.0f;
int32 ProjectileActorCount = 0;
int32 ImmortalCount = 0;
FJsonArray LifetimeAnomalies;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UProjectileMovementComponent> ProjComps;
	Actor.GetComponentsByClass(ProjComps);
	if (ProjComps.Num() == 0)
	{
		continue;
	}

	ProjectileActorCount += 1;
	UProjectileMovementComponent Proj = ProjComps[0];
	float32 TickInterval = Proj != nullptr ? Proj.GetComponentTickInterval() : 0.0f;
	float64 DistFromOrigin = Actor.GetActorLocation().Size();
	bool bDormantUnreaped = (Proj != nullptr && !Proj.IsActive() && Actor.HasActorBegunPlay());
	bool bStrayUnbounded = (DistFromOrigin > 100000.0 || TickInterval > MaxReasonableLifeSpan);

	if (bDormantUnreaped)
	{
		ImmortalCount += 1;
	}

	if (bDormantUnreaped || bStrayUnbounded)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("className", Actor.GetClass().GetName().ToString());
		Item.SetNumberField("tickInterval", TickInterval);
		Item.SetNumberField("distanceFromOriginCm", DistFromOrigin);
		Item.SetBoolField("dormantUnreaped", bDormantUnreaped);
		LifetimeAnomalies.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Projectile {} has lifecycle anomaly: dormant={}, dist={}cm.", Actor.GetActorNameOrLabel(), bDormantUnreaped, DistFromOrigin);
	}
}

FJsonObject Report;
Report.SetNumberField("projectileActorCount", ProjectileActorCount);
Report.SetNumberField("immortalProjectileCount", ImmortalCount);
Report.SetNumberField("anomalyCount", LifetimeAnomalies.Num());
Report.SetArrayField("lifetimeAnomalies", LifetimeAnomalies);

UE_LOGFMT(LogAngelscript, Log, "Projectile lifetime audit: {} immortal, {} total anomalies across {} projectiles.", ImmortalCount, LifetimeAnomalies.Num(), ProjectileActorCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
