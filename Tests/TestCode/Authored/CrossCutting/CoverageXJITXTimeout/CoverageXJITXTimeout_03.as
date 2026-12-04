/**
 * @version v1
 * @summary Cross-cutting CoverageXJITXTimeout orthogonal plane fixture 03.
 * @topic CrossCutting
 * @topic CoverageXJITXTimeout
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for CoverageXJITXTimeout_03.
 * @topic CrossCutting
 */
class UCC_133_CoverageXJ_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 133;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_133_CoverageXJ_03_V1() { return UCC_133_CoverageXJ_03_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for CoverageXJITXTimeout_03.
 * @topic CrossCutting
 */
int32 Run_CC_133_CoverageXJ_03_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 133;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for CoverageXJITXTimeout_03.
 * @topic CrossCutting
 */
struct FCC_133_CoverageXJ_03_Payload { int32 A = 133; float64 B = 133.25; }
bool Run_CC_133_CoverageXJ_03_Struct()
{
	FCC_133_CoverageXJ_03_Payload P;
	return P.A == 133 && Math::IsNearlyEqual(P.B, 133.25);
}
/** @end */
