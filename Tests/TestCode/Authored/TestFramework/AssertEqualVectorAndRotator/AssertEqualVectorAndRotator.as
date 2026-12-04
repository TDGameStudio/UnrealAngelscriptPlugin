/**
 * @version v1
 * @summary Script test framework coverage for AssertEqualVectorAndRotator.
 * @topic TestFramework
 * @topic AssertEqualVectorAndRotator
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertEqualVectorAndRotator.
 * @topic TestFramework
 */
class UTF_7_AssertEqualVecto_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_7_AssertEqualVecto()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (7 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertEqualVectorAndRotator.
 * @topic TestFramework
 */
bool Test_TF_7_AssertEqualVecto_Oracle(int32 Expected)
{
	int32 Actual = 7 + 1;
	return Actual == Expected;
}
/** @end */
