/**
 * @version v1
 * @summary FMath::Abs, Min, Max, and Clamp as Suite usage.
 * @topic TestFramework
 */
/**
 * @version root
 * @summary FMath::Abs, Min, Max, and Clamp as Suite usage.
 * @topic Baseline
 */
UCLASS(meta=(AngelscriptTestFlags="EditorContext;EngineFilter"))
class UScalarAbsMinMaxScriptTests : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void AbsOfSignedIntegers()
	{
		AssertEquals(3, FMath::Abs(int32(3)));
		AssertEquals(3, FMath::Abs(int32(-3)));
		AssertEquals(0, FMath::Abs(int32(0)));
	}

	UFUNCTION(meta=(AngelscriptTest))
	void MinAndMaxOfPair()
	{
		AssertEquals(-1, FMath::Min(int32(3), int32(-1)));
		AssertEquals(3, FMath::Max(int32(3), int32(-1)));
		AssertEquals(4, FMath::Min(int32(4), int32(4)));
		AssertEquals(5.0, FMath::Max3(1.0, 5.0, 3.0));
	}

	UFUNCTION(meta=(AngelscriptTest))
	void ClampKeepsValueInsideRange()
	{
		AssertEquals(0, FMath::Clamp(int32(-1), int32(0), int32(10)));
		AssertEquals(5, FMath::Clamp(int32(5), int32(0), int32(10)));
		AssertEquals(10, FMath::Clamp(int32(15), int32(0), int32(10)));
	}
}
/** @end */
