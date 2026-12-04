/**
 * @version v1
 * @summary Cross-cutting ToolingXProvenanceXMacros orthogonal plane fixture 03.
 * @topic CrossCutting
 * @topic ToolingXProvenanceXMacros
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ToolingXProvenanceXMacros_03.
 * @topic CrossCutting
 */
class UCC_123_ToolingXPr_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 123;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_123_ToolingXPr_03_V1() { return UCC_123_ToolingXPr_03_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ToolingXProvenanceXMacros_03.
 * @topic CrossCutting
 */
int32 Run_CC_123_ToolingXPr_03_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 123;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ToolingXProvenanceXMacros_03.
 * @topic CrossCutting
 */
struct FCC_123_ToolingXPr_03_Payload { int32 A = 123; float64 B = 123.25; }
bool Run_CC_123_ToolingXPr_03_Struct()
{
	FCC_123_ToolingXPr_03_Payload P;
	return P.A == 123 && Math::IsNearlyEqual(P.B, 123.25);
}
/** @end */
