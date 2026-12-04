/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 06.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_06.
 * @topic CrossCutting
 */
class UCC_6_SyntaxXDeb_06_Node : UObject
{
	UPROPERTY()
	int32 Factor = 6;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_6_SyntaxXDeb_06_V1() { return UCC_6_SyntaxXDeb_06_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_06.
 * @topic CrossCutting
 */
int32 Run_CC_6_SyntaxXDeb_06_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 6;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_06.
 * @topic CrossCutting
 */
struct FCC_6_SyntaxXDeb_06_Payload { int32 A = 6; float64 B = 6.25; }
bool Run_CC_6_SyntaxXDeb_06_Struct()
{
	FCC_6_SyntaxXDeb_06_Payload P;
	return P.A == 6 && Math::IsNearlyEqual(P.B, 6.25);
}
/** @end */
