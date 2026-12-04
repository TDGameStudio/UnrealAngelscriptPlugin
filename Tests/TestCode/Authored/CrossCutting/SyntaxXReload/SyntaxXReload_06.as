/**
 * @version v1
 * @summary Cross-cutting SyntaxXReload orthogonal plane fixture 06.
 * @topic CrossCutting
 * @topic SyntaxXReload
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXReload_06.
 * @topic CrossCutting
 */
class UCC_26_SyntaxXRel_06_Node : UObject
{
	UPROPERTY()
	int32 Factor = 26;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_26_SyntaxXRel_06_V1() { return UCC_26_SyntaxXRel_06_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for SyntaxXReload_06.
 * @topic CrossCutting
 */
class UCC_26_SyntaxXRel_06_Node : UObject
{
	UPROPERTY()
	int32 Factor = 36;
	UPROPERTY()
	int32 Offset = 6;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_26_SyntaxXRel_06_V2() { return UCC_26_SyntaxXRel_06_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for SyntaxXReload_06.
 * @topic CrossCutting
 */
class UCC_26_SyntaxXRel_06_Node : UObject
{
	UPROPERTY()
	int32 Factor = 46;
	UPROPERTY()
	int32 Offset = 7;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_26_SyntaxXRel_06_V3() { return UCC_26_SyntaxXRel_06_Node::StaticClass() != nullptr; }
/** @end */
