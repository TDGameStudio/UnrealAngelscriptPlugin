/**
 * @version v1
 * @summary Reflection fixture suite part 2 split from Reflection.as.
 * @topic Unreal
 * @topic Reflection
 */
/**
 * @begin default-float-and-bool-property-applied
 * @summary A float and a bool UPROPERTY whose CDO defaults are set with `default` statements. The verifier returns distinct codes so a failure names which default was missed.
 * @topic Reflection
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

	/**
	 * Verifies both defaults.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the two defaulted UPROPERTYs
	 * @Return 42 when both hold, otherwise 1 or 2 naming the failed check
	 */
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

	/**
	 * Observe that both defaults were applied.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed carrier
	 * @Return true when verification returns 42
	 */
	UFUNCTION()
	bool DefaultFloatAndBoolVerifyPasses()
	{
		return VerifyDefaults() == 42;
	}

	/**
	 * Observe the float boundary where the default no longer holds.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs MyFloat set to 0
	 * @Return true when verification returns 1
	 * @Boundary zero float
	 */
	UFUNCTION()
	bool DefaultFloatZeroBoundaryFailsVerification()
	{
		MyFloat = 0.0f;
		return VerifyDefaults() == 1;
	}

	/**
	 * Observe the bool boundary where the default no longer holds.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs bEnabled set to false
	 * @Return true when verification returns 2
	 * @Boundary disabled flag
	 */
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
 * @topic Reflection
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

	/**
	 * Observe that the CDO default name was applied.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed carrier
	 * @Return true when MyName is n"TestName"
	 */
	UFUNCTION()
	bool DefaultFNameAppliesTestName()
	{
		return MyName == FName("TestName");
	}

	/**
	 * Observe that the default name is not NAME_None.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed carrier
	 * @Return true when MyName is not none
	 * @Boundary NAME_None
	 */
	UFUNCTION()
	bool DefaultFNameIsNotNone()
	{
		return !MyName.IsNone();
	}

	/**
	 * Observe that clearing this carrier leaves another untouched.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs this carrier cleared, compared against a second carrier
	 * @Return true when this carrier is none and the other keeps the default
	 * @Boundary instance independence
	 */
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
 * @topic Reflection
 */
UCLASS()
class ADefaultTagsActor : AActor
{
	ADefaultTagsActor()
	{
		Tags.Add(FName("Alpha"));
		Tags.Add(FName("Beta"));
	}

	/**
	 * Verifies that both default tags were added.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the actor's Tags array
	 * @Return 42 when both tags are present, otherwise 1, 2 or 3
	 */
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

	/**
	 * Observe that both default tags were applied to the CDO.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when verification returns 42
	 */
	UFUNCTION()
	bool DefaultTagsVerifyPasses()
	{
		return VerifyTags() == 42;
	}

	/**
	 * Observe the boundary where the tags have been cleared.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs Tags emptied
	 * @Return true when verification returns 1
	 * @Boundary cleared tags
	 */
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
 * @topic Reflection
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

	/**
	 * Fills every container with its oracle values.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; all four containers are populated
	 */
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

	/**
	 * Observe that a locally constructed actor leaves every container empty.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all four containers report 0
	 * @Boundary default construction
	 */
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

	/**
	 * Observe that a script-side fill lands the expected values.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs both arrays filled from script
	 * @Return true when both counts and first elements match
	 * @Boundary script fill
	 */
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
 * @topic Reflection
 */
UCLASS()
class ACoverageFloatBoundaryActor : AActor
{
	UPROPERTY()
	float FloatValue;

	UPROPERTY()
	double DoubleValue;

	/**
	 * Observe that both properties default to zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when both values are zero
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool FloatBoundaryDefaultEmpty()
	{
		if (!FMath::IsNearlyEqual(FloatValue, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, 0.0);
	}

	/**
	 * Observe that the smallest and largest finite values round-trip.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs both properties written with their smallest and largest values
	 * @Return true when the minima are positive and the maxima are huge
	 * @Boundary extreme values
	 */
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
 * @topic Reflection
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

	/**
	 * Observe that the uninitialized properties read as zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when both uninitialised values are zero
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool FloatDefaultsUninitializedZero()
	{
		if (!FMath::IsNearlyEqual(FloatValue, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, 0.0);
	}

	/**
	 * Observe that the initialized properties hold their initializers.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the values are 1.25 and 2.5
	 * @Boundary initialized values
	 */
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
 * @topic Reflection
 */
UCLASS()
class ACoverageFloatSpecialActor : AActor
{
	UPROPERTY()
	float FloatValue;

	UPROPERTY()
	double DoubleValue;

	/**
	 * Observe that both properties start finite and zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when both values are finite, zero and not NaN
	 * @Boundary default construction
	 */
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
 * @topic Reflection
 */
UCLASS()
class ACoverageFloatWriteActor : AActor
{
	UPROPERTY()
	float FloatValue;

	UPROPERTY()
	double DoubleValue;

	/**
	 * Observe that both properties default to zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when both values are zero
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool FloatWriteDefaultEmpty()
	{
		if (!FMath::IsNearlyEqual(FloatValue, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, 0.0);
	}

	/**
	 * Observe that positive then negative writes both round-trip.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs both properties written positive then negative
	 * @Return true when all four reads match their written values
	 * @Boundary both polarities
	 */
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
 * @topic Reflection
 */
UCLASS()
class ACoverageFloatScriptMutationActor : AActor
{
	UPROPERTY()
	float FloatValue = 1.5f;

