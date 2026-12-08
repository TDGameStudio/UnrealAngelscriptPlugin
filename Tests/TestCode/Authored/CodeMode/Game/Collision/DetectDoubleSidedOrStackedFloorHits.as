/**
 * @version v1
 * @summary Detects coplanar or near-stacked floor collision surfaces that cause Z-fighting and redundant physics hits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-double-sided-or-stacked-floor-hits
 */
/**
 * @begin detect-double-sided-or-stacked-floor-hits
 * @summary Fires downward multi-traces at FloorAuditPoint markers and flags pairs of consecutive hits separated by less than two centimeters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for stacked floor hit detection.");
}

TArray<AActor> AuditPoints;
GetAllActorsOfClassWithTag(FName("FloorAuditPoint"), AuditPoints);

const float64 CoplanarThresholdCm = 2.0;
int32 StackedZones = 0;
FJsonArray StackedHits;

for (int32 Index = 0; Index < AuditPoints.Num(); ++Index)
{
	AActor Marker = AuditPoints[Index];
	if (Marker == nullptr)
	{
		continue;
	}

	FVector Origin = Marker.GetActorLocation();
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Marker);

	TArray<FHitResult> Hits;
	World.LineTraceMultiByChannel(
		Hits,
		Origin + FVector(0.0, 0.0, 200.0),
		Origin - FVector(0.0, 0.0, 400.0),
		ECollisionChannel::ECC_Visibility,
		Params
	);

	for (int32 H = 1; H < Hits.Num(); ++H)
	{
		float64 DeltaZ = FMath::Abs(Hits[H].ImpactPoint.Z - Hits[H - 1].ImpactPoint.Z);
		if (DeltaZ <= CoplanarThresholdCm && Hits[H].GetActor() != Hits[H - 1].GetActor())
		{
			StackedZones += 1;
			FJsonObject Pair;
			Pair.SetStringField("marker", Marker.GetActorNameOrLabel());
			Pair.SetNumberField("deltaZCm", DeltaZ);
			Pair.SetStringField("firstActor", Hits[H - 1].GetActor() != nullptr ? Hits[H - 1].GetActor().GetActorNameOrLabel() : "Unknown");
			Pair.SetStringField("secondActor", Hits[H].GetActor() != nullptr ? Hits[H].GetActor().GetActorNameOrLabel() : "Unknown");
			StackedHits.AddObject(Pair);
			break;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("markersAudited", AuditPoints.Num());
Report.SetNumberField("stackedFloorZones", StackedZones);
Report.SetArrayField("stackedHits", StackedHits);

if (StackedZones > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} markers with stacked coplanar floor collision within {} cm.", StackedZones, CoplanarThresholdCm);
}
UE_LOGFMT(LogAngelscript, Log, "Stacked floor collision audit checked {} markers.", AuditPoints.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
