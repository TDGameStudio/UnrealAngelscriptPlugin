/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 15.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_15.
 * @topic CrossCutting
 */
class UCC_120_DebugXJITD_15_Node : UObject
{
	UPROPERTY()
	int32 Factor = 120;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_120_DebugXJITD_15_V1() { return UCC_120_DebugXJITD_15_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_15.
 * @topic CrossCutting
 */
int32 Run_CC_120_DebugXJITD_15_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 120;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_15.
 * @topic CrossCutting
 */
struct FCC_120_DebugXJITD_15_Payload { int32 A = 120; float64 B = 120.25; }
bool Run_CC_120_DebugXJITD_15_Struct()
{
	FCC_120_DebugXJITD_15_Payload P;
	return P.A == 120 && Math::IsNearlyEqual(P.B, 120.25);
}
/** @end */
