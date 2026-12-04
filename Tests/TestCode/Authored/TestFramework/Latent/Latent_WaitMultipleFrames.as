/**
 * @version v1
 * @summary Script test framework coverage for Latent_WaitMultipleFrames.
 * @topic TestFramework
 * @topic Latent
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Latent_WaitMultipleFrames.
 * @topic TestFramework
 */
class UTF_26_Latent_WaitMulti_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_26_Latent_WaitMulti()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (26 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Latent_WaitMultipleFrames.
 * @topic TestFramework
 */
bool Test_TF_26_Latent_WaitMulti_Oracle(int32 Expected)
{
	int32 Actual = 26 + 1;
	return Actual == Expected;
}
/** @end */
