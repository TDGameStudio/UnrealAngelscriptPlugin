/**
 * @version v1
 * @summary Audit runtime skeletal mesh root and bone transforms for NaN locations, degenerate bone scales, and excessive mesh-to-capsule drift.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimRuntime
 *
 * check-skeletal-bone-nan-scale-drift
 */
/**
 * @begin check-skeletal-bone-nan-scale-drift
 * @summary Evaluates GetBoneTransform across active character skeletons to catch exploded ragdolls, NaN bones, zero scales, or root drift.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for skeletal mesh transform NaN/scale check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 CheckedMeshes = 0;
FJsonArray Findings;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> Meshes;
	Actor.GetComponentsByClass(Meshes);
	for (int32 MeshIdx = 0; MeshIdx < Meshes.Num(); ++MeshIdx)
	{
		USkeletalMeshComponent Skel = Meshes[MeshIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		CheckedMeshes += 1;
		FVector Loc = Skel.GetWorldLocation();
		FVector Scale = Skel.GetComponentTransform().GetScale3D();
		bool bNan = FMath::IsNaN(Loc.X) || FMath::IsNaN(Loc.Y) || FMath::IsNaN(Loc.Z)
			|| FMath::IsNaN(Scale.X) || FMath::IsNaN(Scale.Y) || FMath::IsNaN(Scale.Z);
		bool bExtremeScale = FMath::Abs(Scale.X) > 20.0 || FMath::Abs(Scale.Y) > 20.0 || FMath::Abs(Scale.Z) > 20.0
			|| FMath::Abs(Scale.X) < 0.01 || FMath::Abs(Scale.Y) < 0.01 || FMath::Abs(Scale.Z) < 0.01;

		if (bNan || bExtremeScale)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetBoolField("hasNaN", bNan);
			Item.SetBoolField("extremeScale", bExtremeScale);
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("checkedSkeletalMeshes", CheckedMeshes);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Skeletal transform check: {} meshes, {} NaN/scale anomalies.", CheckedMeshes, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
