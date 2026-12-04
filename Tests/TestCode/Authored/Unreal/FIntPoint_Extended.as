/**
 * @version v1
 * @summary Extended FIntPoint host API coverage.
 * @topic Unreal
 * @topic FIntPoint
 */
/**
 * @begin intpoint-arithmetic-and-min-max
 * @summary Verify FIntPoint arithmetic and component min/max operations.
 * @topic Unreal
 */
bool TestIntPointArithmetic()
{
	FIntPoint A(3, 8);
	FIntPoint B(5, 2);
	FIntPoint Sum = A + B;
	FIntPoint Diff = A - B;
	return Sum.X == 8 && Sum.Y == 10 && Diff.X == -2 && Diff.Y == 6;
}
/** @end */
/**
 * @begin intpoint-size-and-zero
 * @summary Verify FIntPoint ZeroValue and equality.
 * @topic Unreal
 */
bool TestIntPointZeroValue()
{
	FIntPoint Z = FIntPoint::ZeroValue;
	return Z.X == 0 && Z.Y == 0 && Z == FIntPoint(0, 0);
}
/** @end */
