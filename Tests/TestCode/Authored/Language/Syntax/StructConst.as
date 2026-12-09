/**
 * @summary Const methods on structs.
 * @topic Language, Syntax, CoreHost, Positive, JIT
 */

/**
 * @begin struct-const
 * @summary A const reader method that does not mutate members.
 */
struct FSize
{
	int Width;
	int Height;

	int Area() const
	{
		return Width * Height;
	}
}

int ReadArea()
{
	FSize Value;
	Value.Width = 2;
	Value.Height = 3;
	return Value.Area();
}
/** @end */

/**
 * @begin struct-const-method
 * @summary Positive language form retained from legacy struct const method.
 */
struct FStructFuncConst
	{
		int X = 0;

		int Get() const
		{
			return X;
		}
	}
/** @end */

/**
 * @begin struct-const-reader-method
 * @summary Positive language form retained from legacy struct const reader method.
 */
struct FStructMethods
{
	int X = 0;

	int GetX() const
	{
		return X;
	}
}
/** @end */

/**
 * @begin const-method-on-struct
 * @summary A const method that only reads members.
 */
struct FPoint
{
	int X;
	int Y;

	int Sum() const
	{
		return X + Y;
	}
}
/** @end */

/**
 * @begin const-struct-local
 * @summary A const struct local is constructed and only read.
 */
struct FSize
{
	int Width = 0;
}

int UseConstLocal()
{
	const FSize Value;
	return Value.Width;
}
/** @end */

/**
 * @begin const-method-returns-field
 * @summary A const method returns one member.
 */
struct FBox
{
	int Width = 2;

	int ReadWidth() const
	{
		return Width;
	}
}
/** @end */
