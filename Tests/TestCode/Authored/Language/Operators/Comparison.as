/**
 * @summary Relational and equality comparison forms without observation wrappers.
 * @topic Language, Operators, JIT
 */

/**
 * @begin equal-int
 * @summary Integer equality comparison.
 * @topic CoreTest
 */
bool EqualInt()
{
	return 1 == 1;
}
/** @end */

/**
 * @begin not-equal-int
 * @summary Integer inequality comparison.
 * @topic CoreTest
 */
bool NotEqualInt()
{
	return 1 != 2;
}
/** @end */

/**
 * @begin less-int
 * @summary Integer less-than comparison.
 * @topic CoreTest
 */
bool LessInt()
{
	return 1 < 2;
}
/** @end */

/**
 * @begin less-equal-int
 * @summary Integer less-or-equal comparison.
 * @topic CoreTest
 */
bool LessEqualInt()
{
	return 2 <= 2;
}
/** @end */

/**
 * @begin greater-int
 * @summary Integer greater-than comparison.
 * @topic CoreTest
 */
bool GreaterInt()
{
	return 3 > 2;
}
/** @end */

/**
 * @begin greater-equal-int
 * @summary Integer greater-or-equal comparison.
 * @topic CoreTest
 */
bool GreaterEqualInt()
{
	return 3 >= 3;
}
/** @end */

/**
 * @begin equal-float
 * @summary Float equality comparison.
 * @topic CoreTest
 */
bool EqualFloat()
{
	return 1.0f == 1.0f;
}
/** @end */

/**
 * @begin equal-bool
 * @summary Bool equality comparison.
 * @topic CoreTest
 */
bool EqualBool()
{
	return true == true;
}
/** @end */

/**
 * @begin string-equality-operator
 * @summary String equality.
 * @topic RuntimeTest
 */
bool Equal()
{
	return "a" == "a";
}
/** @end */
