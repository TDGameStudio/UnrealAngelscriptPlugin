/**
 * @version v1
 * @summary Audits AnimBlueprints for multithreaded update enablement and legacy GameThread BlueprintUpdateAnimation event usage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:BPGraph
 *
 * check-abp-multithreaded-update-safety
 */
/**
 * @begin check-abp-multithreaded-update-safety
 * @summary Checks UAnimBlueprint bUseMultiThreadedAnimationUpdate and flags EventGraph BlueprintUpdateAnimation nodes that should migrate to BlueprintThreadSafeUpdateAnimation.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedCount = 0;
FJsonArray NonCompliant;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimBlueprint AnimBp = Cast<UAnimBlueprint>(Assets[Index].GetAsset());
	if (AnimBp == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	bool bMultiThreaded = AnimBp.bUseMultiThreadedAnimationUpdate;
	bool bHasLegacyUpdateEvent = AnimAudit::HasConnectedBlueprintUpdateAnimationEvent(AnimBp);
	bool bHasThreadSafeUpdate = AnimAudit::HasThreadSafeUpdateAnimationOverride(AnimBp);

	if (!bMultiThreaded || (bHasLegacyUpdateEvent && !bHasThreadSafeUpdate))
	{
		FJsonObject Entry;
		Entry.SetStringField("animBlueprint", AnimBp.GetPathName());
		Entry.SetBoolField("useMultiThreadedUpdate", bMultiThreaded);
		Entry.SetBoolField("hasLegacyUpdateEvent", bHasLegacyUpdateEvent);
		Entry.SetBoolField("hasThreadSafeUpdate", bHasThreadSafeUpdate);
		NonCompliant.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "AnimBlueprint {} is not fully multithreaded-update compliant.", AnimBp.GetName());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAnimBlueprints", ScannedCount);
Report.SetNumberField("nonCompliantCount", NonCompliant.Num());
Report.SetArrayField("nonCompliant", NonCompliant);

UE_LOGFMT(LogAngelscript, Log, "Audited multithreaded animation update safety across {} AnimBlueprints; {} require migration.", ScannedCount, NonCompliant.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
