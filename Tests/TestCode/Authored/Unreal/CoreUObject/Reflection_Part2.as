/**
 * @summary Reflection fixture suite part 2 split from Reflection.as.
 * @topic Unreal, CoreUObject, GameTest
 */

/**
 * @begin default-float-and-bool-property-applied
 * @summary A float and a bool UPROPERTY whose CDO defaults are set with `default` statements. The verifier returns distinct codes so a failure names which default was missed.
 */
UCLASS()
class UDefaultFloatBoolCarrier : UObject
{
	UPROPERTY()
	float MyFloat;

	UPROPERTY()
	bool bEnabled;

	UDefaultFloatBoolCarrier()
	{
		MyFloat = 3.14f;
		bEnabled = true;
	}

	// Verifies both defaults.
	UFUNCTION()
	int VerifyDefaults()
	{
		if (MyFloat < 3.13f || MyFloat > 3.15f)
		{
			return 1;
		}
		if (!bEnabled)
		{
			return 2;
		}
		return 42;
	}

	// Observe that both defaults were applied.
	UFUNCTION()
	bool DefaultFloatAndBoolVerifyPasses()
	{
		return VerifyDefaults() == 42;
	}

	// Observe the float boundary where the default no longer holds.
	UFUNCTION()
	bool DefaultFloatZeroBoundaryFailsVerification()
	{
		MyFloat = 0.0f;
		return VerifyDefaults() == 1;
	}

	// Observe the bool boundary where the default no longer holds.
	UFUNCTION()
	bool DefaultBoolDisabledBoundaryFailsVerification()
	{
		bEnabled = false;
		return VerifyDefaults() == 2;
	}
}
/** @end */

/**
 * @begin default-f-name-property-applied
 * @summary An FName UPROPERTY whose CDO default is set with a `default` statement. The observers confirm the default name, that it is not NAME_None, and that clearing one instance leaves another intact.
 * @topic Deferred
 */
UCLASS()
class UDefaultFNameCarrier : UObject
{
	UPROPERTY()
	FName MyName;

	UDefaultFNameCarrier()
	{
		MyName = FName("TestName");
	}

	// Observe that the CDO default name was applied.
	UFUNCTION()
	bool DefaultFNameAppliesTestName()
	{
		return MyName == FName("TestName");
	}

	// Observe that the default name is not NAME_None.
	UFUNCTION()
	bool DefaultFNameIsNotNone()
	{
		return !MyName.IsNone();
	}

	// Observe that clearing this carrier leaves another untouched.
	UFUNCTION()
	bool DefaultFNameInstancesAreIndependent()
	{
		UDefaultFNameCarrier Other =
			Cast<UDefaultFNameCarrier>(
				NewObject(GetTransientPackage(), UDefaultFNameCarrier::StaticClass(), FName("DefaultFNameCarrierOther")));
		if (Other == nullptr)
		{
			throw("Test_DefaultFNamePropertyApplied setup: NewObject returned null");
		}

		MyName = NAME_None;

		if (!MyName.IsNone())
		{
			return false;
		}

		return Other.MyName == FName("TestName");
	}
}
/** @end */

/**
 * @begin default-tags-add-executed-on-c-d-o
 * @summary `default` statements that call Tags.Add on the CDO. The verifier returns distinct codes so a failure names which tag is missing.
 */
UCLASS()
class ADefaultTagsActor : AActor
{
	ADefaultTagsActor()
	{
		Tags.Add(FName("Alpha"));
		Tags.Add(FName("Beta"));
	}

	// Verifies that both default tags were added.
	UFUNCTION()
	int VerifyTags()
	{
		if (!Tags.Contains(FName("Alpha")))
		{
			return 1;
		}
		if (!Tags.Contains(FName("Beta")))
		{
			return 2;
		}
		if (Tags.Num() < 2)
		{
			return 3;
		}
		return 42;
	}

	// Observe that both default tags were applied to the CDO.
	UFUNCTION()
	bool DefaultTagsVerifyPasses()
	{
		return VerifyTags() == 42;
	}

