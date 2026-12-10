/**
 * @summary SplineMeshComponent endpoint positions, tangents, scale, roll, and mesh update bindings.
 * @topic Unreal, Spline, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin spline-mesh-endpoints-and-tangents
 * @summary Setting start and end positions and tangents individually and in combination updates SplineMeshComponent geometry parameters.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	USplineMeshComponent SplineMesh = USplineMeshComponent::Create(Host, FName("TestSplineMeshEndpoints"));
	if (SplineMesh == nullptr)
	{
		return 2;
	}

	SplineMesh.SetStartPosition(FVector(10.0, 20.0, 30.0), false);
	FVector ReadStart = SplineMesh.GetStartPosition();
	if (FMath::Abs(ReadStart.X - 10.0) > 0.01 || FMath::Abs(ReadStart.Y - 20.0) > 0.01 || FMath::Abs(ReadStart.Z - 30.0) > 0.01)
	{
		return 3;
	}

	SplineMesh.SetStartTangent(FVector(100.0, 0.0, 0.0), false);
	FVector ReadStartTan = SplineMesh.GetStartTangent();
	if (FMath::Abs(ReadStartTan.X - 100.0) > 0.01)
	{
		return 4;
	}

	SplineMesh.SetEndPosition(FVector(200.0, 50.0, 0.0), false);
	FVector ReadEnd = SplineMesh.GetEndPosition();
	if (FMath::Abs(ReadEnd.X - 200.0) > 0.01 || FMath::Abs(ReadEnd.Y - 50.0) > 0.01)
	{
		return 5;
	}

	SplineMesh.SetStartAndEnd(
		FVector(0.0, 0.0, 0.0),
		FVector(50.0, 25.0, 0.0),
		FVector(300.0, 0.0, 0.0),
		FVector(50.0, -25.0, 0.0),
		true);

	if (FMath::Abs(SplineMesh.GetStartPosition().X) > 0.01 ||
		FMath::Abs(SplineMesh.GetStartTangent().Y - 25.0) > 0.01 ||
		FMath::Abs(SplineMesh.GetEndPosition().X - 300.0) > 0.01)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin spline-mesh-scale-roll-and-update
 * @summary Setting start scale, start roll in degrees, and invoking UpdateMesh succeed and persist parameters on SplineMeshComponent.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	USplineMeshComponent SplineMesh = USplineMeshComponent::Create(Host, FName("TestSplineMeshDeform"));
	if (SplineMesh == nullptr)
	{
		return 2;
	}

	SplineMesh.SetStartScale(FVector2D(1.5, 2.0), false);
	FVector2D ReadScale = SplineMesh.GetStartScale();
	if (FMath::Abs(ReadScale.X - 1.5) > 0.001 || FMath::Abs(ReadScale.Y - 2.0) > 0.001)
	{
		return 3;
	}

	SplineMesh.SetStartRollDegrees(45.0f, false);
	float32 ReadRollRad = SplineMesh.GetStartRoll();
	if (FMath::Abs(ReadRollRad - 0.785398f) > 0.01f)
	{
		return 4;
	}

	SplineMesh.UpdateMesh();
	if (SplineMesh.GetOwner() != Host)
	{
		return 5;
	}

	return 0;
}
/** @end */
