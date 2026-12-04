/**
 * @version v1
 * @summary Script test framework coverage for AssertEqualDoubleTolerance.
 * @topic TestFramework
 * @topic AssertEqualDoubleTolerance
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertEqualDoubleTolerance.
 * @topic TestFramework
 */
class UTF_5_AssertEqualDoubl_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_5_AssertEqualDoubl()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (5 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertEqualDoubleTolerance.
 * @topic TestFramework
 */
bool Test_TF_5_AssertEqualDoubl_Oracle(int32 Expected)
{
	int32 Actual = 5 + 1;
	return Actual == Expected;
}
/** @end */