	// Observe the boundary where the tags have been cleared.
	UFUNCTION()
	bool DefaultTagsClearedFailsVerification()
	{
		Tags.Empty();
		return VerifyTags() == 1;
	}
}
/** @end */

/**
 * @begin float-container-properties
 * @summary Float and double members inside TArray and TMap containers, filled during BeginPlay. The observers confirm the defaults are empty and that a script-side fill lands the expected values.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageFloatContainerActor : AActor
{
	UPROPERTY()
	TArray<float> FloatArray;

	UPROPERTY()
	TArray<double> DoubleArray;

	UPROPERTY()
	TMap<int, float> IntToFloatMap;

	UPROPERTY()
	TMap<FString, double> StringToDoubleMap;

	// Fills every container with its oracle values.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FloatArray.Add(1.1f);
		FloatArray.Add(2.2f);
		FloatArray.Add(3.3f);

		DoubleArray.Add(4.4);
		DoubleArray.Add(5.5);

		IntToFloatMap.Add(10, 100.5f);
		IntToFloatMap.Add(20, 200.5f);

		StringToDoubleMap.Add("Pi", 3.141592653589793);
		StringToDoubleMap.Add("E", 2.718281828459045);
	}

	// Observe that a locally constructed actor leaves every container empty.
	UFUNCTION()
	bool FloatContainersDefaultToEmpty()
	{
		if (FloatArray.Num() != 0)
		{
			return false;
		}

		if (DoubleArray.Num() != 0)
		{
			return false;
		}

		if (IntToFloatMap.Num() != 0)
		{
			return false;
		}

		return StringToDoubleMap.Num() == 0;
	}

	// Observe that a script-side fill lands the expected values.
	UFUNCTION()
	bool FloatContainersScriptFillBoundary()
	{
		FloatArray.Add(1.1f);
		FloatArray.Add(2.2f);
		FloatArray.Add(3.3f);
		DoubleArray.Add(4.4);
		DoubleArray.Add(5.5);

		if (FloatArray.Num() != 3)
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(FloatArray[0], 1.1, 0.001))
		{
			return false;
		}

		if (DoubleArray.Num() != 2)
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleArray[0], 4.4, 0.001);
	}
}
/** @end */

/**
 * @begin float-family-boundary-values
 * @summary Float and double extremes assigned from script: the smallest positive denormal-adjacent values and the largest finite values. The observers confirm the defaults are zero before any write and that both extremes stick.
 */
UCLASS()
class ACoverageFloatBoundaryActor : AActor
{
	UPROPERTY()
	float FloatValue;

	UPROPERTY()
	double DoubleValue;

	// Observe that both properties default to zero.
	UFUNCTION()
	bool FloatBoundaryDefaultEmpty()
	{
		if (!FMath::IsNearlyEqual(FloatValue, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, 0.0);
	}

	// Observe that the smallest and largest finite values round-trip.
	UFUNCTION()
	bool FloatBoundaryScriptMinMax()
	{
		FloatValue = 1.17549435e-38f;
		DoubleValue = 2.2250738585072014e-308;
		bool bMin = FloatValue > 0.0f && DoubleValue > 0.0;
		FloatValue = 3.40282347e+38f;
		DoubleValue = 1.7976931348623157e+308;

		if (!bMin)
		{
			return false;
		}

		if (FloatValue <= 1.0e+38f)
		{
			return false;
		}

		return DoubleValue > 1.0e+308;
	}
}
/** @end */

/**
 * @begin float-family-declaration-defaults
 * @summary Float and double UPROPERTY defaults: two left uninitialized and two carrying initializers. The observers confirm both groups hold their expected values.
 */
UCLASS()
class ACoverageFloatDefaultsActor : AActor
{
	UPROPERTY()
	float FloatValue;

	UPROPERTY()
	double DoubleValue;

	UPROPERTY()
	float InitializedFloat = 1.25f;

	UPROPERTY()
	double InitializedDouble = 2.5;

