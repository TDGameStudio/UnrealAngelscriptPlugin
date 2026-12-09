/**
 * @summary FVector fixture suite part 2 split from FVector.as.
 * @topic Unreal, CoreStructs, GameHost, Positive
 */

/**
 * @begin FVector-NamespaceAndGlobalFunctions_01-expected-observations
 * @summary Observe FVector FVector NamespaceAndGlobalFunctions 01 expected observations behavior.
 * @topic JIT
 */
// Expected observations:
// Zero is (0,0,0). One is (1,1,1). Up is (0,0,1).
// Down is (0,0,-1). Forward is (1,0,0). Backward is (-1,0,0). Right is
// (0,1,0). Left is (0,-1,0).
// Boundary/ownership: Constants are shared values, not factory functions.
// FVector::ZeroVector is (0,0,0). Shared constant.
bool ObserveSurface087Nominal()
{
	return FVector::ZeroVector.X == 0.0 && FVector::ZeroVector.Y == 0.0 && FVector::ZeroVector.Z == 0.0;
}
/** @end */

/**
 * @begin FVector-NamespaceAndGlobalFunctions_01-container-api
 * @summary Observe the container API.
 * @topic JIT
 */
// Expected observations:
// FVector::UpVector is (0,0,1). Shared constant.
bool ObserveSurface089Nominal()
{
	return FVector::UpVector.X == 0.0 && FVector::UpVector.Y == 0.0 && FVector::UpVector.Z == 1.0;
}
/** @end */

/**
 * @begin container-api-2
 * @summary Observe the container API.
 * @topic JIT
 */
// Expected observations:
// FVector::DownVector is (0,0,-1). Shared constant.
bool ObserveSurface090Nominal()
{
	return FVector::DownVector.X == 0.0 && FVector::DownVector.Y == 0.0 && FVector::DownVector.Z == -1.0;
}
/** @end */

/**
 * @begin container-api-3
 * @summary Observe the container API.
 * @topic JIT
 */
// Expected observations:
// FVector::ForwardVector is (1,0,0). Shared constant.
bool ObserveSurface091Nominal()
{
	return FVector::ForwardVector.X == 1.0 && FVector::ForwardVector.Y == 0.0 && FVector::ForwardVector.Z == 0.0;
}
/** @end */

/**
 * @begin container-api-4
 * @summary Observe the container API.
 * @topic JIT
 */
// Expected observations:
// FVector::BackwardVector is (-1,0,0). Shared constant.
bool ObserveSurface092Nominal()
{
	return FVector::BackwardVector.X == -1.0 && FVector::BackwardVector.Y == 0.0 && FVector::BackwardVector.Z == 0.0;
}
/** @end */

/**
 * @begin container-api-5
 * @summary Observe the container API.
 * @topic JIT
 */
// Expected observations:
// FVector::RightVector is (0,1,0). Shared constant.
bool ObserveSurface093Nominal()
{
	return FVector::RightVector.X == 0.0 && FVector::RightVector.Y == 1.0 && FVector::RightVector.Z == 0.0;
}
/** @end */

/**
 * @begin container-api-6
 * @summary Observe the container API.
 * @topic JIT
 */
// Expected observations:
// FVector::LeftVector is (0,-1,0). Shared constant.
bool ObserveSurface094Nominal()
{
	return FVector::LeftVector.X == 0.0 && FVector::LeftVector.Y == -1.0 && FVector::LeftVector.Z == 0.0;
}
/** @end */

/**
 * @begin addition
 * @summary Vector + Other and FString + Vector: (2,4,6)+(1,1,1) is (3,*,7).
 * @topic JIT
 */
bool ObserveAdditionNominal()
{
	FVector Vector(2, 4, 6);
	FVector Sum = Vector + FVector(1, 1, 1);
	FString Combined = FString("v:") + Vector;
	return Sum.X == 3.0 && Sum.Z == 7.0 && Combined.Len() > 2 && Vector.X == 2.0;
}
/** @end */

/**
 * @begin subtraction
 * @summary Vector - Other: (2,4,6)-(1,1,1) is (1,*,5).
 * @topic JIT
 */
