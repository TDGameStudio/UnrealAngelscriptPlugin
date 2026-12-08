/**
 * @version v1
 * @summary FVector host API observes merged from Bindings leftovers.
 * @topic Unreal
 * @topic FVector
 */
/**
 * @begin vector
 * @summary FVector(X,Y,Z), default, uniform, copy, FVector3f: default is zero.
 * @topic Unreal
 */
/**
 * @function ObserveVectorNominal
 * @summary FVector(X,Y,Z), default, uniform, copy, FVector3f: default is zero.
 * @covers FVector.vector
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveVectorNominal()
{
	FVector Explicit(1, 2, 3);
	FVector Zero;
	FVector Uniform(7);
	FVector Copied(Explicit);
	FVector FromFloat(FVector3f(4, 5, 6));
	return Explicit.Z == 3.0 &&
		Zero.IsZero() &&
		Uniform.Y == 7.0 &&
		Copied.X == 1.0 &&
		FromFloat.X == 4.0 &&
		FromFloat.Z == 6.0;
}
/** @end */
/**
 * @begin all-components-equal
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveAllComponentsEqualNominal
 * @summary Results are new values.
 * @covers FVector.all-components-equal
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAllComponentsEqualNominal()
{
	return FVector(1, 1, 1).AllComponentsEqual() && !FVector(1, 2, 1).AllComponentsEqual();
}
/** @end */
/**
 * @begin orthogonal
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveOrthogonalNominal
 * @summary Results are new values.
 * @covers FVector.orthogonal
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveOrthogonalNominal()
{
	return FVector::ForwardVector.Orthogonal(FVector::RightVector) &&
		!FVector::ForwardVector.Orthogonal(FVector::ForwardVector);
}
/** @end */
/**
 * @begin component-clamp
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveComponentClampNominal
 * @summary Results are new values.
 * @covers FVector.component-clamp
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveComponentClampNominal()
{
	FVector Clamped = FVector(2, 0, -1).ComponentClamp(FVector(0, 0, 0), FVector(1, 1, 1));
	return Clamped.Equals(FVector(1, 0, 0));
}
/** @end */
/**
 * @begin size-squared-2-d
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @topic Unreal
 */
/**
 * @function ObserveSizeSquared2DNominal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @covers FVector.size-squared-2-d
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveSizeSquared2DNominal()
{
	return FVector(3, 4, 12).SizeSquared2D() == 25.0 && FVector(0, 0, 9).SizeSquared2D() == 0.0;
}
/** @end */
/**
 * @begin bound-to-cube
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @topic Unreal
 */
/**
 * @function ObserveBoundToCubeNominal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @covers FVector.bound-to-cube
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveBoundToCubeNominal()
{
	FVector Cubed = FVector(10, 0, -20).BoundToCube(5.0);
	return Cubed.Equals(FVector(5, 0, -5));
}
/** @end */
/**
 * @begin mirror-by-vector
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @topic Unreal
 */
/**
 * @function ObserveMirrorByVectorNominal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @covers FVector.mirror-by-vector
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveMirrorByVectorNominal()
{
	FVector Mirrored = FVector(1, 1, 0).MirrorByVector(FVector(1, 0, 0));
	return Mirrored.Equals(FVector(-1, 1, 0));
}
/** @end */
/**
 * @begin cosine-angle-2-d
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObserveCosineAngle2DNominal
 * @summary returns a new vector.
 * @covers FVector.cosine-angle-2-d
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCosineAngle2DNominal()
{
	float64 Aligned = FVector(1, 0, 5).CosineAngle2D(FVector(1, 0, 9));
	float64 Perp = FVector(1, 0, 0).CosineAngle2D(FVector(0, 1, 0));
	return Aligned == 1.0 && Perp == 0.0;
}
/** @end */
/**
 * @begin unwind-euler
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObserveUnwindEulerNominal
 * @summary returns a new vector.
 * @covers FVector.unwind-euler
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveUnwindEulerNominal()
{
	FVector Euler(370, 0, -190);
	Euler.UnwindEuler();
	return Euler.Equals(FVector(10, 0, 170));
}
/** @end */
/**
 * @begin points-are-near
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObservePointsAreNearNominal
 * @summary returns a new vector.
 * @covers FVector.points-are-near
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObservePointsAreNearNominal()
{
	return FVector(0, 0, 0).PointsAreNear(FVector(1, 1, 1), 2.0) &&
		!FVector(0, 0, 0).PointsAreNear(FVector(3, 0, 0), 2.0);
}
/** @end */
/**
 * @begin dist-squared-xy
 * @summary new FRotator.
 * @topic Unreal
 */