	// Observe that the uninitialized properties read as zero.
	UFUNCTION()
	bool FloatDefaultsUninitializedZero()
	{
		if (!FMath::IsNearlyEqual(FloatValue, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, 0.0);
	}

	// Observe that the initialized properties hold their initializers.
	UFUNCTION()
	bool FloatDefaultsInitializedBoundary()
	{
		if (!FMath::IsNearlyEqual(InitializedFloat, 1.25))
		{
			return false;
		}

		return FMath::IsNearlyEqual(InitializedDouble, 2.5);
	}
}
/** @end */

/**
 * @begin float-family-special-values
 * @summary NaN and infinity handling on float and double UPROPERTYs. The C++ runner writes each special through SetByPath and reads it back through VerifyByPath; the observers confirm the defaults are finite before any write.
 */
UCLASS()
class ACoverageFloatSpecialActor : AActor
{
	UPROPERTY()
	float FloatValue;

	UPROPERTY()
	double DoubleValue;

	// Observe that both properties start finite and zero.
	UFUNCTION()
	bool FloatSpecialDefaultFiniteEmpty()
	{
		if (!FMath::IsFinite(FloatValue))
		{
			return false;
		}

		if (!FMath::IsFinite(DoubleValue))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(FloatValue, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(DoubleValue, 0.0))
		{
			return false;
		}

		if (FMath::IsNaN(FloatValue))
		{
			return false;
		}

		return !FMath::IsNaN(DoubleValue);
	}
}
/** @end */

/**
 * @begin float-family-write-round-trip
 * @summary Script-side writes to float and double UPROPERTYs, first positive then negative. The observers confirm the defaults and that both polarities round-trip.
 */
UCLASS()
class ACoverageFloatWriteActor : AActor
{
	UPROPERTY()
	float FloatValue;

	UPROPERTY()
	double DoubleValue;

	// Observe that both properties default to zero.
	UFUNCTION()
	bool FloatWriteDefaultEmpty()
	{
		if (!FMath::IsNearlyEqual(FloatValue, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, 0.0);
	}

	// Observe that positive then negative writes both round-trip.
	UFUNCTION()
	bool FloatWriteScriptRoundTripBoundary()
	{
		FloatValue = 3.14159f;
		DoubleValue = 1.4142135623730951;

		if (!FMath::IsNearlyEqual(FloatValue, 3.14159, 0.00001))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(DoubleValue, 1.4142135623730951, 0.00001))
		{
			return false;
		}

		FloatValue = -2.71828f;
		DoubleValue = -1.7320508075688772;

		if (!FMath::IsNearlyEqual(FloatValue, -2.71828, 0.00001))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, -1.7320508075688772, 0.00001);
	}
}
/** @end */

/**
 * @begin float-property-script-mutation-round-trip
 * @summary UFUNCTIONs mutating float and double UPROPERTYs: a paired assign and two accumulating adds. The observers confirm the defaults, the nominal accumulate-after-assign sequence, and the zero-delta boundary.
 */
UCLASS()
class ACoverageFloatScriptMutationActor : AActor
{
	UPROPERTY()
	float FloatValue = 1.5f;

	UPROPERTY()
	double DoubleValue = 2.25;

	// Assigns both properties at once.
	UFUNCTION()
	void AssignValues(float NewFloat, double NewDouble)
	{
		FloatValue = NewFloat;
		DoubleValue = NewDouble;
	}

	// Adds a delta to the float property.
	UFUNCTION()
	float AddToFloat(float Delta)
	{
		FloatValue += Delta;
		return FloatValue;
	}

	// Adds a delta to the double property.
	UFUNCTION()
	double AddToDouble(double Delta)
	{
		DoubleValue += Delta;
		return DoubleValue;
	}

	// Observe that both properties hold their initializers.
	UFUNCTION()
	bool FloatMutationDefaultEmpty()
	{
		if (!FMath::IsNearlyEqual(FloatValue, 1.5))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, 2.25);
	}

