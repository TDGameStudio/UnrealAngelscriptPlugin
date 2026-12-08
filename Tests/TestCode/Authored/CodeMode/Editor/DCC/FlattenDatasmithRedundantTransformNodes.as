/**
 * @version v1
 * @summary Flattens single-child empty intermediate actors under Datasmith roots by reparenting leaf mesh actors directly to the root with world transform preservation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * flatten-datasmith-redundant-transform-nodes
 */
/**
 * @begin flatten-datasmith-redundant-transform-nodes
 * @summary Finds Datasmith leaf StaticMeshActors attached through chains of empty single-child wrappers and reparents them directly to the top Datasmith root actor.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for Datasmith hierarchy flattening.");
}

TArray<AActor> MeshActors;
GetAllActorsOfClass(AStaticMeshActor::StaticClass(), MeshActors);

int32 CandidatesEvaluated = 0;
int32 FlattenedCount = 0;
int32 CollapsedLevelsTotal = 0;
FJsonArray FlattenedEntries;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr)
	{
		continue;
	}

	AActor ImmediateParent = MeshActor.GetAttachParentActor();
	if (ImmediateParent == nullptr)
	{
		continue;
	}

	AActor RootCandidate = ImmediateParent;
	int32 IntermediateEmptyCount = 0;
	bool bUnderDatasmithRoot = false;

	while (RootCandidate != nullptr)
	{
		FString ParentLabel = RootCandidate.GetActorNameOrLabel();
		if (RootCandidate.ActorHasTag(FName("DatasmithRoot")) || ParentLabel.StartsWith("DatasmithScene"))
		{
			bUnderDatasmithRoot = true;
			break;
		}

		TArray<UPrimitiveComponent> ParentPrims;
		RootCandidate.GetComponentsByClass(UPrimitiveComponent::StaticClass(), ParentPrims);
		if (ParentPrims.Num() == 0)
		{
			IntermediateEmptyCount += 1;
		}
		RootCandidate = RootCandidate.GetAttachParentActor();
	}

	if (!bUnderDatasmithRoot || RootCandidate == nullptr || IntermediateEmptyCount < 2)
	{
		continue;
	}

	CandidatesEvaluated += 1;
	FTransform WorldXf = MeshActor.GetActorTransform();
	CodeMode::Editor::Modify(MeshActor);
	USceneComponent MeshRoot = MeshActor.GetRootComponent();
	USceneComponent TargetRoot = RootCandidate.GetRootComponent();
	if (MeshRoot != nullptr && TargetRoot != nullptr)
	{
		MeshRoot.AttachToComponent(TargetRoot, NAME_None, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);
	}

	FlattenedCount += 1;
	CollapsedLevelsTotal += IntermediateEmptyCount;

	FJsonObject Entry;
	Entry.SetStringField("actorLabel", MeshActor.GetActorNameOrLabel());
	Entry.SetStringField("newParent", RootCandidate.GetActorNameOrLabel());
	Entry.SetNumberField("collapsedEmptyLevels", IntermediateEmptyCount);
	FlattenedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidatesEvaluated", CandidatesEvaluated);
Report.SetNumberField("flattenedActorCount", FlattenedCount);
Report.SetNumberField("collapsedLevelsTotal", CollapsedLevelsTotal);
Report.SetArrayField("flattenedEntries", FlattenedEntries);

if (FlattenedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Log, "Flattened {} Datasmith StaticMeshActors, collapsing {} redundant transform levels.", FlattenedCount, CollapsedLevelsTotal);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No redundant Datasmith intermediate transform chains required flattening.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
