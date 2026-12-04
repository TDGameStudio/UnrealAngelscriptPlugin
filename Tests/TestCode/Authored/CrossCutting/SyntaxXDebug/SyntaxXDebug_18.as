/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 18.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_18.
 * @topic CrossCutting
 */
class UCC_18_SyntaxXDeb_18_Node : UObject
{
	UPROPERTY()
	int32 Factor = 18;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_18_SyntaxXDeb_18_V1() { return UCC_18_SyntaxXDeb_18_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_18.
 * @topic CrossCutting
 */
int32 Run_CC_18_SyntaxXDeb_18_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 18;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_18.
 * @topic CrossCutting
 */
struct FCC_18_SyntaxXDeb_18_Payload { int32 A = 18; float64 B = 18.25; }
bool Run_CC_18_SyntaxXDeb_18_Struct()
{
	FCC_18_SyntaxXDeb_18_Payload P;
	return P.A == 18 && Math::IsNearlyEqual(P.B, 18.25);
}
/** @end */
