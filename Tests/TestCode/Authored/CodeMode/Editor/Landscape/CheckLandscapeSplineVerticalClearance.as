/**
 * @version v1
 * @summary Sweeps vertical clearance probes along landscape road splines to detect low overhangs, bridges, or rocks blocking vehicles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-vertical-clearance
 */
/**
 * @begin check-landscape-spline-vertical-clearance
 * @summary Performs upward box sweeps above ULandscapeSplineSegment centerline points to report world geometry encroaching below 420 cm vehicle clearance.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline vertical clearance audit.");
}

const float64 RequiredClearanceCm = 420.0;
const float64 ProbeStartHeightCm = 60.0;
const FVector SweepHalfExtent = FVector(90.0, 90.0, 20.0);

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 SweepsExecuted = 0;
FJsonArray ClearanceObstructions;

for (int32 ProxyIdx = 0; ProxyIdx < Proxies.Num(); ++ProxyIdx)
{
	ALandscapeProxy Proxy = Proxies[ProxyIdx];
	if (Proxy == nullptr)
	{
		continue;
	}

	ULandscapeSplinesComponent SplinesComp = Proxy.GetSplinesComponent();
	if (SplinesComp == nullptr)
	{
		continue;
	}

	FTransform SplineTransform = SplinesComp.GetComponentTransform();
	TArray<ULandscapeSplineSegment> Segments = SplinesComp.GetSegments();

	for (int32 SegIdx = 0; SegIdx < Segments.Num(); ++SegIdx)
	{
		ULandscapeSplineSegment Segment = Segments[SegIdx];
		if (Segment == nullptr)
		{
			continue;
		}

		TArray<FLandscapeSplineInterpPoint> Points = Segment.GetPoints();
		for (int32 PtIdx = 0; PtIdx < Points.Num(); PtIdx += 2)
		{
			FVector BaseWorld = SplineTransform.TransformPosition(Points[PtIdx].Center);
			FVector Start = BaseWorld + FVector(0.0, 0.0, ProbeStartHeightCm);
			FVector End = BaseWorld + FVector(0.0, 0.0, RequiredClearanceCm);

			FHitResult Hit;
			TArray<AActor> IgnoreActors;
			IgnoreActors.Add(Proxy);

			SweepsExecuted += 1;
			bool bBlocked = UKismetSystemLibrary::BoxTraceSingle(
				Start,
				End,
				SweepHalfExtent,
				FRotator::ZeroRotator,
				ETraceTypeQuery::Visibility,
				false,
				IgnoreActors,
				EDrawDebugTrace::None,
				Hit,
				true);

			if (bBlocked && Hit.GetActor() != nullptr)
			{
				float64 MeasuredClearanceCm = Hit.ImpactPoint.Z - BaseWorld.Z;
				if (MeasuredClearanceCm < RequiredClearanceCm)
				{
					FJsonObject Entry;
					Entry.SetStringField("segmentName", Segment.GetName());
					Entry.SetStringField("blockingActor", Hit.GetActor().GetActorNameOrLabel());
					Entry.SetNumberField("measuredClearanceCm", MeasuredClearanceCm);
					Entry.SetNumberField("requiredClearanceCm", RequiredClearanceCm);
					Entry.SetNumberField("hitX", Hit.ImpactPoint.X);
					Entry.SetNumberField("hitY", Hit.ImpactPoint.Y);
					Entry.SetNumberField("hitZ", Hit.ImpactPoint.Z);
					ClearanceObstructions.AddObject(Entry);
					break;
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("requiredClearanceCm", RequiredClearanceCm);
Report.SetNumberField("sweepsExecuted", SweepsExecuted);
Report.SetNumberField("obstructionCount", ClearanceObstructions.Num());
Report.SetArrayField("clearanceObstructions", ClearanceObstructions);

if (ClearanceObstructions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape spline segments with overhead clearance below {} cm.", ClearanceObstructions.Num(), RequiredClearanceCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Executed {} vertical clearance sweeps along landscape splines with zero obstructions.", SweepsExecuted);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
