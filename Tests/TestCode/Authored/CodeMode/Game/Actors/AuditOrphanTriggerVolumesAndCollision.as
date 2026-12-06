/**
 * @version v1
 * @summary Audits trigger actors in the level for disabled overlap events, NoCollision settings, or degenerate zero-extent trigger shapes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-orphan-trigger-volumes-and-collision
 */
/**
 * @begin audit-orphan-trigger-volumes-and-collision
 * @summary Inspects all ATriggerBase instances to verify their collision components generate overlaps, have active query collision, and possess non-zero bounds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for trigger volume hygiene audit.");
}

TArray<ATriggerBase> Triggers;
GetAllActorsOfClass(Triggers);

int32 DisabledOverlapCount = 0;
int32 NoCollisionCount = 0;
int32 ZeroBoundsCount = 0;
FJsonArray BrokenTriggers;

for (int32 Idx = 0; Idx < Triggers.Num(); ++Idx)
{
	ATriggerBase Trigger = Triggers[Idx];
	if (Trigger == nullptr)
	{
		continue;
	}

	UShapeComponent ShapeComp = Trigger.CollisionComponent;
	FJsonArray Issues;

	if (ShapeComp == nullptr)
	{
		Issues.AddString("missing-collision-component");
	}
	else
	{
		if (!ShapeComp.GetGenerateOverlapEvents())
		{
			DisabledOverlapCount += 1;
			Issues.AddString("overlap-events-disabled");
		}
		if (ShapeComp.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			NoCollisionCount += 1;
			Issues.AddString("collision-disabled");
		}
	}

	FVector Origin;
	FVector Extent;
	Trigger.GetActorBounds(false, Origin, Extent);
	if (Extent.X <= 0.1 || Extent.Y <= 0.1 || Extent.Z <= 0.1)
	{
		ZeroBoundsCount += 1;
		Issues.AddString("degenerate-bounds");
	}

	if (Issues.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("trigger", Trigger.GetActorNameOrLabel());
		Item.SetStringField("className", f"{Trigger.GetClass().GetName()}");
		Item.SetNumberField("tagCount", Trigger.Tags.Num());
		Item.SetArrayField("issues", Issues);
		BrokenTriggers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalTriggers", Triggers.Num());
Report.SetNumberField("disabledOverlapCount", DisabledOverlapCount);
Report.SetNumberField("noCollisionCount", NoCollisionCount);
Report.SetNumberField("zeroBoundsCount", ZeroBoundsCount);
Report.SetArrayField("brokenTriggers", BrokenTriggers);

Log(f"Trigger audit: {Triggers.Num()} triggers checked, {BrokenTriggers.Num()} misconfigured triggers detected.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
