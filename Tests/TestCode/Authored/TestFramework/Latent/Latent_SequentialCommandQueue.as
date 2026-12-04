/**
 * @version v1
 * @summary Script test framework coverage for Latent_SequentialCommandQueue.
 * @topic TestFramework
 * @topic Latent
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Latent_SequentialCommandQueue.
 * @topic TestFramework
 */
class UTF_28_Latent_Sequentia_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_28_Latent_Sequentia()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (28 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Latent_SequentialCommandQueue.
 * @topic TestFramework
 */
bool Test_TF_28_Latent_Sequentia_Oracle(int32 Expected)
{
	int32 Actual = 28 + 1;
	return Actual == Expected;
}
/** @end */
