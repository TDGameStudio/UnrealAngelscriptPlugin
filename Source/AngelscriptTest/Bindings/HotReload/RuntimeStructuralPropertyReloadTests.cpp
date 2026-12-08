#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Core/Compilation/AngelscriptCompilationEvents.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Class.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#define ASTEST_AS(Source) AngelscriptRuntimeStructuralPropertyReloadTests::NormalizeInlineASSource(TEXT(Source))
#define ASTEST_RESET_ENGINE(Engine) (Engine).Runtime.Stop()
namespace AngelscriptRuntimeStructuralPropertyReloadTests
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

struct FAngelscriptCompileTraceDiagnosticSummary
{
	FString Section;
	int32 Row = 0;
	int32 Column = 0;
	bool bIsError = false;
	bool bIsInfo = false;
	FString Message;
};

struct FAngelscriptCompileTraceSummary
{
	bool bCompileSucceeded = false;
	ECompileType CompileType = ECompileType::SoftReloadOnly;
	ECompileResult CompileResult = ECompileResult::Error;
	bool bUsedPreprocessor = false;
	int32 ModuleDescCount = 0;
	int32 CompiledModuleCount = 0;
	TArray<FString> ModuleNames;
	TArray<FString> AbsoluteFilenames;
	TArray<FAngelscriptCompileTraceDiagnosticSummary> Diagnostics;
};

    struct FRuntimeStructuralPropertyFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/structural-properties") / Id);
        FAngelscriptEngine Runtime;
        FAngelscriptEngine& Context() const
        {
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
            check(Context); return *Context;
        }
        auto GetEnum(const FString& Name) { return Context().GetEnum(Name); }
        bool Write(const FString& Filename, const FString& Source)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename));
        }
        bool Start()
        {
            FAngelscriptEngineStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASStructuralProperty_") + Id;
            Runtime.Start(Request); return Runtime.IsReady();
        }
        void DiscardModule(const TCHAR*) { Runtime.Stop(); }
    };

