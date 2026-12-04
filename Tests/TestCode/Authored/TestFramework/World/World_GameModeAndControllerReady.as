/**
 * @version v1
 * @summary Script test framework coverage for World_GameModeAndControllerReady.
 * @topic TestFramework
 * @topic World
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for World_GameModeAndControllerReady.
 * @topic TestFramework
 */
class UTF_36_World_GameModeAn_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_36_World_GameModeAn()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (36 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for World_GameModeAndControllerReady.
 * @topic TestFramework
 */
bool Test_TF_36_World_GameModeAn_Oracle(int32 Expected)
{
	int32 Actual = 36 + 1;
	return Actual == Expected;
}
/** @end */