/**
 * @function ObserveDistSquaredXYNominal
 * @summary new FRotator.
 * @covers FVector.dist-squared-xy
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// InitFromString

bool ObserveDistSquaredXYNominal()
{
	return FVector(0, 0, 0).DistSquaredXY(FVector(3, 4, 12)) == 25.0;
}
/** @end */
/**
 * @begin init-from-string
 * @summary new FRotator.
 * @topic Unreal
 */
/**
 * @function ObserveInitFromStringNominal
 * @summary new FRotator.
 * @covers FVector.init-from-string
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// InitFromString

bool ObserveInitFromStringNominal()
{
	FVector Parsed;
	bool bValid = Parsed.InitFromString("X=1 Y=2 Z=3");
	FVector EmptyTarget(9, 9, 9);
	bool bEmpty = EmptyTarget.InitFromString("");
	return bValid && Parsed.Equals(FVector(1, 2, 3)) && !bEmpty;
}
/** @end */
/**
 * @begin to-orientation-rotator
 * @summary return new rotator/quat values.
 * @topic Unreal
 */
/**
 * @function ObserveToOrientationRotatorNominal
 * @summary return new rotator/quat values.
 * @covers FVector.to-orientation-rotator
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveToOrientationRotatorNominal()
{
	FRotator Forward = FVector::ForwardVector.ToOrientationRotator();
	FRotator Up = FVector::UpVector.ToOrientationRotator();
	return Forward.Pitch == 0.0 && Forward.Yaw == 0.0 && Up.Pitch == 90.0;
}
/** @end */
/**
 * @begin FVector-Operators_01-vector-other-per-component
 * @summary Vector / Other is per-component: (2,4,6)/(2,2,3) is (1,2,2).
 * @topic Unreal
 */
/**
 * @function ObserveSurface015Nominal
 * @summary Vector / Other is per-component: (2,4,6)/(2,2,3) is (1,2,2).
 * @covers FVector.vector-other-per-component
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface015Nominal()
{
	FVector Vector(2, 4, 6);
	FVector Quotient = Vector / FVector(2, 2, 3);
	return Quotient.X == 1.0 && Quotient.Y == 2.0 && Quotient.Z == 2.0;
}
/** @end */
/**
 * @begin index
 * @summary Vector[Index]: [0] is X, [2] is Z, write [1] mutates Y.
 * @topic Unreal
 */
/**
 * @function ObserveIndexNominal
 * @summary Vector[Index]: [0] is X, [2] is Z, write [1] mutates Y.
 * @covers FVector.index
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIndexNominal()
{
	FVector Vector(2, 4, 6);
	const FVector ConstVector(2, 4, 6);
	float64 X = Vector[0];
	float64 Z = Vector[2];
	Vector[1] = 9.0;
	float64 ConstZ = ConstVector[2];
	return X == 2.0 && Z == 6.0 && Vector.Y == 9.0 && ConstZ == 6.0 && ConstVector.Y == 4.0;
}
/** @end */
/**
 * @begin get-abs-max
 * @summary not mutate the receiver.
 * @topic Unreal
 */
/**
 * @function ObserveGetAbsMaxNominal
 * @summary not mutate the receiver.
 * @covers FVector.get-abs-max
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveGetAbsMaxNominal()
{
	return FVector(2, -8, 4).GetAbsMax() == 8.0 && FVector(0, 0, 0).GetAbsMax() == 0.0;
}
/** @end */
/**
 * @begin get-abs
 * @summary not mutate the receiver.
 * @topic Unreal
 */
/**
 * @function ObserveGetAbsNominal
 * @summary not mutate the receiver.
 * @covers FVector.get-abs
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveGetAbsNominal()
{
	FVector Abs = FVector(-1, 2, -3).GetAbs();
	return Abs.X == 1.0 && Abs.Y == 2.0 && Abs.Z == 3.0;
}
/** @end */
/**
 * @begin is-normalized
 * @summary not mutate the receiver.
 * @topic Unreal
 */
/**
 * @function ObserveIsNormalizedNominal
 * @summary not mutate the receiver.
 * @covers FVector.is-normalized
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveIsNormalizedNominal()
{
	return FVector(1, 0, 0).IsNormalized() && !FVector(2, 0, 0).IsNormalized() && !FVector(0, 0, 0).IsNormalized();
}
/** @end */
/**
 * @begin get-clamped-to-max-size
 * @summary writebacks.
 * @topic Unreal
 */
