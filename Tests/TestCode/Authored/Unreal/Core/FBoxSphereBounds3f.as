/**
 * @summary FBoxSphereBounds3f host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, Geometry, GameTest, JIT
 */

/**
 * @begin bounds
 * @summary FBoxSphereBounds3f from parts, FBoxSphereBounds, box, sphere, and points.
 */
bool ObserveBoundsNominal()
{
	FBoxSphereBounds3f DefaultBounds;
	FBoxSphereBounds3f FromParts(FVector3f(1, 1, 1), FVector3f(1, 1, 1), 2.0);
	FBoxSphereBounds DoubleBounds(FVector::ZeroVector, FVector(1, 1, 1), 1.0);
	FBoxSphereBounds3f FromDouble(DoubleBounds);
	FBox3f Box(FVector3f(0, 0, 0), FVector3f(2, 2, 2));
	FSphere3f Sphere(FVector3f(1, 1, 1), 2.0);
	FBoxSphereBounds3f FromBoxSphere(Box, Sphere);
	FBoxSphereBounds3f FromBox(Box);
	FBoxSphereBounds3f FromSphere(Sphere);
	TArray<FVector3f> Points;
	Points.Add(FVector3f::ZeroVector);
	Points.Add(FVector3f(2, 2, 2));
	FBoxSphereBounds3f FromPoints(Points);
	return FromParts.Origin.X == 1.0 && FromParts.SphereRadius == 2.0 && FromDouble.SphereRadius > 0.0 && FromPoints.BoxExtent.X > 0.0 && FromBoxSphere.SphereRadius > 0.0 && FromBox.SphereRadius > 0.0 && FromSphere.SphereRadius > 0.0 && DefaultBounds.SphereRadius == 0.0;
}
/** @end */

/**
 * @begin surface-008
 * @summary FBoxSphereBounds3f.
 */
// Origin on (1,0,0) extent 1 radius 2. Oracle: Origin.X==1. Field read does not mutate.
bool ObserveSurface008Nominal()
{
	FBoxSphereBounds3f Bounds(FVector3f(1, 0, 0), FVector3f(1, 1, 1), 2.0);
	return Bounds.Origin.X == 1.0;
}
/** @end */

/**
 * @begin fboxspherebounds3f-boxextent-origin
 * @summary Observe FBoxSphereBounds3f fboxspherebounds3f boxextent origin behavior.
 */
// 0 extent (2,1,1). Oracle: BoxExtent.X==2. Field read does not mutate.
bool ObserveSurface009Nominal()
{
	FBoxSphereBounds3f Bounds(FVector3f::ZeroVector, FVector3f(2, 1, 1), 2.0);
	return Bounds.BoxExtent.X == 2.0;
}
/** @end */

/**
 * @begin fboxspherebounds3f-sphereradius-origin-0
 * @summary FBoxSphereBounds3f.SphereRadius on origin 0 radius 3.
 */
bool ObserveSurface010Nominal()
{
	FBoxSphereBounds3f Bounds(FVector3f::ZeroVector, FVector3f(1, 1, 1), 3.0);
	return Bounds.SphereRadius == 3.0;
}
/** @end */

/**
 * @begin compute-squared-distance-from-box-to-point
 * @summary Boundary/ownership: Helpers return new values.
 */
bool ObserveComputeSquaredDistanceFromBoxToPointNominal()
{
	FBoxSphereBounds3f Bounds(FVector3f::ZeroVector, FVector3f(1, 1, 1), 2.0);
	float32 Interior = Bounds.ComputeSquaredDistanceFromBoxToPoint(FVector3f::ZeroVector);
	float32 Exterior = Bounds.ComputeSquaredDistanceFromBoxToPoint(FVector3f(5, 0, 0));
	return Interior == 0.0 && Exterior > 0.0;
}
/** @end */

/**
 * @begin expand-by
 * @summary Boundary/ownership: Helpers return new values.
 */
bool ObserveExpandByNominal()
{
	FBoxSphereBounds3f Bounds(FVector3f::ZeroVector, FVector3f(1, 1, 1), 2.0);
	FBoxSphereBounds3f Expanded = Bounds.ExpandBy(1.0);
	return Expanded.SphereRadius > Bounds.SphereRadius;
}
/** @end */

/**
 * @begin transform-by
 * @summary Boundary/ownership: Helpers return new values.
 * @topic Deferred
 */
