/**
 * @version v1
 * @summary Cross-cutting ToolingXProvenanceXMacros orthogonal plane fixture 07.
 * @topic CrossCutting
 * @topic ToolingXProvenanceXMacros
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ToolingXProvenanceXMacros_07.
 * @topic CrossCutting
 */
class UCC_127_ToolingXPr_07_Node : UObject
{
	UPROPERTY()
	int32 Factor = 127;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_127_ToolingXPr_07_V1() { return UCC_127_ToolingXPr_07_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ToolingXProvenanceXMacros_07.
 * @topic CrossCutting
 */
int32 Run_CC_127_ToolingXPr_07_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 127;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ToolingXProvenanceXMacros_07.
 * @topic CrossCutting
 */
struct FCC_127_ToolingXPr_07_Payload { int32 A = 127; float64 B = 127.25; }
bool Run_CC_127_ToolingXPr_07_Struct()
{
	FCC_127_ToolingXPr_07_Payload P;
	return P.A == 127 && Math::IsNearlyEqual(P.B, 127.25);
}
/** @end */
