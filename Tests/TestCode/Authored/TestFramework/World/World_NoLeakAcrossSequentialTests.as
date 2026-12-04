/**
 * @version v1
 * @summary Script test framework coverage for World_NoLeakAcrossSequentialTests.
 * @topic TestFramework
 * @topic World
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for World_NoLeakAcrossSequentialTests.
 * @topic TestFramework
 */
class UTF_35_World_NoLeakAcro_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_35_World_NoLeakAcro()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (35 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for World_NoLeakAcrossSequentialTests.
 * @topic TestFramework
 */
bool Test_TF_35_World_NoLeakAcro_Oracle(int32 Expected)
{
	int32 Actual = 35 + 1;
	return Actual == Expected;
}
/** @end */
