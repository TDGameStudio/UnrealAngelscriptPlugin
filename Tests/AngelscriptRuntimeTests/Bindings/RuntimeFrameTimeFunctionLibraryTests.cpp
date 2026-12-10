// Migrated from Legacy/FunctionLibraries/AngelscriptFrameTimeFunctionLibraryTests.cpp (1 native method; 1 ScriptMixin method in Editor RuntimeFunctionLibraryMetadataTests.cpp).
#include "BindTestHarness.h"
#include "Misc/QualifiedFrameTime.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeFrameTimeFunctionLibraryTestsPrivate
{
struct FFrameTimeFixture : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void NativeBaselines()
	{
		static constexpr double Tol = 1.e-9;
		struct FCase { const TCHAR* Label; FQualifiedFrameTime Value; double Expected; };
		const FCase Cases[] = {
			{ TEXT("48 @ 24fps"), FQualifiedFrameTime(FFrameTime(48), FFrameRate(24, 1)), 2.0 },
			{ TEXT("90 @ 30fps"), FQualifiedFrameTime(FFrameTime(90), FFrameRate(30, 1)), 3.0 },
			{ TEXT("12 @ 25fps"), FQualifiedFrameTime(FFrameTime(FFrameNumber(12)), FFrameRate(25, 1)), 0.48 }
		};
		for (const FCase& C : Cases)
		{
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(C.Value.AsSeconds(), C.Expected, Tol), C.Label));
		}
	}
};
}

TEST_CASE("AngelscriptBind.FunctionLibraries.FrameTime.NativeBaselines", "[Bindings][FunctionLibraries]")
{
	RuntimeFrameTimeFunctionLibraryTestsPrivate::FFrameTimeFixture F; F.NativeBaselines();
}
#endif
