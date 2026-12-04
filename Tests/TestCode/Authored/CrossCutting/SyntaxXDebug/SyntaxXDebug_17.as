/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 17.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_17.
 * @topic CrossCutting
 */
class UCC_17_SyntaxXDeb_17_Node : UObject
{
	UPROPERTY()
	int32 Factor = 17;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_17_SyntaxXDeb_17_V1() { return UCC_17_SyntaxXDeb_17_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_17.
 * @topic CrossCutting
 */
int32 Run_CC_17_SyntaxXDeb_17_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 17;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_17.
 * @topic CrossCutting
 */
struct FCC_17_SyntaxXDeb_17_Payload { int32 A = 17; float64 B = 17.25; }
bool Run_CC_17_SyntaxXDeb_17_Struct()
{
	FCC_17_SyntaxXDeb_17_Payload P;
	return P.A == 17 && Math::IsNearlyEqual(P.B, 17.25);
}
/** @end */
