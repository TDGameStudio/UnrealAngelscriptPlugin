class UExpectErrorSmokeSuite : UAngelscriptTestSuite
{
	void Helper_ExplicitThrow()
	{
		Throw("IntentionalScriptSuiteThrow");
	}

	void Helper_ConditionalThrow()
	{
		ThrowIf(true, "ConditionalScriptSuiteThrow");
	}

	void Test_ThrowAndThrowIfContracts()
	{
		ThrowIf(false, "ShouldNotThrow");
		AssertThrows(FName("Helper_ExplicitThrow"), "IntentionalScriptSuiteThrow");
		AssertThrows(FName("Helper_ConditionalThrow"), "ConditionalScriptSuiteThrow");
	}
}
