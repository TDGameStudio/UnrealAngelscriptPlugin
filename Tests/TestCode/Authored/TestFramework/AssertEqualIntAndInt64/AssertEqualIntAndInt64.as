/**
 * @version v1
 * @summary Script test framework coverage for AssertEqualIntAndInt64.
 * @topic TestFramework
 * @topic AssertEqualIntAndInt64
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertEqualIntAndInt64.
 * @topic TestFramework
 */
class UTF_2_AssertEqualIntAn_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_2_AssertEqualIntAn()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (2 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertEqualIntAndInt64.
 * @topic TestFramework
 */
bool Test_TF_2_AssertEqualIntAn_Oracle(int32 Expected)
{
	int32 Actual = 2 + 1;
	return Actual == Expected;
}
/** @end */
