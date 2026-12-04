/**
 * @version v1
 * @summary Cross-cutting DebugXJITDeopt orthogonal plane fixture 08.
 * @topic CrossCutting
 * @topic DebugXJITDeopt
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for DebugXJITDeopt_08.
 * @topic CrossCutting
 */
class UCC_113_DebugXJITD_08_Node : UObject
{
	UPROPERTY()
	int32 Factor = 113;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_113_DebugXJITD_08_V1() { return UCC_113_DebugXJITD_08_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for DebugXJITDeopt_08.
 * @topic CrossCutting
 */
int32 Run_CC_113_DebugXJITD_08_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 113;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for DebugXJITDeopt_08.
 * @topic CrossCutting
 */
struct FCC_113_DebugXJITD_08_Payload { int32 A = 113; float64 B = 113.25; }
bool Run_CC_113_DebugXJITD_08_Struct()
{
	FCC_113_DebugXJITD_08_Payload P;
	return P.A == 113 && Math::IsNearlyEqual(P.B, 113.25);
}
/** @end */
