/**
 * @version v1
 * @summary Sweep PlaytestPOI waypoints against world trigger volumes to verify progression triggers generate overlaps and cover intended patrol points.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PlaytestPatrol
 *
 * verify-trigger-volume-coverage-at-waypoints
 */
/**
 * @begin verify-trigger-volume-coverage-at-waypoints
 * @summary Audits ATriggerBase actors for valid overlap generation and checks whether ProgressionPOI waypoints intersect active trigger volumes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for trigger volume coverage verification.");
}

TArray<ATriggerBase> Triggers;
GetAllActorsOfClass(Triggers);
FJsonArray MisconfiguredTriggers;

for (int32 Idx = 0; Idx < Triggers.Num(); ++Idx)
{
	ATriggerBase Trigger = Triggers[Idx];
	if (Trigger == nullptr)
	{
		continue;
	}

	TArray<UShapeComponent> Shapes;
	Trigger.GetComponentsByClass(Shapes);
	UShapeComponent Shape = Shapes.Num() > 0 ? Shapes[0] : nullptr;
	if (Shape == nullptr || !Shape.GetGenerateOverlapEvents() || Shape.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
	{
		FJsonObject Bad;
		Bad.SetStringField("trigger", Trigger.GetActorNameOrLabel());
		Bad.SetBoolField("hasShape", Shape != nullptr);
		Bad.SetBoolField("generatesOverlaps", Shape != nullptr && Shape.GetGenerateOverlapEvents());
		MisconfiguredTriggers.AddObject(Bad);
	}
}

TArray<AActor> ProgressionPois;
GetAllActorsOfClassWithTag(FName("ProgressionPOI"), ProgressionPois);
FJsonArray UncoveredPois;
int32 CoveredCount = 0;

for (int32 Idx = 0; Idx < ProgressionPois.Num(); ++Idx)
{
	AActor Poi = ProgressionPois[Idx];
	if (Poi == nullptr)
	{
		continue;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Poi);
	FCollisionShape Probe = FCollisionShape::MakeSphere(50.0f);
	World.OverlapMultiByChannel(Overlaps, Poi.GetActorLocation(), FQuat::Identity, ECollisionChannel::ECC_WorldDynamic, Probe, Params);

	bool bHitTrigger = false;
	for (int32 OvIdx = 0; OvIdx < Overlaps.Num(); ++OvIdx)
	{
		AActor HitActor = Overlaps[OvIdx].GetActor();
		if (HitActor != nullptr && Cast<ATriggerBase>(HitActor) != nullptr)
		{
			bHitTrigger = true;
			break;
		}
	}

	if (bHitTrigger)
	{
		CoveredCount += 1;
	}
	else
	{
		FJsonObject Missed;
		Missed.SetStringField("poi", Poi.GetActorNameOrLabel());
		Missed.SetNumberField("overlapCount", Overlaps.Num());
		UncoveredPois.AddObject(Missed);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("triggerCount", Triggers.Num());
Report.SetNumberField("misconfiguredTriggerCount", MisconfiguredTriggers.Num());
Report.SetNumberField("progressionPoiCount", ProgressionPois.Num());
Report.SetNumberField("coveredPoiCount", CoveredCount);
Report.SetArrayField("misconfiguredTriggers", MisconfiguredTriggers);
Report.SetArrayField("uncoveredPois", UncoveredPois);

UE_LOGFMT(LogAngelscript, Log, "Trigger coverage verified {}/{} POIs covered ({} misconfigured triggers).", CoveredCount, ProgressionPois.Num(), MisconfiguredTriggers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
