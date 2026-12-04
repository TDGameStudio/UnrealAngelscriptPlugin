/**
 * @version v1
 * @summary Cross-cutting SyntaxXReload orthogonal plane fixture 02.
 * @topic CrossCutting
 * @topic SyntaxXReload
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXReload_02.
 * @topic CrossCutting
 */
class UCC_22_SyntaxXRel_02_Node : UObject
{
	UPROPERTY()
	int32 Factor = 22;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_22_SyntaxXRel_02_V1() { return UCC_22_SyntaxXRel_02_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for SyntaxXReload_02.
 * @topic CrossCutting
 */
class UCC_22_SyntaxXRel_02_Node : UObject
{
	UPROPERTY()
	int32 Factor = 32;
	UPROPERTY()
	int32 Offset = 2;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_22_SyntaxXRel_02_V2() { return UCC_22_SyntaxXRel_02_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for SyntaxXReload_02.
 * @topic CrossCutting
 */
class UCC_22_SyntaxXRel_02_Node : UObject
{
	UPROPERTY()
	int32 Factor = 42;
	UPROPERTY()
	int32 Offset = 3;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_22_SyntaxXRel_02_V3() { return UCC_22_SyntaxXRel_02_Node::StaticClass() != nullptr; }
/** @end */
