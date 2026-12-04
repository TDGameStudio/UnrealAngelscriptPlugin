/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 12.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_12.
 * @topic CrossCutting
 */
class UCC_12_SyntaxXDeb_12_Node : UObject
{
	UPROPERTY()
	int32 Factor = 12;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_12_SyntaxXDeb_12_V1() { return UCC_12_SyntaxXDeb_12_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_12.
 * @topic CrossCutting
 */
int32 Run_CC_12_SyntaxXDeb_12_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 12;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_12.
 * @topic CrossCutting
 */
struct FCC_12_SyntaxXDeb_12_Payload { int32 A = 12; float64 B = 12.25; }
bool Run_CC_12_SyntaxXDeb_12_Struct()
{
	FCC_12_SyntaxXDeb_12_Payload P;
	return P.A == 12 && Math::IsNearlyEqual(P.B, 12.25);
}
/** @end */
