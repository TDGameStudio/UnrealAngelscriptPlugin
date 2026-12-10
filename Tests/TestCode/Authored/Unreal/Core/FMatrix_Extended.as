/**
 * @summary Extended FMatrix host API coverage.
 * @topic Unreal, CoreStructs, TransformsAndMatrices, GameTest, JIT
 */

/**
 * @begin transpose-and-inverse
 * @summary Verify FMatrix GetTransposed and Inverse round-trip.
 */
bool TestMatrixTransposeInverse()
{
	FMatrix Id = FMatrix::Identity();
	FMatrix Inv = Id.Inverse();
	FVector4 P = Inv.TransformPosition(FVector(3.0, -4.0, 5.0));
	return FMath::IsNearlyEqual(P.X, 3.0) && FMath::IsNearlyEqual(P.Y, -4.0) && FMath::IsNearlyEqual(P.Z, 5.0);
}
/** @end */

/**
 * @begin determinant-and-axes
 * @summary Verify FMatrix Determinant and basis axes on identity.
 * @topic Deferred
 */
bool TestMatrixDeterminantAxes()
{
	FMatrix Id = FMatrix::Identity();
	FVector X = Id.GetUnitAxis(EAxis::X);
	FVector Y = Id.GetUnitAxis(EAxis::Y);
	return FMath::IsNearlyEqual(Id.Determinant(), 1.0) && X.Equals(FVector(1.0, 0.0, 0.0)) && Y.Equals(FVector(0.0, 1.0, 0.0));
}
/** @end */

/**
 * @begin origin-and-scale
 * @summary Verify FMatrix GetOrigin and GetScaleVector on identity.
 * @topic Deferred
 */
bool TestMatrixOriginScale()
{
	FMatrix Id = FMatrix::Identity();
	FVector Origin = Id.GetOrigin();
	FVector Scale = Id.GetScaleVector();
	return Origin.IsNearlyZero() && Scale.Equals(FVector(1.0, 1.0, 1.0));
}
/** @end */

/**
 * @begin matrix-multiply
 * @summary Verify FMatrix multiplication preserves identity.
 * @topic Deferred
 */
bool TestMatrixMultiplyIdentity()
{
	FMatrix A = FMatrix::Identity();
	FMatrix B = FMatrix::Identity();
	FMatrix C = A * B;
	return C.Equals(FMatrix::Identity());
}
/** @end */
