/**
 * @version v1
 * @summary Audits Chaos Cloth LOD switching against skeletal mesh render LODs to detect distant characters still simulating high-density LOD0 cloth.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosCloth
 *
 * check-chaos-cloth-lod-distance-culling
 */
/**
 * @begin check-chaos-cloth-lod-distance-culling
 * @summary Compares skeletal mesh active render LOD indices with Chaos Cloth simulation LODs and cloth max distance culling thresholds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth LOD switching audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedMeshes = 0;
int32 LodMismatchCount = 0;
FJsonArray Mismatches;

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

		FChaosClothLodState LodState = ChaosClothDebug::GetClothLodState(Skel);
		if (!LodState.bHasActiveCloth)
		{
			continue;
		}

		AuditedMeshes++;
		bool bStuckAtLod0 = LodState.RenderLodIndex >= 2 && LodState.ClothSimLodIndex == 0;
		bool bMissingDistanceCull = LodState.ClothDisableDistance <= 0.0f;

		if (bStuckAtLod0 || bMissingDistanceCull)
		{
			LodMismatchCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("renderLod", LodState.RenderLodIndex);
			Item.SetNumberField("clothSimLod", LodState.ClothSimLodIndex);
			Item.SetNumberField("clothDisableDistance", LodState.ClothDisableDistance);
			Mismatches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedClothMeshes", AuditedMeshes);
Report.SetNumberField("lodMismatchCount", LodMismatchCount);
Report.SetArrayField("mismatches", Mismatches);

if (LodMismatchCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Cloth meshes stuck on LOD0 at distance or lacking cloth distance culling.", LodMismatchCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified Chaos Cloth LOD switching cleanly across {} active cloth meshes.", AuditedMeshes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