bool ObserveSubtractionNominal()
{
	FVector Vector(2, 4, 6);
	FVector Difference = Vector - FVector(1, 1, 1);
	return Difference.X == 1.0 && Difference.Z == 5.0 && Vector.X == 2.0;
}
/** @end */

/**
 * @begin vector-other-per-component
 * @summary Vector * Other is per-component: (2,4,6)*(1,2,3) is (2,8,18).
 * @topic JIT
 */
bool ObserveSurface014Nominal()
{
	FVector Vector(2, 4, 6);
	FVector Product = Vector * FVector(1, 2, 3);
	return Product.X == 2.0 && Product.Y == 8.0 && Product.Z == 18.0 && Vector.Y == 4.0;
}
/** @end */

/**
 * @begin vector-scale-2-4
 * @summary Vector * Scale: (2,4,6)
 * @topic JIT
 */
// 2 is (4,*,12). Source X stays 2.
bool ObserveSurface016Nominal()
{
	FVector Vector(2, 4, 6);
	FVector Scaled = Vector * 2.0;
	return Scaled.X == 4.0 && Scaled.Z == 12.0 && Vector.X == 2.0;
}
/** @end */

/**
 * @begin FVector-Operators_01-vector-scale-2-4
 * @summary Observe FVector FVector Operators 01 vector scale 2 4 behavior.
 * @topic JIT
 */
// 2 is (1,2,3).
bool ObserveSurface017Nominal()
{
	FVector Vector(2, 4, 6);
	FVector Quotient = Vector / 2.0;
	return Quotient.X == 1.0 && Quotient.Y == 2.0 && Quotient.Z == 3.0;
}
/** @end */

/**
 * @begin equality
 * @summary Vector == Other is exact: copies compare true.
 * @topic JIT
 */
bool ObserveEqualityNominal()
{
	FVector Left(2, 4, 6);
	FVector Right(2, 4, 6);
	FVector Different(2, 4, 7);
	return (Left == Right) && !(Left == Different);
}
/** @end */

/**
 * @begin equals
 * @summary Observe FVector equals behavior.
 * @topic JIT
 */
// Expected observations:
// GetMax of (2,-8,4) is 4. GetAbsMax is 8. GetMin is
// -8. GetAbsMin is 2. GetAbs drops signs. Zero is exactly zero; a tiny
// vector is nearly zero. Unit X is normalized. Sign vector of (1,-2,0) is
// (1,-1,1).
// Boundary/ownership: Equals uses tolerance unlike operator==. Queries do
// not mutate the receiver. Zero components sign as +1.
bool ObserveEqualsNominal()
{
	FVector Left(1, 2, 3);
	FVector Right(1, 2, 3);
	FVector Perturbed(1.0 + KINDA_SMALL_NUMBER * 0.5, 2, 3);
	FVector Far(2, 2, 3);
	return Left.Equals(Right) && Left.Equals(Perturbed) && !Left.Equals(Far, 0.0);
}
/** @end */

/**
 * @begin get-max
 * @summary not mutate the receiver.
 * @topic JIT
 */
// Expected observations:

bool ObserveGetMaxNominal()
{
	return FVector(2, -8, 4).GetMax() == 4.0 && FVector(0, 0, 0).GetMax() == 0.0;
}
/** @end */

/**
 * @begin get-min
 * @summary not mutate the receiver.
 * @topic JIT
 */
// Expected observations:

bool ObserveGetMinNominal()
{
	return FVector(2, -8, 4).GetMin() == -8.0 && FVector(0, 0, 0).GetMin() == 0.0;
}
/** @end */

/**
 * @begin get-abs-min
 * @summary not mutate the receiver.
 * @topic JIT
 */
// Expected observations:

bool ObserveGetAbsMinNominal()
{
	return FVector(2, -8, 4).GetAbsMin() == 2.0 && FVector(-1, -1, -1).GetAbsMin() == 1.0;
}
/** @end */

/**
 * @begin is-nearly-zero
 * @summary not mutate the receiver.
 * @topic JIT
 */
// Expected observations:

bool ObserveIsNearlyZeroNominal()
{
	FVector Tiny(KINDA_SMALL_NUMBER * 0.5, 0, 0);
	return FVector(0, 0, 0).IsNearlyZero() && Tiny.IsNearlyZero() && !FVector(1, 0, 0).IsNearlyZero();
}
/** @end */

