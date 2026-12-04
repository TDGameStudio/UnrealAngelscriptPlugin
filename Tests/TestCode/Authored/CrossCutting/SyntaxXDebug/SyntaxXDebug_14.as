/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 14.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_14.
 * @topic CrossCutting
 */
class UCC_14_SyntaxXDeb_14_Node : UObject
{
	UPROPERTY()
	int32 Factor = 14;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_14_SyntaxXDeb_14_V1() { return UCC_14_SyntaxXDeb_14_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_14.
 * @topic CrossCutting
 */
int32 Run_CC_14_SyntaxXDeb_14_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 14;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_14.
 * @topic CrossCutting
 */
struct FCC_14_SyntaxXDeb_14_Payload { int32 A = 14; float64 B = 14.25; }
bool Run_CC_14_SyntaxXDeb_14_Struct()
{
	FCC_14_SyntaxXDeb_14_Payload P;
	return P.A == 14 && Math::IsNearlyEqual(P.B, 14.25);
}
/** @end */
