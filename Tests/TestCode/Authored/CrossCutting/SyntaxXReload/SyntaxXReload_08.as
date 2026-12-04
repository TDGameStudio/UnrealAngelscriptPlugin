/**
 * @version v1
 * @summary Cross-cutting SyntaxXReload orthogonal plane fixture 08.
 * @topic CrossCutting
 * @topic SyntaxXReload
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXReload_08.
 * @topic CrossCutting
 */
class UCC_28_SyntaxXRel_08_Node : UObject
{
	UPROPERTY()
	int32 Factor = 28;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_28_SyntaxXRel_08_V1() { return UCC_28_SyntaxXRel_08_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for SyntaxXReload_08.
 * @topic CrossCutting
 */
class UCC_28_SyntaxXRel_08_Node : UObject
{
	UPROPERTY()
	int32 Factor = 38;
	UPROPERTY()
	int32 Offset = 8;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_28_SyntaxXRel_08_V2() { return UCC_28_SyntaxXRel_08_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for SyntaxXReload_08.
 * @topic CrossCutting
 */
class UCC_28_SyntaxXRel_08_Node : UObject
{
	UPROPERTY()
	int32 Factor = 48;
	UPROPERTY()
	int32 Offset = 9;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_28_SyntaxXRel_08_V3() { return UCC_28_SyntaxXRel_08_Node::StaticClass() != nullptr; }
/** @end */
