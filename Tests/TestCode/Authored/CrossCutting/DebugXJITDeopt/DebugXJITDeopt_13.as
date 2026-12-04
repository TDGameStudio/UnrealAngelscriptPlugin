/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 13.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_13.
 * @topic CrossCutting
 */
class UCC_118_DebugXJITD_13_Node : UObject
{
	UPROPERTY()
	int32 Factor = 118;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_118_DebugXJITD_13_V1() { return UCC_118_DebugXJITD_13_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_13.
 * @topic CrossCutting
 */
int32 Run_CC_118_DebugXJITD_13_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 118;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_13.
 * @topic CrossCutting
 */
struct FCC_118_DebugXJITD_13_Payload { int32 A = 118; float64 B = 118.25; }
bool Run_CC_118_DebugXJITD_13_Struct()
{
	FCC_118_DebugXJITD_13_Payload P;
	return P.A == 118 && Math::IsNearlyEqual(P.B, 118.25);
}
/** @end */
