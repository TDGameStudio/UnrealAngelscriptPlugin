#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(UClassAccessCoverage, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    static bool CompileUClassFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& ScriptSource)
    {
        FCompileObservation Observation;
        const FName ActualModuleName(*FPaths::GetBaseFilename(Filename));
        const bool bCompiled = Runtime.Compile(ActualModuleName, Filename, ScriptSource, Observation);
        return Test.TestTrue(*FString::Printf(TEXT("UCLASS coverage module '%s' should compile"), *OriginalModuleName.ToString()), bCompiled);
    }

    using FFunctionInvoker = AngelscriptBoundValueTest::FBoundValueUFunctionInvoker;

    static bool CompileUClassFixtureShouldFail(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& Source,
        TArrayView<const FString> ExpectedDiagnosticFragments)
    {
        FCompileObservation Observation;
        const bool Compiled = Runtime.Compile(FName(*FPaths::GetBaseFilename(Filename)), Filename, Source, Observation);
        bool Passed = Test.TestFalse(*FString::Printf(TEXT("UCLASS coverage module '%s' should fail compilation"),
            *OriginalModuleName.ToString()), Compiled);
        Passed &= Test.TestEqual(TEXT("Rejected UCLASS compile result should be Error"), Observation.CompileResult, ECompileResult::Error);
        Passed &= Test.TestEqual(TEXT("Rejected UCLASS publishes no module"), Observation.CompiledModuleCount, 0);
        for (const FString& Expected : ExpectedDiagnosticFragments)
        {
            const bool Found = Observation.Diagnostics.ContainsByPredicate([&](const FCompileDiagnosticObservation& Diagnostic)
            { return Diagnostic.bIsError && Diagnostic.Message.Contains(Expected); });
            Passed &= Test.TestTrue(*FString::Printf(TEXT("UCLASS '%s' diagnostics should contain '%s'"),
                *OriginalModuleName.ToString(), *Expected), Found);
        }
        if (Runtime.CompiledOwner)
        {
            Passed &= Test.TestFalse(TEXT("Rejected UCLASS leaves Runtime unready"), Runtime.CompiledOwner->IsReady());
            Passed &= Test.TestEqual(TEXT("Rejected UCLASS releases its owned SDK"),
                Runtime.CompiledOwner->GetNativeEngineReleaseCount(), Runtime.CompiledOwner->GetNativeEngineCreateCount());
        }
        Runtime.StopCompiled();
        return Passed;
    }

	TEST_METHOD(UClassAccessControlCompileFailures)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		TArray<FString> PrivateAccessDiagnostics;
		PrivateAccessDiagnostics.Add(TEXT("Illegal access to private property 'SecretValue'"));

		const FString PrivateAccessSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPrivateAccessObject : UObject
			{
				private int SecretValue = 42;
			}

			int ReadPrivateAccess(UCoverageUClassPrivateAccessObject Object)
			{
				return Object.SecretValue;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_PrivateAccessFailure"),
			TEXT("ASCoverageUClassPrivateAccessFailure.as"),
			PrivateAccessSource,
			MakeArrayView(PrivateAccessDiagnostics))));

		TArray<FString> ProtectedAccessDiagnostics;
		ProtectedAccessDiagnostics.Add(TEXT("Illegal access to protected property 'ProtectedValue'"));

		const FString ProtectedAccessSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassProtectedAccessObject : UObject
			{
				protected int ProtectedValue = 23;
			}

			int ReadProtectedAccess(UCoverageUClassProtectedAccessObject Object)
			{
				return Object.ProtectedValue;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_ProtectedAccessFailure"),
			TEXT("ASCoverageUClassProtectedAccessFailure.as"),
			ProtectedAccessSource,
			MakeArrayView(ProtectedAccessDiagnostics))));

		TArray<FString> InheritedPrivateDiagnostics;
		InheritedPrivateDiagnostics.Add(TEXT("Illegal access to inherited private property 'BaseSecret'"));

		const FString InheritedPrivateSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPrivateBaseObject : UObject
			{
				private int BaseSecret = 17;
			}

			UCLASS()
			class UCoverageUClassPrivateDerivedObject : UCoverageUClassPrivateBaseObject
			{
				int ReadBaseSecret()
				{
					return BaseSecret;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_InheritedPrivateAccessFailure"),
			TEXT("ASCoverageUClassInheritedPrivateAccessFailure.as"),
			InheritedPrivateSource,
			MakeArrayView(InheritedPrivateDiagnostics))));
	}

	TEST_METHOD(UClassPrivateAllowPrivateAccessPropertyVisibility)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageUClass_PrivateAllowPrivateAccessPropertyVisibility"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPrivatePropertyVisibilityObject : UObject
			{
				UPROPERTY(BlueprintReadWrite, meta=(AllowPrivateAccess))
				private int AllowedPrivateValue = 37;

				UPROPERTY(BlueprintReadWrite)
				private int HiddenPrivateValue = 41;

				UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess))
				private int ReadOnlyPrivateValue = 43;

				UFUNCTION(BlueprintCallable)
				int ReadValues()
				{
					return AllowedPrivateValue + HiddenPrivateValue + ReadOnlyPrivateValue;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPrivateAllowPrivateAccessPropertyVisibility.as"), ScriptSource)));

		UClass* VisibilityClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPrivatePropertyVisibilityObject"));
		ASSERT_THAT(IsNotNull(VisibilityClass, TEXT("Private property visibility class should be generated")));
		if (VisibilityClass == nullptr)
		{
			return;
		}

		FProperty* AllowedPrivateProperty = VisibilityClass->FindPropertyByName(TEXT("AllowedPrivateValue"));
		FProperty* HiddenPrivateProperty = VisibilityClass->FindPropertyByName(TEXT("HiddenPrivateValue"));
		FProperty* ReadOnlyPrivateProperty = VisibilityClass->FindPropertyByName(TEXT("ReadOnlyPrivateValue"));
		ASSERT_THAT(IsNotNull(AllowedPrivateProperty, TEXT("AllowPrivateAccess private property should be generated")));
		ASSERT_THAT(IsNotNull(HiddenPrivateProperty, TEXT("Plain private property should still be generated")));
		ASSERT_THAT(IsNotNull(ReadOnlyPrivateProperty, TEXT("BlueprintReadOnly private property should be generated")));
		if (AllowedPrivateProperty == nullptr || HiddenPrivateProperty == nullptr || ReadOnlyPrivateProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(AllowedPrivateProperty->HasMetaData(TEXT("AllowPrivateAccess")), TEXT("AllowPrivateAccess metadata should round-trip on private properties")));
		ASSERT_THAT(IsTrue(AllowedPrivateProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("AllowPrivateAccess should permit BlueprintReadWrite visibility on private properties")));
		ASSERT_THAT(IsFalse(AllowedPrivateProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("BlueprintReadWrite private property should remain writable when AllowPrivateAccess is present")));

		ASSERT_THAT(IsFalse(HiddenPrivateProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("Private BlueprintReadWrite property without AllowPrivateAccess should not be Blueprint visible")));
		ASSERT_THAT(IsFalse(HiddenPrivateProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("Hidden private BlueprintReadWrite property should not become Blueprint read-only")));

		ASSERT_THAT(IsTrue(ReadOnlyPrivateProperty->HasMetaData(TEXT("AllowPrivateAccess")), TEXT("AllowPrivateAccess metadata should round-trip on read-only private properties")));
		ASSERT_THAT(IsTrue(ReadOnlyPrivateProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("AllowPrivateAccess should permit BlueprintReadOnly visibility on private properties")));
		ASSERT_THAT(IsTrue(ReadOnlyPrivateProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("BlueprintReadOnly private property should remain read-only when AllowPrivateAccess is present")));

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), VisibilityClass, TEXT("CoveragePrivatePropertyVisibilityObject"), RF_Transient);
		ASSERT_THAT(IsNotNull(Instance, TEXT("Private property visibility object should instantiate")));
		if (Instance == nullptr)
		{
			return;
		}

		FFunctionInvoker ReadValuesInvoker(*TestRunner, Instance, TEXT("ReadValues"));
		ASSERT_THAT(IsTrue(ReadValuesInvoker.IsValid(), TEXT("ReadValues should be invokable on the private property visibility object")));
		if (!ReadValuesInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(121, ReadValuesInvoker.CallAndReturn<int32>(INDEX_NONE), TEXT("Private values should remain script-readable inside the declaring class")));
	}
};

#endif
