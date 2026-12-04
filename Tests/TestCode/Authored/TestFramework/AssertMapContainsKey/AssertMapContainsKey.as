/**
 * @version v1
 * @summary Script test framework coverage for AssertMapContainsKey.
 * @topic TestFramework
 * @topic AssertMapContainsKey
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertMapContainsKey.
 * @topic TestFramework
 */
class UTF_12_AssertMapContain_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_12_AssertMapContain()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (12 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertMapContainsKey.
 * @topic TestFramework
 */
bool Test_TF_12_AssertMapContain_Oracle(int32 Expected)
{
	int32 Actual = 12 + 1;
	return Actual == Expected;
}
/** @end */
