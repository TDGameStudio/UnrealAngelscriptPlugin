/**
 * @summary TOptional Set, IsSet, GetValue, and Reset as Suite usage.
 * @topic TestSuite, GameHost
 */

UCLASS(meta=(AngelscriptTestFlags="EditorContext;EngineFilter"))
class UOptionalSetAndGetScriptTests : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void SetStoresValueAndMarksSet()
	{
		TOptional<int> Opt;
		AssertFalse(Opt.IsSet());
		Opt.Set(42);
		AssertTrue(Opt.IsSet());
		AssertEquals(42, Opt.GetValue());
	}

	UFUNCTION(meta=(AngelscriptTest))
	void ResetUnsetsAfterSet()
	{
		TOptional<int> Opt;
		Opt.Set(42);
		AssertTrue(Opt.IsSet());
		Opt.Reset();
		AssertFalse(Opt.IsSet());
		Opt.Set(7);
		AssertTrue(Opt.IsSet());
		AssertEquals(7, Opt.GetValue());
	}
}
