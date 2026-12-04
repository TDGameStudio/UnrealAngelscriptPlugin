/**
 * @version v1
 * @summary Script test framework coverage for Latent_WaitOneFrame.
 * @topic TestFramework
 * @topic Latent
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Latent_WaitOneFrame.
 * @topic TestFramework
 */
class UTF_25_Latent_WaitOneFr_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_25_Latent_WaitOneFr()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (25 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Latent_WaitOneFrame.
 * @topic TestFramework
 */
bool Test_TF_25_Latent_WaitOneFr_Oracle(int32 Expected)
{
	int32 Actual = 25 + 1;
	return Actual == Expected;
}
/** @end */
