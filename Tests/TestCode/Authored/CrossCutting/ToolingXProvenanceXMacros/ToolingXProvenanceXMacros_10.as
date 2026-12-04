/**
 * @version v1
 * @summary Cross-cutting ToolingXProvenanceXMacros orthogonal plane fixture 10.
 * @topic CrossCutting
 * @topic ToolingXProvenanceXMacros
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ToolingXProvenanceXMacros_10.
 * @topic CrossCutting
 */
class UCC_130_ToolingXPr_10_Node : UObject
{
	UPROPERTY()
	int32 Factor = 130;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_130_ToolingXPr_10_V1() { return UCC_130_ToolingXPr_10_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ToolingXProvenanceXMacros_10.
 * @topic CrossCutting
 */
int32 Run_CC_130_ToolingXPr_10_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 130;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ToolingXProvenanceXMacros_10.
 * @topic CrossCutting
 */
struct FCC_130_ToolingXPr_10_Payload { int32 A = 130; float64 B = 130.25; }
bool Run_CC_130_ToolingXPr_10_Struct()
{
	FCC_130_ToolingXPr_10_Payload P;
	return P.A == 130 && Math::IsNearlyEqual(P.B, 130.25);
}
/** @end */
