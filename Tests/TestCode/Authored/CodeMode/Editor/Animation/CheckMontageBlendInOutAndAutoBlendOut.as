/**
 * @version v1
 * @summary Audits montage blend-in, blend-out, and auto-blend-out settings to catch zero-frame pops and blends longer than clip duration.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-montage-blend-in-out-and-auto-blend-out
 */
/**
 * @begin check-montage-blend-in-out-and-auto-blend-out
 * @summary Checks UAnimMontage BlendIn, BlendOut, BlendOutTriggerTime, and bEnableAutoBlendOut against play length to detect visual snapping.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

int32 ScannedMontages = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimMontage Montage = Cast<UAnimMontage>(Assets[Index].GetAsset());
	if (Montage == nullptr)
	{
		continue;
	}

	ScannedMontages += 1;
	float32 PlayLen = Montage.GetPlayLength();
	float32 BlendInTime = Montage.BlendIn.GetBlendTime();
	float32 BlendOutTime = Montage.BlendOut.GetBlendTime();
	bool bAutoBlendOut = Montage.bEnableAutoBlendOut;

	bool bZeroPop = (BlendInTime <= 0.001 || BlendOutTime <= 0.001);
	bool bExceedsLength = (BlendInTime + BlendOutTime > PlayLen && PlayLen > 0.0);
	bool bDisabledAutoBlendOut = !bAutoBlendOut && !Montage.GetName().Contains("Hold");

	if (bZeroPop || bExceedsLength || bDisabledAutoBlendOut)
	{
		FJsonObject Entry;
		Entry.SetStringField("montage", Montage.GetPathName());
		Entry.SetNumberField("playLength", PlayLen);
		Entry.SetNumberField("blendInTime", BlendInTime);
		Entry.SetNumberField("blendOutTime", BlendOutTime);
		Entry.SetBoolField("enableAutoBlendOut", bAutoBlendOut);
		Entry.SetBoolField("zeroBlendPop", bZeroPop);
		Entry.SetBoolField("blendsExceedLength", bExceedsLength);
		Issues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMontages", ScannedMontages);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited blend-in/out timings across {} montages; flagged {} assets.", ScannedMontages, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
