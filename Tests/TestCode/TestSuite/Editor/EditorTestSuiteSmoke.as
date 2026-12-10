/**
 * @summary Editor-hosted UAngelscriptTestSuite starter smoke suite.
 * @topic TestSuite, EditorTest
 */

UCLASS(meta=(AngelscriptTestFlags="EditorContext;EngineFilter"))
class UEditorTestSuiteSmoke : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void Test_EditorSuiteDiscoverySmoke()
	{
		AssertTrue(true, "Editor TestSuite smoke check");
	}
}
