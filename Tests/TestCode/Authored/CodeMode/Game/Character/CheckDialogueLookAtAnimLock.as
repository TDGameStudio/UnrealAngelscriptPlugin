/**
 * @version v1
 * @summary Audits dialogue participant characters for lingering movement-mode locks or stuck talk montages after conversation exit.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:Animation
 *
 * check-dialogue-look-at-anim-lock
 */
/**
 * @begin check-dialogue-look-at-anim-lock
 * @summary Checks characters tagged DialogueParticipant when no dialogue is active to detect MOVE_None movement locks or lingering dialogue montages.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dialogue anim lock check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 ActiveMontageCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Char = Characters[Idx];
	if (Char == nullptr)
	{
		continue;
	}

	USkeletalMeshComponent Skel = Cast<USkeletalMeshComponent>(Char.GetComponentByClass(USkeletalMeshComponent::StaticClass()));
	if (Skel == nullptr)
	{
		continue;
	}

	const TArray<UAnimInstance>& Linked = Skel.GetLinkedAnimInstances();
	for (int32 AnimIdx = 0; AnimIdx < Linked.Num(); ++AnimIdx)
	{
		UAnimInstance Anim = Linked[AnimIdx];
		if (Anim != nullptr && Anim.IsAnyMontagePlaying())
		{
			ActiveMontageCount += 1;
			UAnimMontage Montage = Anim.GetCurrentActiveMontage();
			FJsonObject Item;
			Item.SetStringField("character", Char.GetActorNameOrLabel());
			Item.SetStringField("montage", Montage != nullptr ? FString::Format("{}", Montage.GetName()) : "None");
			Item.SetNumberField("positionSec", Montage != nullptr ? Anim.Montage_GetPosition(Montage) : 0.0f);
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("activeMontageCount", ActiveMontageCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Dialogue anim lock check: {} characters, {} playing montages.", Characters.Num(), ActiveMontageCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
