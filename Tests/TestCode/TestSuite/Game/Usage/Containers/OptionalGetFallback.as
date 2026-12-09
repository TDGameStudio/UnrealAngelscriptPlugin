/**
 * @summary TOptional.Get returns the value when set and the fallback when unset.
 * @topic TestSuite, GameHost
 */

UCLASS(meta=(AngelscriptTestFlags="EditorContext;EngineFilter"))
class UOptionalGetFallbackScriptTests : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void GetReturnsValueWhenSet()
	{
		TOptional<int> Opt;
		Opt.Set(42);
		AssertEquals(42, Opt.Get(7));
		AssertTrue(Opt.IsSet());
	}

	UFUNCTION(meta=(AngelscriptTest))
	void GetReturnsFallbackWhenUnset()
	{
		TOptional<int> Opt;
		AssertFalse(Opt.IsSet());
		AssertEquals(7, Opt.Get(7));
		AssertFalse(Opt.IsSet());
	}
}
