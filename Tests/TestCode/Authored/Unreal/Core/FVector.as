/**
 * @summary FVector host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, Vectors, GameTest, JIT
 */

/**
 * @begin vector
 * @summary FVector(X,Y,Z), default, uniform, copy, FVector3f: default is zero.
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
 */
bool ObserveAllComponentsEqualNominal()
{
	return FVector(1, 1, 1).AllComponentsEqual() && !FVector(1, 2, 1).AllComponentsEqual();
}
/** @end */

/**
 * @begin orthogonal
 * @summary Results are new values.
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
 */
namespace FVectorTest
{
	// Measure the length of a vector passed by read-only reference.
	UFUNCTION()
	float AcceptVectorIn(const FVector& v)
	{
		return v.Size();
	}

	// Observe that the measured length matches the expected value.
	UFUNCTION()
	bool AcceptVectorInNominal()
	{
		FVector Input = FVector(3, 4, 0);
		return FMath::IsNearlyEqual(AcceptVectorIn(Input), 5.0, 0.001);
	}

	// Observe that an empty argument measures zero.
	UFUNCTION()
	bool AcceptVectorInDefaultEmpty()
	{
		FVector Empty = FVector();
		return FMath::IsNearlyEqual(AcceptVectorIn(Empty), 0.0, 0.001);
	}

	// Observe that reading through the reference leaves the caller's vector alone.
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
 */
bool ObserveSizeNominal()
{
	return FVector(3, 4, 0).Size() == 5.0 && FVector(0, 0, 0).Size() == 0.0;
}
/** @end */

/**
 * @begin size-squared
 * @summary Observe FVector size squared behavior.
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
 * @topic Deferred
 */
bool ObserveHeadingAngleNominal()
{
	return FVector::ForwardVector.HeadingAngle() == 0.0 && FVector::RightVector.HeadingAngle() == HALF_PI;
}
/** @end */

/**
 * @begin points-are-same
 * @summary returns a new vector.
 */
bool ObservePointsAreSameNominal()
{
	return FVector(1, 2, 3).PointsAreSame(FVector(1, 2, 3)) && !FVector(1, 2, 3).PointsAreSame(FVector(10, 0, 0));
}
/** @end */

/**
 * @begin distance
 * @summary returns a new vector.
 */
bool ObserveDistanceNominal()
{
	return FVector(0, 0, 0).Distance(FVector(3, 4, 12)) == 13.0 && FVector(1, 2, 3).Distance(FVector(1, 2, 3)) == 0.0;
}
/** @end */

/**
 * @begin dist-squared
 * @summary InitFromString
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
 * @topic Deferred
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
 * @topic Deferred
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
 * @topic Deferred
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
 */
// Expected observations:
// FVector::OneVector is (1,1,1). Shared constant.
bool ObserveSurface088Nominal()
{
	return FVector::OneVector.X == 1.0 && FVector::OneVector.Y == 1.0 && FVector::OneVector.Z == 1.0;
}
/** @end */
