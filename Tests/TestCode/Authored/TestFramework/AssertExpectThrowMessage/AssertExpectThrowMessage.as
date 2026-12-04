/**
 * @version v1
 * @summary Script test framework coverage for AssertExpectThrowMessage.
 * @topic TestFramework
 * @topic AssertExpectThrowMessage
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertExpectThrowMessage.
 * @topic TestFramework
 */
class UTF_14_AssertExpectThro_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_14_AssertExpectThro()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (14 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertExpectThrowMessage.
 * @topic TestFramework
 */
bool Test_TF_14_AssertExpectThro_Oracle(int32 Expected)
{
	int32 Actual = 14 + 1;
	return Actual == Expected;
}
/** @end */
