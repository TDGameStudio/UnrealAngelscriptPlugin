/**
 * @version v1
 * @summary Audits projectile actors for missing InitialLifeSpan or expired lifetimes that cause permanent world accumulation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ProjectileMovement
 *
 * audit-projectile-lifetime-and-span-leaks
 */
/**
 * @begin audit-projectile-lifetime-and-span-leaks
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
	float32 RemainingSpan = Actor.GetLifeSpan();
	float32 InitialSpan = Actor.InitialLifeSpan;
	bool bNoExpiration = (RemainingSpan <= 0.0f && InitialSpan <= 0.0f);
	bool bExcessiveSpan = (RemainingSpan > MaxReasonableLifeSpan || InitialSpan > MaxReasonableLifeSpan);

	if (bNoExpiration)
	{
		ImmortalCount += 1;
	}

	if (bNoExpiration || bExcessiveSpan)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("className", Actor.GetClass().GetName());
		Item.SetNumberField("initialLifeSpan", InitialSpan);
		Item.SetNumberField("remainingLifeSpan", RemainingSpan);
		Item.SetBoolField("immortalProjectile", bNoExpiration);
		LifetimeAnomalies.AddObject(Item);
		Warning(f"Projectile {Actor.GetActorNameOrLabel()} has unsafe lifespan: initial={InitialSpan}s, remaining={RemainingSpan}s.");
	}
}

FJsonObject Report;
Report.SetNumberField("projectileActorCount", ProjectileActorCount);
Report.SetNumberField("immortalProjectileCount", ImmortalCount);
Report.SetNumberField("anomalyCount", LifetimeAnomalies.Num());
Report.SetArrayField("lifetimeAnomalies", LifetimeAnomalies);

Log(f"Projectile lifetime audit: {ImmortalCount} immortal, {LifetimeAnomalies.Num()} total anomalies across {ProjectileActorCount} projectiles.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
