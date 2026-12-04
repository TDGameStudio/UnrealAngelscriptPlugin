/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 02.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_02.
 * @topic CrossCutting
 */
class UCC_2_SyntaxXDeb_02_Node : UObject
{
	UPROPERTY()
	int32 Factor = 2;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_2_SyntaxXDeb_02_V1() { return UCC_2_SyntaxXDeb_02_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_02.
 * @topic CrossCutting
 */
int32 Run_CC_2_SyntaxXDeb_02_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 2;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_02.
 * @topic CrossCutting
 */
struct FCC_2_SyntaxXDeb_02_Payload { int32 A = 2; float64 B = 2.25; }
bool Run_CC_2_SyntaxXDeb_02_Struct()
{
	FCC_2_SyntaxXDeb_02_Payload P;
	return P.A == 2 && Math::IsNearlyEqual(P.B, 2.25);
}
/** @end */
