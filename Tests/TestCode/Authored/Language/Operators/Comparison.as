/**
 * @summary Relational and equality comparison forms without observation wrappers.
 * @topic Language, Operators, CoreHost, Positive, JIT
 */

/**
 * @begin equal-int
 * @summary Integer equality comparison.
 */
bool EqualInt()
{
	return 1 == 1;
}
/** @end */

/**
 * @begin not-equal-int
 * @summary Integer inequality comparison.
 */
bool NotEqualInt()
{
	return 1 != 2;
}
/** @end */

/**
 * @begin less-int
 * @summary Integer less-than comparison.
 */
bool LessInt()
{
	return 1 < 2;
}
/** @end */

/**
 * @begin less-equal-int
 * @summary Integer less-or-equal comparison.
 */
bool LessEqualInt()
{
	return 2 <= 2;
}
/** @end */

/**
 * @begin greater-int
 * @summary Integer greater-than comparison.
 */
bool GreaterInt()
{
	return 3 > 2;
}
/** @end */

/**
 * @begin greater-equal-int
 * @summary Integer greater-or-equal comparison.
 */
bool GreaterEqualInt()
{
	return 3 >= 3;
}
/** @end */

/**
 * @begin equal-float
 * @summary Float equality comparison.
 */
bool EqualFloat()
{
	return 1.0f == 1.0f;
}
/** @end */

/**
 * @begin equal-bool
 * @summary Bool equality comparison.
 */
bool EqualBool()
{
	return true == true;
}
/** @end */

/**
 * @begin string-equality-operator
 * @summary String equality.
 */
bool Equal()
{
	return "a" == "a";
}
/** @end */
