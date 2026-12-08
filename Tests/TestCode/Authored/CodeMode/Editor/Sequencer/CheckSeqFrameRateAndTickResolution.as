/**
 * @version v1
 * @summary Validates LevelSequence DisplayRate and TickResolution across /Game/Cinematics against project frame-rate standards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-seq-frame-rate-and-tick-resolution
 */
/**
 * @begin check-seq-frame-rate-and-tick-resolution
 * @summary Flags UMovieScene assets whose DisplayRate is not 24 or 30 fps or whose TickResolution deviates from 24000 ticks per second.
 * @topic CodeMode
 */
int32 ExpectedTickResolutionNum = 24000;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics"), Assets, true);

FJsonArray Mismatches;
TMap<FString, int32> FrameRateCounts;
int32 ScannedSequences = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	ULevelSequence Sequence = Cast<ULevelSequence>(Assets[Index].GetAsset());
	if (Sequence == nullptr)
	{
		continue;
	}

	UMovieScene MovieScene = Sequence.GetMovieScene();
	if (MovieScene == nullptr)
	{
		continue;
	}

	ScannedSequences += 1;
	FFrameRate DisplayRate = MovieScene.GetDisplayRate();
	FFrameRate TickRes = MovieScene.GetTickResolution();
	FString RateKey = FString::Format("{}/{}", DisplayRate.Numerator, DisplayRate.Denominator);

	int32 Existing = 0;
	if (FrameRateCounts.Find(RateKey, Existing))
	{
		FrameRateCounts[RateKey] = Existing + 1;
	}
	else
	{
		FrameRateCounts.Add(RateKey, 1);
	}

	bool bValidDisplay = (DisplayRate.Denominator == 1 && (DisplayRate.Numerator == 24 || DisplayRate.Numerator == 30));
	bool bValidTickRes = (TickRes.Denominator == 1 && TickRes.Numerator == ExpectedTickResolutionNum);

	if (!bValidDisplay || !bValidTickRes)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Sequence.GetPathName());
		Entry.SetStringField("displayRate", RateKey);
		Entry.SetStringField("tickResolution", FString::Format("{}/{}", TickRes.Numerator, TickRes.Denominator));
		Entry.SetBoolField("invalidDisplayRate", !bValidDisplay);
		Entry.SetBoolField("invalidTickResolution", !bValidTickRes);
		Mismatches.AddObject(Entry);
	}
}

FJsonObject RateSummary;
for (auto& __Pair : FrameRateCounts)
{
	auto RateStr = __Pair.Key;
	auto Count = __Pair.Value;
	RateSummary.SetNumberField(RateStr, Count);
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedSequences);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetObjectField("displayRateHistogram", RateSummary);
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Audited frame rates across {} LevelSequences; found {} DisplayRate or TickResolution mismatches.", ScannedSequences, Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
