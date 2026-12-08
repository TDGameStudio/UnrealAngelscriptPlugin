/**
 * @version v1
 * @summary Detects Chaos Cloth meshes with bloated physics asset collision capsule counts or unnecessary world environment collision enabled.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosCloth
 *
 * detect-chaos-cloth-environment-collision-capsule-bloat
 */
/**
 * @begin detect-chaos-cloth-environment-collision-capsule-bloat
 * @summary Counts collision spheres, tapered capsules, and convexes evaluated per cloth particle alongside bCollideWithEnvironment flags.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth collision capsule bloat audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCount = 0;
int32 BloatedCount = 0;
int32 MaxRecommendedShapes = 24;
FJsonArray BloatedList;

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

		FChaosClothCollisionShapeStats ShapeStats = ChaosClothDebug::GetCollisionShapeStats(Skel);
		if (!ShapeStats.bHasActiveCloth)
		{
			continue;
		}

		AuditedCount++;
		int32 TotalShapes = ShapeStats.SphereCount + ShapeStats.TaperedCapsuleCount + ShapeStats.ConvexCount;
		if (TotalShapes > MaxRecommendedShapes || ShapeStats.bCollideWithEnvironment)
		{
			BloatedCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("totalCollisionShapes", TotalShapes);
			Item.SetNumberField("taperedCapsules", ShapeStats.TaperedCapsuleCount);
			Item.SetNumberField("convexShapes", ShapeStats.ConvexCount);
			Item.SetBoolField("collideWithEnvironment", ShapeStats.bCollideWithEnvironment);
			BloatedList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedClothMeshes", AuditedCount);
Report.SetNumberField("bloatedOrEnvCollidingCount", BloatedCount);
Report.SetArrayField("flaggedMeshes", BloatedList);

if (BloatedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Cloth meshes with over {} collision shapes or environment collision enabled.", BloatedCount, MaxRecommendedShapes);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} Chaos Cloth meshes with lean collision primitive budgets.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
