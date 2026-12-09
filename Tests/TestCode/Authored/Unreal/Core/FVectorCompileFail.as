/**
 * @summary FVector instantiations that must not compile.
 * @topic Unreal, CoreStructs, GameHost, CompileFail
 */

/**
 * @begin method-aliases-unsupported
 * @summary The isolated failing program: the method aliases have no script-facing signatures.
 */
void TryUnsupportedVectorMethodAliases()
{
	FVector A = FVector(3, 4, 0);
	FVector B = FVector(1, 0, 0);
	float Length = A.Length();
	float SquaredLength = A.SquaredLength();
	FVector Normal = A.GetNormalized();
	float Distance = FVector::Distance(A, B);
	float Dot = A.Dot(B);
	FVector Cross = A.Cross(B);
}
/** @end */

/**
 * @begin param-in-length-unsupported
 * @summary FVector::Length is not bound, so calling it through an `&` parameter fails to compile.
 */
/*
 * The isolated failing program: Length has no script-facing signature, so the body cannot
 * compile even though the parameter direction itself is well formed.
 */
float TryVectorLength(const FVector& v)
{
	return v.Length();
}
/** @end */

/**
 * @begin static-and-operator-products-unsupported
 * @summary The isolated failing program: the product operators and static product helpers have no script-facing signatures.
 */
void TryUnsupportedVectorProducts()
{
	FVector A = FVector(1, 0, 0);
	FVector B = FVector(0, 1, 0);
	float Dot = A | B;
	FVector Cross = A ^ B;
	float StaticDot = FVector::DotProduct(A, B);
	FVector StaticCross = FVector::CrossProduct(A, B);
}
/** @end */

/**
 * @begin static-distance-unsupported
 * @summary The static FVector::Distance helper is not bound, so this program is rejected.
 */
// The isolated failing program: the static Distance helper has no script-facing signature.
float TryStaticDistance(FVector A, FVector B)
{
	return FVector::Distance(A, B);
}
/** @end */

/**
 * @begin unit-functions-unsupported
 * @summary The isolated failing program: the three unit-axis aliases have no script-facing signatures.
 */
void TryUnsupportedUnitFunctions()
{
	FVector UnitX = FVector::UnitX();
	FVector UnitY = FVector::UnitY();
	FVector UnitZ = FVector::UnitZ();
}
/** @end */
