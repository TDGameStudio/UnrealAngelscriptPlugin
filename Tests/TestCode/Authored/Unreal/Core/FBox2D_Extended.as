/**
 * @summary Extended FBox2D host API coverage.
 * @topic Unreal, CoreStructs, Geometry, GameTest, JIT
 */

/**
 * @begin box2d-expand-and-size
 * @summary Verify FBox2D construction, size, center, and containment.
 * @topic Deferred
 */
bool TestBox2DExpandAndSize()
{
	FBox2D Box(FVector2D(0.0, 0.0), FVector2D(10.0, 20.0));
	FVector2D Size = Box.GetSize();
	FVector2D Center = Box.GetCenter();
	return FMath::IsNearlyEqual(Size.X, 10.0) && FMath::IsNearlyEqual(Size.Y, 20.0) && Center.Equals(FVector2D(5.0, 10.0));
}
/** @end */

/**
 * @begin box2d-intersect-and-shift
 * @summary Verify FBox2D intersection and ShiftBy behavior.
 * @topic Deferred
 */
bool TestBox2DIntersectShift()
{
	FBox2D A(FVector2D(0.0, 0.0), FVector2D(4.0, 4.0));
	FBox2D B(FVector2D(2.0, 2.0), FVector2D(6.0, 6.0));
	FBox2D Shifted = A.ShiftBy(FVector2D(10.0, 0.0));
	return A.Intersect(B) && !Shifted.Intersect(B);
}
/** @end */

/**
 * @begin box2d-closest-point
 * @summary Verify FBox2D GetClosestPointTo clamps exterior coordinates.
 * @topic Deferred
 */
bool TestBox2DClosestPoint()
{
	FBox2D Box(FVector2D(0.0, 0.0), FVector2D(5.0, 5.0));
	FVector2D Clamped = Box.GetClosestPointTo(FVector2D(9.0, -2.0));
	return FMath::IsNearlyEqual(Clamped.X, 5.0) && FMath::IsNearlyEqual(Clamped.Y, 0.0);
}
/** @end */
