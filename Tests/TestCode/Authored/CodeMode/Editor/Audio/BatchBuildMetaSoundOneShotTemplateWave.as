/**
 * @version v1
 * @summary Generates standardized one-shot MetaSoundSource wrappers from staged SoundWaves via UMetaSoundBuilderSubsystem.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * batch-build-metasound-one-shot-template-from-wave
 */
/**
 * @begin batch-build-metasound-one-shot-template-from-wave
 * @summary Builds MetaSoundSource assets with WavePlayer and OnFinished trigger wiring for SoundWaves under /Game/Audio/Staging.
 * @topic CodeMode
 */
UMetaSoundBuilderSubsystem BuilderSubsystem = UMetaSoundBuilderSubsystem::Get();
if (BuilderSubsystem == nullptr)
{
	Throw("UMetaSoundBuilderSubsystem is unavailable.");
}

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/Staging"), Assets, true);

FJsonArray BuiltAssets;
int32 ScannedWaves = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	ScannedWaves += 1;
	FString TargetName = "MSS_" + Wave.GetName();
	FString TargetPath = "/Game/Audio/Generated";

	EMetaSoundBuilderResult Result;
	FMetaSoundBuilderNodeOutputHandle OnPlayOut;
	FMetaSoundBuilderNodeInputHandle OnFinishedIn;
	TArray<FMetaSoundBuilderNodeInputHandle> AudioOutInputs;

	UMetaSoundSourceBuilder SourceBuilder = BuilderSubsystem.CreateSourceBuilder(
		FName(TargetName),
		OnPlayOut,
		OnFinishedIn,
		AudioOutInputs,
		Result,
		EMetaSoundOutputAudioFormat::Mono,
		true);

	if (SourceBuilder == nullptr || Result != EMetaSoundBuilderResult::Succeeded)
	{
		continue;
	}

	FMetasoundFrontendClassName WavePlayerClass;
	WavePlayerClass.Namespace = FName("UE");
	WavePlayerClass.Name = FName("Wave Player");
	WavePlayerClass.Variant = FName("Mono");

	FMetaSoundNodeHandle WavePlayerNode = SourceBuilder.AddNodeByClassName(WavePlayerClass, Result, 1);
	if (Result == EMetaSoundBuilderResult::Succeeded)
	{
		FMetaSoundBuilderNodeInputHandle PlayIn = SourceBuilder.FindNodeInputByName(WavePlayerNode, FName("Play"), Result);
		FMetaSoundBuilderNodeInputHandle WaveAssetIn = SourceBuilder.FindNodeInputByName(WavePlayerNode, FName("Wave Asset"), Result);
		FMetaSoundBuilderNodeOutputHandle FinishedOut = SourceBuilder.FindNodeOutputByName(WavePlayerNode, FName("On Finished"), Result);
		FMetaSoundBuilderNodeOutputHandle MonoOut = SourceBuilder.FindNodeOutputByName(WavePlayerNode, FName("Out Mono"), Result);

		FMetasoundFrontendLiteral WaveLiteral = BuilderSubsystem.CreateObjectMetaSoundLiteral(Wave);
		SourceBuilder.SetNodeInputDefault(WaveAssetIn, WaveLiteral, Result);
		SourceBuilder.ConnectNodes(OnPlayOut, PlayIn, Result);
		SourceBuilder.ConnectNodes(FinishedOut, OnFinishedIn, Result);
		if (AudioOutInputs.Num() > 0)
		{
			SourceBuilder.ConnectNodes(MonoOut, AudioOutInputs[0], Result);
		}

		UObject BuiltAsset = SourceBuilder.BuildToAsset(TargetName, TargetPath, Result);
		if (BuiltAsset != nullptr && Result == EMetaSoundBuilderResult::Succeeded)
		{
			FJsonObject Entry;
			Entry.SetStringField("sourceWave", Wave.GetPathName());
			Entry.SetStringField("generatedMetaSound", BuiltAsset.GetPathName());
			BuiltAssets.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedStagedWaves", ScannedWaves);
Report.SetNumberField("generatedMetaSoundCount", BuiltAssets.Num());
Report.SetArrayField("generatedAssets", BuiltAssets);

UE_LOGFMT(LogAngelscript, Log, "Generated {} standardized one-shot MetaSoundSource assets from {} staged waves.", BuiltAssets.Num(), ScannedWaves);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
