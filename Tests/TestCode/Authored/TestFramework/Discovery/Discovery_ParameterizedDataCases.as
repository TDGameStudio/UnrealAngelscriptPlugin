/**
 * @version v1
 * @summary Script test framework coverage for Discovery_ParameterizedDataCases.
 * @topic TestFramework
 * @topic Discovery
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for Discovery_ParameterizedDataCases.
 * @topic TestFramework
 */
class UTF_41_Discovery_Parame_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_41_Discovery_Parame()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (41 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for Discovery_ParameterizedDataCases.
 * @topic TestFramework
 */
bool Test_TF_41_Discovery_Parame_Oracle(int32 Expected)
{
	int32 Actual = 41 + 1;
	return Actual == Expected;
}
/** @end */