/**
 * @function ObserveGetClampedToMaxSizeNominal
 * @summary writebacks.
 * @covers FVector.get-clamped-to-max-size
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations: Unsafe

bool ObserveGetClampedToMaxSizeNominal()
{
	FVector Long = FVector(10, 0, 0).GetClampedToMaxSize(5.0);
	FVector Short = FVector(1, 0, 0).GetClampedToMaxSize(5.0);
	return Long.Equals(FVector(5, 0, 0)) && Short.Equals(FVector(1, 0, 0));
}
/** @end */
/**
 * @begin get-safe-normal
 * @summary writebacks.
 * @topic Unreal
 */
/**
 * @function ObserveGetSafeNormalNominal
 * @summary writebacks.
 * @covers FVector.get-safe-normal
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations: Unsafe

bool ObserveGetSafeNormalNominal()
{
	FVector Unit = FVector(0, 0, 2).GetSafeNormal();
	FVector ZeroDefault = FVector::ZeroVector.GetSafeNormal();
	FVector ZeroFallback = FVector::ZeroVector.GetSafeNormal(SMALL_NUMBER, FVector::OneVector);
	return Unit.Equals(FVector(0, 0, 1)) && ZeroDefault.IsZero() && ZeroFallback == FVector::OneVector;
}
/** @end */
/**
 * @begin contains-na-n
 * @summary writebacks.
 * @topic Unreal
 */
/**
 * @function ObserveContainsNaNNominal
 * @summary writebacks.
 * @covers FVector.contains-na-n
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations: Unsafe

bool ObserveContainsNaNNominal()
{
	FVector MaybeNonFinite = FVector::ZeroVector.GetUnsafeNormal();
	return !FVector(1, 2, 3).ContainsNaN() && MaybeNonFinite.ContainsNaN();
}
/** @end */
/**
 * @begin function-parameters-in
 * @summary A FVector passed by read-only reference, where the callee reads through the caller's value without taking a copy. C++ executes the entrypoint and checks the value it produces, so the name is part of the contract and is.
 * @topic Unreal
 */
namespace FVectorTest
{
	/**
	 * Measure the length of a vector passed by read-only reference.
	 *
	 * @Kind Observe
	 * @Covers FVector.FunctionParametersIn
	 * @Inputs a vector
	 * @Return the length of the vector
	 * @Param v the vector to measure
	 */
	UFUNCTION()
	float AcceptVectorIn(const FVector& v)
	{
		return v.Size();
	}

	/**
	 * Observe that the measured length matches the expected value.
	 *
	 * @Kind Observe
	 * @Covers FVector.FunctionParametersIn
	 * @Inputs none
	 * @Return true when the length is 5
	 */
	UFUNCTION()
	bool AcceptVectorInNominal()
	{
		FVector Input = FVector(3, 4, 0);
		return FMath::IsNearlyEqual(AcceptVectorIn(Input), 5.0, 0.001);
	}

	/**
	 * Observe that an empty argument measures zero.
	 *
	 * @Kind Observe
	 * @Covers FVector.FunctionParametersIn
	 * @Inputs a default-constructed vector
	 * @Return true when the length is 0
	 * @Boundary default value
	 */
	UFUNCTION()
	bool AcceptVectorInDefaultEmpty()
	{
		FVector Empty = FVector();
		return FMath::IsNearlyEqual(AcceptVectorIn(Empty), 0.0, 0.001);
	}

