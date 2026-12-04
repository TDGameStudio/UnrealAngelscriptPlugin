/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 08.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_08.
 * @topic CrossCutting
 */
class UCC_8_SyntaxXDeb_08_Node : UObject
{
	UPROPERTY()
	int32 Factor = 8;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_8_SyntaxXDeb_08_V1() { return UCC_8_SyntaxXDeb_08_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_08.
 * @topic CrossCutting
 */
int32 Run_CC_8_SyntaxXDeb_08_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 8;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_08.
 * @topic CrossCutting
 */
struct FCC_8_SyntaxXDeb_08_Payload { int32 A = 8; float64 B = 8.25; }
bool Run_CC_8_SyntaxXDeb_08_Struct()
{
	FCC_8_SyntaxXDeb_08_Payload P;
	return P.A == 8 && Math::IsNearlyEqual(P.B, 8.25);
}
/** @end */
