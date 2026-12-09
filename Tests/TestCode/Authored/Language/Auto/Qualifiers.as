/**
 * @summary const auto locals inferred from a literal or a call.
 * @topic Language, Auto, CoreHost, Positive, JIT
 */

/**
 * @begin const-auto-local
 * @summary const auto Value = 3 infers a const int local.
 */
int ConstLocal()
{
	const auto Value = 3;
	return Value;
}
/** @end */

/**
 * @begin const-auto-from-call
 * @summary const auto Value = Make() infers a const local from the callee return.
 */
int Make()
{
	return 3;
}

int ConstFromCall()
{
	const auto Value = Make();
	return Value;
}
/** @end */
