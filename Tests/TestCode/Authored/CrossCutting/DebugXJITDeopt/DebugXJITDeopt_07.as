/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 07.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_07.
 * @topic CrossCutting
 */
class UCC_112_DebugXJITD_07_Node : UObject
{
	UPROPERTY()
	int32 Factor = 112;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_112_DebugXJITD_07_V1() { return UCC_112_DebugXJITD_07_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_07.
 * @topic CrossCutting
 */
int32 Run_CC_112_DebugXJITD_07_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 112;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_07.
 * @topic CrossCutting
 */
struct FCC_112_DebugXJITD_07_Payload { int32 A = 112; float64 B = 112.25; }
bool Run_CC_112_DebugXJITD_07_Struct()
{
	FCC_112_DebugXJITD_07_Payload P;
	return P.A == 112 && Math::IsNearlyEqual(P.B, 112.25);
}
/** @end */
