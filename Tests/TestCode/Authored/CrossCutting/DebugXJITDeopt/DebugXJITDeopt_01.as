/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 01.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_01.
 * @topic CrossCutting
 */
class UCC_106_DebugXJITD_01_Node : UObject
{
	UPROPERTY()
	int32 Factor = 106;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_106_DebugXJITD_01_V1() { return UCC_106_DebugXJITD_01_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_01.
 * @topic CrossCutting
 */
int32 Run_CC_106_DebugXJITD_01_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 106;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_01.
 * @topic CrossCutting
 */
struct FCC_106_DebugXJITD_01_Payload { int32 A = 106; float64 B = 106.25; }
bool Run_CC_106_DebugXJITD_01_Struct()
{
	FCC_106_DebugXJITD_01_Payload P;
	return P.A == 106 && Math::IsNearlyEqual(P.B, 106.25);
}
/** @end */
