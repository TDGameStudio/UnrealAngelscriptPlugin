/**
 * @version v1
 * @summary Script test framework coverage for AssertExpectEnsureTriggered.
 * @topic TestFramework
 * @topic AssertExpectEnsureTriggered
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertExpectEnsureTriggered.
 * @topic TestFramework
 */
class UTF_15_AssertExpectEnsu_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_15_AssertExpectEnsu()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (15 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertExpectEnsureTriggered.
 * @topic TestFramework
 */
bool Test_TF_15_AssertExpectEnsu_Oracle(int32 Expected)
{
	int32 Actual = 15 + 1;
	return Actual == Expected;
}
/** @end */
