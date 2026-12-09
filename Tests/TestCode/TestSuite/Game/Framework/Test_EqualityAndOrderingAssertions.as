UCLASS(meta=(AngelscriptTestFlags="EditorContext;EngineFilter"))
class UTestSourceEqualityAndOrderingAssertionsSuite : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void VerifyEqualityAndOrderingAssertions()
	{
		AssertEquals(7, 7);
		AssertNotEquals(7, 8);
		AssertEquals(int64(9), int64(9));
		AssertNotEquals(int64(9), int64(10));
		AssertEquals(float32(1.25), float32(1.25));
		AssertNotEquals(float32(1.25), float32(2.25));
		AssertEquals(float64(2.5), float64(2.5));
		AssertNotEquals(float64(2.5), float64(3.5));
		AssertEquals(true, true);
		AssertNotEquals(true, false);
		AssertEquals(FName("Alpha"), FName("Alpha"));
		AssertNotEquals(FName("Alpha"), FName("Beta"));
		AssertEquals("Alpha", "Alpha");
		AssertNotEquals("Alpha", "Beta");

		FText TextA = FText::FromString("Alpha");
		FText TextB = FText::FromString("Alpha");
		AssertEquals(TextA.ToString(), TextB.ToString());
		AssertNotEquals(
			FText::FromString("Alpha").ToString(),
			FText::FromString("Beta").ToString());

		AssertTrue(
			EObjectTypeQuery::WorldStatic == EObjectTypeQuery::WorldStatic,
			"TS-FW-ASSERTIONS-002 enum equality payload");
		AssertTrue(
			EObjectTypeQuery::WorldStatic != EObjectTypeQuery::WorldDynamic,
			"TS-FW-ASSERTIONS-002 enum inequality payload");

		const FVector VectorA(1.0, 2.0, 3.0);
		const FRotator RotatorA(1.0, 2.0, 3.0);
		const FQuat QuatA = FQuat::Identity;
		const FTransform TransformA(QuatA, VectorA, FVector::OneVector);
		AssertEquals(VectorA, FVector(1.0, 2.0, 3.0));
		AssertEquals(RotatorA, FRotator(1.0, 2.0, 3.0));
		AssertEquals(QuatA, FQuat::Identity);
		AssertEquals(TransformA, FTransform(QuatA, VectorA, FVector::OneVector));
		AssertNotEquals(VectorA, FVector::ZeroVector);
		AssertNotEquals(RotatorA, FRotator::ZeroRotator);
		AssertNotEquals(QuatA, FQuat(1.0, 0.0, 0.0, 0.0));
		AssertNotEquals(
			TransformA,
			FTransform(QuatA, FVector::ZeroVector, FVector::OneVector));

		AssertLessThan(1, 2);
		AssertLessThanOrEqual(2, 2);
		AssertGreaterThan(2, 1);
		AssertGreaterThanOrEqual(2, 2);
		AssertLessThan(int64(1), int64(2));
		AssertLessThan(float32(1.0), float32(2.0));
		AssertLessThan(float64(1.0), float64(2.0));
	}
}
