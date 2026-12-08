/**
 * @version v1
 * @summary Verify melee weapon hitbox collision activation is synchronized with active attack animation notify windows to catch permanently hot hitboxes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * verify-melee-hitbox-activation-window-sync
 */
/**
 * @begin verify-melee-hitbox-activation-window-sync
 * @summary Compares live melee weapon collision state against active AnimNotifyState_MeleeWindow intervals on each character's current montage.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for melee hitbox synchronization check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Desyncs;
int32 MeleeWeaponsChecked = 0;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr || CharActor.Mesh == nullptr)
	{
		continue;
	}

	UAnimInstance AnimInst = CharActor.Mesh.GetAnimInstance();
	bool bInMeleeNotifyWindow = false;
	if (AnimInst != nullptr && AnimInst.IsAnyMontagePlaying())
	{
		UAnimMontage Montage = AnimInst.GetCurrentActiveMontage();
		double Pos = AnimInst.Montage_GetPosition(Montage);
		bInMeleeNotifyWindow = AnimAudit::IsPositionInsideNotifyState(Montage, FName("MeleeHitboxWindow"), Pos);
	}

	TArray<AActor> Attached;
	CharActor.GetAttachedActors(Attached, true);
	for (int32 AIdx = 0; AIdx < Attached.Num(); ++AIdx)
	{
		AActor Weapon = Attached[AIdx];
		if (Weapon == nullptr || !Weapon.ActorHasTag(FName("MeleeWeapon")))
		{
			continue;
		}

		MeleeWeaponsChecked += 1;
		TArray<UPrimitiveComponent> Hitboxes;
		Weapon.GetComponentsByClass(Hitboxes);
		bool bHitboxEnabled = false;
		for (int32 HIdx = 0; HIdx < Hitboxes.Num(); ++HIdx)
		{
			if (Hitboxes[HIdx] != nullptr && Hitboxes[HIdx].GetCollisionEnabled() != ECollisionEnabled::NoCollision)
			{
				bHitboxEnabled = true;
				break;
			}
		}

		if (bHitboxEnabled && !bInMeleeNotifyWindow)
		{
			FJsonObject Item;
			Item.SetStringField("character", CharActor.GetActorNameOrLabel());
			Item.SetStringField("weapon", Weapon.GetActorNameOrLabel());
			Item.SetBoolField("hitboxEnabled", bHitboxEnabled);
			Item.SetBoolField("inMeleeNotifyWindow", bInMeleeNotifyWindow);
			Item.SetStringField("issue", "MeleeHitboxHotOutsideNotifyWindow");
			Desyncs.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("meleeWeaponsChecked", MeleeWeaponsChecked);
Report.SetNumberField("desyncCount", Desyncs.Num());
Report.SetBoolField("passed", Desyncs.Num() == 0);
Report.SetArrayField("desyncs", Desyncs);

UE_LOGFMT(LogAngelscript, Log, "Melee hitbox window audit inspected {} weapons ({} notify desyncs).", MeleeWeaponsChecked, Desyncs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
