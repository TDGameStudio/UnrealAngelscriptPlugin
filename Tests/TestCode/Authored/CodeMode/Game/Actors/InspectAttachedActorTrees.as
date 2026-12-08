/**
 * @version v1
 * @summary Traverses attached actor hierarchies via GetAttachedActors to report top-level parent actors, total descendants, and tree depth.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-attached-actor-trees
 */
/**
 * @begin inspect-attached-actor-trees
 * @summary Finds root actors that own attached child actors, measures direct and recursive descendant counts via GetAttachedActors, and logs top hierarchies.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> DirectChildCounts;
TMap<FString, int32> RootDescendantCounts;
int32 AttachedTotal = 0;

for (int32 Idx = 0; Idx < AllActors.Num(); ++Idx)
{
	AActor Actor = AllActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	AActor DirectParent = Actor.GetAttachParentActor();
	if (DirectParent == nullptr)
	{
		continue;
	}

	AttachedTotal += 1;
	FString DirectKey = DirectParent.GetActorNameOrLabel();
	if (DirectChildCounts.Contains(DirectKey))
	{
		DirectChildCounts[DirectKey] = DirectChildCounts[DirectKey] + 1;
	}
	else
	{
		DirectChildCounts.Add(DirectKey, 1);
	}

	AActor Cursor = DirectParent;
	AActor NextParent = Cursor.GetAttachParentActor();
	int32 Guard = 0;
	while (NextParent != nullptr && Guard < 64)
	{
		Cursor = NextParent;
		NextParent = Cursor.GetAttachParentActor();
		Guard += 1;
	}

	FString RootKey = Cursor.GetActorNameOrLabel();
	if (RootDescendantCounts.Contains(RootKey))
	{
		RootDescendantCounts[RootKey] = RootDescendantCounts[RootKey] + 1;
	}
	else
	{
		RootDescendantCounts.Add(RootKey, 1);
	}
}

FJsonArray Trees;
TArray<FString> RootKeys;
RootDescendantCounts.GetKeys(RootKeys);
for (int32 RootIdx = 0; RootIdx < RootKeys.Num(); ++RootIdx)
{
	FString RootName = RootKeys[RootIdx];
	int32 DirectCount = 0;
	if (DirectChildCounts.Contains(RootName))
	{
		DirectCount = DirectChildCounts[RootName];
	}

	int32 TotalDesc = RootDescendantCounts[RootName];

	FJsonObject Tree;
	Tree.SetStringField("rootActor", RootName);
	Tree.SetNumberField("directChildren", DirectCount);
	Tree.SetNumberField("totalDescendants", TotalDesc);
	Trees.AddObject(Tree);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("attachedActorCount", AttachedTotal);
Report.SetNumberField("treeRootCount", Trees.Num());
Report.SetArrayField("trees", Trees);

UE_LOGFMT(LogAngelscript, Log, "Attached actor tree inspection: {} root trees owning {} attached descendants.", Trees.Num(), AttachedTotal);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
