/**
 * @summary FIntVector host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, Vectors, GameTest, JIT
 */

/**
 * @begin vector
 * @summary Verify FIntVector vector behavior.
 */
// axes. Negation flips signs.
// Size of (3,4,12) is 13.
// Boundary/ownership: Size is integer length. Constructors copy values.
// FIntVector(X,Y,Z), default zero, uniform F, and copy. Inputs (3,4,12) and 7.
bool ObserveVectorNominal()
{
	FIntVector Explicit(3, 4, 12);
	FIntVector Zero;
	FIntVector Uniform(7);
	FIntVector Copied(Explicit);
	return Explicit.Z == 12 && Zero.IsZero() && Uniform.Y == 7 && Copied.X == 3;
}
/** @end */

/**
 * @begin surface-006
 * @summary FIntVector.
 */
// axes. Negation flips signs.
// X of (3,4,12) is 3. Query, no fixture.
bool ObserveSurface006Nominal()
{
	return FIntVector(3, 4, 12).X == 3;
}
/** @end */

/**
 * @begin surface-007
 * @summary FIntVector.
 */
// axes. Negation flips signs.
// Y of (3,4,12) is 4. Query, no fixture.
bool ObserveSurface007Nominal()
{
	return FIntVector(3, 4, 12).Y == 4;
}
/** @end */

/**
 * @begin surface-008
 * @summary FIntVector.
 */
// axes. Negation flips signs.
// Z of (3,4,12) is 12. Query, no fixture.
bool ObserveSurface008Nominal()
{
	return FIntVector(3, 4, 12).Z == 12;
}
/** @end */

/**
 * @begin unary-fintvector-3-4
 * @summary Unary -FIntVector(3,4,12) is (-3,-4,-12).
 */
// axes. Negation flips signs.

bool ObserveSurface012Nominal()
{
	FIntVector Negated = -FIntVector(3, 4, 12);
	return Negated.X == -3 && Negated.Z == -12;
}
/** @end */

/**
 * @begin size
 * @summary FIntVector.
 */
// axes. Negation flips signs.
// Size of (3,4,12) is 13 and Size of zero is 0. Integer Euclidean length.
bool ObserveSizeNominal()
{
	return FIntVector(3, 4, 12).Size() == 13 && FIntVector(0, 0, 0).Size() == 0;
}
/** @end */

/**
 * @begin surface-001
 * @summary Observe FIntVector surface 001 behavior.
 */
// construction is (0,0,0). Type declaration, no fixture.
bool ObserveSurface001Nominal()
{
	FIntVector Vector;
	return Vector.X == 0 && Vector.Y == 0 && Vector.Z == 0;
}
/** @end */

/**
 * @begin assignment
 * @summary Vector =
 */
// Other copies (1,1,1) into (2,4,6). Assignment mutates Left.
bool ObserveAssignmentNominal()
{
	FIntVector Vector(2, 4, 6);
	FIntVector Other(1, 1, 1);
	Vector = Other;
	return Vector.X == 1 && Vector.Z == 1;
}
/** @end */

/**
 * @begin multiply-assign
 * @summary Vector *=
 */
// 2 doubles (2,4,6) to (4,8,12). In-place scale.
bool ObserveMultiplyAssignNominal()
{
	FIntVector Vector(2, 4, 6);
	Vector *= 2;
	return Vector.X == 4 && Vector.Z == 12;
}
/** @end */

/**
 * @begin divide-assign
 * @summary Vector /=
 */
// 2 halves (2,4,6) to (1,2,3) with integer division.
bool ObserveDivideAssignNominal()
{
	FIntVector Vector(2, 4, 6);
	Vector /= 2;
	return Vector.X == 1 && Vector.Y == 2 && Vector.Z == 3;
}
/** @end */

/**
 * @begin add-assign
 * @summary Vector += (1,1,1) yields (3,5,7).
 */
bool ObserveAddAssignNominal()
{
	FIntVector Vector(2, 4, 6);
	Vector += FIntVector(1, 1, 1);
	return Vector.X == 3 && Vector.Z == 7;
}
/** @end */

/**
 * @begin subtract-assign
 * @summary Vector -= (1,1,1) yields (1,3,5).
 * @topic Deferred
 */
bool ObserveSubtractAssignNominal()
{
	FIntVector Vector(2, 4, 6);
	Vector -= FIntVector(1, 1, 1);
	FString Text = "v:";
	Text += Vector;
	return Vector.X == 1 && Text.Len() > 2;
}
/** @end */

