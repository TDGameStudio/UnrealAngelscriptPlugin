/**
 * @version v1
 * @summary Verifies trigger volumes have overlap generation enabled, use QueryOnly collision, and reports any pre-overlapping actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-trigger-volume-overlap-responses
 */
/**
 * @begin verify-trigger-volume-overlap-responses
 * @summary Audits Trigger tagged actors for proper overlap configuration and runs OverlapMultiByChannel inside their bounds to detect initial overlaps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for trigger overlap verification.");
}

TArray<AActor> Triggers;
GetAllActorsOfClassWithTag(FName("Trigger"), Triggers);

int32 MisconfiguredCount = 0;
int32 ActiveOverlapTriggers = 0;
FJsonArray TriggerReports;

for (int32 Index = 0; Index < Triggers.Num(); ++Index)
{
	AActor Trigger = Triggers[Index];
	if (Trigger == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Trigger.GetComponentsByClass(Prims);
	if (Prims.Num() == 0 || Prims[0] == nullptr)
	{
		continue;
	}

	UPrimitiveComponent RootPrim = Prims[0];
	bool bGeneratesOverlaps = RootPrim.GetGenerateOverlapEvents();
	ECollisionEnabled CollisionMode = RootPrim.GetCollisionEnabled();
	bool bConfigValid = bGeneratesOverlaps && (CollisionMode == ECollisionEnabled::QueryOnly);
	if (!bConfigValid)
	{
		MisconfiguredCount += 1;
	}

	FVector Origin = RootPrim.GetBoundsOrigin();
	FVector Extent = RootPrim.GetBoundsExtent();
	FCollisionShape BoxShape = FCollisionShape::MakeBox(Extent);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Trigger);

	TArray<FOverlapResult> Overlaps;
	World.OverlapMultiByChannel(
		Overlaps,
		Origin,
		Trigger.GetActorRotation().Quaternion(),
		ECollisionChannel::ECC_Pawn,
		BoxShape,
		Params
	);

	if (Overlaps.Num() > 0)
	{
		ActiveOverlapTriggers += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("trigger", Trigger.GetActorNameOrLabel());
	Entry.SetBoolField("generatesOverlaps", bGeneratesOverlaps);
	Entry.SetBoolField("isQueryOnly", CollisionMode == ECollisionEnabled::QueryOnly);
	Entry.SetStringField("profile", RootPrim.GetCollisionProfileName().ToString());
	Entry.SetNumberField("overlappingCount", Overlaps.Num());
	TriggerReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("triggersChecked", Triggers.Num());
Report.SetNumberField("misconfiguredTriggers", MisconfiguredCount);
Report.SetNumberField("triggersWithInitialOverlaps", ActiveOverlapTriggers);
Report.SetArrayField("triggers", TriggerReports);

if (MisconfiguredCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "{} trigger actors have invalid overlap or collision-enabled settings.", MisconfiguredCount);
}
UE_LOGFMT(LogAngelscript, Log, "Verified {} trigger volumes: {} misconfigured, {} with current overlaps.", Triggers.Num(), MisconfiguredCount, ActiveOverlapTriggers);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
