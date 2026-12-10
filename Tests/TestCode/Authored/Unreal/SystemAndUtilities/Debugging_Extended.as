/**
 * @summary Extended Debugging host API coverage.
 * @topic Unreal, SystemAndUtilities, GameTest
 */

/**
 * @begin ensure-true-passes
 * @summary Verify ensure returns true when condition holds.
 * @topic Deferred
 */
bool TestEnsureTruePasses()
{
	bool bOk = ensure(2 + 2 == 4);
	return bOk;
}
/** @end */

/**
 * @begin ensure-always-true-passes
 * @summary Verify ensureAlways returns true when condition holds.
 * @topic Deferred
 */
bool TestEnsureAlwaysTruePasses()
{
	bool bOk = ensureAlways(10 > 3);
	return bOk;
}
/** @end */

/**
 * @begin check-predicate-passes
 * @summary Verify check passes on satisfied invariant.
 */
bool TestCheckPredicatePasses()
{
	int32 Value = 16;
	check(Value == 16);
	return Value == 16;
}
/** @end */
