/**
 * @summary FVector2D instantiations that must not compile.
 * @topic Unreal, CoreStructs, GameHost, CompileFail
 */

/**
 * @begin construct-unsupported
 * @summary The isolated failing program: the single-value constructor and the unbound constants have no script-facing signatures.
 */
void TryUnsupportedVector2DConstruction()
{
	FVector2D Single = FVector2D(5.0);
	FVector2D One = FVector2D::One;
	FVector2D UnitX = FVector2D::UnitX;
	FVector2D UnitY = FVector2D::UnitY;
}
/** @end */

/**
 * @begin dot-operator-unsupported
 * @summary The FVector2D `|` operator is not bound, so this program is rejected.
 */
// The isolated failing program: the bitwise-or spelling of a 2D dot product is not bound.
float TryDotOperator()
{
	FVector2D A = FVector2D(1.0, 0.0);
	FVector2D B = FVector2D(0.0, 1.0);
	return A | B;
}
/** @end */

/**
 * @begin param-in-length-unsupported
 * @summary FVector2D::Length is not bound, so calling it through an `&` parameter fails to compile.
 */
/*
 * The isolated failing program: Length has no script-facing signature, so the body cannot
 * compile even though the parameter direction itself is well formed.
 */
float TryVectorLength(const FVector2D& v)
{
	return v.Length();
}
/** @end */

/**
 * @begin static-distance-unsupported
 * @summary The static FVector2D::Distance helper is not bound, so this program is rejected.
 */
// The isolated failing program: the static Distance helper has no script-facing signature.
float TryStaticDistance(FVector2D A, FVector2D B)
{
	return FVector2D::Distance(A, B);
}
/** @end */
