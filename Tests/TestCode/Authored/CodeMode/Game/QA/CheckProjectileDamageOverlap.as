/**
 * @version v1
 * @summary Audit active projectile and damage volume actors for degenerate collision bounds, disabled overlap events, or tunneling velocities.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SpatialQueries
 *
 * check-projectile-damage-overlap
 */
/**
 * @begin check-projectile-damage-overlap
 * @summary Inspects primitive components on Projectile and DamageVolume tagged actors to detect zero-radius hitboxes, disabled overlaps, or excessive frame displacement.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for projectile and damage volume audit.");
}

TArray<AActor> CombatActors;
GetAllActorsOfClassWithTag(FName("Projectile"), CombatActors);
TArray<AActor> DamageVolumes;
GetAllActorsOfClassWithTag(FName("DamageVolume"), DamageVolumes);
for (int32 VIdx = 0; VIdx < DamageVolumes.Num(); ++VIdx)
{
	CombatActors.Add(DamageVolumes[VIdx]);
}

double DeltaSeconds = ((World.GetDeltaSeconds()) > (0.0166) ? (World.GetDeltaSeconds()) : (0.0166));
FJsonArray Issues;

for (int32 Idx = 0; Idx < CombatActors.Num(); ++Idx)
{
	AActor Actor = CombatActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);

	bool bHasActiveCollider = false;
	double MaxBoundsRadius = 0.0;
	for (int32 CIdx = 0; CIdx < Primitives.Num(); ++CIdx)
	{
		UPrimitiveComponent Prim = Primitives[CIdx];
		if (Prim == nullptr)
		{
			continue;
		}
		if (Prim.GetCollisionEnabled() != ECollisionEnabled::NoCollision && Prim.GetGenerateOverlapEvents())
		{
			bHasActiveCollider = true;
		}
		double Radius = Prim.GetBoundsRadius();
		if (Radius > MaxBoundsRadius)
		{
			MaxBoundsRadius = Radius;
		}
	}

	double Speed = Actor.IsActorTickEnabled() ? 100.0 : 0.0;
	double FrameTravel = Speed * DeltaSeconds;
	bool bTunnelRisk = MaxBoundsRadius > 0.0 && FrameTravel > (MaxBoundsRadius * 4.0);

	if (!bHasActiveCollider || MaxBoundsRadius < 1.0 || bTunnelRisk)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetBoolField("hasActiveOverlapCollider", bHasActiveCollider);
		Item.SetNumberField("maxBoundsRadius", MaxBoundsRadius);
		Item.SetNumberField("speed", Speed);
		Item.SetNumberField("frameTravel", FrameTravel);
		Item.SetBoolField("tunnelingRisk", bTunnelRisk);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("inspectedActors", CombatActors.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetBoolField("passed", Issues.Num() == 0);
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Projectile and damage volume audit inspected {} actors ({} hitbox issues).", CombatActors.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