/**
 * @begin is-zero
 * @summary not mutate the receiver.
 * @topic JIT
 */
// Expected observations:

bool ObserveIsZeroNominal()
{
	return FVector(0, 0, 0).IsZero() && !FVector(0, 0, 1).IsZero();
}
/** @end */

/**
 * @begin get-sign-vector
 * @summary not mutate the receiver.
 * @topic JIT
 */
// Expected observations:

bool ObserveGetSignVectorNominal()
{
	FVector Signs = FVector(1, -2, 0).GetSignVector();
	return Signs.X == 1.0 && Signs.Y == -1.0 && Signs.Z == 1.0;
}
/** @end */

/**
 * @begin get-unsafe-normal
 * @summary Observe FVector get unsafe normal behavior.
 * @topic JIT
 */
// Expected observations: Unsafe
// normal of (0,0,2) is (0,0,1). Size clamp of
// (10,0,0) into [2,5] is length 5. 2D clamps preserve Z. Uniform (2,2,2) is
// true. Safe normal of zero is ZeroVector or ResultIfZero. Best axes are
// unit and orthogonal to UpVector. Finite vectors are not NaN.
// Boundary/ownership: GetSafeNormal does not mutate. Out Axis1/Axis2 are
// writebacks. GetUnsafeNormal of zero may be non-finite.
bool ObserveGetUnsafeNormalNominal()
{
	FVector Normal = FVector(0, 0, 2).GetUnsafeNormal();
	return Normal.Equals(FVector(0, 0, 1));
}
/** @end */

/**
 * @begin get-clamped-to-size
 * @summary writebacks.
 * @topic JIT
 */
// Expected observations: Unsafe

bool ObserveGetClampedToSizeNominal()
{
	FVector Long = FVector(10, 0, 0).GetClampedToSize(2.0, 5.0);
	FVector Short = FVector(1, 0, 0).GetClampedToSize(2.0, 5.0);
	return Long.Equals(FVector(5, 0, 0)) && Short.Equals(FVector(2, 0, 0));
}
/** @end */

/**
 * @begin get-clamped-to-size-2-d
 * @summary writebacks.
 * @topic JIT
 */
// Expected observations: Unsafe

bool ObserveGetClampedToSize2DNominal()
{
	FVector Clamped = FVector(10, 0, 7).GetClampedToSize2D(0.0, 5.0);
	return Clamped.Equals(FVector(5, 0, 7));
}
/** @end */

/**
 * @begin get-clamped-to-max-size-2-d
 * @summary writebacks.
 * @topic JIT
 */
// Expected observations: Unsafe

bool ObserveGetClampedToMaxSize2DNominal()
{
	FVector Clamped = FVector(10, 0, 7).GetClampedToMaxSize2D(5.0);
	return Clamped.Equals(FVector(5, 0, 7));
}
/** @end */

/**
 * @begin is-uniform
 * @summary writebacks.
 * @topic JIT
 */
// Expected observations: Unsafe

bool ObserveIsUniformNominal()
{
	return FVector(2, 2, 2).IsUniform() && !FVector(2, 2, 3).IsUniform();
}
/** @end */

/**
 * @begin get-safe-normal-2-d
 * @summary writebacks.
 * @topic JIT
 */
// Expected observations: Unsafe

bool ObserveGetSafeNormal2DNominal()
{
	FVector UnitXY = FVector(3, 4, 9).GetSafeNormal2D();
	FVector ZeroXY = FVector(0, 0, 5).GetSafeNormal2D();
	FVector Fallback = FVector(0, 0, 5).GetSafeNormal2D(SMALL_NUMBER, FVector::OneVector);
	return UnitXY.Equals(FVector(0.6, 0.8, 0)) && ZeroXY.IsZero() && Fallback == FVector::OneVector;
}
/** @end */

/**
 * @begin find-best-axis-vectors
 * @summary writebacks.
 * @topic JIT
 */
// Expected observations: Unsafe

