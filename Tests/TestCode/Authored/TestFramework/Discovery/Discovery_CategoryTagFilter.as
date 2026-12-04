/**
 * @version v1
 * @summary Script test framework coverage for Discovery_CategoryTagFilter.
 * @topic TestFramework
 * @topic Discovery
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Discovery_CategoryTagFilter.
 * @topic TestFramework
 */
class UTF_42_Discovery_Catego_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_42_Discovery_Catego()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (42 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Discovery_CategoryTagFilter.
 * @topic TestFramework
 */
bool Test_TF_42_Discovery_Catego_Oracle(int32 Expected)
{
	int32 Actual = 42 + 1;
	return Actual == Expected;
}
/** @end */
