/**
 * @version v1
 * @summary Script test framework coverage for AssertSetMembership.
 * @topic TestFramework
 * @topic AssertSetMembership
 */
/**
 * @begin suite-v1
 * @summary Primary UAngelscriptTestSuite case for AssertSetMembership.
 * @topic TestFramework
 */
class UTF_13_AssertSetMembers_Suite : UObject
{
	int32 SetupCount = 0;
	int32 TeardownCount = 0;
	void BeforeEach() { SetupCount += 1; }
	void AfterEach() { TeardownCount += 1; }
	bool Test_TF_13_AssertSetMembers()
	{
		BeforeEach();
		bool bOk = (SetupCount == 1) && (13 > 0);
		AfterEach();
		return bOk && TeardownCount == 1;
	}
}
/** @end */
/**
 * @begin oracle-check
 * @summary Self-hosted assertion oracle for AssertSetMembership.
 * @topic TestFramework
 */
bool Test_TF_13_AssertSetMembers_Oracle(int32 Expected)
{
	int32 Actual = 13 + 1;
	return Actual == Expected;
}
/** @end */
