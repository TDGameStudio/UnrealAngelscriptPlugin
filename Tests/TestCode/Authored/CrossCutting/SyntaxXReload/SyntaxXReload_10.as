/**
 * @version v1
 * @summary Cross-cutting SyntaxXReload orthogonal plane fixture 10.
 * @topic CrossCutting
 * @topic SyntaxXReload
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXReload_10.
 * @topic CrossCutting
 */
class UCC_30_SyntaxXRel_10_Node : UObject
{
	UPROPERTY()
	int32 Factor = 30;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_30_SyntaxXRel_10_V1() { return UCC_30_SyntaxXRel_10_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for SyntaxXReload_10.
 * @topic CrossCutting
 */
class UCC_30_SyntaxXRel_10_Node : UObject
{
	UPROPERTY()
	int32 Factor = 40;
	UPROPERTY()
	int32 Offset = 10;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_30_SyntaxXRel_10_V2() { return UCC_30_SyntaxXRel_10_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for SyntaxXReload_10.
 * @topic CrossCutting
 */
class UCC_30_SyntaxXRel_10_Node : UObject
{
	UPROPERTY()
	int32 Factor = 50;
	UPROPERTY()
	int32 Offset = 11;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_30_SyntaxXRel_10_V3() { return UCC_30_SyntaxXRel_10_Node::StaticClass() != nullptr; }
/** @end */
