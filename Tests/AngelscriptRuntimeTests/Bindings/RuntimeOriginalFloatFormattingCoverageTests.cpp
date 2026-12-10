#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Core/AngelscriptType.h"
#if WITH_ANGELSCRIPT_TESTS
namespace OriginalFloatFormattingCoveragePrivate
{
struct FBindFixture_RuntimeOriginalFloatFormattingCoverageTests_OriginalFloatFormattingCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void FloatDebuggerFormatting()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FAngelscriptTypeUsage FloatUsage(FAngelscriptType::GetByAngelscriptTypeName(TEXT("float")));
		ASSERT_THAT(IsTrue(FloatUsage.IsValid(), TEXT("Float debugger formatting test should resolve the float type")));

		const bool bFloatUsesFloat64 = Engine.GetScriptEngine()->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
		FDebuggerValue DebugValue;
		if (bFloatUsesFloat64)
		{
			double SmallValue = 0.000000123456;
			ASSERT_THAT(IsTrue(FloatUsage.GetDebuggerValue(&SmallValue, DebugValue), TEXT("Float debugger formatting should read a small float64 value")));
		}
		else
		{
			float SmallValue = 0.000000123456f;
			ASSERT_THAT(IsTrue(FloatUsage.GetDebuggerValue(&SmallValue, DebugValue), TEXT("Float debugger formatting should read a small float value")));
		}

		const bool bUsesScientificNotation = DebugValue.Value.Contains(TEXT("e")) || DebugValue.Value.Contains(TEXT("E"));
		ASSERT_THAT(IsTrue(bUsesScientificNotation, TEXT("Small float debugger values should use scientific notation")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.OriginalFloatFormattingCoverage.FloatDebuggerFormatting", "[Bindings][OriginalFloatFormattingCoverage]")
{
	FBindFixture_RuntimeOriginalFloatFormattingCoverageTests_OriginalFloatFormattingCoverage_0 FixtureInstance;
	FixtureInstance.FloatDebuggerFormatting();
}

}
#endif
