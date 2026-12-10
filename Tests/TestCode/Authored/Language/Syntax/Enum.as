/**
 * @summary Enum declarations, explicit values, and local use.
 * @topic Language, Syntax, JIT
 */

/**
 * @begin enum
 * @summary An implicit enum and an explicitly numbered enum used as a local.
 * @topic CoreTest
 */
enum EColor
{
	Red,
	Green,
	Blue
}

enum EMask
{
	None = 0,
	Read = 1,
	Write = 2,
	ReadWrite = 3
}

int LocalEnum()
{
	EColor Color = EColor::Green;
	EMask Mask = EMask::Read;
	if (Color == EColor::Green)
	{
		return int(Mask);
	}
	return 0;
}
/** @end */

/**
 * @begin basic-enum-values
 * @summary Positive language form retained from legacy basic enum values.
 * @topic CoreTest
 */
enum EEnumBasic
{
	Value1,
	Value2,
	Value3
}
/** @end */

/**
 * @begin empty-enum-declaration
 * @summary Positive language form retained from legacy empty enum declaration.
 * @topic CoreTest
 */
enum EEnumEmpty
{
}
/** @end */

/**
 * @begin enum-explicit-values
 * @summary Positive language form retained from legacy enum explicit values.
 * @topic CoreTest
 */
enum EEnumExplicit
{
	Value1 = 0,
	Value2 = 5,
	Value3 = 10
}
/** @end */

/**
 * @begin enum-local-usage
 * @summary Positive language form retained from legacy enum local usage.
 * @topic CoreTest
 */
enum EEnumUsage
{
	Val1,
	Val2
}

namespace SyntaxTest
{
	void Test()
	{
		EEnumUsage E = EEnumUsage::Val1;
	}

	
	}
/** @end */

/**
 * @begin enum-trailing-comma
 * @summary An enumerator list that ends with a trailing comma.
 * @topic RuntimeTest
 */
enum ELane
{
	Low,
	High,
}

int Use()
{
	return int(ELane::High);
}
/** @end */
