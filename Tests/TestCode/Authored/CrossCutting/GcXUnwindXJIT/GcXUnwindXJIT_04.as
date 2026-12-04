/**
 * @version v1
 * @summary Cross-cutting GcXUnwindXJIT orthogonal plane fixture 04.
 * @topic CrossCutting
 * @topic GcXUnwindXJIT
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for GcXUnwindXJIT_04.
 * @topic CrossCutting
 */
class UCC_149_GcXUnwindX_04_Node : UObject
{
	UPROPERTY()
	int32 Factor = 149;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_149_GcXUnwindX_04_V1() { return UCC_149_GcXUnwindX_04_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for GcXUnwindXJIT_04.
 * @topic CrossCutting
 */
int32 Run_CC_149_GcXUnwindX_04_Parity(int32 Input)
{
	int32 Acc = 149;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for GcXUnwindXJIT_04.
 * @topic CrossCutting
 */
struct FCC_149_GcXUnwindX_04_Payload { int32 A = 149; float64 B = 149.25; }
bool Run_CC_149_GcXUnwindX_04_Struct()
{
	FCC_149_GcXUnwindX_04_Payload P;
	return P.A == 149 && Math::IsNearlyEqual(P.B, 149.25);
}
/** @end */
