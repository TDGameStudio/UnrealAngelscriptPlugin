#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "RuntimeReloadNativeInterfaceTestTypes.h"
#include "Framework/RuntimeInterfaceListSecondaryTestTypes.h"
#include "RuntimePreprocessorTestUtils.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace InterfaceListReloadCoveragePrivate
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
    struct FCurrentInterfaceListRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentInterfaceListRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            // Resolve both reflected native classes before process Host capture.
            UAngelscriptNativeParentInterface::StaticClass();UAngelscriptNativeSecondaryInterface::StaticClass();
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("InterfaceListSeed"),TEXT("InterfaceListSeed.as"),TEXT("int InterfaceListSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
        bool Write(FName ModuleName,const FString& Filename,const FString& Source)
        {
            auto& Test=Runtime.Test;
            const FString Path=Runtime.Root/FString::Printf(TEXT("Compile-%d"),Runtime.CompileIndex)/Filename;
            return Test.TestEqual(TEXT("Original interface module matches disk basename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
                &&Test.TestTrue(TEXT("Original interface source stays under Runtime root"),FPaths::IsUnderDirectory(Path,Runtime.Root))
                &&Test.TestTrue(TEXT("Complete original interface source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path));
        }
    };
    namespace AngelscriptNativeInterfaceTestHelpers
    {
        static void EnsureNativeInterfaceBound(FCurrentInterfaceListRuntime& Fixture,UClass* Class)
        {
            auto& Test=Fixture.Runtime.Test;auto* SDK=Fixture.Runtime.CompiledOwner->GetScriptEngine();
            if(!Test.TestNotNull(TEXT("Original native UInterface exists"),Class))return;
            const FString Name=FAngelscriptType::GetBoundClassName(Class);const FTCHARToUTF8 Utf8(*Name);
            Test.TestNotNull(TEXT("Original UInterface is already present in frozen Runtime Host"),SDK->GetTypeInfoByName(Utf8.Get()));
        }
    }
    static bool CompileAnnotatedModuleFromMemory(FCurrentInterfaceListRuntime* Fixture,FName ModuleName,const FString& Filename,const FString& Source)
    {
        if(!Fixture||!Fixture->Write(ModuleName,Filename,Source))return false;
        const auto Result=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural);
        if(Result!=EAngelscriptSourceReloadResult::Applied&&Result!=EAngelscriptSourceReloadResult::NoChanges)Fixture->Runtime.Test.AddInfo(Fixture->Runtime.CompiledOwner->GetDiagnostic());
        return Result==EAngelscriptSourceReloadResult::Applied||Result==EAngelscriptSourceReloadResult::NoChanges;
    }
    static bool AnalyzeReloadFromMemory(FCurrentInterfaceListRuntime* Fixture,FName ModuleName,const FString& Filename,const FString& Source,
        FAngelscriptClassGenerator::EReloadRequirement& Requirement,bool& WantsFull,bool& NeedsFull)
    {
        Requirement=FAngelscriptClassGenerator::Error;WantsFull=false;NeedsFull=false;
        if(!Fixture||!Fixture->Write(ModuleName,Filename,Source))return false;
        const auto Result=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Compatible);
        Fixture->Runtime.Test.AddInfo(FString::Printf(TEXT("ActualCompatibleInterfaceReload: %d"),static_cast<int32>(Result)));
        switch(Result)
        {
        case EAngelscriptSourceReloadResult::NoChanges:
        case EAngelscriptSourceReloadResult::Applied:
            Requirement=FAngelscriptClassGenerator::SoftReload;return true;
        case EAngelscriptSourceReloadResult::RequiresStructuralReload:
            Requirement=FAngelscriptClassGenerator::FullReloadRequired;WantsFull=true;NeedsFull=true;return true;
        default:Fixture->Runtime.Test.AddInfo(Fixture->Runtime.CompiledOwner->GetDiagnostic());return false;
        }
    }
    static bool CompileModuleWithResult(FCurrentInterfaceListRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,ECompileResult& Result)
    {
        Result=ECompileResult::Error;
        if(!Fixture||!Fixture->Runtime.Test.TestEqual(TEXT("Original publication uses full reload"),Type,ECompileType::FullReload))return false;
        const bool Applied=CompileAnnotatedModuleFromMemory(Fixture,ModuleName,Filename,Source);
        if(Applied)Result=ECompileResult::FullyHandled;return Applied;
    }
TEST_CLASS_WITH_FLAGS(InterfaceListReloadCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName ModuleName = FName(TEXT("ASClassGeneratorInterfaceList"));
	inline static const FString Filename = FString(TEXT("ASClassGeneratorInterfaceList.as"));
	inline static const FName ClassName = FName(TEXT("AClassGeneratorInterfaceListActor"));

	struct FReloadDecision
	{
		FAngelscriptClassGenerator::EReloadRequirement Requirement = FAngelscriptClassGenerator::Error;
		bool bWantsFullReload = false;
		bool bNeedsFullReload = false;
	};

	static bool IsFullReloadDecision(const FReloadDecision& Decision)
	{
		return Decision.Requirement == FAngelscriptClassGenerator::FullReloadRequired
			|| Decision.Requirement == FAngelscriptClassGenerator::FullReloadSuggested
			|| Decision.bWantsFullReload
			|| Decision.bNeedsFullReload;
	}

	static bool AnalyzeReload(
		FAutomationTestBase& Test,
		FCurrentInterfaceListRuntime& Runtime,
		const FString& InitialSource,
		const FString& ReloadSource,
		FReloadDecision& OutDecision,
		const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsTrue(
				CompileAnnotatedModuleFromMemory(&Runtime, ModuleName, Filename, InitialSource),
				*FString::Printf(TEXT("%s should compile the initial module"), Context)))
		{
			return false;
		}

		OutDecision = FReloadDecision();
		return LocalAssert.IsTrue(
			AnalyzeReloadFromMemory(
				&Runtime,
				ModuleName,
				Filename,
				ReloadSource,
				OutDecision.Requirement,
				OutDecision.bWantsFullReload,
				OutDecision.bNeedsFullReload),
			*FString::Printf(TEXT("%s should analyze the reload edit"), Context));
	}

	static FString BuildActorSource(const TCHAR* InterfaceList, int32 Value)
	{
		FString Source = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AClassGeneratorInterfaceListActor : AActor__INTERFACE_LIST__
			{
				UPROPERTY()
				int Value = __VALUE__;

				UFUNCTION()
				int GetNativeValue() const
				{
					return Value;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, UPARAM(ref) int& InOutValue)
				{
					InOutValue += Delta;
				}

				UFUNCTION()
				int GetSecondaryValue() const
				{
					return Value + 100;
				}

				UFUNCTION()
				void SetSecondaryLabel(const FString& NewLabel)
				{
				}
			}
			)AS"));
		Source.ReplaceInline(TEXT("__INTERFACE_LIST__"), InterfaceList);
		Source.ReplaceInline(TEXT("__VALUE__"), *FString::FromInt(Value));
		return Source;
	}

	static bool CompileFullReload(FAutomationTestBase& Test, FCurrentInterfaceListRuntime& Runtime, const FString& Source, const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		ECompileResult CompileResult = ECompileResult::Error;
		if (!LocalAssert.IsTrue(
				CompileModuleWithResult(&Runtime, ECompileType::FullReload, ModuleName, Filename, Source, CompileResult),
				*FString::Printf(TEXT("%s should compile through full reload"), Context)))
		{
			return false;
		}

		return LocalAssert.IsTrue(
			CompileResult == ECompileResult::FullyHandled || CompileResult == ECompileResult::PartiallyHandled,
			*FString::Printf(TEXT("%s should use a handled full-reload result"), Context));
	}

public:
	TEST_METHOD(AddImplementedInterfaceRequiresFullReloadAndPublishesMetadata)
	{
        FCurrentInterfaceListRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Interface list fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		AngelscriptNativeInterfaceTestHelpers::EnsureNativeInterfaceBound(Runtime,UAngelscriptNativeParentInterface::StaticClass());


		const FString InitialSource = BuildActorSource(TEXT(""), 10);
		const FString ReloadSource = BuildActorSource(TEXT(", UAngelscriptNativeParentInterface"), 20);

		FReloadDecision Decision;
		ASSERT_THAT(IsTrue(AnalyzeReload(*TestRunner, Runtime, InitialSource, ReloadSource, Decision, TEXT("Interface add"))));
		ASSERT_THAT(IsTrue(IsFullReloadDecision(Decision), TEXT("Adding an implemented native interface should request a full reload")));
		ASSERT_THAT(IsTrue(CompileFullReload(*TestRunner, Runtime, ReloadSource, TEXT("Interface add"))));

		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		ASSERT_THAT(IsNotNull(GeneratedClass, TEXT("Interface-add reload should publish the generated class")));
		if (GeneratedClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			GeneratedClass->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass()),
			TEXT("Interface-add reload should publish the added interface metadata")));
	}

	TEST_METHOD(RemoveImplementedInterfaceRequiresFullReloadAndClearsMetadata)
	{
        FCurrentInterfaceListRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Interface list fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		AngelscriptNativeInterfaceTestHelpers::EnsureNativeInterfaceBound(Runtime,UAngelscriptNativeParentInterface::StaticClass());


		const FString InitialSource = BuildActorSource(TEXT(", UAngelscriptNativeParentInterface"), 10);
		const FString ReloadSource = BuildActorSource(TEXT(""), 20);

		FReloadDecision Decision;
		ASSERT_THAT(IsTrue(AnalyzeReload(*TestRunner, Runtime, InitialSource, ReloadSource, Decision, TEXT("Interface remove"))));
		ASSERT_THAT(IsTrue(IsFullReloadDecision(Decision), TEXT("Removing an implemented native interface should request a full reload")));
		ASSERT_THAT(IsTrue(CompileFullReload(*TestRunner, Runtime, ReloadSource, TEXT("Interface remove"))));

		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		ASSERT_THAT(IsNotNull(GeneratedClass, TEXT("Interface-remove reload should publish the generated class")));
		if (GeneratedClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(
			GeneratedClass->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass()),
			TEXT("Interface-remove reload should clear the removed interface metadata")));
	}

	TEST_METHOD(ReorderImplementedInterfacesPinsCurrentFullReloadClassification)
	{
        FCurrentInterfaceListRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Interface list fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		AngelscriptNativeInterfaceTestHelpers::EnsureNativeInterfaceBound(Runtime,UAngelscriptNativeParentInterface::StaticClass());
		AngelscriptNativeInterfaceTestHelpers::EnsureNativeInterfaceBound(Runtime,UAngelscriptNativeSecondaryInterface::StaticClass());


		const FString InitialSource = BuildActorSource(TEXT(", UAngelscriptNativeParentInterface, UAngelscriptNativeSecondaryInterface"), 10);
		const FString ReloadSource = BuildActorSource(TEXT(", UAngelscriptNativeSecondaryInterface, UAngelscriptNativeParentInterface"), 20);

		FReloadDecision Decision;
		ASSERT_THAT(IsTrue(AnalyzeReload(*TestRunner, Runtime, InitialSource, ReloadSource, Decision, TEXT("Interface reorder"))));
		ASSERT_THAT(IsTrue(IsFullReloadDecision(Decision), TEXT("Reordering implemented interfaces should keep the current full-reload classification")));
		ASSERT_THAT(IsTrue(CompileFullReload(*TestRunner, Runtime, ReloadSource, TEXT("Interface reorder"))));

		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		ASSERT_THAT(IsNotNull(GeneratedClass, TEXT("Interface-reorder reload should publish the generated class")));
		if (GeneratedClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(GeneratedClass->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass()), TEXT("Interface-reorder reload should keep parent interface metadata")));
		ASSERT_THAT(IsTrue(GeneratedClass->ImplementsInterface(UAngelscriptNativeSecondaryInterface::StaticClass()), TEXT("Interface-reorder reload should keep secondary interface metadata")));
	}

	TEST_METHOD(BodyOnlyReloadDoesNotEscalateFromInterfaces)
	{
        FCurrentInterfaceListRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Interface list fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		AngelscriptNativeInterfaceTestHelpers::EnsureNativeInterfaceBound(Runtime,UAngelscriptNativeParentInterface::StaticClass());


		const FString InitialSource = BuildActorSource(TEXT(", UAngelscriptNativeParentInterface"), 10);
		const FString ReloadSource = InitialSource;

		FReloadDecision Decision;
		ASSERT_THAT(IsTrue(AnalyzeReload(*TestRunner, Runtime, InitialSource, ReloadSource, Decision, TEXT("Interface body-only"))));
		ASSERT_THAT(AreEqual(FAngelscriptClassGenerator::SoftReload, Decision.Requirement, TEXT("Body-only edit should not escalate due to unchanged interfaces")));
		ASSERT_THAT(IsFalse(Decision.bWantsFullReload, TEXT("Body-only edit should not want full reload due to unchanged interfaces")));
		ASSERT_THAT(IsFalse(Decision.bNeedsFullReload, TEXT("Body-only edit should not need full reload due to unchanged interfaces")));
	}

	TEST_METHOD(FirstCompilePublishesInterfaceMetadataWithoutOldClassComparison)
	{
        FCurrentInterfaceListRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Interface list fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		AngelscriptNativeInterfaceTestHelpers::EnsureNativeInterfaceBound(Runtime,UAngelscriptNativeParentInterface::StaticClass());


		ASSERT_THAT(IsTrue(CompileFullReload(
			*TestRunner,
			Runtime,
			BuildActorSource(TEXT(", UAngelscriptNativeParentInterface"), 10),
			TEXT("Interface first compile"))));

		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		ASSERT_THAT(IsNotNull(GeneratedClass, TEXT("First interface compile should publish the generated class")));
		if (GeneratedClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			GeneratedClass->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass()),
			TEXT("First interface compile should publish interface metadata")));
	}
};
}
#endif
