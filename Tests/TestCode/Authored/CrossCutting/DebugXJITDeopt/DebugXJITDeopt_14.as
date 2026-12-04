/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 14.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_14.
 * @topic CrossCutting
 */
class UCC_119_DebugXJITD_14_Node : UObject
{
	UPROPERTY()
	int32 Factor = 119;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_119_DebugXJITD_14_V1() { return UCC_119_DebugXJITD_14_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_14.
 * @topic CrossCutting
 */
int32 Run_CC_119_DebugXJITD_14_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 119;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_14.
 * @topic CrossCutting
 */
struct FCC_119_DebugXJITD_14_Payload { int32 A = 119; float64 B = 119.25; }
bool Run_CC_119_DebugXJITD_14_Struct()
{
	FCC_119_DebugXJITD_14_Payload P;
	return P.A == 119 && Math::IsNearlyEqual(P.B, 119.25);
}
/** @end */
