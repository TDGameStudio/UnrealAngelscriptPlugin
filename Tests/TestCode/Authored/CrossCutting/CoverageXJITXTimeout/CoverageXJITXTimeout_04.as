/**
 * @version v1
 * @summary Cross-cutting CoverageXJITXTimeout orthogonal plane fixture 04.
 * @topic CrossCutting
 * @topic CoverageXJITXTimeout
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for CoverageXJITXTimeout_04.
 * @topic CrossCutting
 */
class UCC_134_CoverageXJ_04_Node : UObject
{
	UPROPERTY()
	int32 Factor = 134;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_134_CoverageXJ_04_V1() { return UCC_134_CoverageXJ_04_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for CoverageXJITXTimeout_04.
 * @topic CrossCutting
 */
int32 Run_CC_134_CoverageXJ_04_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 134;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for CoverageXJITXTimeout_04.
 * @topic CrossCutting
 */
struct FCC_134_CoverageXJ_04_Payload { int32 A = 134; float64 B = 134.25; }
bool Run_CC_134_CoverageXJ_04_Struct()
{
	FCC_134_CoverageXJ_04_Payload P;
	return P.A == 134 && Math::IsNearlyEqual(P.B, 134.25);
}
/** @end */
