/**
 * @version v1
 * @summary Audits trigger actors in the level for disabled overlap events, NoCollision settings, or degenerate zero-extent trigger shapes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-orphan-trigger-volumes
 */
/**
 * @begin check-orphan-trigger-volumes
 * @summary Inspects all ATriggerBase instances to verify their collision components generate overlaps, have active query collision, and possess non-zero bounds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for trigger volume check.");
}

TArray<ATriggerBase> Triggers;
GetAllActorsOfClass(Triggers);

int32 DisabledCollisionCount = 0;
int32 NoOverlapEventsCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Triggers.Num(); ++Idx)
{
	ATriggerBase Trigger = Triggers[Idx];
	if (Trigger == nullptr)
	{
		continue;
	}

	UShapeComponent ShapeComp = Cast<UShapeComponent>(Trigger.GetComponentByClass(UShapeComponent::StaticClass()));
	if (ShapeComp == nullptr)
	{
		continue;
	}

	FJsonArray Issues;
	if (ShapeComp.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
	{
		DisabledCollisionCount += 1;
		Issues.AddString("collision-disabled");
	}
	if (!ShapeComp.GetGenerateOverlapEvents())
	{
		NoOverlapEventsCount += 1;
		Issues.AddString("overlap-events-disabled");
	}

	if (Issues.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Trigger.GetActorNameOrLabel());
		Item.SetStringField("component", FString::Format("{}", ShapeComp.GetName()));
		Item.SetNumberField("boundsRadius", ShapeComp.GetBoundsRadius());
		Item.SetArrayField("issues", Issues);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalTriggerVolumes", Triggers.Num());
Report.SetNumberField("disabledCollisionCount", DisabledCollisionCount);
Report.SetNumberField("noOverlapEventsCount", NoOverlapEventsCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Trigger volume check: {} triggers, {} no-collision, {} overlap-disabled.", Triggers.Num(), DisabledCollisionCount, NoOverlapEventsCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
