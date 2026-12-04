/**
 * @version v1
 * @summary Cross-cutting TestFrameworkXHotReloadXPIE orthogonal plane fixture 05.
 * @topic CrossCutting
 * @topic TestFrameworkXHotReloadXPIE
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for TestFrameworkXHotReloadXPIE_05.
 * @topic CrossCutting
 */
class UCC_145_TestFramew_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 145;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_145_TestFramew_05_V1() { return UCC_145_TestFramew_05_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for TestFrameworkXHotReloadXPIE_05.
 * @topic CrossCutting
 */
class UCC_145_TestFramew_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 155;
	UPROPERTY()
	int32 Offset = 5;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_145_TestFramew_05_V2() { return UCC_145_TestFramew_05_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for TestFrameworkXHotReloadXPIE_05.
 * @topic CrossCutting
 */
class UCC_145_TestFramew_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 165;
	UPROPERTY()
	int32 Offset = 6;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_145_TestFramew_05_V3() { return UCC_145_TestFramew_05_Node::StaticClass() != nullptr; }
/** @end */
