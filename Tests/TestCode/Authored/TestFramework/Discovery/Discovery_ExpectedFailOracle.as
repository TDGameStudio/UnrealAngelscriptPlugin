/**
 * @version v1
 * @summary Script test framework coverage for Discovery_ExpectedFailOracle.
 * @topic TestFramework
 * @topic Discovery
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Discovery_ExpectedFailOracle.
 * @topic TestFramework
 */
class UTF_44_Discovery_Expect_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_44_Discovery_Expect()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (44 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Discovery_ExpectedFailOracle.
 * @topic TestFramework
 */
bool Test_TF_44_Discovery_Expect_Oracle(int32 Expected)
{
	int32 Actual = 44 + 1;
	return Actual == Expected;
}
/** @end */