/**
 * @begin to-string
 * @summary Boundary/ownership: ToString returns a new FString.
 */
bool ObserveToStringNominal()
{
	FIntVector Vector(1, 2, 3);
	FString Text = Vector.ToString();
	FString ZeroText = FIntVector(0, 0, 0).ToString();
	return Text.Len() > 0 && ZeroText.Len() > 0 && Vector.X == 1;
}
/** @end */

/**
 * @begin append
 * @summary Boundary/ownership: Append copies formatted text.
 * @topic Deferred
 */
bool ObserveAppendNominal()
{
	FString Text = "v:";
	FIntVector Vector(1, 2, 3);
	int Before = Text.Len();
	Text.Append(Vector);
	int AfterFirst = Text.Len();
	Text.Append(Vector);
	int AfterSecond = Text.Len();
	Text.Empty();
	return AfterFirst > Before && AfterSecond > AfterFirst && Text.IsEmpty() && Vector.X == 1;
}
/** @end */

/**
 * @begin addition
 * @summary Vector +
 * @topic Deferred
 */
// Other is (3,5,7). FString + Vector is longer than "v:". Source unchanged.
bool ObserveAdditionNominal()
{
	FIntVector Vector(2, 4, 6);
	FIntVector Sum = Vector + FIntVector(1, 1, 1);
	FString Combined = FString("v:") + Vector;
	return Sum.X == 3 && Sum.Z == 7 && Combined.Len() > 2 && Vector.X == 2;
}
/** @end */

/**
 * @begin subtraction
 * @summary Observe FIntVector subtraction behavior.
 */
// Other is (1,3,5). Value-returning subtraction.
bool ObserveSubtractionNominal()
{
	FIntVector Vector(2, 4, 6);
	FIntVector Difference = Vector - FIntVector(1, 1, 1);
	return Difference.X == 1 && Difference.Z == 5;
}
/** @end */

/**
 * @begin surface-013
 * @summary Verify FIntVector surface 013 behavior.
 */
// 2 is (4,8,12). Value-returning scale.
bool ObserveSurface013Nominal()
{
	FIntVector Vector(2, 4, 6);
	FIntVector Scaled = Vector * 2;
	return Scaled.X == 4 && Scaled.Z == 12;
}
/** @end */

/**
 * @begin surface-014
 * @summary Observe FIntVector surface 014 behavior.
 */
// 2 is (1,2,3) with integer division.
bool ObserveSurface014Nominal()
{
	FIntVector Vector(2, 4, 6);
	FIntVector Quotient = Vector / 2;
	return Quotient.Y == 2 && Quotient.Z == 3;
}
/** @end */

/**
 * @begin index
 * @summary Vector[0] is X and Vector[2] is Z.
 */
bool ObserveIndexNominal()
{
	FIntVector Vector(2, 4, 6);
	return Vector[0] == 2 && Vector[2] == 6;
}
/** @end */

/**
 * @begin equality
 * @summary Copies compare true; differing Z compares false.
 */
bool ObserveEqualityNominal()
{
	FIntVector Left(2, 4, 6);
	FIntVector Right(2, 4, 6);
	FIntVector Different(2, 4, 7);
	return (Left == Right) && !(Left == Different);
}
/** @end */

/**
 * @begin get-max
 * @summary Observe the container API.
 */
// only for (0,0,0). Negative components participate in min.
// Boundary/ownership: Queries return scalars and do not mutate the vector.
bool ObserveGetMaxNominal()
{
	FIntVector Vector(2, 8, 4);
	FIntVector Zero(0, 0, 0);
	return Vector.GetMax() == 8 && Zero.GetMax() == 0;
}
/** @end */

/**
 * @begin get-min
 * @summary Boundary/ownership: Queries return scalars and do not mutate the vector.
 */
//

bool ObserveGetMinNominal()
{
	FIntVector Vector(2, 8, 4);
	FIntVector Negative(-3, 1, 2);
	return Vector.GetMin() == 2 && Negative.GetMin() == -3;
}
/** @end */

/**
 * @begin is-zero
 * @summary Boundary/ownership: Queries return scalars and do not mutate the vector.
 */
//

bool ObserveIsZeroNominal()
{
	return FIntVector(0, 0, 0).IsZero() && !FIntVector(0, 0, 1).IsZero();
}
/** @end */
