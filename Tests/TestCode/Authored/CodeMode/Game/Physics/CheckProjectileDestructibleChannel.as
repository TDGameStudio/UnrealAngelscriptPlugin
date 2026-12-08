/**
 * @version v1
 * @summary Audits active projectile collision channels and responses against GeometryCollection destructibles to prevent shots passing through cover.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsQuery
 *
 * check-projectile-destructible-channel
 */
/**
 * @begin check-projectile-destructible-channel
 * @summary Compares collision enabled states and profile names on projectile movement actors versus UGeometryCollectionComponent actors in the world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for projectile-versus-destructible collision audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 ProjectileActors = 0;
int32 NoCollisionProjectiles = 0;
int32 DestructibleComponents = 0;
int32 NoQueryDestructibles = 0;
FJsonArray Mismatches;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UProjectileMovementComponent> ProjComps;
	Actor.GetComponentsByClass(ProjComps);
	if (ProjComps.Num() > 0)
	{
		ProjectileActors++;
		TArray<UPrimitiveComponent> Prims;
		Actor.GetComponentsByClass(Prims);
		bool bHasQueryPrim = false;
		for (int32 P = 0; P < Prims.Num(); ++P)
		{
			if (Prims[P] != nullptr && Prims[P].GetCollisionEnabled() != ECollisionEnabled::NoCollision)
			{
				bHasQueryPrim = true;
				break;
			}
		}
		if (!bHasQueryPrim)
		{
			NoCollisionProjectiles++;
			FJsonObject Item;
			Item.SetStringField("kind", "ProjectileNoCollision");
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Mismatches.AddObject(Item);
		}
	}

	TArray<UGeometryCollectionComponent> GeoComps;
	Actor.GetComponentsByClass(GeoComps);
	for (int32 G = 0; G < GeoComps.Num(); ++G)
	{
		UGeometryCollectionComponent Geo = GeoComps[G];
		if (Geo == nullptr)
		{
			continue;
		}

		DestructibleComponents++;
		ECollisionEnabled CollMode = Geo.GetCollisionEnabled();
		if (CollMode == ECollisionEnabled::NoCollision || CollMode == ECollisionEnabled::PhysicsOnly)
		{
			NoQueryDestructibles++;
			FJsonObject Item;
			Item.SetStringField("kind", "DestructibleBlocksNoQueries");
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("profile", FString::Format("{}", Geo.GetCollisionProfileName()));
			Mismatches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("projectileActors", ProjectileActors);
Report.SetNumberField("noCollisionProjectiles", NoCollisionProjectiles);
Report.SetNumberField("destructibleComponents", DestructibleComponents);
Report.SetNumberField("noQueryDestructibles", NoQueryDestructibles);
Report.SetArrayField("mismatches", Mismatches);

if (Mismatches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} projectile/destructible collision mismatches ({} non-colliding projectiles, {} non-query destructibles).", Mismatches.Num(), NoCollisionProjectiles, NoQueryDestructibles);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified collision alignment across {} projectiles and {} destructible components.", ProjectileActors, DestructibleComponents);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
