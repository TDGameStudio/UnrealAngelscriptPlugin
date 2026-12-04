/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 15.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_15.
 * @topic CrossCutting
 */
class UCC_15_SyntaxXDeb_15_Node : UObject
{
	UPROPERTY()
	int32 Factor = 15;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_15_SyntaxXDeb_15_V1() { return UCC_15_SyntaxXDeb_15_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_15.
 * @topic CrossCutting
 */
int32 Run_CC_15_SyntaxXDeb_15_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 15;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_15.
 * @topic CrossCutting
 */
struct FCC_15_SyntaxXDeb_15_Payload { int32 A = 15; float64 B = 15.25; }
bool Run_CC_15_SyntaxXDeb_15_Struct()
{
	FCC_15_SyntaxXDeb_15_Payload P;
	return P.A == 15 && Math::IsNearlyEqual(P.B, 15.25);
}
/** @end */
