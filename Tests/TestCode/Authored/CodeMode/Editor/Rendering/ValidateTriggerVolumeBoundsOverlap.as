/**
 * @version v1
 * @summary Audits TriggerVolume actors for disabled overlap events, missing collision, or degenerate brush bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-trigger-volume-bounds-overlap
 */
/**
 * @begin validate-trigger-volume-bounds-overlap
 * @summary Inspects all TriggerVolume brush components to ensure overlap events and valid collision queries are enabled.
 * @topic CodeMode
 */
const float MinExtentCm = 5.0;

TArray<ATriggerVolume> Triggers;
GetAllActorsOfClass(Triggers);

int32 MissingOverlapCount = 0;
int32 NoCollisionCount = 0;
int32 DegenerateBoundsCount = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < Triggers.Num(); ++Index)
{
	ATriggerVolume Trigger = Triggers[Index];
	if (Trigger == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Trigger.GetActorBounds(false, Origin, Extent);
	bool bTinyBounds = Extent.X < MinExtentCm || Extent.Y < MinExtentCm || Extent.Z < MinExtentCm;

	bool bOverlapEnabled = false;
	bool bHasCollision = false;
	TArray<UPrimitiveComponent> Prims;
	Trigger.GetComponentsByClass(Prims);
	for (int32 CompIdx = 0; CompIdx < Prims.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Prims[CompIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		if (Prim.GetGenerateOverlapEvents())
		{
			bOverlapEnabled = true;
		}
		if (Prim.GetCollisionEnabled() != ECollisionEnabled::NoCollision)
		{
			bHasCollision = true;
		}
	}

	if (!bOverlapEnabled || !bHasCollision || bTinyBounds)
	{
		if (!bOverlapEnabled)
		{
			MissingOverlapCount += 1;
		}
		if (!bHasCollision)
		{
			NoCollisionCount += 1;
		}
		if (bTinyBounds)
		{
			DegenerateBoundsCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("actor", Trigger.GetActorNameOrLabel());
		Item.SetBoolField("overlapEnabled", bOverlapEnabled);
		Item.SetBoolField("collisionEnabled", bHasCollision);
		Item.SetBoolField("tinyBounds", bTinyBounds);
		Issues.AddObject(Item);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} TriggerVolumes: missingOverlap={}, noCollision={}, tinyBounds={}.", Triggers.Num(), MissingOverlapCount, NoCollisionCount, DegenerateBoundsCount);

FJsonObject Report;
Report.SetNumberField("totalTriggerVolumes", Triggers.Num());
Report.SetNumberField("missingOverlapCount", MissingOverlapCount);
Report.SetNumberField("noCollisionCount", NoCollisionCount);
Report.SetNumberField("degenerateBoundsCount", DegenerateBoundsCount);
Report.SetArrayField("issues", Issues);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
