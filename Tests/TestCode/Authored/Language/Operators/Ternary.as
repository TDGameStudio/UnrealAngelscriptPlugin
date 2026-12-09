/**
 * @summary Conditional-expression forms without observation wrappers.
 * @topic Language, Operators, CoreHost, Positive, JIT
 */

/**
 * @begin ternary
 * @summary A ternary selecting between two integer arms.
 */
int Pick(bool Flag)
{
	return Flag ? 1 : 2;
}
/** @end */

/**
 * @begin nested-ternary
 * @summary A ternary nested in the true arm of an outer ternary.
 */
int Nested(int Value)
{
	return Value > 0 ? (Value > 10 ? 2 : 1) : 0;
}
/** @end */

/**
 * @begin ternary-as-return
 * @summary A function whose body is a single ternary return.
 */
int Sign(int Value)
{
	return Value < 0 ? -1 : 1;
}
/** @end */

/**
 * @begin ternary-false-arm
 * @summary A ternary whose condition is false selects the else arm.
 */
int FalseArm()
{
	return false ? 1 : 2;
}
/** @end */

/**
 * @begin ternary-nested-else
 * @summary A ternary nested in the else arm of an outer ternary.
 */
int NestedElse(int Value)
{
	return Value > 0 ? 1 : (Value < 0 ? -1 : 0);
}
/** @end */

/**
 * @begin ternary-as-argument
 * @summary A ternary passed as a function argument.
 */
int Use(int Value)
{
	return Value;
}

int AsArgument(bool Flag)
{
	return Use(Flag ? 1 : 2);
}
/** @end */

/**
 * @begin ternary-int-arms
 * @summary A ternary whose both arms are integer literals.
 */
int IntArms(bool Flag)
{
	return Flag ? 10 : 20;
}
/** @end */
