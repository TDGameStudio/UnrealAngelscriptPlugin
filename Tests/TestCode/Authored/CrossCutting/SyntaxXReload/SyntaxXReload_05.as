/**
 * @version v1
 * @summary Cross-cutting SyntaxXReload orthogonal plane fixture 05.
 * @topic CrossCutting
 * @topic SyntaxXReload
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXReload_05.
 * @topic CrossCutting
 */
class UCC_25_SyntaxXRel_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 25;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_25_SyntaxXRel_05_V1() { return UCC_25_SyntaxXRel_05_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for SyntaxXReload_05.
 * @topic CrossCutting
 */
class UCC_25_SyntaxXRel_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 35;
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
bool Verify_CC_25_SyntaxXRel_05_V2() { return UCC_25_SyntaxXRel_05_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for SyntaxXReload_05.
 * @topic CrossCutting
 */
class UCC_25_SyntaxXRel_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 45;
	UPROPERTY()
	int32 Offset = 6;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_25_SyntaxXRel_05_V3() { return UCC_25_SyntaxXRel_05_Node::StaticClass() != nullptr; }
/** @end */
