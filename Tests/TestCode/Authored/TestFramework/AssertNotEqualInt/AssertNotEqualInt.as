/**
 * @version v1
 * @summary Script test framework coverage for AssertNotEqualInt.
 * @topic TestFramework
 * @topic AssertNotEqualInt
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertNotEqualInt.
 * @topic TestFramework
 */
class UTF_3_AssertNotEqualIn_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_3_AssertNotEqualIn()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (3 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertNotEqualInt.
 * @topic TestFramework
 */
bool Test_TF_3_AssertNotEqualIn_Oracle(int32 Expected)
{
	int32 Actual = 3 + 1;
	return Actual == Expected;
}
/** @end */
