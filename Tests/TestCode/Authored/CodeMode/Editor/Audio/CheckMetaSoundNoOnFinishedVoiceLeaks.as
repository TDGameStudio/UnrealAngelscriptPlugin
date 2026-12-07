/**
 * @version v1
 * @summary Audits one-shot MetaSoundSource graphs for disconnected OnFinished trigger outputs that cause permanent voice leaks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * check-meta-sound-no-on-finished-voice-leaks
 */
/**
 * @begin check-meta-sound-no-on-finished-voice-leaks
 * @summary Inspects FMetasoundFrontendDocument edges on non-looping MetaSoundSource assets to verify OnFinished trigger wiring.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Audio", Assets, true);

FJsonArray VoiceLeaks;
int32 ScannedSources = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMetaSoundSource MetaSource = Cast<UMetaSoundSource>(Assets[Index].GetAsset());
	if (MetaSource == nullptr)
	{
		continue;
	}

	ScannedSources += 1;
	if (!MetaSource.IsOneShot())
	{
		continue;
	}

	FMetasoundFrontendDocument Doc = AudioAudit::InspectMetaSoundDocument(MetaSource);
	bool bHasOnFinishedOutput = false;
	FGuid OnFinishedVertexId;

	for (int32 OutIdx = 0; OutIdx < Doc.RootGraph.Interface.Outputs.Num(); ++OutIdx)
	{
		FMetasoundFrontendClassOutput OutputPin = Doc.RootGraph.Interface.Outputs[OutIdx];
		if (OutputPin.Name == n"UE.Source.OneShot.OnFinished" || OutputPin.Name == n"On Finished")
		{
			bHasOnFinishedOutput = true;
			OnFinishedVertexId = OutputPin.VertexID;
			break;
		}
	}

	bool bOnFinishedConnected = false;
	if (bHasOnFinishedOutput)
	{
		for (int32 EdgeIdx = 0; EdgeIdx < Doc.RootGraph.Graph.Edges.Num(); ++EdgeIdx)
		{
			if (Doc.RootGraph.Graph.Edges[EdgeIdx].ToVertexID == OnFinishedVertexId)
			{
				bOnFinishedConnected = true;
				break;
			}
		}
	}

	if (!bHasOnFinishedOutput || !bOnFinishedConnected)
	{
		FJsonObject Entry;
		Entry.SetStringField("metaSound", MetaSource.GetPathName());
		Entry.SetBoolField("hasOnFinishedInterface", bHasOnFinishedOutput);
		Entry.SetBoolField("onFinishedConnected", bOnFinishedConnected);
		VoiceLeaks.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMetaSoundSources", ScannedSources);
Report.SetNumberField("voiceLeakRiskCount", VoiceLeaks.Num());
Report.SetArrayField("voiceLeaks", VoiceLeaks);

if (VoiceLeaks.Num() > 0)
{
	Warning(f"Detected {VoiceLeaks.Num()} one-shot MetaSoundSource assets with unwired OnFinished triggers.");
}
Log(f"Audited {ScannedSources} MetaSoundSource assets; found {VoiceLeaks.Num()} potential voice leaks.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
