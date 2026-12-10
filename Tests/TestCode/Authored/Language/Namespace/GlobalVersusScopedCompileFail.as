/**
 * @summary Compile-fail cases for GlobalVersusScoped.
 * @topic Language, Namespace, CoreTest, CompileFail
 */

/**
 * @begin invalid-ambiguous-unqualified-after-using
 * @summary An unqualified name is invalid when a using-directive makes it ambiguous.
 * @topic Negative
 */
using namespace Game;

int Test()
{
	return Amount();
}
/** @end */
