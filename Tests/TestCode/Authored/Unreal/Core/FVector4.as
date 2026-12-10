/**
 * @summary FVector4 host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, Vectors, GameTest, JIT
 */

/**
 * @begin vector
 * @summary Observe FVector4 vector behavior.
 */
// Expected observations:
// Default is (0,0,0,0). Copy preserves W 4. FVector
// conversion fills XYZ and the supplied W. FVector4f conversion keeps all
// four components. Fields match constructors.
// Boundary/ownership: Constructors copy values. Components are float64.
// FVector4(X,Y,Z,W), default, copy, FVector+W, and FVector4f constructors.
bool ObserveVectorNominal()
{
	FVector4 Explicit(1, 2, 3, 4);
	FVector4 Zero;
	FVector4 Copied(Explicit);
	FVector4 From3(FVector(5, 6, 7), 8);
	FVector4 FromFloat(FVector4f(9.0f, 10.0f, 11.0f, 12.0f));
	return Explicit.W == 4.0 &&
		Zero.X == 0.0 &&
		Zero.W == 0.0 &&
		Copied.Y == 2.0 &&
		From3.X == 5.0 &&
		From3.Z == 7.0 &&
		From3.W == 8.0 &&
		FromFloat.X == 9.0 &&
		FromFloat.W == 12.0;
}
/** @end */

/**
 * @begin surface-006
 * @summary FVector4.
 */
// Expected observations:
// X of (1,2,3,4) is 1. Field read does not mutate.
bool ObserveSurface006Nominal()
{
	return FVector4(1, 2, 3, 4).X == 1.0;
}
/** @end */

/**
 * @begin surface-007
 * @summary FVector4.
 */
// Expected observations:
// Y of (1,2,3,4) is 2. Field read does not mutate.
bool ObserveSurface007Nominal()
{
	return FVector4(1, 2, 3, 4).Y == 2.0;
}
/** @end */

/**
 * @begin surface-008
 * @summary FVector4.
 */
// Expected observations:
// Z of (1,2,3,4) is 3. Field read does not mutate.
bool ObserveSurface008Nominal()
{
	return FVector4(1, 2, 3, 4).Z == 3.0;
}
/** @end */

/**
 * @begin surface-009
 * @summary FVector4.
 */
// Expected observations:
// W of (1,2,3,4) is 4. Field read does not mutate.
bool ObserveSurface009Nominal()
{
	return FVector4(1, 2, 3, 4).W == 4.0;
}
/** @end */

/**
 * @begin assignment
 * @summary copies digits into a new FString.
 */
bool ObserveAssignmentNominal()
{
	FVector4 Left(2, 4, 6, 8);
	FVector4 Right(1, 1, 1, 1);
	Left = Right;
	Left.W = 9.0;
	FVector4 Vector(2, 4, 6, 8);
	FVector4 Sum = Vector + Right;
	FVector4 Difference = Vector - Right;
	FVector4 Scaled = Vector * 2.0;
	FVector4 Quotient = Vector / 2.0;
	FVector4 Zero;
	FString Text = FString::Format("{}", Vector);
	FString ZeroText = FString::Format("{}", Zero);
	return Left.W == 9.0 &&
		Right.W == 1.0 &&
		Sum.X == 3.0 &&
		Sum.W == 9.0 &&
		Difference.X == 1.0 &&
		Scaled.W == 16.0 &&
		Quotient.W == 4.0 &&
		Text.Len() > 0 &&
		ZeroText.Len() > 0 &&
		Vector.W == 8.0;
}
/** @end */

/**
 * @begin multiply-assign
 * @summary copies digits into a new FString.
 */
bool ObserveMultiplyAssignNominal()
{
	FVector4 Vector(2, 4, 6, 8);
	Vector *= 2.0;
	return Vector.X == 4.0 && Vector.W == 16.0;
}
/** @end */

/**
 * @begin index
 * @summary diagnostic path.
 * @topic Deferred
 */
bool ObserveIndexNominal()
{
	FVector4 Vector(2, 4, 6, 8);
	float64 X = Vector[0];
	float64 W = Vector[3];
	Vector[1] = 9.0;
	return X == 2.0 && W == 8.0 && Vector.Y == 9.0;
}
/** @end */

/**
 * @begin equality
 * @summary diagnostic path.
 */
bool ObserveEqualityNominal()
{
	FVector4 Left(2, 4, 6, 8);
	FVector4 Right(2, 4, 6, 8);
	FVector4 Different(2, 4, 6, 9);
	return (Left == Right) && !(Left == Different);
}
/** @end */
