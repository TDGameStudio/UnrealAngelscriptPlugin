/**
 * @version v1
 * @summary Detects unused graph inputs and disconnected graph outputs in MetaSoundSource and MetaSoundPatch documents.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * detect-unused-metasound-graph-inputs-and-outputs
 */
/**
 * @begin detect-unused-metasound-graph-inputs-and-outputs
 * @summary Cross-references FMetasoundFrontendDocument interface vertices against RootGraph edges to find dead parameters.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray DirtyGraphs;
int32 ScannedGraphs = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UObject AssetObj = Assets[Index].GetAsset();
	if (Cast<UMetaSoundSource>(AssetObj) == nullptr && Cast<UMetaSoundPatch>(AssetObj) == nullptr)
	{
		continue;
	}

	ScannedGraphs += 1;
	FMetasoundFrontendDocument Doc = AudioAudit::InspectMetaSoundDocument(AssetObj);

	TSet<FGuid> ConnectedFromVertices;
	TSet<FGuid> ConnectedToVertices;
	for (int32 EdgeIdx = 0; EdgeIdx < Doc.RootGraph.Graph.Edges.Num(); ++EdgeIdx)
	{
		ConnectedFromVertices.Add(Doc.RootGraph.Graph.Edges[EdgeIdx].FromVertexID);
		ConnectedToVertices.Add(Doc.RootGraph.Graph.Edges[EdgeIdx].ToVertexID);
	}

	FJsonArray UnusedInputs;
	for (int32 InIdx = 0; InIdx < Doc.RootGraph.Interface.Inputs.Num(); ++InIdx)
	{
		FMetasoundFrontendClassInput InputPin = Doc.RootGraph.Interface.Inputs[InIdx];
		if (!ConnectedFromVertices.Contains(InputPin.VertexID))
		{
			UnusedInputs.AddString(FString::Format("{}", InputPin.Name));
		}
	}

	FJsonArray UnconnectedOutputs;
	for (int32 OutIdx = 0; OutIdx < Doc.RootGraph.Interface.Outputs.Num(); ++OutIdx)
	{
		FMetasoundFrontendClassOutput OutputPin = Doc.RootGraph.Interface.Outputs[OutIdx];
		if (!ConnectedToVertices.Contains(OutputPin.VertexID))
		{
			UnconnectedOutputs.AddString(FString::Format("{}", OutputPin.Name));
		}
	}

	if (UnusedInputs.Num() > 0 || UnconnectedOutputs.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", AssetObj.GetPathName());
		Entry.SetArrayField("unusedInputs", UnusedInputs);
		Entry.SetArrayField("unconnectedOutputs", UnconnectedOutputs);
		DirtyGraphs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMetaSounds", ScannedGraphs);
Report.SetNumberField("graphsWithDeadPins", DirtyGraphs.Num());
Report.SetArrayField("dirtyGraphs", DirtyGraphs);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} MetaSound graphs; found {} with unused inputs or unconnected outputs.", ScannedGraphs, DirtyGraphs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