	UPROPERTY()
	double DoubleValue = 2.25;

	/**
	 * Assigns both properties at once.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the new values
	 * @Return nothing; both properties are overwritten
	 * @Param NewFloat the new float value
	 * @Param NewDouble the new double value
	 */
	UFUNCTION()
	void AssignValues(float NewFloat, double NewDouble)
	{
		FloatValue = NewFloat;
		DoubleValue = NewDouble;
	}

	/**
	 * Adds a delta to the float property.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the delta to add
	 * @Return the updated float value
	 * @Param Delta the delta to add
	 */
	UFUNCTION()
	float AddToFloat(float Delta)
	{
		FloatValue += Delta;
		return FloatValue;
	}

	/**
	 * Adds a delta to the double property.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the delta to add
	 * @Return the updated double value
	 * @Param Delta the delta to add
	 */
	UFUNCTION()
	double AddToDouble(double Delta)
	{
		DoubleValue += Delta;
		return DoubleValue;
	}

	/**
	 * Observe that both properties hold their initializers.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the values are 1.5 and 2.25
	 * @Boundary default values
	 */
	UFUNCTION()
	bool FloatMutationDefaultEmpty()
	{
		if (!FMath::IsNearlyEqual(FloatValue, 1.5))
		{
			return false;
		}

		return FMath::IsNearlyEqual(DoubleValue, 2.25);
	}

	/**
	 * Observe the assign-then-accumulate sequence.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs AssignValues followed by both adds
	 * @Return true when both returns and both properties match
	 */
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

	/**
	 * Observe that a zero delta leaves the assigned values unchanged.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs AssignValues followed by zero deltas
	 * @Return true when both returns equal the assigned values
	 * @Boundary zero delta
	 */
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
 * @topic Reflection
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

	/**
	 * The replication callback wired to RepNotifyFloat.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing
	 */
	UFUNCTION()
	void OnRep_RepNotifyFloat()
	{
	}

	/**
	 * The replication callback wired to PreciseValue.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing
	 */
	UFUNCTION()
	void OnRep_PreciseValue()
	{
	}

	/**
	 * Observe that all four replicated properties hold their initializers.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the values are 1.25, 2.5, 3.75 and 4.5
	 * @Boundary default values
	 */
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

	/**
	 * Observe that a zero assignment overwrites the initializers.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs both plain replicated members set to zero
	 * @Return true when both read zero
	 * @Boundary zero assignment
	 */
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
 * @topic Reflection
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

	/**
	 * Runs the copy, assign, invert and rotate sequence.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; every member records the flow's outcome
	 */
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

	/**
	 * Observe that a locally constructed actor starts untouched.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the current is identity, history is empty and flags are false
	 * @Boundary default construction
	 */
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

	/**
	 * Observe that copy and assignment produce equal quaternions.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a local turn assigned, copied and re-assigned
	 * @Return true when the copy equals the assignment and the current keeps the turn
	 * @Boundary copy independence
	 */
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
 * @topic Reflection
 */
UCLASS()
class ACoverageFQuatContainerActor : AActor
{
	UPROPERTY()
	TArray<FQuat> QuatArray;

	UPROPERTY()
	TMap<int, FQuat> IntToQuatMap;

	/**
	 * Fills both containers with their oracle values.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; both containers are populated
	 */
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

	/**
	 * Observe that a locally constructed actor leaves both containers empty.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when both containers report 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool FQuatContainersDefaultToEmpty()
	{
		if (QuatArray.Num() != 0)
		{
			return false;
		}

		return IntToQuatMap.Num() == 0;
	}

	/**
	 * Observe that a script-side fill lands the expected values.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs both containers filled from script
	 * @Return true when the count, identity and yawed entries match
	 * @Boundary script fill
	 */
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
 * @topic Reflection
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

	/**
	 * Observe that the explicit identity default materializes.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when IdentityQuat is the identity
	 * @Boundary identity default
	 */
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

	/**
	 * Observe that an uninitialized FQuat falls back to identity.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when NoDefaultQuat is the identity
	 * @Boundary default construction
	 */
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
 * @topic Reflection
 */
UCLASS()
class ACoverageFQuatWriteActor : AActor
{
	UPROPERTY()
	FQuat QuatValue;

	/**
	 * Observe that the property defaults to the identity-like state.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the value is 0,0,0,1
	 * @Boundary default construction
	 */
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

	/**
	 * Observe that script-side component writes all stick.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs all four components written from script
	 * @Return true when all four components read back
	 * @Boundary component writes
	 */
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
 * @topic Reflection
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

	/**
	 * Fills every geometric container.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the arrays and map receive their oracle values
	 */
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

	/**
	 * Observe that a locally constructed actor leaves every container empty.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all three containers report 0
	 * @Boundary default construction
	 */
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

	/**
	 * Observe that the box default survived reflection.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs the BoxValue default
	 * @Return true when Min and Max equal their declared corners
	 */
	UFUNCTION()
	bool GeometricStructBoxDefault()
	{
		if (!BoxValue.Min.Equals(FVector(-1, -2, -3), 0.001))
		{
			return false;
		}

		return BoxValue.Max.Equals(FVector(4, 5, 6), 0.001);
	}

	/**
	 * Observe the container counts after BeginPlay runs.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BeginPlay() then all three containers
	 * @Return true when all three counts are 2
	 */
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
