/**
 * @version v1
 * @summary Audits UBlackboardData Parent inheritance graphs for circular parent links and inheritance chains exceeding the depth limit.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BlackboardInspect
 *
 * check-bb-parent-chain-depth-and-circular-links
 */
/**
 * @begin check-bb-parent-chain-depth-and-circular-links
 * @summary Walks UBlackboardData::Parent pointers across all /Game Blackboards to flag circular parent chains and hierarchies deeper than 3 ancestors.
 * @topic CodeMode
 */
int32 MaxAllowedParentDepth = 3;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedBlackboards = 0;
int32 CycleCount = 0;
int32 ExcessiveDepthCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BlackboardData"))
	{
		continue;
	}

	UBlackboardData BB = Cast<UBlackboardData>(Assets[Index].GetAsset());
	if (BB == nullptr)
	{
		continue;
	}

	ScannedBlackboards += 1;
	TMap<FString, bool> Visited;
	Visited.Add(BB.GetPathName(), true);

	int32 Depth = 0;
	bool bCycleDetected = false;
	UBlackboardData Cursor = BB.Parent;

	while (Cursor != nullptr)
	{
		FString CursorPath = Cursor.GetPathName();
		bool bSeen = false;
		if (Visited.Find(CursorPath, bSeen))
		{
			bCycleDetected = true;
			break;
		}
		Visited.Add(CursorPath, true);
		Depth += 1;
		Cursor = Cursor.Parent;
	}

	if (bCycleDetected || Depth > MaxAllowedParentDepth)
	{
		if (bCycleDetected)
		{
			CycleCount += 1;
		}
		if (Depth > MaxAllowedParentDepth)
		{
			ExcessiveDepthCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("blackboardPath", BB.GetPathName());
		Item.SetNumberField("parentChainDepth", Depth);
		Item.SetBoolField("circularParentChain", bCycleDetected);
		Item.SetBoolField("exceedsMaxDepth", Depth > MaxAllowedParentDepth);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlackboards", ScannedBlackboards);
Report.SetNumberField("maxAllowedParentDepth", MaxAllowedParentDepth);
Report.SetNumberField("circularChainCount", CycleCount);
Report.SetNumberField("excessiveDepthCount", ExcessiveDepthCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} circular Blackboard parent chains and {} overly deep hierarchies across {} assets.", CycleCount, ExcessiveDepthCount, ScannedBlackboards);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Blackboard parent hierarchies are acyclic and within depth {}.", ScannedBlackboards, MaxAllowedParentDepth);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