	/**
	 * Observe that reading through the reference leaves the caller's vector alone.
	 *
	 * @Kind Observe
	 * @Covers FVector.FunctionParametersIn
	 * @Inputs a vector read through the reference
	 * @Return true when the argument still reads FVector(3, 4, 0) and the size is 5
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool AcceptVectorInCopyIndependence()
	{
		FVector Input = FVector(3, 4, 0);
		float Size = AcceptVectorIn(Input);

		if (!Input.Equals(FVector(3, 4, 0)))
		{
			return false;
		}
		return FMath::IsNearlyEqual(Size, 5.0, 0.001);
	}
}
/** @end */
/**
 * @begin expected-observations
 * @summary Observe FVector expected observations behavior.
 * @topic Unreal
 */
/**
 * @function ObserveSurface002Nominal
 * @summary Observe FVector expected observations behavior.
 * @covers FVector.expected-observations
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:
// Default is (0,0,0). Uniform 7 fills all axes. Copy
// preserves (1,2,3). FVector3f conversion keeps 4/5/6. Fields match. Negation
// flips signs. Net-quantize properties are observed as FVector values.
// Boundary/ownership: Constructors copy values. FVector_NetQuantize* reflected
// properties route to FVector rather than a distinct script type.
// FVector_NetQuantize publishes as FVector: (1,2,3) stores XYZ. Value copy, no fixture.
bool ObserveSurface002Nominal()
{
	FVector Quantized(1, 2, 3);
	return Quantized.X == 1.0 && Quantized.Y == 2.0 && Quantized.Z == 3.0;
}
/** @end */
/**
 * @begin surface-008
 * @summary FVector.
 * @topic Unreal
 */
/**
 * @function ObserveSurface008Nominal
 * @summary FVector.
 * @covers FVector.surface-008
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:
// X of (1,2,3) is 1. Field read, no mutation.
bool ObserveSurface008Nominal()
{
	return FVector(1, 2, 3).X == 1.0;
}
/** @end */
/**
 * @begin surface-009
 * @summary FVector.
 * @topic Unreal
 */
/**
 * @function ObserveSurface009Nominal
 * @summary FVector.
 * @covers FVector.surface-009
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:
// Y of (1,2,3) is 2. Field read, no mutation.
bool ObserveSurface009Nominal()
{
	return FVector(1, 2, 3).Y == 2.0;
}
/** @end */
/**
 * @begin surface-010
 * @summary FVector.
 * @topic Unreal
 */
/**
 * @function ObserveSurface010Nominal
 * @summary FVector.
 * @covers FVector.surface-010
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:
// Z of (1,2,3) is 3. Field read, no mutation.
bool ObserveSurface010Nominal()
{
	return FVector(1, 2, 3).Z == 3.0;
}
/** @end */
/**
 * @begin surface-018
 * @summary Verify FVector surface 018 behavior.
 * @topic Unreal
 */
/**
 * @function ObserveSurface018Nominal
 * @summary Unary
 * @covers FVector.surface-018
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:
// minus of (1,2,3) is (-1,-2,-3). Returns a new vector.
bool ObserveSurface018Nominal()
{
	FVector Negated = -FVector(1, 2, 3);
	return Negated.X == -1.0 && Negated.Y == -2.0 && Negated.Z == -3.0;
}
/** @end */
/**
 * @begin cross-product
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveCrossProductNominal
 * @summary Results are new values.
 * @covers FVector.cross-product
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCrossProductNominal()
{
	FVector Cross = FVector(1, 0, 0).CrossProduct(FVector(0, 1, 0));
	return Cross.Equals(FVector(0, 0, 1));
}
/** @end */
/**
 * @begin dot-product
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveDotProductNominal
 * @summary Results are new values.
 * @covers FVector.dot-product
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveDotProductNominal()
{
	float64 Orthogonal = FVector(1, 0, 0).DotProduct(FVector(0, 1, 0));
	float64 Aligned = FVector(1, 0, 0).DotProduct(FVector(1, 0, 0));
	return Orthogonal == 0.0 && Aligned == 1.0;
}
/** @end */
/**
 * @begin parallel
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveParallelNominal
 * @summary Results are new values.
 * @covers FVector.parallel
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveParallelNominal()
{
	return FVector::ForwardVector.Parallel(FVector::ForwardVector) &&
		FVector::ForwardVector.Parallel(FVector::BackwardVector) &&
		!FVector::ForwardVector.Parallel(FVector::RightVector);
}
/** @end */
/**
 * @begin coincident
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveCoincidentNominal
 * @summary Results are new values.
 * @covers FVector.coincident
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCoincidentNominal()
{
	return FVector::ForwardVector.Coincident(FVector::ForwardVector) &&
		!FVector::ForwardVector.Coincident(FVector::BackwardVector);
}
/** @end */
/**
 * @begin component-min
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveComponentMinNominal
 * @summary Results are new values.
 * @covers FVector.component-min
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveComponentMinNominal()
{
	FVector Min = FVector(2, 0, -1).ComponentMin(FVector(1, 1, 1));
	return Min.Equals(FVector(1, 0, -1));
}
/** @end */
/**
 * @begin component-max
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveComponentMaxNominal
 * @summary Results are new values.
 * @covers FVector.component-max
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveComponentMaxNominal()
{
	FVector Max = FVector(2, 0, -1).ComponentMax(FVector(1, 1, 1));
	return Max.Equals(FVector(2, 1, 1));
}
/** @end */
/**
 * @begin size
 * @summary Results are new values.
 * @topic Unreal
 */
/**
 * @function ObserveSizeNominal
 * @summary Results are new values.
 * @covers FVector.size
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSizeNominal()
{
	return FVector(3, 4, 0).Size() == 5.0 && FVector(0, 0, 0).Size() == 0.0;
}
/** @end */
/**
 * @begin size-squared
 * @summary Observe FVector size squared behavior.
 * @topic Unreal
 */
/**
 * @function ObserveSizeSquaredNominal
 * @summary Observe FVector size squared behavior.
 * @covers FVector.size-squared
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:
// SizeSquared of (3,4,12) is 169. Size2D of (3,4,12)
// is 5. Normalize of (3,0,0) yields unit X and true; zero stays zero and
// false. Projection of (2,4,2) is (1,2,1). GridSnap rounds to integers.
// Cube/box clamp components. Reciprocal of 2 is 0.5; zero uses BIG_NUMBER.
// Mirror of (1,1,0) across X is (-1,1,0).
// Boundary/ownership: Normalize mutates. Other helpers return copies.
// Reciprocal of zero is BIG_NUMBER, not an exception.
bool ObserveSizeSquaredNominal()
{
	return FVector(3, 4, 12).SizeSquared() == 169.0 && FVector(0, 0, 0).SizeSquared() == 0.0;
}
/** @end */
/**
 * @begin size-2-d
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @topic Unreal
 */
/**
 * @function ObserveSize2DNominal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @covers FVector.size-2-d
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveSize2DNominal()
{
	return FVector(3, 4, 12).Size2D() == 5.0 && FVector(0, 0, 9).Size2D() == 0.0;
}
/** @end */
/**
 * @begin normalize
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @topic Unreal
 */
/**
 * @function ObserveNormalizeNominal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @covers FVector.normalize
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveNormalizeNominal()
{
	FVector Vector(3, 0, 0);
	bool bNormalized = Vector.Normalize();
	FVector Zero;
	bool bZeroFailed = Zero.Normalize();
	return bNormalized && Vector.Equals(FVector(1, 0, 0)) && !bZeroFailed && Zero.IsZero();
}
/** @end */
/**
 * @begin projection
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @topic Unreal
 */
/**
 * @function ObserveProjectionNominal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @covers FVector.projection
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveProjectionNominal()
{
	FVector Projected = FVector(2, 4, 2).Projection();
	return Projected.Equals(FVector(1, 2, 1));
}
/** @end */
/**
 * @begin grid-snap
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @topic Unreal
 */
/**
 * @function ObserveGridSnapNominal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @covers FVector.grid-snap
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveGridSnapNominal()
{
	FVector Snapped = FVector(1.2, 2.7, -1.4).GridSnap(1.0);
	return Snapped.Equals(FVector(1, 3, -1));
}
/** @end */
/**
 * @begin bound-to-box
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @topic Unreal
 */
/**
 * @function ObserveBoundToBoxNominal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @covers FVector.bound-to-box
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveBoundToBoxNominal()
{
	FVector Boxed = FVector(2, -1, 0.5).BoundToBox(FVector(0, 0, 0), FVector(1, 1, 1));
	return Boxed.Equals(FVector(1, 0, 0.5));
}
/** @end */
/**
 * @begin reciprocal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @topic Unreal
 */
/**
 * @function ObserveReciprocalNominal
 * @summary Reciprocal of zero is BIG_NUMBER, not an exception.
 * @covers FVector.reciprocal
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveReciprocalNominal()
{
	FVector Reciprocal = FVector(2, 4, 0).Reciprocal();
	return Reciprocal.X == 0.5 && Reciprocal.Y == 0.25 && Reciprocal.Z == BIG_NUMBER;
}
/** @end */
/**
 * @begin vector-plane-project
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObserveVectorPlaneProjectNominal
 * @summary returns a new vector.
 * @covers FVector.vector-plane-project
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveVectorPlaneProjectNominal()
{
	FVector Projected = FVector(1, 2, 3).VectorPlaneProject(FVector(0, 0, 1));
	return Projected.Equals(FVector(1, 2, 0));
}
/** @end */
/**
 * @begin rotate-angle-axis
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObserveRotateAngleAxisNominal
 * @summary returns a new vector.
 * @covers FVector.rotate-angle-axis
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveRotateAngleAxisNominal()
{
	FVector Rotated = FVector(1, 0, 0).RotateAngleAxis(90.0, FVector(0, 0, 1));
	return Rotated.Equals(FVector(0, 1, 0));
}
/** @end */
/**
 * @begin project-on-to
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObserveProjectOnToNominal
 * @summary returns a new vector.
 * @covers FVector.project-on-to
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveProjectOnToNominal()
{
	FVector Projected = FVector(2, 2, 0).ProjectOnTo(FVector(1, 0, 0));
	return Projected.Equals(FVector(2, 0, 0));
}
/** @end */
/**
 * @begin project-on-to-normal
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObserveProjectOnToNormalNominal
 * @summary returns a new vector.
 * @covers FVector.project-on-to-normal
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveProjectOnToNormalNominal()
{
	FVector Projected = FVector(2, 2, 0).ProjectOnToNormal(FVector(0, 1, 0));
	return Projected.Equals(FVector(0, 2, 0));
}
/** @end */
/**
 * @begin heading-angle
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObserveHeadingAngleNominal
 * @summary returns a new vector.
 * @covers FVector.heading-angle
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveHeadingAngleNominal()
{
	return FVector::ForwardVector.HeadingAngle() == 0.0 && FVector::RightVector.HeadingAngle() == HALF_PI;
}
/** @end */
/**
 * @begin points-are-same
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObservePointsAreSameNominal
 * @summary returns a new vector.
 * @covers FVector.points-are-same
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObservePointsAreSameNominal()
{
	return FVector(1, 2, 3).PointsAreSame(FVector(1, 2, 3)) && !FVector(1, 2, 3).PointsAreSame(FVector(10, 0, 0));
}
/** @end */
/**
 * @begin distance
 * @summary returns a new vector.
 * @topic Unreal
 */
/**
 * @function ObserveDistanceNominal
 * @summary returns a new vector.
 * @covers FVector.distance
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveDistanceNominal()
{
	return FVector(0, 0, 0).Distance(FVector(3, 4, 12)) == 13.0 && FVector(1, 2, 3).Distance(FVector(1, 2, 3)) == 0.0;
}
/** @end */
/**
 * @begin dist-squared
 * @summary InitFromString
 * @topic Unreal
 */
/**
 * @function ObserveDistSquaredNominal
 * @summary InitFromString
 * @covers FVector.dist-squared
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// InitFromString
// true parses (1,2,3); empty returns false.
// Boundary/ownership: DistXY aliases Dist2D. DistSquared2D aliases
// DistSquaredXY. InitFromString mutates the receiver. Rotation returns a
// new FRotator.
bool ObserveDistSquaredNominal()
{
	return FVector(0, 0, 0).DistSquared(FVector(3, 4, 12)) == 169.0 && FVector(1, 1, 1).DistSquared(FVector(1, 1, 1)) == 0.0;
}
/** @end */
/**
 * @begin dist-2-d
 * @summary new FRotator.
 * @topic Unreal
 */
/**
 * @function ObserveDist2DNominal
 * @summary new FRotator.
 * @covers FVector.dist-2-d
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// InitFromString

bool ObserveDist2DNominal()
{
	return FVector(0, 0, 0).Dist2D(FVector(3, 4, 12)) == 5.0 && FVector(0, 0, 9).Dist2D(FVector(0, 0, 1)) == 0.0;
}
/** @end */
/**
 * @begin dist-xy
 * @summary new FRotator.
 * @topic Unreal
 */
/**
 * @function ObserveDistXYNominal
 * @summary new FRotator.
 * @covers FVector.dist-xy
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// InitFromString

bool ObserveDistXYNominal()
{
	return FVector(0, 0, 0).DistXY(FVector(3, 4, 12)) == 5.0;
}
/** @end */
/**
 * @begin dist-squared-2-d
 * @summary new FRotator.
 * @topic Unreal
 */
/**
 * @function ObserveDistSquared2DNominal
 * @summary new FRotator.
 * @covers FVector.dist-squared-2-d
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// InitFromString

bool ObserveDistSquared2DNominal()
{
	return FVector(0, 0, 0).DistSquared2D(FVector(3, 4, 12)) == 25.0;
}
/** @end */
/**
 * @begin rotation
 * @summary new FRotator.
 * @topic Unreal
 */
/**
 * @function ObserveRotationNominal
 * @summary new FRotator.
 * @covers FVector.rotation
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// InitFromString

bool ObserveRotationNominal()
{
	FRotator Forward = FVector::ForwardVector.Rotation();
	FRotator Up = FVector::UpVector.Rotation();
	return Forward.Pitch == 0.0 && Forward.Yaw == 0.0 && Up.Pitch == 90.0;
}
/** @end */
/**
 * @begin struct-fvector
 * @summary struct FVector.
 * @topic Unreal
 */
/**
 * @function ObserveSurface001Nominal
 * @summary struct FVector.
 * @covers FVector.struct-fvector
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Value is (0,0,0). Declaration, no fixture.
bool ObserveSurface001Nominal()
{
	FVector Value;
	return Value.X == 0.0 && Value.Y == 0.0 && Value.Z == 0.0;
}
/** @end */
/**
 * @begin assignment
 * @summary Vector = Other copies XYZ.
 * @topic Unreal
 */
/**
 * @function ObserveAssignmentNominal
 * @summary Vector = Other copies XYZ.
 * @covers FVector.assignment
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAssignmentNominal()
{
	FVector Vector(2, 4, 6);
	FVector Other(1, 1, 1);
	Vector = Other;
	Vector.X = 9.0;
	return Vector.X == 9.0 && Other.X == 1.0 && Other.Z == 1.0;
}
/** @end */
/**
 * @begin multiply-assign
 * @summary Vector *= Scale then *= Other: (2,4,6)
 * @topic Unreal
 */
/**
 * @function ObserveMultiplyAssignNominal
 * @summary Vector *= Scale then *= Other: (2,4,6)
 * @covers FVector.multiply-assign
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// 2 is (4,8,12); *0.5 restores (2,4,6). Mutates receiver.
bool ObserveMultiplyAssignNominal()
{
	FVector Vector(2, 4, 6);
	Vector *= 2.0;
	bool bScale = Vector.X == 4.0 && Vector.Y == 8.0 && Vector.Z == 12.0;
	Vector *= FVector(0.5, 0.5, 0.5);
	return bScale && Vector.X == 2.0 && Vector.Z == 6.0;
}
/** @end */
/**
 * @begin divide-assign
 * @summary Observe FVector divide assign behavior.
 * @topic Unreal
 */
/**
 * @function ObserveDivideAssignNominal
 * @summary Observe FVector divide assign behavior.
 * @covers FVector.divide-assign
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// 2 is (1,2,3); /(1,2,3) is (1,1,1). Mutates receiver.
bool ObserveDivideAssignNominal()
{
	FVector Vector(2, 4, 6);
	Vector /= 2.0;
	bool bScale = Vector.X == 1.0 && Vector.Y == 2.0 && Vector.Z == 3.0;
	Vector /= FVector(1, 2, 3);
	return bScale && Vector.X == 1.0 && Vector.Y == 1.0 && Vector.Z == 1.0;
}
/** @end */
/**
 * @begin add-assign
 * @summary Vector += Other: (2,4,6)+(1,1,1) is (3,5,7).
 * @topic Unreal
 */
/**
 * @function ObserveAddAssignNominal
 * @summary Vector += Other: (2,4,6)+(1,1,1) is (3,5,7).
 * @covers FVector.add-assign
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAddAssignNominal()
{
	FVector Vector(2, 4, 6);
	FVector Other(1, 1, 1);
	Vector += Other;
	return Vector.X == 3.0 && Vector.Z == 7.0 && Other.X == 1.0;
}
/** @end */
/**
 * @begin subtract-assign
 * @summary Vector -= Other then Text += Vector: (2,4,6)-(1,1,1) is (1,3,5).
 * @topic Unreal
 */
/**
 * @function ObserveSubtractAssignNominal
 * @summary Vector -= Other then Text += Vector: (2,4,6)-(1,1,1) is (1,3,5).
 * @covers FVector.subtract-assign
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSubtractAssignNominal()
{
	FVector Vector(2, 4, 6);
	Vector -= FVector(1, 1, 1);
	FString Text = "v:";
	Text += Vector;
	return Vector.X == 1.0 && Vector.Z == 5.0 && Text.Len() > 2;
}
/** @end */
/**
 * @begin to-direction-and-length
 * @summary Observe FVector to direction and length behavior.
 * @topic Unreal
 */
/**
 * @function ObserveToDirectionAndLengthNominal
 * @summary Observe FVector to direction and length behavior.
 * @covers FVector.to-direction-and-length
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:
// Direction of (3,4,0) is (0.6,0.8,0) for both
// overloads. Zero writes zero direction and length 0. Forward orientation
// rotator is identity. Up rotator pitch is 90. Forward quat W is 1. ToString
// is non-empty.
// Boundary/ownership: OutDir/OutLength are writebacks. Orientation helpers
// return new rotator/quat values. ToString returns a new FString.
bool ObserveToDirectionAndLengthNominal()
{
	FVector Dir;
	float64 Length64 = -1.0;
	FVector(3, 4, 0).ToDirectionAndLength(Dir, Length64);
	FVector Dir32;
	float32 Length32 = -1.0f;
	FVector(3, 4, 0).ToDirectionAndLength(Dir32, Length32);
	FVector ZeroDir = FVector::OneVector;
	float64 ZeroLength = -1.0;
	FVector::ZeroVector.ToDirectionAndLength(ZeroDir, ZeroLength);
	return Dir.Equals(FVector(0.6, 0.8, 0)) &&
		Length64 == 5.0 &&
		Dir32.Equals(FVector(0.6, 0.8, 0)) &&
		Length32 == 5.0f &&
		ZeroDir.IsZero() &&
		ZeroLength == 0.0;
}
/** @end */
/**
 * @begin to-orientation-quat
 * @summary return new rotator/quat values.
 * @topic Unreal
 */
/**
 * @function ObserveToOrientationQuatNominal
 * @summary return new rotator/quat values.
 * @covers FVector.to-orientation-quat
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveToOrientationQuatNominal()
{
	FQuat Forward = FVector::ForwardVector.ToOrientationQuat();
	FQuat Up = FVector::UpVector.ToOrientationQuat();
	return Forward.W == 1.0 && Forward.X == 0.0 && Up.W != 0.0;
}
/** @end */
/**
 * @begin to-string
 * @summary return new rotator/quat values.
 * @topic Unreal
 */
/**
 * @function ObserveToStringNominal
 * @summary return new rotator/quat values.
 * @covers FVector.to-string
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveToStringNominal()
{
	FVector Vector(1, 2, 3);
	FString Text = Vector.ToString();
	FString ZeroText = FVector::ZeroVector.ToString();
	return Text.Len() > 0 && ZeroText.Len() > 0 && Vector.X == 1.0;
}
/** @end */
/**
 * @begin add-bounded
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveAddBoundedNominal
 * @summary Observe the container API.
 * @covers FVector.add-bounded
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Seeded (0,0,0) plus (100,0,0) with Radius 10, default-radius add of
// (1,0,0), text "v:", vector (1,2,3), repeated append, Empty cleanup.
// Expected observations: Radius 10 clamps X to 10. Default radius keeps 1.
// First append grows length, second grows further, Empty restores 0. Vector
// is unchanged by Append.
// Boundary/ownership: AddBounded mutates the receiver then clamps to a
// symmetric cube. Append copies formatted text.
bool ObserveAddBoundedNominal()
{
	FVector Vector;
	Vector.AddBounded(FVector(100, 0, 0), 10.0);
	FVector DefaultRadius;
	DefaultRadius.AddBounded(FVector(1, 0, 0));
	return Vector.Equals(FVector(10, 0, 0)) && DefaultRadius.Equals(FVector(1, 0, 0));
}
/** @end */
/**
 * @begin append
 * @summary symmetric cube.
 * @topic Unreal
 */
/**
 * @function ObserveAppendNominal
 * @summary symmetric cube.
 * @covers FVector.append
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveAppendNominal()
{
	FString Text = "v:";
	FVector Vector(1, 2, 3);
	int Before = Text.Len();
	Text.Append(Vector);
	int AfterFirst = Text.Len();
	Text.Append(Vector);
	int AfterSecond = Text.Len();
	Text.Empty();
	return AfterFirst > Before && AfterSecond > AfterFirst && Text.IsEmpty() && Vector.X == 1.0;
}
/** @end */
/**
 * @begin container-api
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveSurface088Nominal
 * @summary Observe the container API.
 * @covers FVector.container-api
 * @inputs FVector values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:
// FVector::OneVector is (1,1,1). Shared constant.
bool ObserveSurface088Nominal()
{
	return FVector::OneVector.X == 1.0 && FVector::OneVector.Y == 1.0 && FVector::OneVector.Z == 1.0;
}
/** @end */
