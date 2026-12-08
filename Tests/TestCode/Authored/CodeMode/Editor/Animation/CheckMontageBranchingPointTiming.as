/**
 * @version v1
 * @summary Audits gameplay-critical combat montage notifies to ensure they use BranchingPoint tick type instead of Queued.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-montage-branching-point-timing
 */
/**
 * @begin check-montage-branching-point-timing
 * @summary Inspects UAnimMontage Notifies and MontageTickType so combo window, hitbox, and cancel-frame notifies fire deterministically via BranchingPoint.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations/Combat"), Assets, true);

int32 ScannedMontages = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimMontage Montage = Cast<UAnimMontage>(Assets[Index].GetAsset());
	if (Montage == nullptr)
	{
		continue;
	}

	ScannedMontages += 1;
	TArray<FAnimNotifyEvent> Events = Montage.Notifies;
	FJsonArray MisconfiguredNotifies;

	for (int32 EvIdx = 0; EvIdx < Events.Num(); ++EvIdx)
	{
		FAnimNotifyEvent Event = Events[EvIdx];
		FString Label = FString::Format("{}", Event.NotifyName);
		if (Event.Notify != nullptr)
		{
			Label = Event.Notify.GetClass().GetName();
		}
		else if (Event.NotifyStateClass != nullptr)
		{
			Label = Event.NotifyStateClass.GetClass().GetName();
		}

		FString Lower = Label.ToLower();
		bool bGameplayCritical = Lower.Contains("hitbox") || Lower.Contains("combo") || Lower.Contains("parry") || Lower.Contains("cancel");
		if (bGameplayCritical && Event.MontageTickType != EMontageNotifyTickType::BranchingPoint)
		{
			FJsonObject Item;
			Item.SetStringField("notify", Label);
			Item.SetNumberField("triggerTime", Event.GetTriggerTime());
			Item.SetStringField("actualTickType", "Queued");
			MisconfiguredNotifies.AddObject(Item);
		}
	}

	if (MisconfiguredNotifies.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("montage", Montage.GetPathName());
		Entry.SetNumberField("branchingPointCount", Montage.BranchingPointMarkers.Num());
		Entry.SetArrayField("misconfiguredNotifies", MisconfiguredNotifies);
		Violations.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Combat montage {} has {} critical notifies using Queued tick type.", Montage.GetName(), MisconfiguredNotifies.Num());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCombatMontages", ScannedMontages);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited branching points across {} combat montages; {} need tick type fixes.", ScannedMontages, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
