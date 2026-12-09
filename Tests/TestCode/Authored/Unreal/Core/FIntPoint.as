/**
 * @summary FIntPoint host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, GameHost, Positive, JIT
 */

/**
 * @begin inputs-zero-3-4
 * @summary Observe FIntPoint inputs zero 3 4 behavior.
 */
// Inputs: Default/zero, (3,4) so Size is 5, uniform 7,
// copy of (3,4).
// Expected observations: Default is (0,0). Uniform 7 is (7,7). Copy preserves
// (3,4). Size of (3,4) is 5.
// Boundary/ownership: Size is integer length of the vector. Construction
// copies values.
// FIntPoint Value; default construction is (0, 0). No fixture.
bool ObserveSurface001Nominal()
{
	FIntPoint Value;
	return Value.X == 0 && Value.Y == 0;
}
/** @end */

/**
 * @begin fintpoint-x-y-fintpoint
 * @summary FIntPoint(X,Y), FIntPoint(), FIntPoint(F), and copy.
 */
// Inputs: Default/zero, (3,4) so Size is 5, uniform 7,
// copy of (3,4).
bool ObserveValueNominal()
{
	FIntPoint Explicit(3, 4);
	FIntPoint Zero;
	FIntPoint Uniform(7);
	FIntPoint Copied(Explicit);
	return Explicit.X == 3 && Uniform.X == 7 && Uniform.Y == 7 && Copied.Y == 4;
}
/** @end */

/**
 * @begin fintpoint-x
 * @summary FIntPoint.X
 */
// Inputs: Default/zero, (3,4) so Size is 5, uniform 7,
// field of (3,4) is 3. Query, no fixture.
bool ObserveSurface006Nominal()
{
	FIntPoint Point(3, 4);
	return Point.X == 3;
}
/** @end */

/**
 * @begin fintpoint-y
 * @summary FIntPoint.Y
 */
// Inputs: Default/zero, (3,4) so Size is 5, uniform 7,
// field of (3,4) is 4. Query, no fixture.
bool ObserveSurface007Nominal()
{
	FIntPoint Point(3, 4);
	return Point.Y == 4;
}
/** @end */

/**
 * @begin size
 * @summary FIntPoint.
 */
// Inputs: Default/zero, (3,4) so Size is 5, uniform 7,
// Size of (3,4) is 5 and Size of (0,0) is 0. Integer Euclidean length.
bool ObserveSizeNominal()
{
	FIntPoint Point(3, 4);
	FIntPoint Zero(0, 0);
	return Point.Size() == 5 && Zero.Size() == 0;
}
/** @end */

/**
 * @begin assignment
 * @summary Expected observations: + is (3,5).
 */
// Expected observations: + is (3,5). *
// 2 is (4,8). / 2 is (1,2). += mutates
// in place. Zero addition is stable. Integer division truncates.
// Boundary/ownership: Value-returning operators do not mutate Point.
bool ObserveAssignmentNominal()
{
	FIntPoint Point(2, 4);
	FIntPoint Other(1, 1);
	Point = Other;
	FIntPoint Sum = Point + Other;
	FIntPoint Difference = Point - Other;
	FIntPoint Negated = -Point;
	return Point.X == 1 && Point.Y == 1 && Sum.X == 2 && Difference.X == 0 && Negated.X == -1;
}
/** @end */

/**
 * @begin multiply-assign
 * @summary Boundary/ownership: Value-returning operators do not mutate Point.
 */
// Expected observations: + is (3,5). *

bool ObserveMultiplyAssignNominal()
{
	FIntPoint Point(2, 4);
	FIntPoint Scaled = Point * 2;
	Point *= 2;
	return Scaled.X == 4 && Point.X == 4 && Point.Y == 8;
}
/** @end */

/**
 * @begin divide-assign
 * @summary Boundary/ownership: Value-returning operators do not mutate Point.
 */
// Expected observations: + is (3,5). *

bool ObserveDivideAssignNominal()
{
	FIntPoint Point(2, 4);
	FIntPoint Quotient = Point / 2;
	Point /= 2;
	return Quotient.X == 1 && Point.X == 1 && Point.Y == 2;
}
/** @end */

/**
 * @begin add-assign
 * @summary Boundary/ownership: Value-returning operators do not mutate Point.
 */
// Expected observations: + is (3,5). *

bool ObserveAddAssignNominal()
{
	FIntPoint Point(2, 4);
	Point += FIntPoint(1, 1);
	return Point.X == 3 && Point.Y == 5;
}
/** @end */

/**
 * @begin subtract-assign
 * @summary Boundary/ownership: Value-returning operators do not mutate Point.
 */
// Expected observations: + is (3,5). *

bool ObserveSubtractAssignNominal()
{
	FIntPoint Point(2, 4);
	Point -= FIntPoint(1, 1);
	return Point.X == 1 && Point.Y == 3;
}
/** @end */

/**
 * @begin index
 * @summary Observe Observe_Index_Nominal on FIntPoint.
 */
bool ObserveIndexNominal()
{
	FIntPoint Point(2, 4);
	return Point[0] == 2 && Point[1] == 4;
}
/** @end */

/**
 * @begin equality
 * @summary Observe Observe_Equality_Nominal on FIntPoint.
 */
bool ObserveEqualityNominal()
{
	FIntPoint Point(2, 4);
	FIntPoint Other(2, 4);
	FIntPoint Different(2, 5);
	return (Point == Other) && !(Point == Different);
}
/** @end */

/**
 * @begin get-max
 * @summary Boundary/ownership: These return component values, not indices.
 */
bool ObserveGetMaxNominal()
{
	FIntPoint Point(2, 4);
	FIntPoint Swapped(4, 2);
	FIntPoint Zero(0, 0);
	return Point.GetMax() == 4 && Swapped.GetMax() == 4 && Zero.GetMax() == 0;
}
/** @end */

/**
 * @begin get-min
 * @summary Boundary/ownership: These return component values, not indices.
 */
bool ObserveGetMinNominal()
{
	FIntPoint Point(2, 4);
	FIntPoint Swapped(4, 2);
	FIntPoint Zero(0, 0);
	return Point.GetMin() == 2 && Swapped.GetMin() == 2 && Zero.GetMin() == 0;
}
/** @end */
