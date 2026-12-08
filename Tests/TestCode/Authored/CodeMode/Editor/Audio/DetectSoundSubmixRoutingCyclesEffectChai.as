/**
 * @version v1
 * @summary Detects routing cycles, excessive nesting depth, and heavy DSP effect chains across USoundSubmix assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * detect-sound-submix-routing-cycles-and-effect-chains
 */
/**
 * @begin detect-sound-submix-routing-cycles-and-effect-chains
 * @summary Walks USoundSubmix parent/child routing graphs and flags cycles, depth above 5, or more than 4 submix DSP effects.
 * @topic CodeMode
 */
int32 MaxSubmixDepth = 5;
int32 MaxEffectsPerSubmix = 4;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray SubmixIssues;
int32 ScannedSubmixes = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundSubmix Submix = Cast<USoundSubmix>(Assets[Index].GetAsset());
	if (Submix == nullptr)
	{
		continue;
	}

	ScannedSubmixes += 1;
	int32 EffectCount = Submix.SubmixEffectChain.Num();
	int32 NullEffectSlots = 0;
	for (int32 FxIdx = 0; FxIdx < EffectCount; ++FxIdx)
	{
		if (Submix.SubmixEffectChain[FxIdx] == nullptr)
		{
			NullEffectSlots += 1;
		}
	}

	TSet<USoundSubmixBase> Visited;
	USoundSubmixBase Cursor = Submix;
	int32 Depth = 0;
	bool bCycle = false;

	while (Cursor != nullptr && Depth < 32)
	{
		if (Visited.Contains(Cursor))
		{
			bCycle = true;
			break;
		}
		Visited.Add(Cursor);
		USoundSubmixWithParentBase WithParent = Cast<USoundSubmixWithParentBase>(Cursor);
		Cursor = WithParent != nullptr ? WithParent.ParentSubmix : nullptr;
		Depth += 1;
	}

	if (bCycle || Depth > MaxSubmixDepth || EffectCount > MaxEffectsPerSubmix || NullEffectSlots > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("submix", Submix.GetPathName());
		Entry.SetNumberField("routingDepth", Depth);
		Entry.SetNumberField("effectChainLength", EffectCount);
		Entry.SetNumberField("nullEffectSlots", NullEffectSlots);
		Entry.SetBoolField("routingCycle", bCycle);
		SubmixIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSubmixes", ScannedSubmixes);
Report.SetNumberField("flaggedSubmixCount", SubmixIssues.Num());
Report.SetArrayField("submixIssues", SubmixIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} USoundSubmix assets; flagged {} with routing or DSP chain issues.", ScannedSubmixes, SubmixIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
