/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 03.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_03.
 * @topic CrossCutting
 */
class UCC_3_SyntaxXDeb_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 3;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_3_SyntaxXDeb_03_V1() { return UCC_3_SyntaxXDeb_03_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_03.
 * @topic CrossCutting
 */
int32 Run_CC_3_SyntaxXDeb_03_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 3;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_03.
 * @topic CrossCutting
 */
struct FCC_3_SyntaxXDeb_03_Payload { int32 A = 3; float64 B = 3.25; }
bool Run_CC_3_SyntaxXDeb_03_Struct()
{
	FCC_3_SyntaxXDeb_03_Payload P;
	return P.A == 3 && Math::IsNearlyEqual(P.B, 3.25);
}
/** @end */
