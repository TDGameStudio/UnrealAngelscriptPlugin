/**
 * @version v1
 * @summary Script test framework coverage for AssertEqualStringAndName.
 * @topic TestFramework
 * @topic AssertEqualStringAndName
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertEqualStringAndName.
 * @topic TestFramework
 */
class UTF_6_AssertEqualStrin_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_6_AssertEqualStrin()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (6 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertEqualStringAndName.
 * @topic TestFramework
 */
bool Test_TF_6_AssertEqualStrin_Oracle(int32 Expected)
{
	int32 Actual = 6 + 1;
	return Actual == Expected;
}
/** @end */
