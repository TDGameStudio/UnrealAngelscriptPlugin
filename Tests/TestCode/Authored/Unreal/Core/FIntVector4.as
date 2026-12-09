/**
 * @summary FIntVector4 host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, GameHost, Positive, JIT
 */

/**
 * @begin vector
 * @summary FIntVector4(X,Y,Z,W), default zero, uniform F, and copy.
 */
bool ObserveVectorNominal()
{
	FIntVector4 Explicit(1, 2, 3, 4);
	FIntVector4 Zero;
	FIntVector4 Uniform(7);
	FIntVector4 Copied(Explicit);
	return Explicit.W == 4 && Zero.X == 0 && Uniform.Z == 7 && Copied.Y == 2;
}
/** @end */

/**
 * @begin surface-005
 * @summary FIntVector4.
 */
// X of (1,2,3,4) is 1. Query, no fixture.
bool ObserveSurface005Nominal()
{
	return FIntVector4(1, 2, 3, 4).X == 1;
}
/** @end */

/**
 * @begin surface-006
 * @summary FIntVector4.
 */
// Y of (1,2,3,4) is 2. Query, no fixture.
bool ObserveSurface006Nominal()
{
	return FIntVector4(1, 2, 3, 4).Y == 2;
}
/** @end */

/**
 * @begin surface-007
 * @summary FIntVector4.
 */
// Z of (1,2,3,4) is 3. Query, no fixture.
bool ObserveSurface007Nominal()
{
	return FIntVector4(1, 2, 3, 4).Z == 3;
}
/** @end */

/**
 * @begin surface-008
 * @summary FIntVector4.
 */
// W of (1,2,3,4) is 4. Query, no fixture.
bool ObserveSurface008Nominal()
{
	return FIntVector4(1, 2, 3, 4).W == 4;
}
/** @end */

/**
 * @begin assignment
 * @summary truncates.
 */
bool ObserveAssignmentNominal()
{
	FIntVector4 Left(2, 4, 6, 8);
	FIntVector4 Right(1, 1, 1, 1);
	Left = Right;
	FIntVector4 Sum = Left + Right;
	FIntVector4 Difference = Left - Right;
	FIntVector4 Negated = -Left;
	return Left.W == 1 && Sum.X == 2 && Difference.X == 0 && Negated.X == -1;
}
/** @end */

/**
 * @begin multiply-assign
 * @summary truncates.
 */
bool ObserveMultiplyAssignNominal()
{
	FIntVector4 Vector(2, 4, 6, 8);
	FIntVector4 Scaled = Vector * 2;
	Vector *= 2;
	return Scaled.W == 16 && Vector.W == 16;
}
/** @end */

/**
 * @begin divide-assign
 * @summary truncates.
 */
bool ObserveDivideAssignNominal()
{
	FIntVector4 Vector(2, 4, 6, 8);
	FIntVector4 Quotient = Vector / 2;
	Vector /= 2;
	return Quotient.W == 4 && Vector.W == 4;
}
/** @end */

/**
 * @begin add-assign
 * @summary truncates.
 */
bool ObserveAddAssignNominal()
{
	FIntVector4 Vector(2, 4, 6, 8);
	Vector += FIntVector4(1, 1, 1, 1);
	return Vector.W == 9;
}
/** @end */

/**
 * @begin subtract-assign
 * @summary truncates.
 */
bool ObserveSubtractAssignNominal()
{
	FIntVector4 Vector(2, 4, 6, 8);
	Vector -= FIntVector4(1, 1, 1, 1);
	return Vector.W == 7;
}
/** @end */

/**
 * @begin FIntVector4-ConstructionAndAssignment_02-assignment
 * @summary Boundary/ownership: Formatter copies digits into a new FString.
 */
bool ObserveAssignmentNominal()
{
	FIntVector4 Vector(1, 2, 3, 4);
	FString Text = FString::Format("{}", Vector);
	FString ZeroText = FString::Format("{}", FIntVector4());
	return Text.Len() > 0 && ZeroText.Len() > 0 && Vector.W == 4;
}
/** @end */

/**
 * @begin index
 * @summary Boundary/ownership: Out-of-range index is the diagnostic path.
 */
bool ObserveIndexNominal()
{
	FIntVector4 Vector(2, 4, 6, 8);
	return Vector[0] == 2 && Vector[3] == 8;
}
/** @end */

/**
 * @begin equality
 * @summary Boundary/ownership: Out-of-range index is the diagnostic path.
 */
bool ObserveEqualityNominal()
{
	FIntVector4 Left(2, 4, 6, 8);
	FIntVector4 Right(2, 4, 6, 8);
	FIntVector4 Different(2, 4, 6, 9);
	return (Left == Right) && !(Left == Different);
}
/** @end */
