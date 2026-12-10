#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptPreprocessorContextFile
{
using namespace AngelscriptPreprocessorTestUtils;

PreprocessorTestHelpers::FSession RunPreprocessSession(FAngelscriptEngine& Engine,
    const PreprocessorTestHelpers::FFixtureFile& File, const FAngelscriptPreprocessorContext& Context)
{
    return PreprocessorTestHelpers::RunPreprocessSession(Engine, File, Context);
}

struct FBindFixture_RuntimePreprocessorContextTests_PreprocessorContext_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void ExplicitContextControlsFlagsAndDefaults()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
        if (!RuntimeOwner.EnsurePreprocessOwner()) return;
        FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		FAngelscriptPreprocessorContext Context = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
		Context.PreprocessorFlags.Add(TEXT("CONTEXT_ENABLED"), true);
		Context.bDefaultFunctionBlueprintCallable = false;
		Context.DefaultPropertyEditSpecifier = EAngelscriptPropertyEditSpecifier::EditDefaultsOnly;
		Context.DefaultPropertyBlueprintSpecifier = EAngelscriptPropertyBlueprintSpecifier::BlueprintReadOnly;

		FFixtureFile File(TEXT("Tests/Preprocessor/Context/ExplicitContextControlsFlagsAndDefaults.as"), TEXT(R"(
#if CONTEXT_ENABLED
UCLASS()
class UExplicitContextCarrier : UObject
{
    UFUNCTION()
    void ImplicitFunction()
    {
    }

    UPROPERTY()
    int ImplicitProperty;
}
#else
UCLASS()
class UWrongContextCarrier : UObject
{
    UPROPERTY()
    int WrongProperty;
}
#endif
)"));

		PreprocessorTestHelpers::FSession Session = PreprocessorTestHelpers::RunPreprocessSession(Engine, File, Context);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertErrorCount(*TestRunner, Session.Result, 0);
		AssertNoDiagnostics(*TestRunner, Session.Result);

		FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner,
			Session.Result,
			TEXT("Tests.Preprocessor.Context.ExplicitContextControlsFlagsAndDefaults"));
		if (Module == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(
			Module->GetClass(TEXT("UWrongContextCarrier")).IsValid(),
			TEXT("Inactive context branch should not be detected")));

		const TSharedPtr<FAngelscriptClassDesc> ClassDesc = Module->GetClass(TEXT("UExplicitContextCarrier"));
		ASSERT_THAT(IsTrue(ClassDesc.IsValid(), TEXT("Explicit context class should be detected")));
        if (!ClassDesc.IsValid()) return;

		const TSharedPtr<FAngelscriptFunctionDesc> FunctionDesc = ClassDesc->GetMethod(TEXT("ImplicitFunction"));
		if (this->Assert.IsTrue(FunctionDesc.IsValid(), TEXT("Implicit function should be detected")))
		{
			ASSERT_THAT(IsFalse(
				FunctionDesc->bBlueprintCallable,
				TEXT("Implicit UFUNCTION should use explicit context default callable flag")));
		}

		const TSharedPtr<FAngelscriptPropertyDesc> PropertyDesc = ClassDesc->GetProperty(TEXT("ImplicitProperty"));
		if (this->Assert.IsTrue(PropertyDesc.IsValid(), TEXT("Implicit property should be detected")))
		{
			ASSERT_THAT(IsTrue(
				PropertyDesc->bEditableOnDefaults,
				TEXT("Implicit property should use explicit EditDefaultsOnly default")));
			ASSERT_THAT(IsFalse(
				PropertyDesc->bEditableOnInstance,
				TEXT("Implicit property should not be instance-editable under explicit EditDefaultsOnly default")));
			ASSERT_THAT(IsTrue(
				PropertyDesc->bBlueprintReadable,
				TEXT("Implicit property should be blueprint-readable under explicit BlueprintReadOnly default")));
			ASSERT_THAT(IsFalse(
				PropertyDesc->bBlueprintWritable,
				TEXT("Implicit property should not be blueprint-writable under explicit BlueprintReadOnly default")));
		}

        if (FunctionDesc.IsValid() && PropertyDesc.IsValid()) TestRunner->AddInfo(TEXT("PreprocessorExplicitContext SelectedClass=1 Callable=0 DefaultEdit=1 InstanceEdit=0 BlueprintRead=1 BlueprintWrite=0"));
		}
	}

	void CurrentEngineContextMatchesCompatibilityConstructor()
	{
		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
        if (!RuntimeOwner.EnsurePreprocessOwner()) return;
        FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FAngelscriptPreprocessorContext EngineContext = FAngelscriptPreprocessorContext::CreateFromEngine(Engine);
		const FAngelscriptPreprocessorContext CurrentContext = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();

		const TMap<FString, bool> EngineFlagMap = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(EngineContext);
		const TMap<FString, bool> CurrentFlagMap = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(CurrentContext);

		ASSERT_THAT(AreEqual(
			EngineFlagMap.Num(),
			CurrentFlagMap.Num(),
			TEXT("Context factory should preserve engine flag count")));

		for (const TPair<FString, bool>& Flag : EngineFlagMap)
		{
			const bool* ExplicitValue = CurrentFlagMap.Find(Flag.Key);
			if (this->Assert.IsNotNull(
				ExplicitValue,
				*FString::Printf(TEXT("Explicit context should contain flag %s"), *Flag.Key)))
			{
				ASSERT_THAT(AreEqual(
					Flag.Value,
					*ExplicitValue,
					*FString::Printf(TEXT("Explicit context flag %s should match engine context"), *Flag.Key)));
			}
		}

		ASSERT_THAT(AreEqual(
			EngineContext.bDefaultFunctionBlueprintCallable,
			CurrentContext.bDefaultFunctionBlueprintCallable,
			TEXT("Default function callable setting should match engine context")));
		ASSERT_THAT(AreEqual(
			EngineContext.DefaultPropertyEditSpecifier,
			CurrentContext.DefaultPropertyEditSpecifier,
			TEXT("Default class property edit setting should match engine context")));
		ASSERT_THAT(AreEqual(
			EngineContext.DefaultPropertyEditSpecifierForStructs,
			CurrentContext.DefaultPropertyEditSpecifierForStructs,
			TEXT("Default struct property edit setting should match engine context")));
		ASSERT_THAT(AreEqual(
			EngineContext.DefaultPropertyBlueprintSpecifier,
			CurrentContext.DefaultPropertyBlueprintSpecifier,
			TEXT("Default property blueprint setting should match engine context")));

        TestRunner->AddInfo(TEXT("PreprocessorCompatibilityContext AllFlagKeysAndValuesCompared=1 DefaultSettingsCompared=1"));
		}
	}

};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorContext.ExplicitContextControlsFlagsAndDefaults", "[Bindings][PreprocessorContext]")
{
	FBindFixture_RuntimePreprocessorContextTests_PreprocessorContext_0 FixtureInstance;
	FixtureInstance.ExplicitContextControlsFlagsAndDefaults();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorContext.CurrentEngineContextMatchesCompatibilityConstructor", "[Bindings][PreprocessorContext]")
{
	FBindFixture_RuntimePreprocessorContextTests_PreprocessorContext_0 FixtureInstance;
	FixtureInstance.CurrentEngineContextMatchesCompatibilityConstructor();
}

}
#endif
