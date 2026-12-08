/**
 * @version v1
 * @summary Audits runtime ATriggerBase actors to ensure overlap events are enabled, collision is query-only, and bounding scales are non-degenerate.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-trigger-box-overlap-channel-coll-profile
 */
/**
 * @begin check-trigger-box-overlap-channel-coll-profile
 * @summary Inspects all ATriggerBase actors in the runtime world for disabled overlap generation, physical blocking collision, or zero-axis scale.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for trigger overlap collision audit.");
}

TArray<ATriggerBase> Triggers;
GetAllActorsOfClass(Triggers);

int32 AuditedTriggers = 0;
int32 DefectiveTriggers = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Triggers.Num(); ++Idx)
{
	ATriggerBase Trigger = Triggers[Idx];
	if (Trigger == nullptr)
	{
		continue;
	}

	AuditedTriggers += 1;
	FJsonArray Issues;

	FVector Scale = Trigger.GetActorScale3D();
	if (Scale.X <= 0.001 || Scale.Y <= 0.001 || Scale.Z <= 0.001)
	{
		Issues.AddString("zero-or-negative-trigger-scale");
	}

	TArray<UShapeComponent> Shapes;
	Trigger.GetComponentsByClass(Shapes);
	if (Shapes.Num() == 0)
	{
		Issues.AddString("trigger-missing-shape-component");
	}
	else
	{
		bool bAnyOverlapEnabled = false;
		bool bHasPhysicsBlocking = false;
		for (int32 ShapeIdx = 0; ShapeIdx < Shapes.Num(); ++ShapeIdx)
		{
			UShapeComponent Shape = Shapes[ShapeIdx];
			if (Shape == nullptr)
			{
				continue;
			}
			if (Shape.GetGenerateOverlapEvents())
			{
				bAnyOverlapEnabled = true;
			}
			ECollisionEnabled CollMode = Shape.GetCollisionEnabled();
			if (CollMode == ECollisionEnabled::PhysicsOnly || CollMode == ECollisionEnabled::QueryAndPhysics)
			{
				bHasPhysicsBlocking = true;
			}
		}

		if (!bAnyOverlapEnabled)
		{
			Issues.AddString("generate-overlap-events-disabled");
		}
		if (bHasPhysicsBlocking)
		{
			Issues.AddString("trigger-uses-physics-collision-instead-of-query-only");
		}
	}

	if (Issues.Num() > 0)
	{
		DefectiveTriggers += 1;
		FJsonObject Item;
		Item.SetStringField("trigger", Trigger.GetActorNameOrLabel());
		Item.SetStringField("className", FString::Format("{}", Trigger.GetClass().GetName()));
		Item.SetArrayField("issues", Issues);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTriggers", AuditedTriggers);
Report.SetNumberField("defectiveTriggers", DefectiveTriggers);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Trigger collision audit: {} of {} triggers have overlap, collision mode, or scale defects.", DefectiveTriggers, AuditedTriggers);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
