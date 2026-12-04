/**
 * @version v1
 * @summary Script test framework coverage for HotReload_UpdateBeforeEachHook.
 * @topic TestFramework
 * @topic HotReload
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for HotReload_UpdateBeforeEachHook.
 * @topic TestFramework
 */
class UTF_53_HotReload_Update_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_53_HotReload_Update()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (53 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for HotReload_UpdateBeforeEachHook.
 * @topic TestFramework
 */
bool Test_TF_53_HotReload_Update_Oracle(int32 Expected)
{
	int32 Actual = 53 + 1;
	return Actual == Expected;
}
/** @end */
/**
 * @begin suite-v2-reloaded
 * @parent suite-v1
 * @summary HotReloaded test suite revision for HotReload_UpdateBeforeEachHook.
 * @topic TestFramework
 */
class UTF_53_HotReload_Update_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	int32 ReloadGen = 2;
	void BeforeEach() { SetupCount += ReloadGen; }
	void AfterEach() { TeardownCount += ReloadGen; }
	bool Test_TF_53_HotReload_Update()
	{
		BeforeEach();
		bool bOk = (SetupCount == 2) && (ReloadGen == 2);
		AfterEach();
		return bOk && TeardownCount == 2;
	}
}
/** @end */
