/**
 * @version v1
 * @summary Cross-cutting ToolingXProvenanceXMacros orthogonal plane fixture 05.
 * @topic CrossCutting
 * @topic ToolingXProvenanceXMacros
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ToolingXProvenanceXMacros_05.
 * @topic CrossCutting
 */
class UCC_125_ToolingXPr_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 125;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_125_ToolingXPr_05_V1() { return UCC_125_ToolingXPr_05_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ToolingXProvenanceXMacros_05.
 * @topic CrossCutting
 */
int32 Run_CC_125_ToolingXPr_05_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 125;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ToolingXProvenanceXMacros_05.
 * @topic CrossCutting
 */
struct FCC_125_ToolingXPr_05_Payload { int32 A = 125; float64 B = 125.25; }
bool Run_CC_125_ToolingXPr_05_Struct()
{
	FCC_125_ToolingXPr_05_Payload P;
	return P.A == 125 && Math::IsNearlyEqual(P.B, 125.25);
}
/** @end */