	// Observe the assign-then-accumulate sequence.
	UFUNCTION()
	bool FloatMutationNominal()
	{
		AssignValues(12.5f, 42.75);
		float AddedF = AddToFloat(0.25f);
		double AddedD = AddToDouble(0.125);

		if (!FMath::IsNearlyEqual(AddedF, 12.75, 0.001))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(FloatValue, 12.75, 0.001))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(AddedD, 42.875, 0.0001))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, 42.875, 0.0001);
	}

	// Observe that a zero delta leaves the assigned values unchanged.
	UFUNCTION()
	bool FloatMutationZeroDeltaBoundary()
	{
		AssignValues(12.5f, 42.75);
		float AddedF = AddToFloat(0.0f);
		double AddedD = AddToDouble(0.0);

		if (!FMath::IsNearlyEqual(AddedF, 12.5, 0.001))
		{
			return false;
		}

		return FMath::IsNearlyEqual(AddedD, 42.75, 0.001);
	}
}
/** @end */

/**
 * @begin float-replicated-properties
 * @summary Replicated float and double UPROPERTYs: two plain Replicated members and two ReplicatedUsing members wired to OnRep handlers. The observers confirm the initializers and the zero-assignment boundary.
 */
UCLASS()
class ACoverageFloatReplicationActor : AActor
{
	ACoverageFloatReplicationActor()
	{
		SetReplicates(true);
	}

	UPROPERTY(Replicated)
	float ReplicatedFloat = 1.25f;

	UPROPERTY(Replicated)
	double ReplicatedDouble = 2.5;

	UPROPERTY(ReplicatedUsing=OnRep_RepNotifyFloat)
	float RepNotifyFloat = 3.75f;

	UPROPERTY(ReplicatedUsing=OnRep_PreciseValue)
	double PreciseValue = 4.5;

	// The replication callback wired to RepNotifyFloat.
	UFUNCTION()
	void OnRep_RepNotifyFloat()
	{
	}

	// The replication callback wired to PreciseValue.
	UFUNCTION()
	void OnRep_PreciseValue()
	{
	}