TEST_CLASS_WITH_FLAGS(StructuralPropertyReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:

	inline static const FName BasicModuleName = FName(TEXT("HotReloadPropertyFullBasic"));
	inline static const FString BasicFilename = FString(TEXT("HotReloadPropertyFullBasic.as"));
	inline static const FName BasicClassName = FName(TEXT("UFullReloadTarget"));

	inline static const FName EnumModuleName = FName(TEXT("HotReloadPropertyFullEnum"));
	inline static const FString EnumFilename = FString(TEXT("HotReloadPropertyFullEnum.as"));
	inline static const FName EnumClassName = FName(TEXT("UFullReloadEnumTarget"));
	inline static const FString EnumName = FString(TEXT("EFullReloadEnumState"));

	inline static const FName FailureModuleName = FName(TEXT("HotReloadPropertyFullFailure"));
	inline static const FString FailureFilename = FString(TEXT("HotReloadPropertyFullFailure.as"));
	inline static const FName FailureClassName = FName(TEXT("UFullReloadFailureTarget"));

	inline static const FName RemovalModuleName = FName(TEXT("HotReloadPropertyFullRemoval"));
	inline static const FString RemovalFilename = FString(TEXT("HotReloadPropertyFullRemoval.as"));
	inline static const FName RemovalClassName = FName(TEXT("UFullReloadRemovalTarget"));

	inline static const FName TypeChangeModuleName = FName(TEXT("HotReloadPropertyFullTypeChange"));
	inline static const FString TypeChangeFilename = FString(TEXT("HotReloadPropertyFullTypeChange.as"));
	inline static const FName TypeChangeClassName = FName(TEXT("UFullReloadTypeChangeTarget"));

	inline static const FName SpecifierModuleName = FName(TEXT("HotReloadPropertyFullSpecifier"));
	inline static const FString SpecifierFilename = FString(TEXT("HotReloadPropertyFullSpecifier.as"));
	inline static const FName SpecifierClassName = FName(TEXT("UFullReloadSpecifierTarget"));

	inline static const FName MultiClassModuleName = FName(TEXT("HotReloadPropertyFullMultiClass"));
	inline static const FString MultiClassFilename = FString(TEXT("HotReloadPropertyFullMultiClass.as"));
	inline static const FName MultiClassAName = FName(TEXT("UFullReloadMultiClassA"));
	inline static const FName MultiClassBName = FName(TEXT("UFullReloadMultiClassB"));

	inline static const FName InheritanceModuleName = FName(TEXT("HotReloadPropertyFullInheritance"));
	inline static const FString InheritanceFilename = FString(TEXT("HotReloadPropertyFullInheritance.as"));
	inline static const FName InheritanceBaseClassName = FName(TEXT("UFullReloadBaseTarget"));
	inline static const FName InheritanceChildClassName = FName(TEXT("UFullReloadChildTarget"));

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static bool IsErrorReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::Error || ReloadResult == ECompileResult::ErrorNeedFullReload;
	}

	static bool TryFindEnumValueBySuffix(const UEnum& Enum, const TCHAR* Suffix, int64& OutValue)
	{
		const FString ExpectedSuffix(Suffix);
		const int32 EnumeratorsToCheck = Enum.NumEnums();
		for (int32 Index = 0; Index < EnumeratorsToCheck; ++Index)
		{
			const FString EnumEntryName = Enum.GetNameByIndex(Index).ToString();
			if (EnumEntryName.EndsWith(TEXT("_MAX")))
			{
				continue;
			}

			if (EnumEntryName.EndsWith(ExpectedSuffix))
			{
				OutValue = Enum.GetValueByIndex(Index);
				return true;
			}
		}

		return false;
	}

	static int64 ReadEnumPropertyValue(const FEnumProperty& Property, const UObject& Object)
	{
		const uint8* ValuePtr = Property.ContainerPtrToValuePtr<uint8>(&Object);
		return Property.GetUnderlyingProperty()->GetSignedIntPropertyValue(ValuePtr);
	}

    static UObject* GetTransientPackageAsObject() { return GetTransientPackage(); }
    static UClass* FindGeneratedClass(FRuntimeStructuralPropertyFixture* Fixture, FName Name)
    { return Fixture->Runtime.FindScriptClass(Name.ToString()); }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeStructuralPropertyFixture* Fixture, FName Name,
        const FString& Filename, const FString& Source)
    {
        return FPaths::GetBaseFilename(Filename) == Name.ToString() && Fixture->Write(Filename, Source) && Fixture->Start();
    }
    static bool CompileModuleWithResult(FRuntimeStructuralPropertyFixture* Fixture, ECompileType Type, FName Name,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (Type != ECompileType::FullReload || FPaths::GetBaseFilename(Filename) != Name.ToString() || !Fixture->Write(Filename, Source)) return false;
        const auto Reload = Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        Result = Reload == EAngelscriptSourceReloadResult::Applied ? ECompileResult::FullyHandled
            : Reload == EAngelscriptSourceReloadResult::RequiresStructuralReload ? ECompileResult::ErrorNeedFullReload : ECompileResult::Error;
        return Result == ECompileResult::FullyHandled;
    }

    bool CompileModuleWithSummary(FRuntimeStructuralPropertyFixture* Fixture, ECompileType Type, FName Name,
        const FString& Filename, const FString& Source, bool bUsePreprocessor,
        FAngelscriptCompileTraceSummary& Summary, bool bSuppressCompileErrorLogs)
    {
        Summary = FAngelscriptCompileTraceSummary();
        Summary.CompileType = Type;
        if (!Fixture || !Fixture->Runtime.IsReady() || !bUsePreprocessor || Type != ECompileType::FullReload
            || FPaths::GetBaseFilename(Filename) != Name.ToString() || !Fixture->Write(Filename, Source)) return false;
        FAngelscriptEngine& Context = Fixture->Context();
        Context.Diagnostics.Empty();
        Context.LastEmittedDiagnostics.Empty();
        Context.bDiagnosticsDirty = false;
        Context.bIgnoreCompileErrorDiagnostics = false;
        // The retained caller requests expected-error handling. Keep all other
        // errors visible instead of muting the Angelscript log category.
        if (bSuppressCompileErrorLogs)
            TestRunner->AddExpectedError(TEXT("Angelscript: Hot reload failed due to script compile errors. Keeping all old script code."),
                EAutomationExpectedErrorFlags::Exact, 1);
        uint64 CompilationRunId = 0;
        int32 CompileEndCount = 0;
        const FDelegateHandle Listener = FAngelscriptCompilationEvents::RegisterListener(
            [&](const FAngelscriptCompilationEvent& Event)
            {
                if (!Event.bOnGameThread || !Event.ModuleNames.Contains(Name.ToString())) return;
                if (Event.Type == EAngelscriptCompilationEventType::PreprocessProcessChunks
                    || Event.Type == EAngelscriptCompilationEventType::PreprocessPostProcessCode)
                    Summary.bUsedPreprocessor = true;
                if (Event.Type == EAngelscriptCompilationEventType::CompileBegin)
                    CompilationRunId = Event.CompilationRunId;
                if (Event.Type != EAngelscriptCompilationEventType::CompileEnd
                    || !CompilationRunId || Event.CompilationRunId != CompilationRunId) return;
                ++CompileEndCount;
                Summary.CompileType = Event.CompileType;
                Summary.CompileResult = Event.CompileResult;
                Summary.bCompileSucceeded = Event.bSucceeded;
                Summary.ModuleDescCount = Event.ModuleCount;
                Summary.CompiledModuleCount = Event.CompiledModuleCount;
                Summary.ModuleNames = Event.ModuleNames;
                for (const FString& RelativeFilename : Event.FileNames)
                    Summary.AbsoluteFilenames.AddUnique(FPaths::ConvertRelativePathToFull(Fixture->Root / RelativeFilename));
            });
        ON_SCOPE_EXIT { FAngelscriptCompilationEvents::UnregisterListener(Listener); };
        const auto Reload = Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        for (const FString& AbsoluteFilename : Summary.AbsoluteFilenames)
        {
            if (const auto* Diagnostics = Context.Diagnostics.Find(AbsoluteFilename))
            {
                for (const auto& Diagnostic : Diagnostics->Diagnostics)
                {
                    auto& Item = Summary.Diagnostics.AddDefaulted_GetRef();
                    Item.Section = AbsoluteFilename;
                    Item.Row = Diagnostic.Row;
                    Item.Column = Diagnostic.Column;
                    Item.bIsError = Diagnostic.bIsError;
                    Item.bIsInfo = Diagnostic.bIsInfo;
                    Item.Message = Diagnostic.Message;
                }
            }
        }
        if (bSuppressCompileErrorLogs && (Summary.Diagnostics.Num() != 1 || !Summary.Diagnostics[0].bIsError
            || !Summary.Diagnostics[0].Message.Contains(TEXT("unresolved-return:UFullReloadFailureTarget::GetMissingValue"))))
            TestRunner->AddError(TEXT("The retained MissingType candidate must report its unresolved GetMissingValue return type."));
        if (CompileEndCount != 1 || !Summary.bUsedPreprocessor || Summary.Diagnostics.IsEmpty())
            TestRunner->AddError(TEXT("The retained failure scene requires a real preprocessor, one CompileEnd event and structured diagnostics."));
        if (Summary.bCompileSucceeded != (Reload == EAngelscriptSourceReloadResult::Applied))
            TestRunner->AddError(TEXT("The compiler event and Runtime reload result must agree for this single-module scene."));
        TestRunner->AddInfo(FString::Printf(TEXT("Retained structural property reload: CompileTrace result=%d modules=%d compiled=%d preprocessed=%d ends=%d diagnostics=%d"),
            int32(Summary.CompileResult), Summary.ModuleDescCount, Summary.CompiledModuleCount,
            Summary.bUsedPreprocessor, CompileEndCount, Summary.Diagnostics.Num()));
        for (const auto& Diagnostic : Summary.Diagnostics)
            TestRunner->AddInfo(FString::Printf(TEXT("Retained structural property reload: CompileDiagnostic row=%d column=%d error=%d message=%s"),
                Diagnostic.Row, Diagnostic.Column, Diagnostic.bIsError, *Diagnostic.Message));
        return Summary.bCompileSucceeded;
    }

