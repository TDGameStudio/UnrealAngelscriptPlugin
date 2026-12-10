/**
 * @summary Boolean, null, and object identity assertions in UAngelscriptTestSuite.
 * @topic TestSuite, GameTest
 */

UCLASS()
class UTestSourceBooleanIdentityObject : UObject
{
}

UCLASS(meta=(AngelscriptTestFlags="EditorContext;EngineFilter"))
class UTestSourceBooleanNullIdentityAssertionsSuite : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void VerifyBooleanNullIdentityAssertions()
	{
		UObject Other = FAngelscriptTest::SpawnObject(
			UTestSourceBooleanIdentityObject::StaticClass());
		AssertTrue(true);
		AssertFalse(false);
		AssertNull(nullptr);
		AssertNotNull(this);
		AssertSame(this, this);
		AssertNotSame(this, Other);
		AssertNotSame(this, nullptr);
	}
}
