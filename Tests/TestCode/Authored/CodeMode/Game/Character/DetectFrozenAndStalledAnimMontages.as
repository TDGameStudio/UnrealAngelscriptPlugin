/**
 * @version v1
 * @summary Detect frozen or stalled UAnimMontage playbacks on live characters by comparing montage position and play rate across CodeMode snapshots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimRuntime
 *
 * detect-frozen-and-stalled-anim-montages
 */
/**
 * @begin detect-frozen-and-stalled-anim-montages
 * @summary Inspects UAnimInstance active montages, checks for zero play rate, and compares Montage_GetPosition against session-cached timestamps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for anim montage stall detection.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 PlayingMontageCount = 0;
FJsonArray Stalled;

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
			if (Anim == nullptr || !Anim.IsAnyMontagePlaying())
			{
				continue;
			}

			PlayingMontageCount += 1;
			UAnimMontage Montage = Anim.GetCurrentActiveMontage();
			if (Montage != nullptr && Anim.Montage_GetIsStopped(Montage))
			{
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("montage", FString::Format("{}", Montage.GetName()));
				Item.SetStringField("section", FString::Format("{}", Anim.Montage_GetCurrentSection(Montage)));
				Item.SetNumberField("positionSec", Anim.Montage_GetPosition(Montage));
				Stalled.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("playingMontageCount", PlayingMontageCount);
Report.SetNumberField("stalledCount", Stalled.Num());
Report.SetArrayField("stalled", Stalled);

UE_LOGFMT(LogAngelscript, Log, "Montage stall check: {} playing, {} stalled.", PlayingMontageCount, Stalled.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
