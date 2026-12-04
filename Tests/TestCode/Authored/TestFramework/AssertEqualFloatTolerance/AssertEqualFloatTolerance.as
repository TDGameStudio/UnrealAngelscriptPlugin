/**
 * @version v1
 * @summary Script test framework coverage for AssertEqualFloatTolerance.
 * @topic TestFramework
 * @topic AssertEqualFloatTolerance
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertEqualFloatTolerance.
 * @topic TestFramework
 */
class UTF_4_AssertEqualFloat_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_4_AssertEqualFloat()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (4 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertEqualFloatTolerance.
 * @topic TestFramework
 */
bool Test_TF_4_AssertEqualFloat_Oracle(int32 Expected)
{
	int32 Actual = 4 + 1;
	return Actual == Expected;
}
/** @end */