bool ObserveFindBestAxisVectorsNominal()
{
	FVector Axis1;
	FVector Axis2;
	FVector::UpVector.FindBestAxisVectors(Axis1, Axis2);
	return Axis1.IsNormalized() &&
		Axis2.IsNormalized() &&
		Axis1.Orthogonal(FVector::UpVector) &&
		Axis2.Orthogonal(FVector::UpVector) &&
		Axis1.Orthogonal(Axis2);
}
/** @end */

/**
 * @begin is-unit
 * @summary Verify FVector is unit behavior.
 * @topic JIT
 */
// not. A large tolerance
// can treat (2,0,0) as unit when squared length is
// near one only under that wide window if the API uses |SizeSquared-1|.
// Boundary/ownership: Query does not mutate. Default tolerance is
// KINDA_SMALL_NUMBER.
bool ObserveIsUnitNominal()
{
	return FVector(1, 0, 0).IsUnit() &&
		!FVector(2, 0, 0).IsUnit() &&
		!FVector(0, 0, 0).IsUnit() &&
		FVector(1, 0, 0).IsUnit(1.0);
}
/** @end */

/**
 * @begin arithmetic-operators
 * @summary Divide a vector in place.
 * @topic JIT
 */
UFUNCTION()
bool OpAddNominal()
{
	return OpAdd().Equals(FVector(5, 7, 9));
}
/** @end */

/**
 * @begin comparison-operators
 * @summary Compare two identical vectors for equality.
 * @topic JIT
 */
bool OpEquals_True()
{
	FVector a = FVector(1, 2, 3);
	FVector b = FVector(1, 2, 3);
	return a == b;
}
/** @end */

/**
 * @begin construction
 * @summary Observe that the default constructor yields the zero vector.
 * @topic JIT
 */
bool DefaultNominal()
{
	return ConstructDefault().Equals(FVector::ZeroVector);
}
/** @end */

/**
 * @begin declarations-and-index-access
 * @summary Read a member off an unconstructed plain struct, which raises a null pointer access.
 * @topic JIT
 */
const FVector GlobalConstVector = FVector::ZeroVector;

/*
 * A plain script struct holding a vector, used to show that reading a member off an
 * unconstructed one is a runtime boundary rather than a compile error.
 */
class FPlainVectorHolder
{
	FVector Value;

	/**
	 * Populate the held vector.
	 *
	 * @Kind Helper
	 * @Covers FVector.DeclarationsAndIndexAccess
	 * @Inputs none
	 * @Return Value set

int PlainClassMemberValueRaisesBoundary()
{
	FPlainVectorHolder Holder;
	return Holder.Value.X + Holder.Value.Y + Holder.Value.Z;
}
/** @end */

/**
 * @begin dot-and-cross
 * @summary Observe that orthogonal vectors have a zero dot product.
 * @topic JIT
 */
bool DotProductNominal()
{
	return FMath::IsNearlyEqual(DotProduct(), 0.0);
}
/** @end */

/**
 * @begin extended-operators-and-methods
 * @summary Normalize a vector in place and report whether it succeeded.
 * @topic JIT
 */
bool NormalizeMutates()
{
	FVector v = FVector(10, 0, 0);
	bool bNormalized = v.Normalize();

	if (!bNormalized)
	{
		return false;
	}
	return v.Equals(FVector(1, 0, 0), 0.001);
}
/** @end */

/**
 * @begin member-access
 * @summary Observe that reading X yields the expected value.
 * @topic JIT
 */
bool GetXNominal()
{
	return FMath::IsNearlyEqual(GetX(), 10.0);
}
/** @end */

/**
 * @begin methods
 * @summary Ask whether the zero vector is zero.
 * @topic JIT
 */
bool VectorIsZero()
{
	FVector v = FVector::ZeroVector;
	return v.IsZero();
}
/** @end */

/**
 * @begin default-f-vector-property-applied
 * @summary Check each component against the applied default, naming the first one that missed.
 */
UCLASS()
class UDefaultVectorCarrier : UObject
{
	UPROPERTY()
	FVector MyVector;

	UDefaultVectorCarrier()
	{
		MyVector = FVector(1.0f, 2.0f, 3.0f);
	}

