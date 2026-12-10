/**
 * @summary Covers UFieldSystemComponent commands, falloff field nodes, and UPhysicsFieldStatics evaluation queries.
 * @topic Unreal, Physics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin field-system-component-transient-and-persistent-commands
 * @summary Verifies ApplyLinearForce, ApplyStayDynamicField, ApplyRadialForce, falloff force, strain, and persistent fields.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	UFieldSystemComponent FieldComp = UFieldSystemComponent::Create(Host, FName("FieldSystem"));
	URadialFalloff RadialNode = URadialFalloff::Create(Host, FName("PersistentRadialFalloff"));
	if (FieldComp == nullptr || RadialNode == nullptr)
	{
		return 3;
	}

	FVector Origin(0.0, 0.0, 100.0);
	FieldComp.ApplyLinearForce(true, FVector(0.0, 0.0, 1.0), 500.0f);
	FieldComp.ApplyStayDynamicField(true, Origin, 200.0f);
	FieldComp.ApplyRadialForce(true, Origin, 750.0f);
	FieldComp.ApplyRadialVectorFalloffForce(true, Origin, 250.0f, 600.0f);
	FieldComp.ApplyStrainField(true, Origin, 180.0f, 1000.0f, 1);

	URadialFalloff ConfiguredNode = RadialNode.SetRadialFalloff(
		100.0f,
		0.0f,
		1.0f,
		0.0f,
		150.0f,
		Origin,
		EFieldFalloffType::Field_Falloff_Linear);
	if (ConfiguredNode != RadialNode)
	{
		return 4;
	}

	FieldComp.AddPersistentField(true, EFieldPhysicsType::Field_ExternalClusterStrain, nullptr, ConfiguredNode);
	FieldComp.RemovePersistentFields();

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin field-system-falloff-nodes-configuration
 * @summary Verifies URadialFalloff, UBoxFalloff, and UPlaneFalloff parameter setters and property persistence.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	URadialFalloff Radial = URadialFalloff::Create(Host, FName("RadialFalloffNode"));
	UBoxFalloff Box = UBoxFalloff::Create(Host, FName("BoxFalloffNode"));
	UPlaneFalloff Plane = UPlaneFalloff::Create(Host, FName("PlaneFalloffNode"));
	if (Radial == nullptr || Box == nullptr || Plane == nullptr)
	{
		return 3;
	}

	FVector Center(10.0, 20.0, 30.0);
	Radial.SetRadialFalloff(2.5f, 0.1f, 0.9f, 0.0f, 300.0f, Center, EFieldFalloffType::Field_Falloff_Squared);
	if (FMath::Abs(Radial.Magnitude - 2.5f) > 0.01f || FMath::Abs(Radial.Radius - 300.0f) > 0.01f)
	{
		return 4;
	}
	if (!Radial.Position.Equals(Center, 0.01))
	{
		return 5;
	}

	FTransform BoxXform(FRotator::ZeroRotator, FVector(50.0, 60.0, 70.0), FVector(2.0, 2.0, 2.0));
	Box.SetBoxFalloff(3.0f, 0.0f, 1.0f, 0.2f, BoxXform, EFieldFalloffType::Field_Falloff_Linear);
	if (FMath::Abs(Box.Magnitude - 3.0f) > 0.01f || FMath::Abs(Box.MaxRange - 1.0f) > 0.01f)
	{
		return 6;
	}

	FVector PlaneNormal(0.0, 0.0, 1.0);
	Plane.SetPlaneFalloff(4.0f, 0.2f, 0.8f, 0.0f, 125.0f, Center, PlaneNormal, EFieldFalloffType::Field_Falloff_Inverse);
	if (FMath::Abs(Plane.Magnitude - 4.0f) > 0.01f || FMath::Abs(Plane.Distance - 125.0f) > 0.01f)
	{
		return 7;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin physics-field-statics-evaluation
 * @summary Verifies EvalPhysicsVectorField, EvalPhysicsScalarField, and EvalPhysicsIntegerField return finite values in a world.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	FVector SamplePos(0.0, 0.0, 50.0);
	FVector VecResult = UPhysicsFieldStatics::EvalPhysicsVectorField(SamplePos, EFieldVectorType::Vector_LinearForce);
	if (VecResult.ContainsNaN())
	{
		return 2;
	}

	float32 ScalarResult = UPhysicsFieldStatics::EvalPhysicsScalarField(SamplePos, EFieldScalarType::Scalar_ExternalClusterStrain);
	if (ScalarResult != ScalarResult)
	{
		return 3;
	}

	int32 IntResult = UPhysicsFieldStatics::EvalPhysicsIntegerField(SamplePos, EFieldIntegerType::Integer_DynamicState);
	if (IntResult < -1000000 || IntResult > 1000000)
	{
		return 4;
	}

	return 0;
}
/** @end */
