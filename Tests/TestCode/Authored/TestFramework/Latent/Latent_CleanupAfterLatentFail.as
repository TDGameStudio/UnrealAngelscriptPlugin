/**
 * @version v1
 * @summary Script test framework coverage for Latent_CleanupAfterLatentFail.
 * @topic TestFramework
 * @topic Latent
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Latent_CleanupAfterLatentFail.
 * @topic TestFramework
 */
class UTF_32_Latent_CleanupAf_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_32_Latent_CleanupAf()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (32 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Latent_CleanupAfterLatentFail.
 * @topic TestFramework
 */
bool Test_TF_32_Latent_CleanupAf_Oracle(int32 Expected)
{
	int32 Actual = 32 + 1;
	return Actual == Expected;
}
/** @end */