	int VerifyVector()
	{
		if (MyVector.X < 0.9f || MyVector.X > 1.1f)
			return 1;
		if (MyVector.Y < 1.9f || MyVector.Y > 2.1f)
			return 2;
		if (MyVector.Z < 2.9f || MyVector.Z > 3.1f)
			return 3;
		return 42;
	}
/** @end */

/**
 * @begin container-properties
 * @summary WorldStory: BeginPlay fills the array with the three basis vectors and the map with the three named directions.
 */
UCLASS()
class ACoverageFVectorContainerActor : AActor
{
	UPROPERTY()
	TArray<FVector> VectorArray;

	UPROPERTY()
	TMap<int, FVector> IntToVectorMap;

	/*
	 * WorldStory: BeginPlay fills the array with the three basis vectors and the map with
	 * the three named directions.
	 */
	UFUNCTION(BlueprintOverride)

	void BeginPlay()
	{
		VectorArray.Add(FVector(1, 0, 0));
		VectorArray.Add(FVector(0, 1, 0));
		VectorArray.Add(FVector(0, 0, 1));

		IntToVectorMap.Add(1, FVector::ForwardVector);
		IntToVectorMap.Add(2, FVector::RightVector);
		IntToVectorMap.Add(3, FVector::UpVector);
	}
/** @end */

/**
 * @begin declaration-defaults
 * @summary Observe that the zero-vector default reads as the origin.
 */
UCLASS()
class ACoverageFVectorDefaultsActor : AActor
{
	UPROPERTY()
	FVector ZeroVec = FVector::ZeroVector;

	UPROPERTY()
	FVector OneVec = FVector::OneVector;

	UPROPERTY()
	FVector CustomVec = FVector(1, 2, 3);

	UPROPERTY()
	FVector NoDefaultVec;

	UPROPERTY()
	FVector UpVec = FVector::UpVector;

	bool ZeroVecNominal()
	{
		if (ZeroVec.X != 0.0)
		{
			return false;
		}
		if (ZeroVec.Y != 0.0)
		{
			return false;
		}
		return ZeroVec.Z == 0.0;
	}
/** @end */

/**
 * @begin script-member-and-local-usage
 * @summary Read every local and const flavour of vector, naming the first that does not match.
 */
const FVector GlobalForward = FVector::ForwardVector;

UCLASS()
class ACoverageFVectorScriptMemberActor : AActor
{
	FVector RawMember = FVector(4, 5, 6);

	UPROPERTY()
	FVector ReflectedMember = FVector::RightVector;

	int ReadLocalAndConstVectors()
	{
		FVector DefaultLocal;
		FVector CustomLocal = FVector(1, 2, 3);
		const FVector ConstLocal = FVector::UpVector;

		if (DefaultLocal != FVector::ZeroVector)
			return 1;
		if (CustomLocal != FVector(1, 2, 3))
			return 2;
		if (ConstLocal != FVector(0, 0, 1))
			return 3;
		if (GlobalForward != FVector(1, 0, 0))
			return 4;
		return 0;
	}
/** @end */

/**
 * @begin write-round-trip
 * @summary Observe that an untouched property is empty.
 */
UCLASS()
class ACoverageFVectorWriteActor : AActor
{
	UPROPERTY()
	FVector VectorValue;

	bool DefaultEmpty()
	{
		if (VectorValue.X != 0.0)
		{
			return false;
		}
		if (VectorValue.Y != 0.0)
		{
			return false;
		}
		return VectorValue.Z == 0.0;
	}
/** @end */

/**
 * @begin vector-4-int-point-int-vector-expressions
 * @summary Add to and scale a four-component vector, then halve it back.
 * @topic JIT
 */
UFUNCTION()
FIntPoint TestIntPointConstruction()
{
	return FIntPoint(3, 4);
}
/** @end */

/**
 * @begin function-default-parameters
 * @summary A defaulted vector parameter, exercised both with and without the caller supplying it. C++ executes each entrypoint and checks the value it produces, so those names are part of the contract and are kept verbatim. The.
 * @topic JIT
 */
namespace FVectorTest
{
	// Add two vectors, where the second defaults to the one vector.
	UFUNCTION()
	FVector AddWithDefault(FVector a, FVector b = FVector::OneVector)
	{
		return a + b;
	}

