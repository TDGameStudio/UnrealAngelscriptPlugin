/**
 * @version v1
 * @summary Script test framework coverage for Oracle_SelfHostedStackTrace.
 * @topic TestFramework
 * @topic Oracle
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Oracle_SelfHostedStackTrace.
 * @topic TestFramework
 */
class UTF_48_Oracle_SelfHoste_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_48_Oracle_SelfHoste()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (48 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Oracle_SelfHostedStackTrace.
 * @topic TestFramework
 */
bool Test_TF_48_Oracle_SelfHoste_Oracle(int32 Expected)
{
	int32 Actual = 48 + 1;
	return Actual == Expected;
}
/** @end */
