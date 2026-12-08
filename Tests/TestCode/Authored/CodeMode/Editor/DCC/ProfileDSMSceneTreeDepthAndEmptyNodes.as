/**
 * @version v1
 * @summary Walks Datasmith-imported actor attachment hierarchies to detect excessive nesting depth and empty intermediate scene nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * profile-dsm-scene-tree-depth-and-empty-nodes
 */
/**
 * @begin profile-dsm-scene-tree-depth-and-empty-nodes
 * @summary Measures parent-chain depth and empty USceneComponent wrappers on actors tagged Datasmith or prefixed DSM_ to identify hierarchy bloat.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for Datasmith hierarchy audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

const int32 MaxHierarchyDepth = 8;
int32 DatasmithActorsScanned = 0;
int32 DeepActorCount = 0;
int32 EmptyWrapperCount = 0;
int32 MaxObservedDepth = 0;
FJsonArray DeepNodes;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FString Label = Actor.GetActorNameOrLabel();
	bool bDatasmithCandidate = Actor.ActorHasTag(FName("Datasmith")) || Label.StartsWith("DSM_") || Label.Contains("Datasmith");
	if (!bDatasmithCandidate)
	{
		continue;
	}

	DatasmithActorsScanned += 1;

	int32 Depth = 0;
	AActor Cursor = Actor.GetAttachParentActor();
	while (Cursor != nullptr && Depth < 64)
	{
		Depth += 1;
		Cursor = Cursor.GetAttachParentActor();
	}

	if (Depth > MaxObservedDepth)
	{
		MaxObservedDepth = Depth;
	}

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(UPrimitiveComponent::StaticClass(), Prims);
	int32 DirectChildCount = 0;
	for (int32 ChildIdx = 0; ChildIdx < AllActors.Num(); ++ChildIdx)
	{
		if (AllActors[ChildIdx] != nullptr && AllActors[ChildIdx].GetAttachParentActor() == Actor)
		{
			DirectChildCount += 1;
		}
	}

	bool bIsEmptyWrapper = Prims.Num() == 0 && DirectChildCount > 0;
	if (bIsEmptyWrapper)
	{
		EmptyWrapperCount += 1;
	}

	if (Depth > MaxHierarchyDepth)
	{
		DeepActorCount += 1;
		FJsonObject Node;
		Node.SetStringField("actorLabel", Label);
		Node.SetNumberField("depth", Depth);
		Node.SetBoolField("isEmptyWrapper", bIsEmptyWrapper);
		Node.SetNumberField("directChildCount", DirectChildCount);
		DeepNodes.AddObject(Node);
	}
}

FJsonObject Report;
Report.SetNumberField("datasmithActorsScanned", DatasmithActorsScanned);
Report.SetNumberField("maxObservedDepth", MaxObservedDepth);
Report.SetNumberField("depthBudget", MaxHierarchyDepth);
Report.SetNumberField("deepActorCount", DeepActorCount);
Report.SetNumberField("emptyWrapperCount", EmptyWrapperCount);
Report.SetArrayField("deepNodes", DeepNodes);

if (DeepActorCount > 0 || EmptyWrapperCount > 25)
{
	UE_LOGFMT(LogAngelscript, Warning, "Datasmith hierarchy audit found {} actors deeper than {} levels and {} empty wrapper nodes.", DeepActorCount, MaxHierarchyDepth, EmptyWrapperCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Datasmith hierarchy audit passed: {} actors checked, max depth {}.", DatasmithActorsScanned, MaxObservedDepth);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
