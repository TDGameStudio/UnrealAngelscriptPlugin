/**
 * @version v1
 * @summary Attaches loose level props to their nearest anchor actor within a maximum search radius while preserving world transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * attach-nearby-props-to-nearest-anchor-actor
 */
/**
 * @begin attach-nearby-props-to-nearest-anchor-actor
 * @summary Matches each LooseProp actor to the closest SocketAnchor actor within 800 cm and binds the parent-child hierarchy via AttachToActor.
 * @topic CodeMode
 */
TArray<AActor> Anchors;
GetAllActorsOfClassWithTag(FName("SocketAnchor"), Anchors);

TArray<AActor> LooseProps;
GetAllActorsOfClassWithTag(FName("LooseProp"), LooseProps);

float64 MaxAttachRadiusCm = 800.0;
int32 AttachedCount = 0;
int32 UnmatchedCount = 0;
FJsonArray Attachments;

for (int32 PropIndex = 0; PropIndex < LooseProps.Num(); ++PropIndex)
{
	AActor Prop = LooseProps[PropIndex];
	if (Prop == nullptr)
	{
		continue;
	}

	FVector PropLoc = Prop.GetActorLocation();
	AActor BestAnchor = nullptr;
	float64 BestDistance = MaxAttachRadiusCm;

	for (int32 AnchorIndex = 0; AnchorIndex < Anchors.Num(); ++AnchorIndex)
	{
		AActor Candidate = Anchors[AnchorIndex];
		if (Candidate == nullptr || Candidate == Prop)
		{
			continue;
		}

		float64 Dist = PropLoc.Distance(Candidate.GetActorLocation());
		if (Dist <= BestDistance)
		{
			BestDistance = Dist;
			BestAnchor = Candidate;
		}
	}

	if (BestAnchor == nullptr)
	{
		UnmatchedCount += 1;
		continue;
	}

	USceneComponent PropRoot = Prop.GetRootComponent();
	USceneComponent AnchorRoot = BestAnchor.GetRootComponent();
	if (PropRoot == nullptr || AnchorRoot == nullptr)
	{
		UnmatchedCount += 1;
		continue;
	}

	Prop.Modify();
	PropRoot.AttachToComponent(AnchorRoot, NAME_None, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);
	AttachedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("prop", Prop.GetActorNameOrLabel());
	Entry.SetStringField("anchor", BestAnchor.GetActorNameOrLabel());
	Entry.SetNumberField("distanceCm", BestDistance);
	Attachments.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("anchorCount", Anchors.Num());
Report.SetNumberField("loosePropCount", LooseProps.Num());
Report.SetNumberField("attachedCount", AttachedCount);
Report.SetNumberField("unmatchedCount", UnmatchedCount);
Report.SetArrayField("attachments", Attachments);

UE_LOGFMT(LogAngelscript, Log, "Attached {} loose props to their nearest anchor actors ({} beyond {} cm).", AttachedCount, UnmatchedCount, MaxAttachRadiusCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
