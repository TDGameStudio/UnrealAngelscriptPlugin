/**
 * @version v1
 * @summary Cross-cutting SyntaxXDebug orthogonal plane fixture 19.
 * @topic CrossCutting
 * @topic SyntaxXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for SyntaxXDebug_19.
 * @topic CrossCutting
 */
class UCC_19_SyntaxXDeb_19_Node : UObject
{
	UPROPERTY()
	int32 Factor = 19;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_19_SyntaxXDeb_19_V1() { return UCC_19_SyntaxXDeb_19_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for SyntaxXDebug_19.
 * @topic CrossCutting
 */
int32 Run_CC_19_SyntaxXDeb_19_Parity(int32 Input)
{
	int32 /** @breakpoint bp_main */Acc = 19;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += /** @range-begin cc_span */(Input + K)/** @range-end cc_span */;
	}
	return /** @point pt_eval */Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for SyntaxXDebug_19.
 * @topic CrossCutting
 */
struct FCC_19_SyntaxXDeb_19_Payload { int32 A = 19; float64 B = 19.25; }
bool Run_CC_19_SyntaxXDeb_19_Struct()
{
	FCC_19_SyntaxXDeb_19_Payload P;
	return P.A == 19 && Math::IsNearlyEqual(P.B, 19.25);
}
/** @end */