public:
	TEST_METHOD(PropertyRemovalDropsFieldFromReplacementClass)
	{
		FRuntimeStructuralPropertyFixture Engine;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*RemovalModuleName.ToString());
			ASTEST_RESET_ENGINE(Engine);
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadRemovalTarget : UObject
			{
				UPROPERTY()
				int Value;

				UPROPERTY()
				int RemovedValue;

				UFullReloadRemovalTarget()
				{
					Value = 3;
					RemovedValue = 4;
				}
			}
			)AS");

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadRemovalTarget : UObject
			{
				UPROPERTY()
				int Value;

				UFullReloadRemovalTarget()
				{
					Value = 5;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, RemovalModuleName, RemovalFilename, ReloadV1Source),
			TEXT("Initial removal module compile should succeed")));

		UClass* ClassV1 = FindGeneratedClass(&Engine, RemovalClassName);
		ASSERT_THAT(IsNotNull(ClassV1, TEXT("Removal target class should exist before full reload")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ClassV1, TEXT("RemovedValue")), TEXT("Old class should expose RemovedValue before full reload")));

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, RemovalModuleName, RemovalFilename, ReloadV2Source, ReloadResult),
			TEXT("Removal full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Removal full reload should finish on a handled path")));

		UClass* ClassV2 = FindGeneratedClass(&Engine, RemovalClassName);
		ASSERT_THAT(IsNotNull(ClassV2, TEXT("Removal target class should exist after full reload")));
		ASSERT_THAT(AreNotEqual(ClassV1, ClassV2, TEXT("Removal full reload should replace the generated UClass instance")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(ClassV2, TEXT("RemovedValue")), TEXT("Replacement class should drop removed property")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ClassV1, TEXT("RemovedValue")), TEXT("Old class should keep its original removed-property layout")));

		FIntProperty* ValueProperty = FindFProperty<FIntProperty>(ClassV2, TEXT("Value"));
		ASSERT_THAT(IsNotNull(ValueProperty, TEXT("Replacement class should keep Value")));

		UObject* ObjectV2 = NewObject<UObject>(GetTransientPackageAsObject(), ClassV2);
		ASSERT_THAT(IsNotNull(ObjectV2, TEXT("Removal target should instantiate after full reload")));
		ASSERT_THAT(AreEqual(5, ValueProperty->GetPropertyValue_InContainer(ObjectV2), TEXT("Replacement class should use updated surviving property default")));
        TestRunner->AddInfo(TEXT("Retained structural property reload: PropertyRemovalDropsFieldFromReplacementClass originalAssertions=12 originalScripts=2"));
	}

	TEST_METHOD(PropertyTypeChangeReplacesFieldType)
	{
		FRuntimeStructuralPropertyFixture Engine;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*TypeChangeModuleName.ToString());
			ASTEST_RESET_ENGINE(Engine);
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadTypeChangeTarget : UObject
			{
				UPROPERTY()
				int Value;

				UFullReloadTypeChangeTarget()
				{
					Value = 8;
				}
			}
			)AS");

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadTypeChangeTarget : UObject
			{
				UPROPERTY()
				FString Value;

				UFullReloadTypeChangeTarget()
				{
					Value = "Reloaded";
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, TypeChangeModuleName, TypeChangeFilename, ReloadV1Source),
			TEXT("Initial type-change module compile should succeed")));

		UClass* ClassV1 = FindGeneratedClass(&Engine, TypeChangeClassName);
		ASSERT_THAT(IsNotNull(ClassV1, TEXT("Type-change target class should exist before full reload")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ClassV1, TEXT("Value")), TEXT("Old class should expose Value as int before full reload")));

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, TypeChangeModuleName, TypeChangeFilename, ReloadV2Source, ReloadResult),
			TEXT("Type-change full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Type-change full reload should finish on a handled path")));

		UClass* ClassV2 = FindGeneratedClass(&Engine, TypeChangeClassName);
		ASSERT_THAT(IsNotNull(ClassV2, TEXT("Type-change target class should exist after full reload")));
		ASSERT_THAT(AreNotEqual(ClassV1, ClassV2, TEXT("Type-change full reload should replace the generated UClass instance")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ClassV1, TEXT("Value")), TEXT("Old class should keep Value as int after full reload")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(ClassV2, TEXT("Value")), TEXT("Replacement class should no longer expose Value as int")));

		FStrProperty* ValueProperty = FindFProperty<FStrProperty>(ClassV2, TEXT("Value"));
		ASSERT_THAT(IsNotNull(ValueProperty, TEXT("Replacement class should expose Value as FString")));

		UObject* ObjectV2 = NewObject<UObject>(GetTransientPackageAsObject(), ClassV2);
		ASSERT_THAT(IsNotNull(ObjectV2, TEXT("Type-change target should instantiate after full reload")));
		ASSERT_THAT(AreEqual(FString(TEXT("Reloaded")), ValueProperty->GetPropertyValue_InContainer(ObjectV2), TEXT("Replacement class should use the updated FString default")));
        TestRunner->AddInfo(TEXT("Retained structural property reload: PropertyTypeChangeReplacesFieldType originalAssertions=12 originalScripts=2"));
	}

	TEST_METHOD(PropertySpecifierReloadUpdatesFlags)
	{
		FRuntimeStructuralPropertyFixture Engine;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*SpecifierModuleName.ToString());
			ASTEST_RESET_ENGINE(Engine);
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadSpecifierTarget : UObject
			{
				UPROPERTY(NotEditable)
				int Value;

				UFullReloadSpecifierTarget()
				{
					Value = 1;
				}
			}
			)AS");

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadSpecifierTarget : UObject
			{
				UPROPERTY(EditAnywhere)
				int Value;

				UFullReloadSpecifierTarget()
				{
					Value = 2;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, SpecifierModuleName, SpecifierFilename, ReloadV1Source),
			TEXT("Initial specifier module compile should succeed")));

		UClass* ClassV1 = FindGeneratedClass(&Engine, SpecifierClassName);
		ASSERT_THAT(IsNotNull(ClassV1, TEXT("Specifier target class should exist before full reload")));

		FIntProperty* ValueBeforeReload = FindFProperty<FIntProperty>(ClassV1, TEXT("Value"));
		ASSERT_THAT(IsNotNull(ValueBeforeReload, TEXT("Specifier target should expose Value before full reload")));
		ASSERT_THAT(IsFalse(ValueBeforeReload->HasAnyPropertyFlags(CPF_Edit), TEXT("NotEditable should keep CPF_Edit unset before full reload")));

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, SpecifierModuleName, SpecifierFilename, ReloadV2Source, ReloadResult),
			TEXT("Specifier full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Specifier full reload should finish on a handled path")));

		UClass* ClassV2 = FindGeneratedClass(&Engine, SpecifierClassName);
		ASSERT_THAT(IsNotNull(ClassV2, TEXT("Specifier target class should exist after full reload")));
		ASSERT_THAT(AreNotEqual(ClassV1, ClassV2, TEXT("Specifier full reload should replace the generated UClass instance")));

		FIntProperty* ValueAfterReload = FindFProperty<FIntProperty>(ClassV2, TEXT("Value"));
		ASSERT_THAT(IsNotNull(ValueAfterReload, TEXT("Specifier target should expose Value after full reload")));
		ASSERT_THAT(IsTrue(ValueAfterReload->HasAnyPropertyFlags(CPF_Edit), TEXT("EditAnywhere should set CPF_Edit after full reload")));
		ASSERT_THAT(IsFalse(ValueBeforeReload->HasAnyPropertyFlags(CPF_Edit), TEXT("Old class should keep the original NotEditable flag")));

		UObject* ObjectV2 = NewObject<UObject>(GetTransientPackageAsObject(), ClassV2);
		ASSERT_THAT(IsNotNull(ObjectV2, TEXT("Specifier target should instantiate after full reload")));
		ASSERT_THAT(AreEqual(2, ValueAfterReload->GetPropertyValue_InContainer(ObjectV2), TEXT("Specifier reload should update property default with flags")));
        TestRunner->AddInfo(TEXT("Retained structural property reload: PropertySpecifierReloadUpdatesFlags originalAssertions=13 originalScripts=2"));
	}

	TEST_METHOD(InheritanceChainPropertyReloadPropagatesToChild)
	{
		FRuntimeStructuralPropertyFixture Engine;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*InheritanceModuleName.ToString());
			ASTEST_RESET_ENGINE(Engine);
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadBaseTarget : UObject
			{
				UPROPERTY()
				int BaseValue;

				UFullReloadBaseTarget()
				{
					BaseValue = 4;
				}
			}

			UCLASS()
			class UFullReloadChildTarget : UFullReloadBaseTarget
			{
				UPROPERTY()
				int ChildValue;

				UFullReloadChildTarget()
				{
					ChildValue = 6;
				}
			}
			)AS");

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadBaseTarget : UObject
			{
				UPROPERTY()
				int BaseValue;

				UPROPERTY()
				int AddedBaseValue;

				UFullReloadBaseTarget()
				{
					BaseValue = 5;
					AddedBaseValue = 9;
				}
			}

			UCLASS()
			class UFullReloadChildTarget : UFullReloadBaseTarget
			{
				UPROPERTY()
				int ChildValue;

				UFullReloadChildTarget()
				{
					ChildValue = 6;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, InheritanceModuleName, InheritanceFilename, ReloadV1Source),
			TEXT("Initial inheritance module compile should succeed")));

		UClass* BaseClassV1 = FindGeneratedClass(&Engine, InheritanceBaseClassName);
		UClass* ChildClassV1 = FindGeneratedClass(&Engine, InheritanceChildClassName);
		ASSERT_THAT(IsNotNull(BaseClassV1, TEXT("Inheritance base class should exist before full reload")));
		ASSERT_THAT(IsNotNull(ChildClassV1, TEXT("Inheritance child class should exist before full reload")));
		ASSERT_THAT(IsTrue(ChildClassV1->IsChildOf(BaseClassV1), TEXT("Inheritance child should derive from base before full reload")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(ChildClassV1, TEXT("AddedBaseValue")), TEXT("Inheritance child should not expose future base property before full reload")));

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, InheritanceModuleName, InheritanceFilename, ReloadV2Source, ReloadResult),
			TEXT("Inheritance full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Inheritance full reload should finish on a handled path")));

		UClass* BaseClassV2 = FindGeneratedClass(&Engine, InheritanceBaseClassName);
		UClass* ChildClassV2 = FindGeneratedClass(&Engine, InheritanceChildClassName);
		ASSERT_THAT(IsNotNull(BaseClassV2, TEXT("Inheritance base class should exist after full reload")));
		ASSERT_THAT(IsNotNull(ChildClassV2, TEXT("Inheritance child class should exist after full reload")));
		ASSERT_THAT(AreNotEqual(BaseClassV1, BaseClassV2, TEXT("Inheritance base full reload should replace the base UClass instance")));
		ASSERT_THAT(AreNotEqual(ChildClassV1, ChildClassV2, TEXT("Inheritance full reload should replace the child UClass instance")));
		ASSERT_THAT(IsTrue(ChildClassV2->IsChildOf(BaseClassV2), TEXT("Inheritance child should derive from reloaded base after full reload")));

		FIntProperty* BaseValue = FindFProperty<FIntProperty>(ChildClassV2, TEXT("BaseValue"));
		FIntProperty* AddedBaseValue = FindFProperty<FIntProperty>(ChildClassV2, TEXT("AddedBaseValue"));
		FIntProperty* ChildValue = FindFProperty<FIntProperty>(ChildClassV2, TEXT("ChildValue"));
		ASSERT_THAT(IsNotNull(BaseValue, TEXT("Reloaded child should inherit existing base property")));
		ASSERT_THAT(IsNotNull(AddedBaseValue, TEXT("Reloaded child should inherit added base property")));
		ASSERT_THAT(IsNotNull(ChildValue, TEXT("Reloaded child should keep child property")));

		UObject* ChildCDO = ChildClassV2->GetDefaultObject(false);
		ASSERT_THAT(IsNotNull(ChildCDO, TEXT("Reloaded child should have an initialized CDO after full reload")));
		const int32 BaseCDOValue = BaseValue->GetPropertyValue_InContainer(ChildCDO);
		const int32 AddedBaseCDOValue = AddedBaseValue->GetPropertyValue_InContainer(ChildCDO);
		const int32 ChildCDOValue = ChildValue->GetPropertyValue_InContainer(ChildCDO);
		ASSERT_THAT(AreEqual(
			6,
			ChildCDOValue,
			*FString::Printf(
				TEXT("Reloaded child CDO should keep child default, BaseValue=%d AddedBaseValue=%d ChildValue=%d"),
				BaseCDOValue,
				AddedBaseCDOValue,
				ChildCDOValue)));

		UObject* ChildObject = NewObject<UObject>(GetTransientPackageAsObject(), ChildClassV2);
		ASSERT_THAT(IsNotNull(ChildObject, TEXT("Reloaded child should instantiate after inherited property reload")));
		const int32 BaseObjectValue = BaseValue->GetPropertyValue_InContainer(ChildObject);
		const int32 AddedBaseObjectValue = AddedBaseValue->GetPropertyValue_InContainer(ChildObject);
		const int32 ChildObjectValue = ChildValue->GetPropertyValue_InContainer(ChildObject);
		ASSERT_THAT(AreEqual(5, BaseObjectValue, *FString::Printf(TEXT("Reloaded child should read updated inherited base default, actual=%d"), BaseObjectValue)));
		ASSERT_THAT(AreEqual(9, AddedBaseObjectValue, *FString::Printf(TEXT("Reloaded child should read added inherited base default, actual=%d"), AddedBaseObjectValue)));
		ASSERT_THAT(AreEqual(6, ChildObjectValue, *FString::Printf(TEXT("Reloaded child should keep child default, actual=%d"), ChildObjectValue)));
        TestRunner->AddInfo(TEXT("Retained structural property reload: InheritanceChainPropertyReloadPropagatesToChild originalAssertions=21 originalScripts=2"));
	}

	TEST_METHOD(FullReloadUpdatesEnumValueAndDefault)
	{
		FRuntimeStructuralPropertyFixture Engine;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*EnumModuleName.ToString());
			ASTEST_RESET_ENGINE(Engine);
		};

		const FString ScriptV1 = ASTEST_AS(R"AS(
			UENUM(BlueprintType)
			enum class EFullReloadEnumState : uint16
			{
				Alpha,
				Beta = 4
			}

			UCLASS()
			class UFullReloadEnumTarget : UObject
			{
				UPROPERTY()
				EFullReloadEnumState State;

				UFullReloadEnumTarget()
				{
					State = EFullReloadEnumState::Alpha;
				}
			}
			)AS");

		const FString ScriptV2 = ASTEST_AS(R"AS(
			UENUM(BlueprintType)
			enum class EFullReloadEnumState : uint16
			{
				Alpha,
				Beta = 4,
				Gamma = 9
			}

			UCLASS()
			class UFullReloadEnumTarget : UObject
			{
				UPROPERTY()
				EFullReloadEnumState State;

				UFullReloadEnumTarget()
				{
					State = EFullReloadEnumState::Gamma;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, EnumModuleName, EnumFilename, ScriptV1),
			TEXT("Initial enum full-reload module compile should succeed")));

		const TSharedPtr<FAngelscriptEnumDesc> EnumBeforeReload = Engine.GetEnum(EnumName);
		ASSERT_THAT(IsTrue(EnumBeforeReload.IsValid(), TEXT("Enum metadata should exist before full reload")));
		ASSERT_THAT(IsNotNull(EnumBeforeReload->Enum, TEXT("Enum UObject should exist before full reload")));

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, EnumModuleName, EnumFilename, ScriptV2, ReloadResult),
			TEXT("Full reload for enum-bearing module should succeed")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Enum full reload should complete without fatal compile error")));

		const TSharedPtr<FAngelscriptEnumDesc> EnumAfterReload = Engine.GetEnum(EnumName);
		ASSERT_THAT(IsTrue(EnumAfterReload.IsValid(), TEXT("Enum metadata should still exist after full reload")));
		ASSERT_THAT(IsNotNull(EnumAfterReload->Enum, TEXT("Enum UObject should still exist after full reload")));
		ASSERT_THAT(IsTrue(EnumAfterReload->EnumValues.Contains(9), TEXT("Enum metadata should include the new Gamma value")));

		int64 GammaValue = INDEX_NONE;
		ASSERT_THAT(IsTrue(
			TryFindEnumValueBySuffix(*EnumAfterReload->Enum, TEXT("Gamma"), GammaValue),
			TEXT("Reloaded enum UObject should expose the new Gamma enumerator")));
		ASSERT_THAT(AreEqual(9LL, GammaValue, TEXT("Reloaded enum Gamma enumerator should keep its explicit value")));

		UClass* ReloadedClass = FindGeneratedClass(&Engine, EnumClassName);
		ASSERT_THAT(IsNotNull(ReloadedClass, TEXT("Enum carrier class should still exist after full reload")));

		FEnumProperty* StateProperty = FindFProperty<FEnumProperty>(ReloadedClass, TEXT("State"));
		ASSERT_THAT(IsNotNull(StateProperty, TEXT("Enum-backed property should still exist after full reload")));

		UObject* ReloadedObject = NewObject<UObject>(GetTransientPackageAsObject(), ReloadedClass);
		ASSERT_THAT(IsNotNull(ReloadedObject, TEXT("Enum carrier object should instantiate after full reload")));
		ASSERT_THAT(AreEqual(
			9LL,
			ReadEnumPropertyValue(*StateProperty, *ReloadedObject),
			TEXT("Enum-backed property default should update to Gamma after full reload")));
        TestRunner->AddInfo(TEXT("Retained structural property reload: FullReloadUpdatesEnumValueAndDefault originalAssertions=14 originalScripts=2"));
	}

	TEST_METHOD(FailedReloadKeepsOldClassAndProperties)
	{
		FRuntimeStructuralPropertyFixture Engine;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*FailureModuleName.ToString());
			ASTEST_RESET_ENGINE(Engine);
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadFailureTarget : UObject
			{
				UPROPERTY()
				int Value;

				UFullReloadFailureTarget()
				{
					Value = 7;
				}
			}
			)AS");

		const FString BrokenReloadSource = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadFailureTarget : UObject
			{
				UPROPERTY()
				int Value;

				UPROPERTY()
				int PollutedValue;

				UFullReloadFailureTarget()
				{
					Value = 99;
					PollutedValue = 13;
				}

				UFUNCTION()
				MissingType GetMissingValue()
				{
					MissingType Value;
					return Value;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, FailureModuleName, FailureFilename, ReloadV1Source),
			TEXT("Initial failure-isolation module compile should succeed")));

		UClass* ClassV1 = FindGeneratedClass(&Engine, FailureClassName);
		ASSERT_THAT(IsNotNull(ClassV1, TEXT("Failure-isolation target class should exist before broken reload")));

		FIntProperty* OldValueProperty = FindFProperty<FIntProperty>(ClassV1, TEXT("Value"));
		ASSERT_THAT(IsNotNull(OldValueProperty, TEXT("Failure-isolation target should expose Value before broken reload")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(ClassV1, TEXT("PollutedValue")), TEXT("Old class should not expose future PollutedValue before broken reload")));

		UObject* ObjectBeforeFailure = NewObject<UObject>(GetTransientPackageAsObject(), ClassV1);
		ASSERT_THAT(IsNotNull(ObjectBeforeFailure, TEXT("Failure-isolation target should instantiate before broken reload")));
		ASSERT_THAT(AreEqual(7, OldValueProperty->GetPropertyValue_InContainer(ObjectBeforeFailure), TEXT("Old class default should be visible before broken reload")));

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::FullReload,
			FailureModuleName,
			FailureFilename,
			BrokenReloadSource,
			/*bUsePreprocessor=*/ true,
			Summary,
			/*bSuppressCompileErrorLogs=*/ true);
		ASSERT_THAT(IsFalse(bCompiled, TEXT("Broken full reload should fail to compile")));
		ASSERT_THAT(IsTrue(IsErrorReloadResult(Summary.CompileResult), TEXT("Broken full reload should report an error reload state")));

		UClass* ClassAfterFailure = FindGeneratedClass(&Engine, FailureClassName);
		ASSERT_THAT(AreEqual(ClassV1, ClassAfterFailure, TEXT("Failed full reload should leave the old generated class active")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(ClassAfterFailure, TEXT("PollutedValue")), TEXT("Failed full reload should not publish rejected properties")));

		UObject* ObjectAfterFailure = NewObject<UObject>(GetTransientPackageAsObject(), ClassAfterFailure);
		ASSERT_THAT(IsNotNull(ObjectAfterFailure, TEXT("Failure-isolation target should instantiate after broken reload")));
		FIntProperty* ValueAfterFailureProperty = FindFProperty<FIntProperty>(ClassAfterFailure, TEXT("Value"));
		ASSERT_THAT(IsNotNull(ValueAfterFailureProperty, TEXT("Old Value property should remain active after broken reload")));
		ASSERT_THAT(AreEqual(7, ValueAfterFailureProperty->GetPropertyValue_InContainer(ObjectAfterFailure), TEXT("Failed full reload should keep old property defaults active")));
        TestRunner->AddInfo(TEXT("Retained structural property reload: FailedReloadKeepsOldClassAndProperties originalAssertions=13 originalScripts=2"));
	}

	TEST_METHOD(MultiClassModuleReloadUpdatesChangedClassAndKeepsSiblingQueryable)
	{
		FRuntimeStructuralPropertyFixture Engine;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*MultiClassModuleName.ToString());
			ASTEST_RESET_ENGINE(Engine);
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadMultiClassA : UObject
			{
				UPROPERTY()
				int ValueA;

				UFullReloadMultiClassA()
				{
					ValueA = 1;
				}
			}

			UCLASS()
			class UFullReloadMultiClassB : UObject
			{
				UPROPERTY()
				int ValueB;

				UFullReloadMultiClassB()
				{
					ValueB = 10;
				}
			}
			)AS");

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadMultiClassA : UObject
			{
				UPROPERTY()
				int ValueA;

				UPROPERTY()
				int AddedA;

				UFullReloadMultiClassA()
				{
					ValueA = 2;
					AddedA = 3;
				}
			}

			UCLASS()
			class UFullReloadMultiClassB : UObject
			{
				UPROPERTY()
				int ValueB;

				UFullReloadMultiClassB()
				{
					ValueB = 10;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, MultiClassModuleName, MultiClassFilename, ReloadV1Source),
			TEXT("Initial multi-class module compile should succeed")));

		UClass* ClassAV1 = FindGeneratedClass(&Engine, MultiClassAName);
		UClass* ClassBV1 = FindGeneratedClass(&Engine, MultiClassBName);
		ASSERT_THAT(IsNotNull(ClassAV1, TEXT("Multi-class A should exist before full reload")));
		ASSERT_THAT(IsNotNull(ClassBV1, TEXT("Multi-class B should exist before full reload")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(ClassAV1, TEXT("AddedA")), TEXT("Multi-class A should not expose AddedA before full reload")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ClassBV1, TEXT("ValueB")), TEXT("Multi-class B should expose ValueB before full reload")));

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, MultiClassModuleName, MultiClassFilename, ReloadV2Source, ReloadResult),
			TEXT("Multi-class full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Multi-class full reload should finish on a handled path")));

		UClass* ClassAV2 = FindGeneratedClass(&Engine, MultiClassAName);
		UClass* ClassBV2 = FindGeneratedClass(&Engine, MultiClassBName);
		ASSERT_THAT(IsNotNull(ClassAV2, TEXT("Multi-class A should exist after full reload")));
		ASSERT_THAT(IsNotNull(ClassBV2, TEXT("Multi-class B should remain queryable after sibling reload")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ClassAV2, TEXT("AddedA")), TEXT("Multi-class A should expose the added property after full reload")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ClassBV2, TEXT("ValueB")), TEXT("Multi-class B should preserve its original property after full reload")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(ClassBV2, TEXT("AddedA")), TEXT("Multi-class B should not receive sibling properties after full reload")));

		UObject* ObjectA = NewObject<UObject>(GetTransientPackageAsObject(), ClassAV2);
		UObject* ObjectB = NewObject<UObject>(GetTransientPackageAsObject(), ClassBV2);
		ASSERT_THAT(IsNotNull(ObjectA, TEXT("Multi-class A should instantiate after full reload")));
		ASSERT_THAT(IsNotNull(ObjectB, TEXT("Multi-class B should instantiate after full reload")));

		FIntProperty* ValueA = FindFProperty<FIntProperty>(ClassAV2, TEXT("ValueA"));
		FIntProperty* AddedA = FindFProperty<FIntProperty>(ClassAV2, TEXT("AddedA"));
		FIntProperty* ValueB = FindFProperty<FIntProperty>(ClassBV2, TEXT("ValueB"));
		ASSERT_THAT(IsNotNull(ValueA, TEXT("Multi-class A should keep ValueA after full reload")));
		ASSERT_THAT(IsNotNull(AddedA, TEXT("Multi-class A should expose AddedA after full reload")));
		ASSERT_THAT(IsNotNull(ValueB, TEXT("Multi-class B should keep ValueB after full reload")));
		ASSERT_THAT(AreEqual(2, ValueA->GetPropertyValue_InContainer(ObjectA), TEXT("Multi-class A should use its updated default after full reload")));
		ASSERT_THAT(AreEqual(3, AddedA->GetPropertyValue_InContainer(ObjectA), TEXT("Multi-class A should use its added-property default after full reload")));
		ASSERT_THAT(AreEqual(10, ValueB->GetPropertyValue_InContainer(ObjectB), TEXT("Multi-class B should preserve its default after sibling reload")));
        TestRunner->AddInfo(TEXT("Retained structural property reload: MultiClassModuleReloadUpdatesChangedClassAndKeepsSiblingQueryable originalAssertions=20 originalScripts=2"));
	}
};
}
#undef ASTEST_RESET_ENGINE
#undef ASTEST_AS
#endif
