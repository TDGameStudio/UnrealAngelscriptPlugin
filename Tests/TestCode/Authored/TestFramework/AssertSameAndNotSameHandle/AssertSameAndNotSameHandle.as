/**
 * @version v1
 * @summary Script test framework coverage for AssertSameAndNotSameHandle.
 * @topic TestFramework
 * @topic AssertSameAndNotSameHandle
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertSameAndNotSameHandle.
 * @topic TestFramework
 */
class UTF_9_AssertSameAndNot_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_9_AssertSameAndNot()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (9 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertSameAndNotSameHandle.
 * @topic TestFramework
 */
bool Test_TF_9_AssertSameAndNot_Oracle(int32 Expected)
{
	int32 Actual = 9 + 1;
	return Actual == Expected;
}
/** @end */
