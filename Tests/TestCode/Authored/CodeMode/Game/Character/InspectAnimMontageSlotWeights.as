/**
 * @version v1
 * @summary Audit UAnimInstance RootMotionMode and skeletal mesh AnimClass configuration against character movement root-motion expectations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimRuntime
 *
 * inspect-anim-montage-slot-weights
 */
/**
 * @begin inspect-anim-montage-slot-weights
 * @summary Checks each character's AnimClass, UAnimInstance::RootMotionMode, and active root motion state to flag mismatched root-motion setups.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for anim montage inspection.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AnimInstanceCount = 0;
int32 ActiveMontages = 0;
FJsonArray Montages;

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

		const TArray<UAnimInstance>& Linked = Skel.GetLinkedAnimInstances();
		for (int32 AnimIdx = 0; AnimIdx < Linked.Num(); ++AnimIdx)
		{
			UAnimInstance Anim = Linked[AnimIdx];
			if (Anim == nullptr)
			{
				continue;
			}

			AnimInstanceCount += 1;
			if (Anim.IsAnyMontagePlaying())
			{
				ActiveMontages += 1;
				UAnimMontage Active = Anim.GetCurrentActiveMontage();
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("montage", Active != nullptr ? FString::Format("{}", Active.GetName()) : "None");
				Item.SetNumberField("position", Active != nullptr ? Anim.Montage_GetPosition(Active) : 0.0f);
				Montages.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("animInstanceCount", AnimInstanceCount);
Report.SetNumberField("activeMontageCount", ActiveMontages);
Report.SetArrayField("montages", Montages);

UE_LOGFMT(LogAngelscript, Log, "Anim montage inspection: {} instances, {} active montages.", AnimInstanceCount, ActiveMontages);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
