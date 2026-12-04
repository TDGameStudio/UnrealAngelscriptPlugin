/**
 * @version v1
 * @summary Cross-cutting ToolingXProvenanceXMacros orthogonal plane fixture 04.
 * @topic CrossCutting
 * @topic ToolingXProvenanceXMacros
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ToolingXProvenanceXMacros_04.
 * @topic CrossCutting
 */
class UCC_124_ToolingXPr_04_Node : UObject
{
	UPROPERTY()
	int32 Factor = 124;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_124_ToolingXPr_04_V1() { return UCC_124_ToolingXPr_04_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ToolingXProvenanceXMacros_04.
 * @topic CrossCutting
 */
int32 Run_CC_124_ToolingXPr_04_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 124;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ToolingXProvenanceXMacros_04.
 * @topic CrossCutting
 */
struct FCC_124_ToolingXPr_04_Payload { int32 A = 124; float64 B = 124.25; }
bool Run_CC_124_ToolingXPr_04_Struct()
{
	FCC_124_ToolingXPr_04_Payload P;
	return P.A == 124 && Math::IsNearlyEqual(P.B, 124.25);
}
/** @end */
