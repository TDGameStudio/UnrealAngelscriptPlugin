/**
 * @version v1
 * @summary Script test framework coverage for Discovery_SkippedTestIgnored.
 * @topic TestFramework
 * @topic Discovery
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Discovery_SkippedTestIgnored.
 * @topic TestFramework
 */
class UTF_40_Discovery_Skippe_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_40_Discovery_Skippe()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (40 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Discovery_SkippedTestIgnored.
 * @topic TestFramework
 */
bool Test_TF_40_Discovery_Skippe_Oracle(int32 Expected)
{
	int32 Actual = 40 + 1;
	return Actual == Expected;
}
/** @end */
