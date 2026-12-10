/**
 * @summary Compile-fail cases for mutating const locals, const method members, and const value parameters via assignment, compound assignment, and increment.
 * @topic Language, Const, CoreTest, CompileFail
 */

/**
 * @begin invalid-const-local-mutation
 * @summary Assigning to a const local is rejected: a const binding cannot be written through, even from the scope that declared it. This file is the illegal program itself; do not drop the const to make it compile.
 */
void Test()
{
	const int Value = 1;
	Value = 2;
}
/** @end */

/**
 * @begin invalid-const-local-compound
 * @summary A const local cannot be the target of a compound assignment.
 */
void Test()
{
	const int Value = 1;
	Value += 1;
}
/** @end */

/**
 * @begin invalid-const-local-increment
 * @summary A const local cannot be incremented.
 */
void Test()
{
	const int Value = 1;
	Value++;
}
/** @end */

/**
 * @begin invalid-const-method-member-mutation
 * @summary Mutating a member from a const method is rejected: a const method promises not to change the object it is called on. This file is the illegal program itself; do not drop the const to make it compile.
 */
class ConstMutationProbe
{
	int Value = 0;

	void Mutate() const
	{
		Value = 2;
	}
}
/** @end */

/**
 * @begin invalid-const-method-compound
 * @summary A const method cannot compound-assign a member.
 */
class ConstMutationProbe
{
	int Value = 0;

	void Mutate() const
	{
		Value += 1;
	}
}
/** @end */

/**
 * @begin invalid-const-method-increment
 * @summary A const method cannot increment a member.
 */
class ConstMutationProbe
{
	int Value = 0;

	void Mutate() const
	{
		Value++;
	}
}
/** @end */

/**
 * @begin invalid-const-value-parameter-mutation
 * @summary Assigning to a const value parameter is rejected: the parameter is const for the whole body, so it cannot be used as a scratch variable. This file is the illegal program itself; do not drop the const to make it compile.
 */
void Test(const int Value)
{
	Value = 2;
}
/** @end */

/**
 * @begin invalid-const-param-compound
 * @summary A const value parameter cannot be the target of a compound assignment.
 */
void Test(const int Value)
{
	Value += 1;
}
/** @end */

/**
 * @begin invalid-const-param-increment
 * @summary A const value parameter cannot be incremented.
 */
void Test(const int Value)
{
	Value++;
}
/** @end */
