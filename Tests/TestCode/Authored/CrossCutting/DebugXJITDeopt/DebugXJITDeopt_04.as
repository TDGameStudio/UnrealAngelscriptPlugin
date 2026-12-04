/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 04.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_04.
 * @topic CrossCutting
 */
class UCC_109_DebugXJITD_04_Node : UObject
{
	UPROPERTY()
	int32 Factor = 109;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_109_DebugXJITD_04_V1() { return UCC_109_DebugXJITD_04_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_04.
 * @topic CrossCutting
 */
int32 Run_CC_109_DebugXJITD_04_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 109;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_04.
 * @topic CrossCutting
 */
struct FCC_109_DebugXJITD_04_Payload { int32 A = 109; float64 B = 109.25; }
bool Run_CC_109_DebugXJITD_04_Struct()
{
	FCC_109_DebugXJITD_04_Payload P;
	return P.A == 109 && Math::IsNearlyEqual(P.B, 109.25);
}
/** @end */
