/**
 * @summary Constructor forms that do not compile.
 * @topic Language, Class, CoreTest, CompileFail
 */

/**
 * @begin invalid-constructor-wrong-arity
 * @summary A constructor call must match a declared arity.
 * @topic Negative
 */
class APoint
{
	int X;

	APoint(int InX)
	{
		X = InX;
	}
}

void Test()
{
	APoint Value(1, 2);
}
/** @end */

/**
 * @begin invalid-constructor-unknown-arg-type
 * @summary Constructor parameter type must exist.
 * @topic Negative
 */
class APoint
{
	int X;

	APoint(MissingType Value)
	{
		X = 0;
	}
}
/** @end */

/**
 * @begin invalid-constructor-return-type
 * @summary A constructor cannot declare a return type.
 * @topic Negative, Deferred
 */
class APoint
{
	int X;

	int APoint()
	{
		X = 0;
		return 0;
	}
}
/** @end */
