UCLASS(meta=(AngelscriptTestFlags="EditorContext;EngineFilter"))
class UTestSourceNearValueAssertionsSuite : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void VerifyNearValueAssertions()
	{
		const FVector VectorA(1.0, 2.0, 3.0);
		const FRotator RotatorA(1.0, 2.0, 3.0);
		const FQuat QuatA = FQuat::Identity;
		const FTransform TransformA(QuatA, VectorA, FVector::OneVector);

		AssertNear(float32(1.0), float32(1.0));
		AssertNear(float64(1.0), float64(1.0));
		AssertNear(float32(1.0), float32(1.00001));
		AssertNear(float64(1.0), float64(1.00001));
		AssertNear(float32(1.0), float32(1.125), float32(0.125));
		AssertNear(float64(1.0), float64(1.125), float64(0.125));
		AssertNear(VectorA, FVector(1.00001, 2.0, 3.0));
		AssertNear(RotatorA, FRotator(1.00001, 2.0, 3.0));
		AssertNear(QuatA, QuatA);
		AssertNear(TransformA, TransformA);
	}
}
