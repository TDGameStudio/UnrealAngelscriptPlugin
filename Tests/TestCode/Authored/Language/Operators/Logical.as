/**
 * @summary Logical conjunction, disjunction, negation, xor, and short-circuit forms.
 * @topic Language, Operators, CoreHost, Positive, JIT
 */

/**
 * @begin logical-and-true
 * @summary Logical and of two true operands.
 */
bool LogicalAndTrue()
{
	return true && true;
}
/** @end */

/**
 * @begin logical-and-false
 * @summary Logical and with a false operand.
 */
bool LogicalAndFalse()
{
	return true && false;
}
/** @end */

/**
 * @begin logical-or-true
 * @summary Logical or that holds because one operand is true.
 */
bool LogicalOrTrue()
{
	return false || true;
}
/** @end */

/**
 * @begin logical-or-false
 * @summary Logical or of two false operands.
 */
bool LogicalOrFalse()
{
	return false || false;
}
/** @end */

/**
 * @begin logical-not-true
 * @summary Logical not applied to true.
 */
bool LogicalNotTrue()
{
	return !true;
}
/** @end */

/**
 * @begin logical-not-false
 * @summary Logical not applied to false.
 */
bool LogicalNotFalse()
{
	return !false;
}
/** @end */

/**
 * @begin logical-xor-true
 * @summary Logical xor using the live ^^ token, true against false.
 */
bool LogicalXorTrue()
{
	return true ^^ false;
}
/** @end */

/**
 * @begin short-circuit-and
 * @summary Logical and skips the right operand when the left is false.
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
 */
int ProbeOr()
{
	int Value = 0;
	bool Result = (true || (Value = 1) == 1);
	return Result ? 1 : Value;
}
/** @end */
