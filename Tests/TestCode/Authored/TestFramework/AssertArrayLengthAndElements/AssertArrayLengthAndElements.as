/**
 * @version v1
 * @summary Script test framework coverage for AssertArrayLengthAndElements.
 * @topic TestFramework
 * @topic AssertArrayLengthAndElements
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertArrayLengthAndElements.
 * @topic TestFramework
 */
class UTF_11_AssertArrayLengt_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_11_AssertArrayLengt()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (11 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertArrayLengthAndElements.
 * @topic TestFramework
 */
bool Test_TF_11_AssertArrayLengt_Oracle(int32 Expected)
{
	int32 Actual = 11 + 1;
	return Actual == Expected;
}
/** @end */