	// Add to a vector relying on the parameter default.
	UFUNCTION()
	FVector AddUsingDefault(FVector a)
	{
		return AddWithDefault(a);
	}

	// Observe that an explicitly supplied second argument is used.
	UFUNCTION()
	bool AddWithDefaultExplicit()
	{
		return AddWithDefault(FVector(1, 2, 3), FVector(4, 5, 6)).Equals(FVector(5, 7, 9));
	}

	// Observe that the parameter default is applied when the caller omits it.
	UFUNCTION()
	bool AddUsingDefaultNominal()
	{
		return AddUsingDefault(FVector(1, 2, 3)).Equals(FVector(2, 3, 4));
	}

	// Observe that adding an empty vector to the default yields the one vector.
	UFUNCTION()
	bool AddUsingDefaultEmptyZero()
	{
		return AddUsingDefault(FVector()).Equals(FVector::OneVector);
	}

	// Observe that mutating the returned sum leaves the caller's argument alone.
	UFUNCTION()
	bool AddUsingDefaultCopyIndependence()
	{
		FVector Arg1 = FVector(1, 2, 3);
		FVector Result = AddUsingDefault(Arg1);
		Result.X = 0.0;
		return Arg1.Equals(FVector(1, 2, 3));
	}
}
/** @end */

/**
 * @begin function-parameters-in-out
 * @summary A FVector passed by mutable reference and scaled in place. C++ executes the entrypoint and checks the value written back, so the name is part of the contract and is kept verbatim. The observers cover the empty argument.
 * @topic JIT
 */
namespace FVectorTest
{
	// Scale a vector in place through a mutable reference.
	UFUNCTION()
	void ScaleVector(FVector& v, float scale)
	{
		v = v * scale;
	}

	// Observe that the caller's vector is scaled in place.
	UFUNCTION()
	bool ScaleVectorNominal()
	{
		FVector Value = FVector(1, 2, 3);
		ScaleVector(Value, 2.0);
		return Value.Equals(FVector(2, 4, 6), 0.001);
	}

	// Observe that scaling an empty vector stays at the origin.
	UFUNCTION()
	bool ScaleVectorDefaultEmpty()
	{
		FVector Empty = FVector();
		ScaleVector(Empty, 2.0);
		return Empty.Equals(FVector::ZeroVector, 0.001);
	}

	// Observe that scaling one vector leaves a separate copy untouched.
	UFUNCTION()
	bool ScaleVectorCopyIndependence()
	{
		FVector Value = FVector(1, 2, 3);
		FVector Other = Value;
		ScaleVector(Value, 2.0);

		if (!Value.Equals(FVector(2, 4, 6), 0.001))
		{
			return false;
		}
		return Other.Equals(FVector(1, 2, 3), 0.001);
	}
}
/** @end */

/**
 * @begin function-parameters-out
 * @summary FVectors written through out parameters, where the callee fills in the caller's variable. C++ executes each entrypoint and checks the values written, so those names are part of the contract and are kept verbatim. The.
 * @topic JIT
 */
namespace FVectorTest
{
	// Write a fixed vector into an out parameter.
	UFUNCTION()
	void WriteVector(FVector& v)
	{
		v = FVector(10, 20, 30);
	}

	// Write two named directions into two out parameters.
	UFUNCTION()
	void WriteMultipleVectors(FVector& a, FVector& b)
	{
		a = FVector::ForwardVector;
		b = FVector::UpVector;
	}

	// Observe that the single out parameter receives the written value.
	UFUNCTION()
	bool WriteVectorNominal()
	{
		FVector OutValue;
		WriteVector(OutValue);
		return OutValue.Equals(FVector(10, 20, 30));
	}

	// Observe that both out parameters receive their own direction.
	UFUNCTION()
	bool WriteMultipleVectorsNominal()
	{
		FVector OutA;
		FVector OutB;
		WriteMultipleVectors(OutA, OutB);

		if (!OutA.Equals(FVector::ForwardVector))
		{
			return false;
		}
		return OutB.Equals(FVector::UpVector);
	}

	// Observe that an out parameter starts empty before it is written.
	UFUNCTION()
	bool WriteVectorDefaultEmpty()
	{
		FVector Empty;
		return Empty.Equals(FVector::ZeroVector);
	}

