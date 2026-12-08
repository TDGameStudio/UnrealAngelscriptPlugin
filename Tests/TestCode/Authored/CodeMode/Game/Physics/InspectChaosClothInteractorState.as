/**
 * @version v1
 * @summary Audits active ChaosClothingInteractor runtime overrides for stuck non-default gravity, anim-drive stiffness, or velocity scale states.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosCloth
 *
 * inspect-chaos-cloth-interactor-state
 */
/**
 * @begin inspect-chaos-cloth-interactor-state
 * @summary Compares live UChaosClothingInteractor parameters against asset defaults to detect gameplay overrides that were never restored.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth interactor override audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 InteractorCount = 0;
int32 OverriddenCount = 0;
FJsonArray OverriddenList;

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

		FChaosClothInteractorState State = ChaosClothDebug::GetInteractorOverrideState(Skel);
		if (!State.bHasInteractor)
		{
			continue;
		}

		InteractorCount++;
		bool bGravityOverridden = FMath::Abs(State.GravityScale - 1.0f) > 0.05f;
		bool bAnimDriveStuck = State.AnimDriveStiffness > 0.9f;
		bool bVelocityScaleZero = State.LinearVelocityScale.SizeSquared() <= 0.0001f;

		if (bGravityOverridden || bAnimDriveStuck || bVelocityScaleZero)
		{
			OverriddenCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("gravityScale", State.GravityScale);
			Item.SetNumberField("animDriveStiffness", State.AnimDriveStiffness);
			Item.SetNumberField("velocityScaleMag", State.LinearVelocityScale.Size());
			OverriddenList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("activeInteractors", InteractorCount);
Report.SetNumberField("overriddenCount", OverriddenCount);
Report.SetArrayField("overriddenInteractors", OverriddenList);

if (OverriddenCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Cloth interactors with non-default gravity, anim-drive, or zeroed velocity scale.", OverriddenCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} Chaos Cloth interactors with clean default runtime parameters.", InteractorCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
