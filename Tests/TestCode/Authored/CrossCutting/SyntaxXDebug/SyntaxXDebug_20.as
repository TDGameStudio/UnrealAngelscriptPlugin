/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 20.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_20.
 * @topic CrossCutting
 */
class UCC_20_SyntaxXDeb_20_Node : UObject
{
	UPROPERTY()
	int32 Factor = 20;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_20_SyntaxXDeb_20_V1() { return UCC_20_SyntaxXDeb_20_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_20.
 * @topic CrossCutting
 */
int32 Run_CC_20_SyntaxXDeb_20_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 20;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_20.
 * @topic CrossCutting
 */
struct FCC_20_SyntaxXDeb_20_Payload { int32 A = 20; float64 B = 20.25; }
bool Run_CC_20_SyntaxXDeb_20_Struct()
{
	FCC_20_SyntaxXDeb_20_Payload P;
	return P.A == 20 && Math::IsNearlyEqual(P.B, 20.25);
}
/** @end */
