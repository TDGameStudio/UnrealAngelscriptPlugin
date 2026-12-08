/**
 * @version v1
 * @summary Audits additive animation sequences for missing base pose sequences, invalid reference frames, and skeleton mismatches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-additive-anim-base-pose-settings
 */
/**
 * @begin check-additive-anim-base-pose-settings
 * @summary Inspects AdditiveAnimType, RefPoseType, RefPoseSeq, and RefFrameIndex on UAnimSequence assets to prevent runtime additive pose corruption.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

int32 ScannedCount = 0;
int32 AdditiveCount = 0;
FJsonArray BrokenAdditives;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimSequence Seq = Cast<UAnimSequence>(Assets[Index].GetAsset());
	if (Seq == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	if (Seq.AdditiveAnimType == EAdditiveAnimationType::AAT_None)
	{
		continue;
	}

	AdditiveCount += 1;
	bool bNeedsRefSeq = (Seq.RefPoseType == EAdditiveBasePoseType::ABPT_AnimScaled || Seq.RefPoseType == EAdditiveBasePoseType::ABPT_AnimFrame);
	FString Reason = "";

	if (Seq.RefPoseType == EAdditiveBasePoseType::ABPT_None)
	{
		Reason = "AdditiveBasePoseTypeIsNone";
	}
	else if (bNeedsRefSeq && Seq.RefPoseSeq == nullptr)
	{
		Reason = "MissingRefPoseSequence";
	}
	else if (bNeedsRefSeq && Seq.RefPoseSeq.GetSkeleton() != Seq.GetSkeleton())
	{
		Reason = "RefPoseSkeletonMismatch";
	}
	else if (Seq.RefPoseType == EAdditiveBasePoseType::ABPT_AnimFrame && Seq.RefPoseSeq != nullptr)
	{
		int32 RefFrames = Seq.RefPoseSeq.GetDataModel().GetNumberOfFrames();
		if (Seq.RefFrameIndex < 0 || Seq.RefFrameIndex >= RefFrames)
		{
			Reason = "RefFrameIndexOutOfRange";
		}
	}

	if (!Reason.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Seq.GetPathName());
		Entry.SetStringField("reason", Reason);
		Entry.SetNumberField("additiveType", int32(Seq.AdditiveAnimType));
		Entry.SetNumberField("refPoseType", int32(Seq.RefPoseType));
		Entry.SetNumberField("refFrameIndex", Seq.RefFrameIndex);
		BrokenAdditives.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Broken additive sequence {}: {}.", Seq.GetName(), Reason);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedCount);
Report.SetNumberField("additiveSequences", AdditiveCount);
Report.SetNumberField("brokenCount", BrokenAdditives.Num());
Report.SetArrayField("brokenAdditives", BrokenAdditives);

UE_LOGFMT(LogAngelscript, Log, "Audited {} additive sequences out of {} total; found {} invalid configurations.", AdditiveCount, ScannedCount, BrokenAdditives.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
