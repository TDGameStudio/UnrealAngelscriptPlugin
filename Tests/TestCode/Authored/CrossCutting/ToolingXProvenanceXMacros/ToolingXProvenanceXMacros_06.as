/**
 * @version v1
 * @summary Cross-cutting ToolingXProvenanceXMacros orthogonal plane fixture 06.
 * @topic CrossCutting
 * @topic ToolingXProvenanceXMacros
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ToolingXProvenanceXMacros_06.
 * @topic CrossCutting
 */
class UCC_126_ToolingXPr_06_Node : UObject
{
	UPROPERTY()
	int32 Factor = 126;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_126_ToolingXPr_06_V1() { return UCC_126_ToolingXPr_06_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ToolingXProvenanceXMacros_06.
 * @topic CrossCutting
 */
int32 Run_CC_126_ToolingXPr_06_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 126;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ToolingXProvenanceXMacros_06.
 * @topic CrossCutting
 */
struct FCC_126_ToolingXPr_06_Payload { int32 A = 126; float64 B = 126.25; }
bool Run_CC_126_ToolingXPr_06_Struct()
{
	FCC_126_ToolingXPr_06_Payload P;
	return P.A == 126 && Math::IsNearlyEqual(P.B, 126.25);
}
/** @end */
