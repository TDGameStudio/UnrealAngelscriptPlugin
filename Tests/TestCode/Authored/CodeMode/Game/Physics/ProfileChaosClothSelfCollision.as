/**
 * @version v1
 * @summary Audits Chaos Cloth self-collision enablement, collision thickness, and active pair counts to control garment simulation CPU cost.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosCloth
 *
 * profile-chaos-cloth-self-collision
 */
/**
 * @begin profile-chaos-cloth-self-collision
 * @summary Inspects Chaos Cloth self-collision configuration and active self-contact counts across skeletal meshes to flag expensive garments.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth self-collision cost audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 SelfCollidingMeshes = 0;
int32 ExpensiveCount = 0;
int32 MaxSelfCollisionContacts = 256;
FJsonArray ExpensiveList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelMeshes;
	Actor.GetComponentsByClass(SkelMeshes);
	for (int32 CompIdx = 0; CompIdx < SkelMeshes.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelMeshes[CompIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		FChaosClothSelfCollisionStats SelfStats = ChaosClothDebug::GetSelfCollisionStats(Skel);
		if (!SelfStats.bUseSelfCollisions)
		{
			continue;
		}

		SelfCollidingMeshes++;
		bool bTooManyContacts = SelfStats.ActiveSelfCollisionPairs > MaxSelfCollisionContacts;
		bool bThickOverlap = SelfStats.SelfCollisionThickness > 5.0f;

		if (bTooManyContacts || bThickOverlap)
		{
			ExpensiveCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("activeSelfCollisionPairs", SelfStats.ActiveSelfCollisionPairs);
			Item.SetNumberField("selfCollisionThickness", SelfStats.SelfCollisionThickness);
			Item.SetNumberField("selfCollisionFriction", SelfStats.SelfCollisionFriction);
			ExpensiveList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("selfCollidingMeshes", SelfCollidingMeshes);
Report.SetNumberField("expensiveSelfCollisionCount", ExpensiveCount);
Report.SetArrayField("expensiveMeshes", ExpensiveList);

if (ExpensiveCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Cloth components with heavy self-collision contact counts or excessive thickness.", ExpensiveCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} self-colliding Chaos Cloth components within contact budgets.", SelfCollidingMeshes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
