/**
 * @version v1
 * @summary Evaluates root bone displacement in IAnimationDataModel against bEnableRootMotion and bForceRootLock flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-root-motion-displacement-and-lock-flags
 */
/**
 * @begin check-root-motion-displacement-and-lock-flags
 * @summary Compares start and end root bone transforms on UAnimSequence assets to detect moving root tracks missing root motion flags or static clips with root motion enabled.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations/Locomotion"), Assets, true);

float32 DisplacementThresholdCm = 5.0;
int32 ScannedCount = 0;
FJsonArray Anomalies;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimSequence Seq = Cast<UAnimSequence>(Assets[Index].GetAsset());
	if (Seq == nullptr)
	{
		continue;
	}

	IAnimationDataModel DataModel = Seq.GetDataModel();
	USkeleton Skeleton = Seq.GetSkeleton();
	if (DataModel == nullptr || Skeleton == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	FName RootBone = Skeleton.GetReferenceSkeleton().GetBoneName(0);
	int32 NumFrames = DataModel.GetNumberOfFrames();
	if (NumFrames < 2 || !DataModel.IsValidBoneTrackName(RootBone))
	{
		continue;
	}

	FTransform StartTf = DataModel.GetBoneTrackTransform(RootBone, FFrameNumber(0));
	FTransform EndTf = DataModel.GetBoneTrackTransform(RootBone, FFrameNumber(NumFrames - 1));
	float32 Displacement = float32(StartTf.GetLocation().Distance(EndTf.GetLocation()));

	bool bRootMotionOn = Seq.bEnableRootMotion;
	bool bRootLocked = Seq.bForceRootLock;

	FString IssueType = "";
	if (Displacement >= DisplacementThresholdCm && !bRootMotionOn && !bRootLocked)
	{
		IssueType = "UnflaggedRootMotionDisplacement";
	}
	else if (Displacement < 0.5 && bRootMotionOn)
	{
		IssueType = "RootMotionEnabledWithoutDisplacement";
	}

	if (!IssueType.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Seq.GetPathName());
		Entry.SetStringField("issue", IssueType);
		Entry.SetNumberField("rootDisplacementCm", Displacement);
		Entry.SetBoolField("enableRootMotion", bRootMotionOn);
		Entry.SetBoolField("forceRootLock", bRootLocked);
		Anomalies.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "{} on {} (displacement={}cm).", IssueType, Seq.GetName(), Displacement);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedCount);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Audited root motion flags on {} locomotion sequences; found {} anomalies.", ScannedCount, Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
