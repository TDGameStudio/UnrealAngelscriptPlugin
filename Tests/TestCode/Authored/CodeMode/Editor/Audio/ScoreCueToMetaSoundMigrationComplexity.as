/**
 * @version v1
 * @summary Scores SoundCue assets by graph complexity to prioritize and estimate SoundCue-to-MetaSound migration effort.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * score-sound-cue-to-metasound-migration-complexity
 */
/**
 * @begin score-sound-cue-to-metasound-migration-complexity
 * @summary Evaluates SoundCue node types and graph size to classify migration complexity into Trivial, Moderate, or Complex tiers.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray MigrationScores;
int32 TrivialCount = 0;
int32 ModerateCount = 0;
int32 ComplexCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundCue Cue = Cast<USoundCue>(Assets[Index].GetAsset());
	if (Cue == nullptr)
	{
		continue;
	}

	int32 Score = Cue.AllNodes.Num();
	bool bHasBranchOrSwitch = false;
	bool bHasCrossfadeOrConcat = false;

	for (int32 NodeIdx = 0; NodeIdx < Cue.AllNodes.Num(); ++NodeIdx)
	{
		USoundNode Node = Cue.AllNodes[NodeIdx];
		if (Node == nullptr)
		{
			continue;
		}

		if (Cast<USoundNodeBranch>(Node) != nullptr || Cast<USoundNodeSwitch>(Node) != nullptr)
		{
			Score += 6;
			bHasBranchOrSwitch = true;
		}
		else if (Cast<USoundNodeParamCrossFade>(Node) != nullptr || Cast<USoundNodeConcatenator>(Node) != nullptr)
		{
			Score += 5;
			bHasCrossfadeOrConcat = true;
		}
		else if (Cast<USoundNodeDelay>(Node) != nullptr || Cast<USoundNodeLooping>(Node) != nullptr)
		{
			Score += 3;
		}
		else if (Cast<USoundNodeMixer>(Node) != nullptr || Cast<USoundNodeRandom>(Node) != nullptr)
		{
			Score += 2;
		}
	}

	FString Tier = "Trivial";
	if (Score >= 18 || bHasBranchOrSwitch)
	{
		Tier = "Complex";
		ComplexCount += 1;
	}
	else if (Score >= 8 || bHasCrossfadeOrConcat)
	{
		Tier = "Moderate";
		ModerateCount += 1;
	}
	else
	{
		TrivialCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("soundCue", Cue.GetPathName());
	Entry.SetNumberField("nodeCount", Cue.AllNodes.Num());
	Entry.SetNumberField("complexityScore", Score);
	Entry.SetStringField("migrationTier", Tier);
	MigrationScores.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("trivialCount", TrivialCount);
Report.SetNumberField("moderateCount", ModerateCount);
Report.SetNumberField("complexCount", ComplexCount);
Report.SetArrayField("cues", MigrationScores);

UE_LOGFMT(LogAngelscript, Log, "Scored {} SoundCues for MetaSound migration (Trivial={}, Moderate={}, Complex={}).", MigrationScores.Num(), TrivialCount, ModerateCount, ComplexCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