	// Observe that all four replicated properties hold their initializers.
	UFUNCTION()
	bool FloatReplicationDefaultValues()
	{
		if (!FMath::IsNearlyEqual(ReplicatedFloat, 1.25))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(ReplicatedDouble, 2.5))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(RepNotifyFloat, 3.75))
		{
			return false;
		}

		return FMath::IsNearlyEqual(PreciseValue, 4.5);
	}

	// Observe that a zero assignment overwrites the initializers.
	UFUNCTION()
	bool FloatReplicationZeroAssignBoundary()
	{
		ReplicatedFloat = 0.0f;
		ReplicatedDouble = 0.0;

		if (!FMath::IsNearlyEqual(ReplicatedFloat, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(ReplicatedDouble, 0.0);
	}
}
/** @end */

/**
 * @begin f-quat-class-member-runtime-flow
 * @summary FQuat class-member runtime flow: a quarter turn is assigned, copied, inverted and used to rotate a vector, with each intermediate recorded in a history array and three boolean outcomes.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageFQuatRuntimeFlowActor : AActor
{
	UPROPERTY()
	FQuat CurrentQuat = FQuat::Identity;

	UPROPERTY()
	FQuat CopyConstructedQuat;

	UPROPERTY()
	FQuat AssignedQuat;

	UPROPERTY()
	FQuat InverseQuat;

	UPROPERTY()
	FVector RotatedForward;

	UPROPERTY()
	TArray<FQuat> History;

	UPROPERTY()
	bool bCopyEqualsAssigned = false;

	UPROPERTY()
	bool bInverseComposesToIdentity = false;

	UPROPERTY()
	bool bHistoryPreservesValues = false;

	// Runs the copy, assign, invert and rotate sequence.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		const FQuat LocalTurn = FQuat(FVector::UpVector, 1.5707963267948966);
		CurrentQuat = LocalTurn;
		CopyConstructedQuat = FQuat(CurrentQuat);
		AssignedQuat = FQuat::Identity;
		AssignedQuat = CopyConstructedQuat;
		InverseQuat = CurrentQuat.Inverse();
		RotatedForward = CurrentQuat.RotateVector(FVector::ForwardVector);

		History.Add(FQuat::Identity);
		History.Add(CurrentQuat);
		History.Add(InverseQuat);

		bCopyEqualsAssigned = CopyConstructedQuat == AssignedQuat;
		bInverseComposesToIdentity = (CurrentQuat * InverseQuat).IsIdentity(0.001);
		bHistoryPreservesValues = History.Num() == 3
			&& History[1].Equals(CurrentQuat, 0.001)
			&& History[2].Equals(InverseQuat, 0.001);
	}

	// Observe that a locally constructed actor starts untouched.
	UFUNCTION()
	bool FQuatRuntimeFlowDefaultEmpty()
	{
		if (!CurrentQuat.IsIdentity(0.001))
		{
			return false;
		}

		if (History.Num() != 0)
		{
			return false;
		}

		if (bCopyEqualsAssigned)
		{
			return false;
		}

		if (bInverseComposesToIdentity)
		{
			return false;
		}

		return !bHistoryPreservesValues;
	}

	// Observe that copy and assignment produce equal quaternions.
	UFUNCTION()
	bool FQuatRuntimeFlowCopyIndependenceHint()
	{
		FQuat LocalTurn = FQuat(FVector::UpVector, 1.5707963267948966);
		CurrentQuat = LocalTurn;
		CopyConstructedQuat = FQuat(CurrentQuat);
		AssignedQuat = CopyConstructedQuat;

		if (!CopyConstructedQuat.Equals(AssignedQuat, 0.001))
		{
			return false;
		}

		return CurrentQuat.Equals(LocalTurn, 0.001);
	}
}
/** @end */

/**
 * @begin f-quat-container-properties
 * @summary FQuat members inside TArray and TMap containers, filled during BeginPlay. The observers confirm the defaults are empty and that a script-side fill lands the identity and yawed values.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageFQuatContainerActor : AActor
{
	UPROPERTY()
	TArray<FQuat> QuatArray;

	UPROPERTY()
	TMap<int, FQuat> IntToQuatMap;

	// Fills both containers with their oracle values.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		QuatArray.Add(FQuat::Identity);
		QuatArray.Add(FQuat(FRotator(0, 90, 0)));
		QuatArray.Add(FQuat(FRotator(90, 0, 0)));

		IntToQuatMap.Add(1, FQuat::Identity);
		IntToQuatMap.Add(2, FQuat(FRotator(0, 45, 0)));
		IntToQuatMap.Add(3, FQuat(FRotator(45, 0, 0)));
	}

	// Observe that a locally constructed actor leaves both containers empty.
	UFUNCTION()
	bool FQuatContainersDefaultToEmpty()
	{
		if (QuatArray.Num() != 0)
		{
			return false;
		}

		return IntToQuatMap.Num() == 0;
	}

	// Observe that a script-side fill lands the expected values.
	UFUNCTION()
	bool FQuatContainersScriptFillBoundary()
	{
		QuatArray.Add(FQuat::Identity);
		QuatArray.Add(FQuat(FRotator(0, 90, 0)));
		IntToQuatMap.Add(1, FQuat::Identity);

		if (QuatArray.Num() != 2)
		{
			return false;
		}

		if (!QuatArray[0].Equals(FQuat::Identity, 0.001))
		{
			return false;
		}

		if (FMath::Abs(QuatArray[1].Z) <= 0.5)
		{
			return false;
		}

		return IntToQuatMap[1].Equals(FQuat::Identity, 0.001);
	}
}
/** @end */

/**
 * @begin f-quat-declaration-defaults
 * @summary FQuat UPROPERTY defaults: an explicit identity, a constructor expression, a property with no initializer, and one built from a rotator. The observers confirm the identity default and the uninitialized fallback.
 */
UCLASS()
class ACoverageFQuatDefaultsActor : AActor
{
	UPROPERTY()
	FQuat IdentityQuat = FQuat::Identity;

	UPROPERTY()
	FQuat CustomQuat = FQuat(0, 0, 0.707107, 0.707107);

	UPROPERTY()
	FQuat NoDefaultQuat;

	UPROPERTY()
	FQuat FromRotator = FQuat(FRotator(0, 90, 0));

	// Observe that the explicit identity default materializes.
	UFUNCTION()
	bool FQuatDefaultsIdentity()
	{
		if (!FMath::IsNearlyEqual(IdentityQuat.X, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(IdentityQuat.Y, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(IdentityQuat.Z, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(IdentityQuat.W, 1.0);
	}

	// Observe that an uninitialized FQuat falls back to identity.
	UFUNCTION()
	bool FQuatDefaultsNoDefaultEmpty()
	{
		if (!FMath::IsNearlyEqual(NoDefaultQuat.X, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(NoDefaultQuat.W, 1.0);
	}
}
/** @end */

/**
 * @begin f-quat-write-round-trip
 * @summary Component-wise writes to an FQuat UPROPERTY. The observers confirm the default identity-like state and that each component write sticks.
 */
UCLASS()
class ACoverageFQuatWriteActor : AActor
{
	UPROPERTY()
	FQuat QuatValue;

	// Observe that the property defaults to the identity-like state.
	UFUNCTION()
	bool FQuatWriteDefaultEmpty()
	{
		if (!FMath::IsNearlyEqual(QuatValue.X, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(QuatValue.Y, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(QuatValue.Z, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(QuatValue.W, 1.0);
	}

	// Observe that script-side component writes all stick.
	UFUNCTION()
	bool FQuatWriteScriptComponentBoundary()
	{
		QuatValue.X = 0.1;
		QuatValue.Y = 0.2;
		QuatValue.Z = 0.3;
		QuatValue.W = 0.9;

		if (!FMath::IsNearlyEqual(QuatValue.X, 0.1))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(QuatValue.Y, 0.2))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(QuatValue.Z, 0.3))
		{
			return false;
		}

		return FMath::IsNearlyEqual(QuatValue.W, 0.9);
	}
}
/** @end */

/**
 * @begin geometric-struct-reflection-properties-and-containers
 * @summary Geometric structs under reflection: FBox and FPlane as UPROPERTY defaults, and both inside TArray and TMap containers filled during BeginPlay.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageMathGeometricStructActor : AActor
{
	UPROPERTY()
	FBox BoxValue = FBox(FVector(-1, -2, -3), FVector(4, 5, 6));

	UPROPERTY()
	FPlane PlaneValue = FPlane(FVector(0, 0, 10), FVector(0, 0, 1));

	UPROPERTY()
	TArray<FBox> BoxArray;

	UPROPERTY()
	TArray<FPlane> PlaneArray;

	UPROPERTY()
	TMap<int, FBox> BoxMap;

	// Fills every geometric container.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BoxArray.Add(FBox(FVector(1, 2, 3), FVector(4, 5, 6)));
		BoxArray.Add(FBox(FVector(-10, -20, -30), FVector(-1, -2, -3)));

		PlaneArray.Add(FPlane(FVector(0, 0, 8), FVector(0, 0, 1)));
		PlaneArray.Add(FPlane(FVector(2, 0, 0), FVector(1, 0, 0)));

		BoxMap.Add(7, FBox(FVector(10, 20, 30), FVector(40, 50, 60)));
		BoxMap.Add(8, FBox(FVector(-4, -5, -6), FVector(-1, -2, -3)));
	}

	// Observe that a locally constructed actor leaves every container empty.
	UFUNCTION()
	bool GeometricStructDefaultEmptyContainers()
	{
		if (BoxArray.Num() != 0)
		{
			return false;
		}

		if (PlaneArray.Num() != 0)
		{
			return false;
		}

		return BoxMap.Num() == 0;
	}

	// Observe that the box default survived reflection.
	UFUNCTION()
	bool GeometricStructBoxDefault()
	{
		if (!BoxValue.Min.Equals(FVector(-1, -2, -3), 0.001))
		{
			return false;
		}

		return BoxValue.Max.Equals(FVector(4, 5, 6), 0.001);
	}

	// Observe the container counts after BeginPlay runs.
	UFUNCTION()
	bool GeometricStructAfterBeginPlay()
	{
		BeginPlay();

		if (BoxArray.Num() != 2)
		{
			return false;
		}

		if (PlaneArray.Num() != 2)
		{
			return false;
		}

		return BoxMap.Num() == 2;
	}
}
/** @end */
