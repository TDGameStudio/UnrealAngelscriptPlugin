#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "Misc/ScopeExit.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace DefaultStatementSafetyCoveragePrivate
{
	inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}

    using FAngelscriptCompileTraceSummary=AngelscriptPreprocessorTestUtils::FCompileObservation;
    using FAngelscriptCompileTraceDiagnosticSummary=AngelscriptPreprocessorTestUtils::FCompileDiagnosticObservation;
    struct FCurrentDefaultSafetyRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentDefaultSafetyRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("DefaultSafetySeed"),TEXT("DefaultSafetySeed.as"),TEXT("int DefaultSafetySeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static bool CompileModuleWithSummary(FCurrentDefaultSafetyRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressLogs)
    {
        Summary=FAngelscriptCompileTraceSummary();
        if(!Fixture||Type!=ECompileType::FullReload||!Fixture->Runtime.Test.TestTrue(TEXT("Original safety scenario requests preprocessing"),UsePreprocessor))return false;
        auto& Test=Fixture->Runtime.Test;auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());
        if(!Test.TestNotNull(TEXT("Default safety retains explicit owning Engine"),Owner))return false;
        Owner->ResetDiagnostics();
        const FString Path=Fixture->Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture->Runtime.CompileIndex)/Filename;
        if(!Test.TestEqual(TEXT("Original safety module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
            ||!Test.TestTrue(TEXT("Original safety source stays in Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture->Runtime.Root))
            ||!Test.TestTrue(TEXT("Complete original safety source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
        const auto PreviousVerbosity=Angelscript.GetVerbosity();if(SuppressLogs)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
        ON_SCOPE_EXIT{if(SuppressLogs)Angelscript.SetVerbosity(PreviousVerbosity);};
        const bool Applied=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
        Summary.CompileResult=Applied?ECompileResult::FullyHandled:ECompileResult::Error;
        for(const auto& Pair:Owner->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)Summary.Diagnostics.Add({D.Message,D.bIsError});
        if(Summary.Diagnostics.IsEmpty()&&!Fixture->Runtime.CompiledOwner->GetDiagnostic().IsEmpty())Summary.Diagnostics.Add({Fixture->Runtime.CompiledOwner->GetDiagnostic(),!Applied});
        // The old helper compiled one memory module at a time. A rejected disk
        // source must not contaminate the next independent case in this method.
        if(!Applied)Test.TestTrue(TEXT("Rejected safety source is removed before the next original scenario"),IFileManager::Get().Delete(*Path,false,true,true));
        return Applied;
    }

UClass* FindGeneratedClass(FAngelscriptEngine* Engine, FName ClassName)
{
	if (Engine == nullptr)
	{
		return nullptr;
	}

	UPackage* Package = Engine->GetPackageInstance();
	if (Package == nullptr)
	{
		return nullptr;
	}

	const FString ClassNameStr = ClassName.ToString();
	if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr))
	{
		if (UASClass* ScriptClass = Cast<UASClass>(Found))
		{
			return ScriptClass->GetMostUpToDateClass();
		}
		return Found;
	}

	if (ClassNameStr.Len() >= 2 && (ClassNameStr[0] == TEXT('U') || ClassNameStr[0] == TEXT('A')) && FChar::IsUpper(ClassNameStr[1]))
	{
		if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr.Mid(1)))
		{
			if (UASClass* ScriptClass = Cast<UASClass>(Found))
			{
				return ScriptClass->GetMostUpToDateClass();
			}
			return Found;
		}
	}

	return nullptr;
}
TEST_CLASS_WITH_FLAGS(DefaultStatementSafetyCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static bool SummaryContainsDiagnosticMessage(const FAngelscriptCompileTraceSummary& Summary, const FString& ExpectedMessage)
	{
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			if (Diagnostic.Message.Contains(ExpectedMessage))
			{
				return true;
			}
		}

		return false;
	}

	static bool CompileSafetyScript(
		FAutomationTestBase& Test,
        FCurrentDefaultSafetyRuntime& Fixture,
		FAngelscriptEngine& Engine,
		const FName ModuleName,
		const FString& ClassName,
		const FString& Script,
		const bool bExpectedCompile,
		FAngelscriptCompileTraceSummary& OutSummary)
	{
		const bool bCompiled = CompileModuleWithSummary(
            &Fixture,
			ECompileType::FullReload,
			ModuleName,
			FString::Printf(TEXT("%s.as"), *ModuleName.ToString()),
			Script,
			true,
			OutSummary,
			!bExpectedCompile);

        for(const auto& Diagnostic:OutSummary.Diagnostics)Test.AddInfo(TEXT("ActualDefaultSafetyDiagnostic: ")+Diagnostic.Message);
		FNoDiscardAsserter LocalAssert(Test);
		if (bExpectedCompile)
		{
			if (!LocalAssert.IsTrue(bCompiled, *FString::Printf(TEXT("%s should compile"), *ClassName)))
			{
				return false;
			}

			return LocalAssert.IsNotNull(FindGeneratedClass(&Engine, *ClassName), *FString::Printf(TEXT("%s should publish a generated class"), *ClassName));
		}

		return LocalAssert.IsFalse(bCompiled, *FString::Printf(TEXT("%s should fail compilation"), *ClassName));
	}

public:
	TEST_METHOD(UnsafeDuringConstructionRejectsDefaultAndConstructor)
	{
        FCurrentDefaultSafetyRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default safety fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);



		const FString UnsafeDefaultScript = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UUnsafeDefaultTarget : UObject
			{
				UPROPERTY()
				int Value = 0;

				int UnsafeValue() unsafe_during_construction
				{
					return 7;
				}

				UUnsafeDefaultTarget()
				{
					Value = UnsafeValue();
				}
			}
			)AS"));

		FAngelscriptCompileTraceSummary UnsafeDefaultSummary;
		if (!CompileSafetyScript(*TestRunner, Runtime, Engine, TEXT("ASUnsafeDefault"), TEXT("UUnsafeDefaultTarget"), UnsafeDefaultScript, false, UnsafeDefaultSummary))
		{ return; }
		ASSERT_THAT(IsTrue(
			SummaryContainsDiagnosticMessage(UnsafeDefaultSummary, TEXT("unsafe during construction")),
			TEXT("Unsafe default call should report unsafe construction diagnostics")));

		const FString UnsafeConstructorScript = NormalizeInlineASSource(TEXT(R"AS(
			class UnsafeConstructorCarrier
			{
				int Value = 0;

				int UnsafeValue() unsafe_during_construction
				{
					return 7;
				}

				UnsafeConstructorCarrier()
				{
					Value = UnsafeValue();
				}
			}

			int Entry()
			{
				UnsafeConstructorCarrier Carrier = UnsafeConstructorCarrier();
				return Carrier.Value;
			}
			)AS"));

		FAngelscriptCompileTraceSummary UnsafeConstructorSummary;
		if (!CompileSafetyScript(*TestRunner, Runtime, Engine, TEXT("ASUnsafeConstructor"), TEXT("UnsafeConstructorCarrier"), UnsafeConstructorScript, false, UnsafeConstructorSummary))
		{ return; }
		ASSERT_THAT(IsTrue(
			SummaryContainsDiagnosticMessage(UnsafeConstructorSummary, TEXT("unsafe during construction")),
			TEXT("Unsafe constructor call should report unsafe construction diagnostics")));

		const FString UnsafeOrdinaryScript = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UUnsafeOrdinaryTarget : UObject
			{
				UPROPERTY()
				int Value = 0;

				int UnsafeValue() unsafe_during_construction
				{
					return 7;
				}

				UFUNCTION()
				int Entry()
				{
					return UnsafeValue();
				}
			}
			)AS"));

		FAngelscriptCompileTraceSummary UnsafeOrdinarySummary;
		if (!CompileSafetyScript(*TestRunner, Runtime, Engine, TEXT("ASUnsafeOrdinary"), TEXT("UUnsafeOrdinaryTarget"), UnsafeOrdinaryScript, true, UnsafeOrdinarySummary))
		{ return; }
	}
	TEST_METHOD(DefaultsOnlyAccess)
	{
        FCurrentDefaultSafetyRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default safety fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);



		const FString DefaultsOnlyOkScript = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UDefaultsOnlyOkTarget : UObject
			{
				UPROPERTY()
				int Value = 0;

				int BuildDefaultValue() defaults
				{
					Value = 7;
					return Value;
				}

				UDefaultsOnlyOkTarget()
				{
					Value = BuildDefaultValue();
				}
			}
			)AS"));

		FAngelscriptCompileTraceSummary DefaultsOnlyOkSummary;
		if (!CompileSafetyScript(*TestRunner, Runtime, Engine, TEXT("ASDefaultsOnlyOk"), TEXT("UDefaultsOnlyOkTarget"), DefaultsOnlyOkScript, true, DefaultsOnlyOkSummary))
		{ return; }

		const FString DefaultsOnlyRejectScript = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UDefaultsOnlyRejectTarget : UObject
			{
				UPROPERTY()
				int Value = 0;

				int BuildDefaultValue() defaults
				{
					Value = 7;
					return Value;
				}

				UFUNCTION()
				int Entry()
				{
					return BuildDefaultValue();
				}
			}
			)AS"));

		FAngelscriptCompileTraceSummary DefaultsOnlyRejectSummary;
		if (!CompileSafetyScript(*TestRunner, Runtime, Engine, TEXT("ASDefaultsOnlyReject"), TEXT("UDefaultsOnlyRejectTarget"), DefaultsOnlyRejectScript, false, DefaultsOnlyRejectSummary))
		{ return; }
		ASSERT_THAT(IsTrue(
			SummaryContainsDiagnosticMessage(DefaultsOnlyRejectSummary, TEXT("only accessible from default statements")),
			TEXT("Defaults-only ordinary call should report an access diagnostic")));
	}
};
}
#endif
