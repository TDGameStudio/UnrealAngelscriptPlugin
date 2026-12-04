/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 09.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_09.
 * @topic CrossCutting
 */
class UCC_114_DebugXJITD_09_Node : UObject
{
	UPROPERTY()
	int32 Factor = 114;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_114_DebugXJITD_09_V1() { return UCC_114_DebugXJITD_09_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_09.
 * @topic CrossCutting
 */
int32 Run_CC_114_DebugXJITD_09_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 114;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_09.
 * @topic CrossCutting
 */
struct FCC_114_DebugXJITD_09_Payload { int32 A = 114; float64 B = 114.25; }
bool Run_CC_114_DebugXJITD_09_Struct()
{
	FCC_114_DebugXJITD_09_Payload P;
	return P.A == 114 && Math::IsNearlyEqual(P.B, 114.25);
}
/** @end */