	// Observe that mutating one out value leaves the other untouched.
	UFUNCTION()
	bool WriteMultipleVectorsCopyIndependence()
	{
		FVector OutA;
		FVector OutB;
		WriteMultipleVectors(OutA, OutB);
		OutA.X = 0.0;
		return OutB.Equals(FVector::UpVector);
	}
}
/** @end */

/**
 * @begin function-parameters-value
 * @summary FVectors passed by value, where the callee receives its own copy. C++ executes each entrypoint and checks the value it produces, so those names are part of the contract and are kept verbatim. The observers cover the.
 * @topic JIT
 */
namespace FVectorTest
{
	// Double every component of a vector passed by value.
	UFUNCTION()
	FVector AcceptVector(FVector v)
	{
		return v * 2.0;
	}

	// Measure the distance between two vectors passed by value.
	UFUNCTION()
	float AcceptTwoVectors(FVector a, FVector b)
	{
		return a.Distance(b);
	}

	// Observe that the doubling matches the expected value.
	UFUNCTION()
	bool AcceptVectorNominal()
	{
		return AcceptVector(FVector(1, 2, 3)).Equals(FVector(2, 4, 6));
	}

	// Observe that the distance matches the expected value.
	UFUNCTION()
	bool AcceptTwoVectorsNominal()
	{
		return FMath::IsNearlyEqual(AcceptTwoVectors(FVector(0, 0, 0), FVector(3, 4, 0)), 5.0, 0.001);
	}

	// Observe that doubling an empty vector stays at the origin.
	UFUNCTION()
	bool AcceptVectorDefaultEmpty()
	{
		return AcceptVector(FVector()).Equals(FVector::ZeroVector);
	}

	// Observe that mutating the returned vector leaves the caller's argument alone.
	UFUNCTION()
	bool AcceptVectorCopyIndependence()
	{
		FVector Input = FVector(1, 2, 3);
		FVector Result = AcceptVector(Input);
		Result.X = 0.0;
		return Input.Equals(FVector(1, 2, 3));
	}
}
/** @end */

/**
 * @begin function-return-values
 * @summary Vectors returned from functions: a constant, a literal and a computed sum. C++ executes each entrypoint and compares the result with the native equivalent, so those names are part of the contract and are kept verbatim.
 * @topic JIT
 */
namespace FVectorTest
{
	// Return a vector constant.
	UFUNCTION()
	FVector ReturnForwardVector()
	{
		return FVector::ForwardVector;
	}

	// Return a literal vector.
	UFUNCTION()
	FVector ReturnCustomVector()
	{
		return FVector(5, 10, 15);
	}

	// Return a vector computed from two others.
	UFUNCTION()
	FVector ReturnComputedVector()
	{
		FVector a = FVector(1, 2, 3);
		FVector b = FVector(4, 5, 6);
		return a + b;
	}

	// Observe that the constant return matches the forward vector.
	UFUNCTION()
	bool ReturnForwardVectorNominal()
	{
		return ReturnForwardVector().Equals(FVector::ForwardVector);
	}

	// Observe that the literal return matches the expected value.
	UFUNCTION()
	bool ReturnCustomVectorNominal()
	{
		return ReturnCustomVector().Equals(FVector(5, 10, 15));
	}

	// Observe that the computed return matches the expected value.
	UFUNCTION()
	bool ReturnComputedVectorNominal()
	{
		return ReturnComputedVector().Equals(FVector(5, 7, 9));
	}

	// Observe that an empty vector equals the zero vector.
	UFUNCTION()
	bool ReturnCustomVectorDefaultEmpty()
	{
		FVector Empty = FVector();
		return Empty.Equals(FVector::ZeroVector);
	}

	// Observe that mutating a copy leaves the returned vector untouched.
	UFUNCTION()
	bool ReturnCustomVectorCopyIndependence()
	{
		FVector Original = ReturnCustomVector();
		FVector Copy = Original;
		Copy.X = 0.0;

		if (!Original.Equals(FVector(5, 10, 15)))
		{
			return false;
		}
		return Copy.X == 0.0;
	}
}
/** @end */
