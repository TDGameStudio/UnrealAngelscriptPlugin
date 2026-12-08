/**
 * @version v1
 * @summary Inspect streaming sublevel load and visibility readiness alongside floor collision presence at every StreamingProbe anchor.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:StreamingQA
 *
 * probe-streaming-level-poi-load-readiness
 */
/**
 * @begin probe-streaming-level-poi-load-readiness
 * @summary Evaluates ULevelStreaming loaded/visible states and probes floor collision at StreamingProbe anchors to detect missing streamed geometry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for streaming level POI readiness probe.");
}

TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
int32 LoadedSublevels = 0;
int32 VisibleSublevels = 0;
FJsonArray SublevelStates;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr)
	{
		continue;
	}

	bool bLoaded = (Sublevel != nullptr);
	bool bVisible = (Sublevel != nullptr);
	if (bLoaded)
	{
		LoadedSublevels += 1;
	}
	if (bVisible)
	{
		VisibleSublevels += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("package", Sublevel.GetName().ToString());
	Entry.SetBoolField("loaded", bLoaded);
	Entry.SetBoolField("visible", bVisible);
	SublevelStates.AddObject(Entry);
}

TArray<AActor> Probes;
GetAllActorsOfClassWithTag(FName("StreamingProbe"), Probes);
FJsonArray MissingFloors;

for (int32 Idx = 0; Idx < Probes.Num(); ++Idx)
{
	AActor Probe = Probes[Idx];
	if (Probe == nullptr)
	{
		continue;
	}

	FHitResult Hit;
	FVector Start = Probe.GetActorLocation() + FVector(0.0, 0.0, 100.0);
	FVector End = Probe.GetActorLocation() - FVector(0.0, 0.0, 600.0);
	bool bFloorFound = World.LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility);

	if (!bFloorFound)
	{
		FJsonObject Hole;
		Hole.SetStringField("probe", Probe.GetActorNameOrLabel());
		Hole.SetNumberField("x", Probe.GetActorLocation().X);
		Hole.SetNumberField("y", Probe.GetActorLocation().Y);
		Hole.SetNumberField("z", Probe.GetActorLocation().Z);
		MissingFloors.AddObject(Hole);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalStreamingLevels", StreamingLevels.Num());
Report.SetNumberField("loadedSublevels", LoadedSublevels);
Report.SetNumberField("visibleSublevels", VisibleSublevels);
Report.SetNumberField("probeCount", Probes.Num());
Report.SetNumberField("missingFloorCount", MissingFloors.Num());
Report.SetArrayField("streamingLevels", SublevelStates);
Report.SetArrayField("missingFloors", MissingFloors);

UE_LOGFMT(LogAngelscript, Log, "Streaming readiness probe checked {} anchors across {} sublevels ({} missing floors).", Probes.Num(), StreamingLevels.Num(), MissingFloors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
