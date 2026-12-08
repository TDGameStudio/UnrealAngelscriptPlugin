/**
 * @version v1
 * @summary Audits UBodySetup::AggGeom simple collision primitive counts across active runtime components to flag excessive convex hull budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * profile-body-setup-agg-geom-complexity
 */
/**
 * @begin profile-body-setup-agg-geom-complexity
 * @summary Inspects SphereElems, BoxElems, SphylElems, and ConvexElems counts on active UBodySetup::AggGeom instances to catch overly complex hulls.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for AggGeom complexity audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedSetups = 0;
int32 HeavyConvexCount = 0;
int32 MaxConvexHulls = 0;
FJsonArray HeavyAssets;
TMap<FString, bool> SeenSetups;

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
		if (Prim == nullptr || Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}

		UBodySetup Setup = Prim.GetBodySetup();
		if (Setup == nullptr)
		{
			continue;
		}

		FString SetupKey = Setup.GetOuter() != nullptr ? Setup.GetOuter().GetPathName() : Setup.GetPathName();
		if (SeenSetups.Contains(SetupKey))
		{
			continue;
		}
		SeenSetups.Add(SetupKey, true);
		AuditedSetups++;

		FKAggregateGeom AggGeom = Setup.AggGeom;
		int32 Spheres = AggGeom.SphereElems.Num();
		int32 Boxes = AggGeom.BoxElems.Num();
		int32 Capsules = AggGeom.SphylElems.Num();
		int32 Convexes = AggGeom.ConvexElems.Num();
		int32 TotalElems = Spheres + Boxes + Capsules + Convexes;

		if (Convexes > MaxConvexHulls)
		{
			MaxConvexHulls = Convexes;
		}

		if (Convexes > 16 || TotalElems > 32)
		{
			HeavyConvexCount++;
			FJsonObject Item;
			Item.SetStringField("assetPath", SetupKey);
			Item.SetNumberField("sphereElems", Spheres);
			Item.SetNumberField("boxElems", Boxes);
			Item.SetNumberField("capsuleElems", Capsules);
			Item.SetNumberField("convexElems", Convexes);
			Item.SetNumberField("totalElems", TotalElems);
			HeavyAssets.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("uniqueBodySetupsAudited", AuditedSetups);
Report.SetNumberField("heavySetupCount", HeavyConvexCount);
Report.SetNumberField("maxConvexHulls", MaxConvexHulls);
Report.SetArrayField("heavySetups", HeavyAssets);

UE_LOGFMT(LogAngelscript, Log, "AggGeom audit checked {} unique BodySetups; {} exceed complexity limits (max {} convex hulls).", AuditedSetups, HeavyConvexCount, MaxConvexHulls);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
