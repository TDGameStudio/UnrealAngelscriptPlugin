/**
 * @summary Logical conjunction, disjunction, negation, xor, and short-circuit forms.
 * @topic Language, Operators, JIT
 */

/**
 * @begin logical-and-true
 * @summary Logical and of two true operands.
 * @topic CoreTest
 */
bool LogicalAndTrue()
{
	return true && true;
}
/** @end */

/**
 * @begin logical-and-false
 * @summary Logical and with a false operand.
 * @topic CoreTest
 * @expect LogicalAndFalse = false
 */
bool LogicalAndFalse()
{
	return true && false;
}
/** @end */

/**
 * @begin logical-or-true
 * @summary Logical or that holds because one operand is true.
 * @topic CoreTest
 */
bool LogicalOrTrue()
{
	return false || true;
}
/** @end */

/**
 * @begin logical-or-false
 * @summary Logical or of two false operands.
 * @topic CoreTest
 * @expect LogicalOrFalse = false
 */
bool LogicalOrFalse()
{
	return false || false;
}
/** @end */

/**
 * @begin logical-not-true
 * @summary Logical not applied to true.
 * @topic CoreTest
 * @expect LogicalNotTrue = false
 */
bool LogicalNotTrue()
{
	return !true;
}
/** @end */

/**
 * @begin logical-not-false
 * @summary Logical not applied to false.
 * @topic CoreTest
 */
bool LogicalNotFalse()
{
	return !false;
}
/** @end */

/**
 * @begin logical-xor-true
 * @summary Logical xor using the live ^^ token, true against false.
 * @topic RuntimeTest, Deferred
 */
bool LogicalXorTrue()
{
	return true ^^ false;
}
/** @end */

/**
 * @begin short-circuit-and
 * @summary Logical and skips the right operand when the left is false.
 * @topic CoreTest
 */
int ProbeAnd()
{
	int Value = 0;
	bool Result = (false && (Value = 1) == 1);
	return Result ? Value : 0;
}
/** @end */

/**
 * @begin short-circuit-or
 * @summary Logical or skips the right operand when the left is true.
 * @topic CoreTest
 */
int ProbeOr()
{
	int Value = 0;
	bool Result = (true || (Value = 1) == 1);
	return Result ? 1 : Value;
}
/** @end */
