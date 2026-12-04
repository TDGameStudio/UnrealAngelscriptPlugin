/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 11.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_11.
 * @topic CrossCutting
 */
class UCC_11_SyntaxXDeb_11_Node : UObject
{
	UPROPERTY()
	int32 Factor = 11;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_11_SyntaxXDeb_11_V1() { return UCC_11_SyntaxXDeb_11_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_11.
 * @topic CrossCutting
 */
int32 Run_CC_11_SyntaxXDeb_11_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 11;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_11.
 * @topic CrossCutting
 */
struct FCC_11_SyntaxXDeb_11_Payload { int32 A = 11; float64 B = 11.25; }
bool Run_CC_11_SyntaxXDeb_11_Struct()
{
	FCC_11_SyntaxXDeb_11_Payload P;
	return P.A == 11 && Math::IsNearlyEqual(P.B, 11.25);
}
/** @end */
