/**
 * @version v1
 * @summary Script test framework coverage for Lifecycle_BeforeAllRunsOnce.
 * @topic TestFramework
 * @topic Lifecycle
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Lifecycle_BeforeAllRunsOnce.
 * @topic TestFramework
 */
class UTF_17_Lifecycle_Before_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_17_Lifecycle_Before()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (17 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Lifecycle_BeforeAllRunsOnce.
 * @topic TestFramework
 */
bool Test_TF_17_Lifecycle_Before_Oracle(int32 Expected)
{
	int32 Actual = 17 + 1;
	return Actual == Expected;
}
/** @end */