bool ObserveTransformByNominal()
{
	FBoxSphereBounds3f Bounds(FVector3f::ZeroVector, FVector3f(1, 1, 1), 2.0);
	FBoxSphereBounds3f Transformed = Bounds.TransformBy(FTransform3f::Identity);
	return Transformed.Origin.X == 0.0 && Transformed.SphereRadius == 2.0;
}
/** @end */

/**
 * @begin assignment
 * @summary Boundary/ownership: + returns a new single-precision bounds.
 */
bool ObserveAssignmentNominal()
{
	FBoxSphereBounds3f Left(FVector3f::ZeroVector, FVector3f(1, 1, 1), 1.0);
	FBoxSphereBounds3f Right(FVector3f(2, 0, 0), FVector3f(1, 1, 1), 1.0);
	FBoxSphereBounds3f Original = Left;
	FBoxSphereBounds3f Combined = Left + Right;
	FString Text = FString::Format("{}", Combined);
	return Combined.SphereRadius >= Original.SphereRadius && Left.Origin.X == 0.0 && Text.Len() > 0;
}
/** @end */

/**
 * @begin spheres-intersect
 * @summary Boundary/ownership: Static tests do not mutate either operand.
 */
bool ObserveSpheresIntersectNominal()
{
	FBoxSphereBounds3f A(FVector3f::ZeroVector, FVector3f(1, 1, 1), 1.0);
	FBoxSphereBounds3f B(FVector3f(1, 0, 0), FVector3f(1, 1, 1), 1.0);
	FBoxSphereBounds3f Far(FVector3f(10, 0, 0), FVector3f(1, 1, 1), 1.0);
	return FBoxSphereBounds3f::SpheresIntersect(A, B) && !FBoxSphereBounds3f::SpheresIntersect(A, Far, KINDA_SMALL_NUMBER);
}
/** @end */

/**
 * @begin boxes-intersect
 * @summary Boundary/ownership: Static tests do not mutate either operand.
 */
bool ObserveBoxesIntersectNominal()
{
	FBoxSphereBounds3f A(FVector3f::ZeroVector, FVector3f(1, 1, 1), 1.0);
	FBoxSphereBounds3f B(FVector3f(1, 0, 0), FVector3f(1, 1, 1), 1.0);
	FBoxSphereBounds3f Far(FVector3f(10, 0, 0), FVector3f(1, 1, 1), 1.0);
	return FBoxSphereBounds3f::BoxesIntersect(A, B) && !FBoxSphereBounds3f::BoxesIntersect(A, Far);
}
/** @end */

/**
 * @begin equality
 * @summary Boundary/ownership: Equality is exact on stored float32 fields.
 */
bool ObserveEqualityNominal()
{
	FBoxSphereBounds3f Left(FVector3f::ZeroVector, FVector3f(1, 1, 1), 1.0);
	FBoxSphereBounds3f Right(FVector3f::ZeroVector, FVector3f(1, 1, 1), 1.0);
	FBoxSphereBounds3f Different(FVector3f(1, 0, 0), FVector3f(1, 1, 1), 1.0);
	return (Left == Right) && !(Left == Different);
}
/** @end */

/**
 * @begin get-box
 * @summary Boundary/ownership: Returned FBox3f/FSphere3f are value copies.
 */
bool ObserveGetBoxNominal()
{
	FBoxSphereBounds3f Bounds(FVector3f::ZeroVector, FVector3f(1, 1, 1), 2.0);
	FBox3f Box = Bounds.GetBox();
	return Box.Min.X == -1.0 && Box.Max.X == 1.0;
}
/** @end */

/**
 * @begin get-box-extrema
 * @summary Boundary/ownership: Returned FBox3f/FSphere3f are value copies.
 */
bool ObserveGetBoxExtremaNominal()
{
	FBoxSphereBounds3f Bounds(FVector3f::ZeroVector, FVector3f(1, 1, 1), 2.0);
	FVector3f MinCorner = Bounds.GetBoxExtrema(0);
	FVector3f MaxCorner = Bounds.GetBoxExtrema(1);
	return MinCorner.X == -1.0 && MaxCorner.X == 1.0;
}
/** @end */

/**
 * @begin get-sphere
 * @summary Boundary/ownership: Returned FBox3f/FSphere3f are value copies.
 */
bool ObserveGetSphereNominal()
{
	FBoxSphereBounds3f Bounds(FVector3f::ZeroVector, FVector3f(1, 1, 1), 2.0);
	FSphere3f Sphere = Bounds.GetSphere();
	return Sphere.W == 2.0;
}
/** @end */
