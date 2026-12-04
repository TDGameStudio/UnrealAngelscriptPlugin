/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 10.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_10.
 * @topic CrossCutting
 */
class UCC_115_DebugXJITD_10_Node : UObject
{
	UPROPERTY()
	int32 Factor = 115;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_115_DebugXJITD_10_V1() { return UCC_115_DebugXJITD_10_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_10.
 * @topic CrossCutting
 */
int32 Run_CC_115_DebugXJITD_10_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 115;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_10.
 * @topic CrossCutting
 */
struct FCC_115_DebugXJITD_10_Payload { int32 A = 115; float64 B = 115.25; }
bool Run_CC_115_DebugXJITD_10_Struct()
{
	FCC_115_DebugXJITD_10_Payload P;
	return P.A == 115 && Math::IsNearlyEqual(P.B, 115.25);
}
/** @end */
