/**
 * @version v1
 * @summary Cross-cutting GcXUnwindXJIT orthogonal plane fixture 03.
 * @topic CrossCutting
 * @topic GcXUnwindXJIT
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for GcXUnwindXJIT_03.
 * @topic CrossCutting
 */
class UCC_148_GcXUnwindX_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 148;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_148_GcXUnwindX_03_V1() { return UCC_148_GcXUnwindX_03_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for GcXUnwindXJIT_03.
 * @topic CrossCutting
 */
int32 Run_CC_148_GcXUnwindX_03_Parity(int32 Input)
{
	int32 Acc = 148;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for GcXUnwindXJIT_03.
 * @topic CrossCutting
 */
struct FCC_148_GcXUnwindX_03_Payload { int32 A = 148; float64 B = 148.25; }
bool Run_CC_148_GcXUnwindX_03_Struct()
{
	FCC_148_GcXUnwindX_03_Payload P;
	return P.A == 148 && Math::IsNearlyEqual(P.B, 148.25);
}
/** @end */
