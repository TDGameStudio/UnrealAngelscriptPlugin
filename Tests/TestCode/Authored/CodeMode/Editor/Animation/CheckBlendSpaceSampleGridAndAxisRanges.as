/**
 * @version v1
 * @summary Audits BlendSpace sample grids for missing animations, duplicate coordinates, and invalid axis bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-blend-space-sample-grid-and-axis-ranges
 */
/**
 * @begin check-blend-space-sample-grid-and-axis-ranges
 * @summary Inspects UBlendSpace sample entries and blend parameters to catch overlapping sample points, null sequences, and inverted axis ranges.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

int32 ScannedSpaces = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UBlendSpace BlendSpace = Cast<UBlendSpace>(Assets[Index].GetAsset());
	if (BlendSpace == nullptr)
	{
		continue;
	}

	ScannedSpaces += 1;
	FBlendParameter ParamX = BlendSpace.GetBlendParameter(0);
	FBlendParameter ParamY = BlendSpace.GetBlendParameter(1);
	bool bInvalidAxis = (ParamX.Min >= ParamX.Max) || (ParamY.Min > ParamY.Max);

	TArray<FBlendSample> Samples = BlendSpace.GetBlendSamples();
	int32 NullSamples = 0;
	int32 DuplicateCoordCount = 0;
	int32 SkeletonMismatchCount = 0;
	USkeleton ExpectedSkel = BlendSpace.GetSkeleton();

	for (int32 SIdx = 0; SIdx < Samples.Num(); ++SIdx)
	{
		if (Samples[SIdx].Animation == nullptr)
		{
			NullSamples += 1;
		}
		else if (Samples[SIdx].Animation.GetSkeleton() != ExpectedSkel)
		{
			SkeletonMismatchCount += 1;
		}

		for (int32 OtherIdx = SIdx + 1; OtherIdx < Samples.Num(); ++OtherIdx)
		{
			if (Samples[SIdx].SampleValue.Equals(Samples[OtherIdx].SampleValue, 0.01))
			{
				DuplicateCoordCount += 1;
			}
		}
	}

	if (bInvalidAxis || NullSamples > 0 || DuplicateCoordCount > 0 || SkeletonMismatchCount > 0 || Samples.Num() == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("blendSpace", BlendSpace.GetPathName());
		Entry.SetNumberField("sampleCount", Samples.Num());
		Entry.SetBoolField("invalidAxisRange", bInvalidAxis);
		Entry.SetNumberField("nullSamples", NullSamples);
		Entry.SetNumberField("duplicateCoords", DuplicateCoordCount);
		Entry.SetNumberField("skeletonMismatches", SkeletonMismatchCount);
		Issues.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "BlendSpace issue on {}: null={}, dupCoords={}, skelMismatch={}.", BlendSpace.GetName(), NullSamples, DuplicateCoordCount, SkeletonMismatchCount);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlendSpaces", ScannedSpaces);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} BlendSpaces; detected {} sample grid or axis issues.", ScannedSpaces, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
