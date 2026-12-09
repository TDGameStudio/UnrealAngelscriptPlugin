class UCoreAssertionsSmokeSuite : UAngelscriptTestSuite
{
	int BeforeAllCount = 0;
	int BeforeEachCount = 0;
	int BaseValue = 0;

	UFUNCTION(BlueprintOverride)
	void BeforeAll()
	{
		BeforeAllCount += 1;
	}

	UFUNCTION(BlueprintOverride)
	void BeforeEach()
	{
		BeforeEachCount += 1;
		BaseValue = 10;
	}

	int Test_IgnoredNonVoidHelper()
	{
		return 42;
	}

	void Test_IgnoredParameterizedHelper(int Value)
	{
		BaseValue += Value;
	}

	void Helper_DivideByZero()
	{
		int Zero = 0;
		int Crash = 10 / Zero;
	}

	void Test_AutoDiscoveredArithmeticAndNear()
	{
		AssertEquals(1, BeforeEachCount, "BeforeEach runs once per leaf");
		AssertEquals(15, BaseValue + 5, "Basic integer addition");
		AssertNear(15.0f, 10.0f * 1.5f, 0.001f, "Float32 near");
		AssertNear(3.14159, 3.14158, 0.001, "Float64 near");
		AssertEquals(42, Test_IgnoredNonVoidHelper(), "Helper remains callable");
	}

	void Test_AssertThrowsCatchesScriptException()
	{
		AssertThrows(FName("Helper_DivideByZero"), "Divide by zero", "Integer divide by zero throws");
	}

	UFUNCTION(meta=(AngelscriptTest))
	void ExplicitMetaTestStillWorks()
	{
		AssertTrue(BeforeEachCount >= 1, "BeforeEach ran");
		AssertFalse(BaseValue == 0, "BaseValue initialized");
	}
}
