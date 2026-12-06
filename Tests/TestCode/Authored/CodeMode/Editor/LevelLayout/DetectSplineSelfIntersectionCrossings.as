/**
 * @version v1
 * @summary Samples road, fence, and pipe splines into polylines and detects non-adjacent segment self-intersections in world space.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-spline-self-intersection-crossings
 */
/**
 * @begin detect-spline-self-intersection-crossings
 * @summary Discretizes each USplineComponent at 100 cm intervals and tests non-adjacent segment pairs for horizontal crossings within vertical clearance.
 * @topic CodeMode
 */
const float64 SampleStepCm = 100.0;
const float64 VerticalOverlapClearanceCm = 120.0;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AuditedSplines = 0;
int32 CrossingCount = 0;
FJsonArray Crossings;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USplineComponent> Splines;
	Actor.GetComponentsByClass(Splines);

	for (int32 CompIdx = 0; CompIdx < Splines.Num(); ++CompIdx)
	{
		USplineComponent Spline = Splines[CompIdx];
		if (Spline == nullptr)
		{
			continue;
		}

		float64 TotalLen = Spline.GetSplineLength();
		if (TotalLen < SampleStepCm * 4.0)
		{
			continue;
		}

		AuditedSplines += 1;
		int32 NumSamples = Math::Clamp(int32(TotalLen / SampleStepCm) + 1, 5, 400);
		float64 Step = TotalLen / float64(NumSamples - 1);

		TArray<FVector> Samples;
		for (int32 SampleIdx = 0; SampleIdx < NumSamples; ++SampleIdx)
		{
			Samples.Add(Spline.GetLocationAtDistanceAlongSpline(float64(SampleIdx) * Step, ESplineCoordinateSpace::World));
		}

		int32 SegCount = Samples.Num() - 1;
		for (int32 FirstIdx = 0; FirstIdx < SegCount; ++FirstIdx)
		{
			FVector A1 = Samples[FirstIdx];
			FVector A2 = Samples[FirstIdx + 1];
			float64 AMinX = Math::Min(A1.X, A2.X);
			float64 AMaxX = Math::Max(A1.X, A2.X);
			float64 AMinY = Math::Min(A1.Y, A2.Y);
			float64 AMaxY = Math::Max(A1.Y, A2.Y);

			for (int32 SecondIdx = FirstIdx + 2; SecondIdx < SegCount; ++SecondIdx)
			{
				if (Spline.IsClosedLoop() && FirstIdx == 0 && SecondIdx == SegCount - 1)
				{
					continue;
				}

				FVector B1 = Samples[SecondIdx];
				FVector B2 = Samples[SecondIdx + 1];

				if (AMaxX < Math::Min(B1.X, B2.X) || AMinX > Math::Max(B1.X, B2.X)
					|| AMaxY < Math::Min(B1.Y, B2.Y) || AMinY > Math::Max(B1.Y, B2.Y))
				{
					continue;
				}

				float64 D1 = (B2.X - B1.X) * (A1.Y - B1.Y) - (B2.Y - B1.Y) * (A1.X - B1.X);
				float64 D2 = (B2.X - B1.X) * (A2.Y - B1.Y) - (B2.Y - B1.Y) * (A2.X - B1.X);
				float64 D3 = (A2.X - A1.X) * (B1.Y - A1.Y) - (A2.Y - A1.Y) * (B1.X - A1.X);
				float64 D4 = (A2.X - A1.X) * (B2.Y - A1.Y) - (A2.Y - A1.Y) * (B2.X - A1.X);

				if (((D1 > 0.0 && D2 < 0.0) || (D1 < 0.0 && D2 > 0.0))
					&& ((D3 > 0.0 && D4 < 0.0) || (D3 < 0.0 && D4 > 0.0)))
				{
					float64 MidZDelta = Math::Abs(((A1.Z + A2.Z) * 0.5) - ((B1.Z + B2.Z) * 0.5));
					if (MidZDelta <= VerticalOverlapClearanceCm)
					{
						CrossingCount += 1;
						FJsonObject Entry;
						Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
						Entry.SetStringField("component", f"{Spline.GetName()}");
						Entry.SetNumberField("distanceACm", float64(FirstIdx) * Step);
						Entry.SetNumberField("distanceBCm", float64(SecondIdx) * Step);
						Entry.SetNumberField("verticalSeparationCm", MidZDelta);
						Crossings.AddObject(Entry);
					}
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSplineCount", AuditedSplines);
Report.SetNumberField("selfIntersectionCount", CrossingCount);
Report.SetNumberField("verticalClearanceThresholdCm", VerticalOverlapClearanceCm);
Report.SetArrayField("selfIntersections", Crossings);

if (CrossingCount > 0)
{
	Warning(f"Detected {CrossingCount} spline self-intersections within {VerticalOverlapClearanceCm} cm vertical clearance.");
}
else
{
	Log(f"Checked {AuditedSplines} splines with zero self-intersection crossings.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
