/**
 * @summary Compile-fail cases for QualifiedName.
 * @topic Language, Namespace, CoreTest, CompileFail
 */

/**
 * @begin invalid-unknown-qualifier
 * @summary A qualifier that names no namespace is invalid.
 * @topic Negative
 */
int Test()
{
	return Missing::Offset();
}
/** @end */

/**
 * @begin invalid-namespace-anonymous
 * @summary Compile-rejection form retained from legacy namespace anonymous.
 * @topic Negative
 */
namespace
{
	int X;
}
/** @end */

/**
 * @begin invalid-namespace-missing-member
 * @summary Compile-rejection form retained from legacy namespace missing member.
 * @topic Negative, Deferred
 */
int X = 1;
/** @end */

/**
 * @begin invalid-namespace-undeclared
 * @summary Compile-rejection form retained from legacy namespace undeclared.
 * @topic Negative
 */
void Test()
{
	int X = FakeNamespace::Value;
}
/** @end */

/**
 * @begin invalid-namespace-using-directive
 * @summary Compile-rejection form retained from legacy namespace using directive.
 * @topic Negative, Deferred
 */
int Add(int A, int B)
	{
		return A + B;
	}
/** @end */
