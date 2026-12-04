/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 12.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_12.
 * @topic CrossCutting
 */
class UCC_117_DebugXJITD_12_Node : UObject
{
	UPROPERTY()
	int32 Factor = 117;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_117_DebugXJITD_12_V1() { return UCC_117_DebugXJITD_12_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_12.
 * @topic CrossCutting
 */
int32 Run_CC_117_DebugXJITD_12_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 117;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_12.
 * @topic CrossCutting
 */
struct FCC_117_DebugXJITD_12_Payload { int32 A = 117; float64 B = 117.25; }
bool Run_CC_117_DebugXJITD_12_Struct()
{
	FCC_117_DebugXJITD_12_Payload P;
	return P.A == 117 && Math::IsNearlyEqual(P.B, 117.25);
}
/** @end */
