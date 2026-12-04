/**
 * @version v1
 * @summary Cross-cutting ToolingXProvenanceXMacros orthogonal plane fixture 08.
 * @topic CrossCutting
 * @topic ToolingXProvenanceXMacros
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ToolingXProvenanceXMacros_08.
 * @topic CrossCutting
 */
class UCC_128_ToolingXPr_08_Node : UObject
{
	UPROPERTY()
	int32 Factor = 128;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_128_ToolingXPr_08_V1() { return UCC_128_ToolingXPr_08_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ToolingXProvenanceXMacros_08.
 * @topic CrossCutting
 */
int32 Run_CC_128_ToolingXPr_08_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 128;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ToolingXProvenanceXMacros_08.
 * @topic CrossCutting
 */
struct FCC_128_ToolingXPr_08_Payload { int32 A = 128; float64 B = 128.25; }
bool Run_CC_128_ToolingXPr_08_Struct()
{
	FCC_128_ToolingXPr_08_Payload P;
	return P.A == 128 && Math::IsNearlyEqual(P.B, 128.25);
}
/** @end */
