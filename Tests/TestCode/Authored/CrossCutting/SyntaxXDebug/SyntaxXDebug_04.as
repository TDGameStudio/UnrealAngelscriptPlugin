/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 04.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_04.
 * @topic CrossCutting
 */
class UCC_4_SyntaxXDeb_04_Node : UObject
{
	UPROPERTY()
	int32 Factor = 4;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_4_SyntaxXDeb_04_V1() { return UCC_4_SyntaxXDeb_04_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_04.
 * @topic CrossCutting
 */
int32 Run_CC_4_SyntaxXDeb_04_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 4;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_04.
 * @topic CrossCutting
 */
struct FCC_4_SyntaxXDeb_04_Payload { int32 A = 4; float64 B = 4.25; }
bool Run_CC_4_SyntaxXDeb_04_Struct()
{
	FCC_4_SyntaxXDeb_04_Payload P;
	return P.A == 4 && Math::IsNearlyEqual(P.B, 4.25);
}
/** @end */
