/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 11.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_11.
 * @topic CrossCutting
 */
class UCC_116_DebugXJITD_11_Node : UObject
{
	UPROPERTY()
	int32 Factor = 116;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_116_DebugXJITD_11_V1() { return UCC_116_DebugXJITD_11_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_11.
 * @topic CrossCutting
 */
int32 Run_CC_116_DebugXJITD_11_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 116;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_11.
 * @topic CrossCutting
 */
struct FCC_116_DebugXJITD_11_Payload { int32 A = 116; float64 B = 116.25; }
bool Run_CC_116_DebugXJITD_11_Struct()
{
	FCC_116_DebugXJITD_11_Payload P;
	return P.A == 116 && Math::IsNearlyEqual(P.B, 116.25);
}
/** @end */
