/**
 * @version v1
 * @summary Script test framework coverage for Oracle_SelfHostedFailCount.
 * @topic TestFramework
 * @topic Oracle
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Oracle_SelfHostedFailCount.
 * @topic TestFramework
 */
class UTF_46_Oracle_SelfHoste_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_46_Oracle_SelfHoste()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (46 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Oracle_SelfHostedFailCount.
 * @topic TestFramework
 */
bool Test_TF_46_Oracle_SelfHoste_Oracle(int32 Expected)
{
	int32 Actual = 46 + 1;
	return Actual == Expected;
}
/** @end */
