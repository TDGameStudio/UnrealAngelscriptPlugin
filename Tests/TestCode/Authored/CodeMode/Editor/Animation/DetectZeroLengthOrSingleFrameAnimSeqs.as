/**
 * @version v1
 * @summary Detects corrupted zero-length or unintended single-frame animation sequences outside pose asset folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * detect-zero-length-or-single-frame-anim-sequences
 */
/**
 * @begin detect-zero-length-or-single-frame-anim-sequences
 * @summary Queries IAnimationDataModel frame counts and play length on UAnimSequence assets to catch truncated FBX imports.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

int32 ScannedCount = 0;
FJsonArray Suspects;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimSequence Seq = Cast<UAnimSequence>(Assets[Index].GetAsset());
	if (Seq == nullptr)
	{
		continue;
	}

	FString Path = Seq.GetPathName();
	if (Path.Contains("/Poses/") || Path.Contains("/PoseAssets/"))
	{
		continue;
	}

	IAnimationDataModel DataModel = Seq.GetDataModel();
	if (DataModel == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	int32 FrameCount = DataModel.GetNumberOfFrames();
	float32 PlayLength = float32(DataModel.GetPlayLength());

	if (FrameCount <= 1 || PlayLength <= 0.001)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Path);
		Entry.SetNumberField("frameCount", FrameCount);
		Entry.SetNumberField("playLength", PlayLength);
		Entry.SetStringField("severity", FrameCount == 0 ? "Error" : "Warning");
		Suspects.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Degenerate anim sequence {}: frames={}, length={}s.", Seq.GetName(), FrameCount, PlayLength);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedCount);
Report.SetNumberField("suspectCount", Suspects.Num());
Report.SetArrayField("suspects", Suspects);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} animation sequences; detected {} zero-length or single-frame clips.", ScannedCount, Suspects.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
