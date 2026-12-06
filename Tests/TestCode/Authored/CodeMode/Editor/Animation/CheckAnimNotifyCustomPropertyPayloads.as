/**
 * @version v1
 * @summary Inspects custom UAnimNotify and UAnimNotifyState FProperty payloads on montages for null asset references and invalid scalar bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:FPropertyBridge
 *
 * check-anim-notify-custom-property-payloads
 */
/**
 * @begin check-anim-notify-custom-property-payloads
 * @summary Uses AnimAudit::GetMontageNotifyPayloads and Reflection property inspection to validate custom sound, Niagara, and damage payload fields on montage notifies.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Animations", Assets, true);

int32 ScannedMontages = 0;
int32 AuditedPayloads = 0;
FJsonArray BrokenPayloads;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimMontage Montage = Cast<UAnimMontage>(Assets[Index].GetAsset());
	if (Montage == nullptr)
	{
		continue;
	}

	ScannedMontages += 1;
	TArray<UObject> NotifyObjects;
	AnimAudit::GetMontageNotifyPayloads(Montage, NotifyObjects);

	for (int32 ObjIdx = 0; ObjIdx < NotifyObjects.Num(); ++ObjIdx)
	{
		UObject NotifyObj = NotifyObjects[ObjIdx];
		if (NotifyObj == nullptr)
		{
			continue;
		}

		AuditedPayloads += 1;
		FString ClassName = NotifyObj.GetClass().GetName();
		FString SoundVal = Reflection::GetEditorPropertyText(NotifyObj, n"Sound");
		FString NiagaraVal = Reflection::GetEditorPropertyText(NotifyObj, n"Template");
		FString DamageScaleVal = Reflection::GetEditorPropertyText(NotifyObj, n"DamageMultiplier");

		bool bNullSound = ClassName.Contains("PlaySound") && (SoundVal.IsEmpty() || SoundVal == "None");
		bool bNullVfx = ClassName.Contains("Niagara") && (NiagaraVal.IsEmpty() || NiagaraVal == "None");
		bool bZeroDamage = !DamageScaleVal.IsEmpty() && (DamageScaleVal == "0.000000" || DamageScaleVal.StartsWith("-"));

		if (bNullSound || bNullVfx || bZeroDamage)
		{
			FJsonObject Issue;
			Issue.SetStringField("montage", Montage.GetPathName());
			Issue.SetStringField("notifyClass", ClassName);
			Issue.SetBoolField("nullSoundRef", bNullSound);
			Issue.SetBoolField("nullNiagaraTemplate", bNullVfx);
			Issue.SetBoolField("invalidDamageMultiplier", bZeroDamage);
			BrokenPayloads.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMontages", ScannedMontages);
Report.SetNumberField("auditedNotifyPayloads", AuditedPayloads);
Report.SetNumberField("brokenPayloadCount", BrokenPayloads.Num());
Report.SetArrayField("brokenPayloads", BrokenPayloads);

Log(f"Inspected {AuditedPayloads} notify payloads across {ScannedMontages} montages; found {BrokenPayloads.Num()} broken payloads.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
