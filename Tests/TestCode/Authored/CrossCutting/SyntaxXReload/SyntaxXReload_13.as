/**
 * @version v1
 * @summary Cross-cutting SyntaxXReload orthogonal plane fixture 13.
 * @topic CrossCutting
 * @topic SyntaxXReload
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXReload_13.
 * @topic CrossCutting
 */
class UCC_33_SyntaxXRel_13_Node : UObject
{
	UPROPERTY()
	int32 Factor = 33;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_33_SyntaxXRel_13_V1() { return UCC_33_SyntaxXRel_13_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for SyntaxXReload_13.
 * @topic CrossCutting
 */
class UCC_33_SyntaxXRel_13_Node : UObject
{
	UPROPERTY()
	int32 Factor = 43;
	UPROPERTY()
	int32 Offset = 13;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_33_SyntaxXRel_13_V2() { return UCC_33_SyntaxXRel_13_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for SyntaxXReload_13.
 * @topic CrossCutting
 */
class UCC_33_SyntaxXRel_13_Node : UObject
{
	UPROPERTY()
	int32 Factor = 53;
	UPROPERTY()
	int32 Offset = 14;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_33_SyntaxXRel_13_V3() { return UCC_33_SyntaxXRel_13_Node::StaticClass() != nullptr; }
/** @end */
