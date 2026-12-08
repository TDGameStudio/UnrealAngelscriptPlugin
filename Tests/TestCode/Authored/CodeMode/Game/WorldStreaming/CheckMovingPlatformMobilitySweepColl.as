/**
 * @version v1
 * @summary Audits moving platform actors to verify movable root mobility, blocking pawn collision, and disabled unintended physics simulation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-moving-platform-mobility-sweep-coll
 */
/**
 * @begin check-moving-platform-mobility-sweep-coll
 * @summary Inspects MovingPlatform actors and their UPrimitiveComponent hierarchy for static mobility, missing collision, or rogue physics simulation.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for moving platform collision audit.");
}

TArray<AActor> Platforms;
GetAllActorsOfClassWithTag(FName("MovingPlatform"), Platforms);

int32 AuditedPlatforms = 0;
int32 IssuePlatformCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Platforms.Num(); ++Idx)
{
	AActor Platform = Platforms[Idx];
	if (Platform == nullptr)
	{
		continue;
	}

	AuditedPlatforms += 1;
	FJsonArray Issues;

	USceneComponent RootComp = Platform.GetRootComponent();
	if (RootComp == nullptr)
	{
		Issues.AddString("missing-root-component");
	}
	else if (RootComp.Mobility != EComponentMobility::Movable)
	{
		Issues.AddString("root-component-not-movable");
	}

	TArray<UPrimitiveComponent> Prims;
	Platform.GetComponentsByClass(Prims);
	bool bHasBlockingCollider = false;
	bool bSimulatingPhysics = false;

	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Prims[PrimIdx];
		if (Prim == nullptr)
		{
			continue;
		}
		if (Prim.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics || Prim.GetCollisionEnabled() == ECollisionEnabled::PhysicsOnly)
		{
			bHasBlockingCollider = true;
		}
		if (Prim.IsSimulatingPhysics())
		{
			bSimulatingPhysics = true;
		}
	}

	if (!bHasBlockingCollider)
	{
		Issues.AddString("no-blocking-collision-for-passengers");
	}
	if (bSimulatingPhysics)
	{
		Issues.AddString("kinematic-platform-unexpectedly-simulating-physics");
	}

	if (Issues.Num() > 0)
	{
		IssuePlatformCount += 1;
		FJsonObject Item;
		Item.SetStringField("platform", Platform.GetActorNameOrLabel());
		Item.SetBoolField("tickEnabled", Platform.IsActorTickEnabled());
		Item.SetArrayField("issues", Issues);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedPlatforms", AuditedPlatforms);
Report.SetNumberField("issuePlatformCount", IssuePlatformCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Moving platform audit: {} of {} platforms have mobility or collision defects.", IssuePlatformCount, AuditedPlatforms);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
