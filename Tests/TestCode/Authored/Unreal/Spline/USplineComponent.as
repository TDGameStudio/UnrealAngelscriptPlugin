/**
 * @summary Spline component point editing, closed-loop topology, distance queries, polyline conversion, and float attribute channels.
 * @topic Unreal, Spline, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin spline-points-segments-and-closed-loop
 * @summary Clearing, adding, inserting, replacing, removing points, and toggling closed loop update spline topology accurately.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	USplineComponent Spline = USplineComponent::Create(Host, FName("TestSplineTopology"));
	if (Spline == nullptr)
	{
		return 2;
	}

	Spline.ClearSplinePoints(true);
	if (Spline.GetNumberOfSplinePoints() != 0)
	{
		return 3;
	}

	Spline.AddSplinePoint(FVector(0.0, 0.0, 0.0), ESplineCoordinateSpace::Local, true);
	Spline.AddSplinePoint(FVector(200.0, 0.0, 0.0), ESplineCoordinateSpace::Local, true);
	Spline.AddSplinePointAtIndex(FVector(100.0, 0.0, 0.0), 1, ESplineCoordinateSpace::Local, true);
	if (Spline.GetNumberOfSplinePoints() != 3 || Spline.GetNumberOfSplineSegments() != 2)
	{
		return 4;
	}

	Spline.SetClosedLoop(true, true);
	if (!Spline.IsClosedLoop() || Spline.GetNumberOfSplineSegments() != 3)
	{
		return 5;
	}

	Spline.SetClosedLoop(false, true);
	if (Spline.IsClosedLoop())
	{
		return 6;
	}

	Spline.RemoveSplinePoint(1, true);
	if (Spline.GetNumberOfSplinePoints() != 2)
	{
		return 7;
	}

	TArray<FVector> BulkPoints;
	BulkPoints.Add(FVector(0.0, 0.0, 0.0));
	BulkPoints.Add(FVector(100.0, 0.0, 0.0));
	BulkPoints.Add(FVector(200.0, 0.0, 0.0));
	BulkPoints.Add(FVector(300.0, 0.0, 0.0));
	Spline.SetSplinePoints(BulkPoints, ESplineCoordinateSpace::Local, true);
	if (Spline.GetNumberOfSplinePoints() != 4 || Spline.GetNumberOfSplineSegments() != 3)
	{
		return 8;
	}

	float32 TotalLen = Spline.GetSplineLength();
	if (FMath::Abs(TotalLen - 300.0f) > 1.0f)
	{
		return 9;
	}

	return 0;
}
/** @end */

/**
 * @begin spline-distance-sampling-closest-transform-and-polyline
 * @summary Sampling location and tangent along distance, finding closest world transform, and converting to polyline return valid geometry.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	USplineComponent Spline = USplineComponent::Create(Host, FName("TestSplineQueries"));
	if (Spline == nullptr)
	{
		return 2;
	}

	TArray<FVector> LinePoints;
	LinePoints.Add(FVector(0.0, 0.0, 0.0));
	LinePoints.Add(FVector(100.0, 0.0, 0.0));
	LinePoints.Add(FVector(200.0, 0.0, 0.0));
	Spline.SetSplinePoints(LinePoints, ESplineCoordinateSpace::Local, true);

	FVector MidLoc = Spline.GetLocationAtDistanceAlongSpline(100.0f, ESplineCoordinateSpace::Local);
	if (FMath::Abs(MidLoc.X - 100.0) > 1.0 || FMath::Abs(MidLoc.Y) > 1.0)
	{
		return 3;
	}

	FVector MidTan = Spline.GetTangentAtDistanceAlongSpline(100.0f, ESplineCoordinateSpace::Local);
	if (MidTan.X <= 0.0)
	{
		return 4;
	}

	FTransform ClosestTf = Spline.FindTransformClosestToWorldLocation(
		FVector(150.0, 25.0, 0.0),
		ESplineCoordinateSpace::World,
		false);
	if (FMath::Abs(ClosestTf.GetLocation().X - 150.0) > 5.0)
	{
		return 5;
	}

	TArray<FVector> PolyPoints;
	bool bConverted = Spline.ConvertSplineToPolyLine(ESplineCoordinateSpace::Local, 1.0f, PolyPoints);
	if (!bConverted || PolyPoints.Num() < 2)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin spline-float-property-channel
 * @summary Creating a float attribute channel and adding or sampling values at spline input keys works cleanly.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	USplineComponent Spline = USplineComponent::Create(Host, FName("TestSplineAttributes"));
	if (Spline == nullptr)
	{
		return 2;
	}

	TArray<FVector> Pts;
	Pts.Add(FVector(0.0, 0.0, 0.0));
	Pts.Add(FVector(100.0, 0.0, 0.0));
	Pts.Add(FVector(200.0, 0.0, 0.0));
	Spline.SetSplinePoints(Pts, ESplineCoordinateSpace::Local, true);

	if (Spline.SupportsAttributes())
	{
		Spline.CreateFloatPropertyChannel(FName("RoadWidth"));
		Spline.AddFloatPropertyAtSplineInputKey(0.0f, 4.0f, FName("RoadWidth"));
		Spline.AddFloatPropertyAtSplineInputKey(2.0f, 8.0f, FName("RoadWidth"));

		float32 SampledWidth = Spline.GetFloatPropertyAtSplineInputKey(1.0f, FName("RoadWidth"));
		if (SampledWidth < 3.5f || SampledWidth > 8.5f)
		{
			return 3;
		}
	}

	return 0;
}
/** @end */
