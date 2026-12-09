/**
 * @summary FIntVector2 host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, GameHost, Positive, JIT
 */

/**
 * @begin vector
 * @summary FIntVector2(X,Y), default zero, uniform F, and copy.
 */
bool ObserveVectorNominal()
{
	FIntVector2 Explicit(3, 4);
	FIntVector2 Zero;
	FIntVector2 Uniform(7);
	FIntVector2 Copied(Explicit);
	return Explicit.X == 3 && Zero.X == 0 && Uniform.Y == 7 && Copied.Y == 4;
}
/** @end */

/**
 * @begin surface-005
 * @summary FIntVector2.
 */
// X of (3,4) is 3. Query, no fixture.
bool ObserveSurface005Nominal()
{
	return FIntVector2(3, 4).X == 3;
}
/** @end */

/**
 * @begin surface-006
 * @summary FIntVector2.
 */
// Y of (3,4) is 4. Query, no fixture.
bool ObserveSurface006Nominal()
{
	return FIntVector2(3, 4).Y == 4;
}
/** @end */

/**
 * @begin assignment
 * @summary Boundary/ownership: Assignment copies the two integer components.
 */
bool ObserveAssignmentNominal()
{
	FIntVector2 Left(2, 4);
	FIntVector2 Right(5, 6);
	Left = Right;
	Right.X = 0;
	FString Text = FString::Format("{}", Left);
	return Left.X == 5 && Left.Y == 6 && Text.Len() > 0;
}
/** @end */

/**
 * @begin index
 * @summary diagnostic.
 */
bool ObserveIndexNominal()
{
	FIntVector2 Vector(2, 4);
	return Vector[0] == 2 && Vector[1] == 4;
}
/** @end */

/**
 * @begin equality
 * @summary diagnostic.
 */
bool ObserveEqualityNominal()
{
	FIntVector2 Left(2, 4);
	FIntVector2 Right(2, 4);
	FIntVector2 Different(2, 5);
	return (Left == Right) && !(Left == Different);
}
/** @end */
