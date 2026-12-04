/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 13.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_13.
 * @topic CrossCutting
 */
class UCC_13_SyntaxXDeb_13_Node : UObject
{
	UPROPERTY()
	int32 Factor = 13;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_13_SyntaxXDeb_13_V1() { return UCC_13_SyntaxXDeb_13_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_13.
 * @topic CrossCutting
 */
int32 Run_CC_13_SyntaxXDeb_13_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 13;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_13.
 * @topic CrossCutting
 */
struct FCC_13_SyntaxXDeb_13_Payload { int32 A = 13; float64 B = 13.25; }
bool Run_CC_13_SyntaxXDeb_13_Struct()
{
	FCC_13_SyntaxXDeb_13_Payload P;
	return P.A == 13 && Math::IsNearlyEqual(P.B, 13.25);
}
/** @end */
