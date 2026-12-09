/**
 * @version v1
 * @summary FLinearColor constructors and named constants as Suite usage.
 * @topic TestFramework
 */
/**
 * @version root
 * @summary FLinearColor constructors and named constants as Suite usage.
 * @topic Baseline
 */
UCLASS(meta=(AngelscriptTestFlags="EditorContext;EngineFilter"))
class ULinearColorConstructionScriptTests : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void DefaultIsBlackOpaque()
	{
		FLinearColor DefaultColor = FLinearColor();
		AssertEquals(0.0f, DefaultColor.R);
		AssertEquals(0.0f, DefaultColor.G);
		AssertEquals(0.0f, DefaultColor.B);
		AssertEquals(1.0f, DefaultColor.A);
	}

	UFUNCTION(meta=(AngelscriptTest))
	void FourParamAndWhite()
	{
		FLinearColor Four = FLinearColor(0.5f, 0.6f, 0.7f, 0.8f);
		AssertEquals(0.5f, Four.R);
		AssertEquals(0.6f, Four.G);
		AssertEquals(0.7f, Four.B);
		AssertEquals(0.8f, Four.A);
		AssertEquals(1.0f, FLinearColor::White.R);
		AssertEquals(1.0f, FLinearColor::White.G);
		AssertEquals(1.0f, FLinearColor::White.B);
		AssertEquals(1.0f, FLinearColor::White.A);
	}
}
/** @end */
