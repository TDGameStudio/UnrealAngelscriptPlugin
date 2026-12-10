/**
 * @summary Integer and float arithmetic forms without observation wrappers.
 * @topic Language, Operators, JIT
 */

/**
 * @begin add-int
 * @summary Integer addition of two literals.
 * @topic CoreTest
 */
int AddInt()
{
	return 1 + 2;
}
/** @end */

/**
 * @begin sub-int
 * @summary Integer subtraction of two literals.
 * @topic CoreTest
 */
int SubInt()
{
	return 5 - 3;
}
/** @end */

/**
 * @begin mul-int
 * @summary Integer multiplication of two literals.
 * @topic CoreTest
 */
int MulInt()
{
	return 2 * 3;
}
/** @end */

/**
 * @begin div-int
 * @summary Integer division of two literals.
 * @topic CoreTest
 */
int DivInt()
{
	return 10 / 2;
}
/** @end */

/**
 * @begin mod-int
 * @summary Integer remainder of two literals.
 * @topic CoreTest
 */
int ModInt()
{
	return 10 % 3;
}
/** @end */

/**
 * @begin add-float
 * @summary Float addition of two literals.
 * @topic CoreTest
 */
float AddFloat()
{
	return 1.0f + 2.5f;
}
/** @end */

/**
 * @begin sub-float
 * @summary Float subtraction of two literals.
 * @topic CoreTest
 */
float SubFloat()
{
	return 5.5f - 2.0f;
}
/** @end */

/**
 * @begin mul-float
 * @summary Float multiplication of two literals.
 * @topic CoreTest
 */
float MulFloat()
{
	return 2.0f * 3.5f;
}
/** @end */

/**
 * @begin div-float
 * @summary Float division of two literals.
 * @topic CoreTest
 */
float DivFloat()
{
	return 10.0f / 4.0f;
}
/** @end */

/**
 * @begin unary-minus-int
 * @summary Unary minus applied to an integer local.
 * @topic CoreTest
 */
int UnaryMinusInt()
{
	int X = 5;
	return -X;
}
/** @end */

/**
 * @begin unary-plus-int
 * @summary Unary plus applied to an integer local.
 * @topic RuntimeTest, Deferred
 */
int UnaryPlusInt()
{
	int X = 5;
	return +X;
}
/** @end */

/**
 * @begin power-int
 * @summary Integer power using the live ** token.
 * @topic CoreTest
 */
int PowerInt()
{
	return 2 ** 3;
}
/** @end */

/**
 * @begin prefix-increment
 * @summary Prefix increment of an integer local.
 * @topic CoreTest
 */
int PrefixIncrement()
{
	int X = 0;
	++X;
	return X;
}
/** @end */

/**
 * @begin postfix-increment
 * @summary Postfix increment of an integer local.
 * @topic CoreTest
 */
int PostfixIncrement()
{
	int X = 0;
	X++;
	return X;
}
/** @end */

/**
 * @begin prefix-decrement
 * @summary Prefix decrement of an integer local.
 * @topic CoreTest
 */
int PrefixDecrement()
{
	int X = 5;
	--X;
	return X;
}
/** @end */

/**
 * @begin postfix-decrement
 * @summary Postfix decrement of an integer local.
 * @topic CoreTest
 */
int PostfixDecrement()
{
	int X = 5;
	X--;
	return X;
}
/** @end */

/**
 * @begin string-concatenation-plus
 * @summary String concatenation with plus.
 * @topic CoreTest
 */
string Concat()
{
	return "Hello" + " " + "World";
}
/** @end */
