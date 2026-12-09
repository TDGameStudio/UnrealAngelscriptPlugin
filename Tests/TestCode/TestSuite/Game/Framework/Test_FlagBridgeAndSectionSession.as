/**
 * @summary AngelscriptTestFlags and BeforeAll/AfterAll section session isolation.
 * @topic TestSuite, GameHost
 */

UCLASS(meta=(AngelscriptTestFlags="ClientContext;ProductFilter"))
class UTestSourceFlagBridgeClientSectionSuite : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void VerifyClientSectionLeaf()
	{
		AssertTrue(true, "TS-FW-AUTOMATION-001 client section payload");
	}
}

UCLASS(meta=(AngelscriptTestFlags="EditorContext;EngineFilter"))
class UTestSourceFlagBridgeAndSectionSessionSuite : UAngelscriptTestSuite
{
	int SuiteScopeValue = 0;
	int LeafToken = 0;

	UFUNCTION(BlueprintOverride)
	void BeforeAll()
	{
		SuiteScopeValue = 100;
	}

	UFUNCTION(meta=(AngelscriptTest))
	void VerifyFlagBridgeAndSectionSession()
	{
		AssertEquals(0, SuiteScopeValue, "TS-FW-AUTOMATION-001 first leaf saw session state");
		LeafToken = 1;
	}

	UFUNCTION(meta=(AngelscriptTest))
	void VerifySecondSectionLeaf()
	{
		AssertEquals(0, SuiteScopeValue, "TS-FW-AUTOMATION-001 second leaf saw session state");
		AssertEquals(0, LeafToken, "TS-FW-AUTOMATION-001 second leaf shared first instance");
		LeafToken = 2;
	}

	UFUNCTION(BlueprintOverride)
	void AfterAll()
	{
		SuiteScopeValue = 0;
	}
}
