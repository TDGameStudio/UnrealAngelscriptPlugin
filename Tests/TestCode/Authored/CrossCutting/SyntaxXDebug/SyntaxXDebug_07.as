/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 07.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_07.
 * @topic CrossCutting
 */
class UCC_7_SyntaxXDeb_07_Node : UObject
{
	UPROPERTY()
	int32 Factor = 7;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_7_SyntaxXDeb_07_V1() { return UCC_7_SyntaxXDeb_07_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_07.
 * @topic CrossCutting
 */
int32 Run_CC_7_SyntaxXDeb_07_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 7;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_07.
 * @topic CrossCutting
 */
struct FCC_7_SyntaxXDeb_07_Payload { int32 A = 7; float64 B = 7.25; }
bool Run_CC_7_SyntaxXDeb_07_Struct()
{
	FCC_7_SyntaxXDeb_07_Payload P;
	return P.A == 7 && Math::IsNearlyEqual(P.B, 7.25);
}
/** @end */
