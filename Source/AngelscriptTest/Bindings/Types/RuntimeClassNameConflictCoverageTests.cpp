#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "Misc/ScopeExit.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ClassNameConflictCoveragePrivate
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
    struct FCurrentClassNameConflictRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentClassNameConflictRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ClassNameConflictSeed"),TEXT("ClassNameConflictSeed.as"),TEXT("int ClassNameConflictSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
        bool Publish(ECompileType Type,FName ModuleName,const FString& OriginalFilename,const FString& Source,FAngelscriptCompileTraceSummary& Summary,bool SuppressLogs)
        {
            Summary=FAngelscriptCompileTraceSummary();auto& Test=Runtime.Test;
            auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
            if(!Test.TestNotNull(TEXT("Name conflict publication retains its explicit owning Engine"),Owner))return false;
            Owner->ResetDiagnostics();
            const FString Path=Runtime.Root/FString::Printf(TEXT("Compile-%d"),Runtime.CompileIndex)/(ModuleName.ToString()+TEXT(".as"));
            Test.AddInfo(FString::Printf(TEXT("Original name-conflict memory filename=%s;disk module identity=%s"),*OriginalFilename,*Path));
            if(!Test.TestTrue(TEXT("Original name conflict source stays in Runtime scratch root"),FPaths::IsUnderDirectory(Path,Runtime.Root))
                ||!Test.TestTrue(TEXT("Complete original name conflict source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
            const auto PreviousVerbosity=Angelscript.GetVerbosity();if(SuppressLogs)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
            ON_SCOPE_EXIT{if(SuppressLogs)Angelscript.SetVerbosity(PreviousVerbosity);};
            const auto Mode=Type==ECompileType::SoftReloadOnly?EAngelscriptSourceReloadMode::Compatible:EAngelscriptSourceReloadMode::Structural;
            const bool Applied=Runtime.CompiledOwner->ReloadSources(Mode)==EAngelscriptSourceReloadResult::Applied;
            Summary.CompileResult=Applied?ECompileResult::FullyHandled:ECompileResult::Error;
            for(const auto& Pair:Owner->Diagnostics)for(const auto& Diagnostic:Pair.Value.Diagnostics)Summary.Diagnostics.Add({Diagnostic.Message,Diagnostic.bIsError});
            if(Summary.Diagnostics.IsEmpty()&&!Runtime.CompiledOwner->GetDiagnostic().IsEmpty())Summary.Diagnostics.Add({Runtime.CompiledOwner->GetDiagnostic(),!Applied});
            return Applied;
        }
    };
    static bool CompileAnnotatedModuleFromMemory(FCurrentClassNameConflictRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source)
    {FAngelscriptCompileTraceSummary Summary;return Fixture.Publish(ECompileType::FullReload,ModuleName,Filename,Source,Summary,false);}
    static bool CompileModuleWithSummary(FCurrentClassNameConflictRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressLogs)
    {return Fixture&&Fixture->Runtime.Test.TestTrue(TEXT("Original name conflict scenario requests preprocessing"),UsePreprocessor)&&Fixture->Publish(Type,ModuleName,Filename,Source,Summary,SuppressLogs);}
    static bool CompileModuleWithResult(FCurrentClassNameConflictRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,ECompileResult& Result)
    {FAngelscriptCompileTraceSummary Summary;const bool Applied=Fixture&&Fixture->Publish(Type,ModuleName,Filename,Source,Summary,false);Result=Summary.CompileResult;return Applied;}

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
TEST_CLASS_WITH_FLAGS(ClassNameConflictCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName StructConflictModuleName = FName(TEXT("ASClassGeneratorStructNameConflict"));
	inline static const FName ClassConflictModuleName = FName(TEXT("ASClassGeneratorClassNameConflict"));
	inline static const FName ErrorRecoveryModuleName = FName(TEXT("ASClassGeneratorNameConflictRecovery"));

	static const FAngelscriptCompileTraceDiagnosticSummary* FindErrorDiagnosticContaining(
		const TArray<FAngelscriptCompileTraceDiagnosticSummary>& Diagnostics,
		const FString& Fragment)
	{
		return Diagnostics.FindByPredicate(
			[&Fragment](const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic)
			{
				return Diagnostic.bIsError && Diagnostic.Message.Contains(Fragment);
			});
	}

	static UObject* CreatePackageConflictObject(FAngelscriptEngine& Engine, const FName ObjectName)
	{
		return NewObject<UEnum>(
			Engine.GetPackageInstance(),
			ObjectName,
			RF_Transient);
	}

	static void RetireConflictObject(UObject* ConflictObject)
	{
		if (ConflictObject == nullptr)
		{
			return;
		}

		ConflictObject->Rename(
			nullptr,
			GetTransientPackage(),
			REN_DontCreateRedirectors | REN_NonTransactional);
		ConflictObject->MarkAsGarbage();
	}

public:
	TEST_METHOD(StructNameConflictWithNonStructObjectFailsClosed)
	{
        FCurrentClassNameConflictRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Class name conflict fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		UObject* ConflictObject = CreatePackageConflictObject(Engine, TEXT("ClassGeneratorNameConflictStruct"));
        TStrongObjectPtr<UObject> ConflictObservationLease(ConflictObject);
		ON_SCOPE_EXIT
		{
			RetireConflictObject(ConflictObject);
		};

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			USTRUCT()
			struct FClassGeneratorNameConflictStruct
			{
				UPROPERTY()
				int Value = 1;
			}
			)AS"));

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Runtime,
			ECompileType::FullReload,
			StructConflictModuleName,
			TEXT("ClassGeneratorNameConflictStruct.as"),
			ScriptSource,
			true,
			Summary,
			true);

		ASSERT_THAT(IsFalse(bCompiled, TEXT("Struct-vs-nonstruct Unreal name conflict should fail compilation")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Summary.CompileResult, TEXT("Struct-vs-nonstruct conflict should report an error compile result")));
		ASSERT_THAT(IsNotNull(
			FindErrorDiagnosticContaining(Summary.Diagnostics, TEXT("has a name conflict with non-struct unreal object")),
			TEXT("Struct-vs-nonstruct conflict should emit the class-generator diagnostic")));
		ASSERT_THAT(IsFalse(
			Engine.GetClass(TEXT("FClassGeneratorNameConflictStruct")).IsValid(),
			TEXT("Struct-vs-nonstruct conflict should not publish a generated struct desc")));
	}
	TEST_METHOD(ClassNameConflictWithNonClassObjectFailsClosed)
	{
        FCurrentClassNameConflictRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Class name conflict fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		UObject* ConflictObject = CreatePackageConflictObject(Engine, TEXT("UClassGeneratorNameConflictObject"));
        TStrongObjectPtr<UObject> ConflictObservationLease(ConflictObject);
		ON_SCOPE_EXIT
		{
			RetireConflictObject(ConflictObject);
		};

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UClassGeneratorNameConflictObject : UObject
			{
				UPROPERTY()
				int Value = 1;
			}
			)AS"));

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Runtime,
			ECompileType::FullReload,
			ClassConflictModuleName,
			TEXT("ClassGeneratorNameConflictObject.as"),
			ScriptSource,
			true,
			Summary,
			true);

		ASSERT_THAT(IsFalse(bCompiled, TEXT("Class-vs-nonclass Unreal name conflict should fail compilation")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Summary.CompileResult, TEXT("Class-vs-nonclass conflict should report an error compile result")));
		ASSERT_THAT(IsNotNull(
			FindErrorDiagnosticContaining(Summary.Diagnostics, TEXT("has a name conflict with non-class unreal object")),
			TEXT("Class-vs-nonclass conflict should emit the class-generator diagnostic")));
		ASSERT_THAT(IsNull(
			FindGeneratedClass(&Engine, TEXT("UClassGeneratorNameConflictObject")),
			TEXT("Class-vs-nonclass conflict should not publish the generated class")));
	}
	TEST_METHOD(FixingRejectedReloadPublishesCorrectedClass)
	{
        FCurrentClassNameConflictRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Class name conflict fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		ON_SCOPE_EXIT
		{
		};

		const FString InitialSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UClassGeneratorNameConflictRecovery : UObject
			{
				UPROPERTY()
				int Value = 1;
			}
			)AS"));

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(Runtime, ErrorRecoveryModuleName, TEXT("ClassGeneratorNameConflictRecovery.as"), InitialSource),
			TEXT("Initial recovery module should compile")));
		ASSERT_THAT(IsNotNull(
			FindGeneratedClass(&Engine, TEXT("UClassGeneratorNameConflictRecovery")),
			TEXT("Initial recovery class should be published")));

		const FString RejectedSource = NormalizeInlineASSource(TEXT(R"AS(
			USTRUCT()
			struct FClassGeneratorNameConflictRecovery
			{
				UPROPERTY()
				int Value = 2;
			}
			)AS"));

		ECompileResult RejectedResult = ECompileResult::FullyHandled;
		TestRunner->AddExpectedErrorPlain(
			TEXT("Full Reload is required due to UPROPERTY() or UFUNCTION() changes"),
			EAutomationExpectedErrorFlags::Contains,
			1);
		ASSERT_THAT(IsFalse(
			CompileModuleWithResult(&Runtime, ECompileType::SoftReloadOnly, ErrorRecoveryModuleName, TEXT("ClassGeneratorNameConflictRecovery.as"), RejectedSource, RejectedResult),
			TEXT("Rejected reload should fail instead of swapping in the incompatible type kind")));
		ASSERT_THAT(IsTrue(
			RejectedResult == ECompileResult::Error || RejectedResult == ECompileResult::ErrorNeedFullReload,
			TEXT("Rejected reload should report an error result")));

		const FString FixedSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UClassGeneratorNameConflictRecovery : UObject
			{
				UPROPERTY()
				int Value = 3;
			}
			)AS"));

		ECompileResult FixedResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Runtime, ECompileType::FullReload, ErrorRecoveryModuleName, TEXT("ClassGeneratorNameConflictRecovery.as"), FixedSource, FixedResult),
			TEXT("Fixing a rejected reload should compile on the explicit full-reload path")));
		ASSERT_THAT(IsTrue(
			FixedResult == ECompileResult::FullyHandled || FixedResult == ECompileResult::PartiallyHandled,
			TEXT("Fixing a rejected reload should be handled")));

		UClass* FixedClass = FindGeneratedClass(&Engine, TEXT("UClassGeneratorNameConflictRecovery"));
		ASSERT_THAT(IsNotNull(FixedClass, TEXT("Fixing a rejected reload should publish the corrected class")));
		ASSERT_THAT(IsNotNull(
			FixedClass != nullptr ? FindFProperty<FIntProperty>(FixedClass, TEXT("Value")) : nullptr,
			TEXT("Fixing a rejected reload should publish the corrected reflected property")));
        TestRunner->AddInfo(TEXT("NameConflictRecoveryAllOriginalResultsCompleted"));
	}
};
}
#endif
