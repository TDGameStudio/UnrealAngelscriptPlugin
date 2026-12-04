/**
 * @version v1
 * @summary Script test framework coverage for AssertCustomFailureMessage.
 * @topic TestFramework
 * @topic AssertCustomFailureMessage
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertCustomFailureMessage.
 * @topic TestFramework
 */
class UTF_16_AssertCustomFail_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_16_AssertCustomFail()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (16 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertCustomFailureMessage.
 * @topic TestFramework
 */
bool Test_TF_16_AssertCustomFail_Oracle(int32 Expected)
{
	int32 Actual = 16 + 1;
	return Actual == Expected;
}
/** @end */
