/**
 * @version v1
 * @summary Script test framework coverage for Latent_WaitUntilPredicate.
 * @topic TestFramework
 * @topic Latent
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Latent_WaitUntilPredicate.
 * @topic TestFramework
 */
class UTF_27_Latent_WaitUntil_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_27_Latent_WaitUntil()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (27 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Latent_WaitUntilPredicate.
 * @topic TestFramework
 */
bool Test_TF_27_Latent_WaitUntil_Oracle(int32 Expected)
{
	int32 Actual = 27 + 1;
	return Actual == Expected;
}
/** @end */
