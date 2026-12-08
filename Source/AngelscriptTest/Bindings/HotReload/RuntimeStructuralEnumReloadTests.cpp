#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "Engine/UserDefinedEnum.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_module.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#define ASTEST_AS(Source) AngelscriptRuntimeStructuralEnumReloadTests::NormalizeInlineASSource(TEXT(Source))
namespace AngelscriptRuntimeStructuralEnumReloadTests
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

    struct FRuntimeEnumFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/structural-enums") / Id);
        FAngelscriptEngine Runtime;
        FAngelscriptEngine& Context() const
        {
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
            check(Context); return *Context;
        }
        bool Write(const FString& Filename, const FString& Source)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename));
        }
        bool Start()
        {
            FAngelscriptEngineStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASStructuralEnum_") + Id;
            Runtime.Start(Request); return Runtime.IsReady();
        }
        bool IsInitialCompileFinished() const { return Context().IsInitialCompileFinished(); }
        auto GetModule(const FString& Name) { return Context().GetModule(Name); }
        auto GetEnum(const FString& Name) { return Context().GetEnum(Name); }
        auto& GetOnEnumCreated() { return Context().GetOnEnumCreated(); }
        auto& GetOnEnumChanged() { return Context().GetOnEnumChanged(); }
        auto& GetOnFullReload() { return Context().GetOnFullReload(); }
        auto& GetOnPostReload() { return Context().GetOnPostReload(); }
        void DiscardModule(const TCHAR*) { Runtime.Stop(); }
    };
}
using namespace AngelscriptRuntimeStructuralEnumReloadTests;

TEST_CLASS_WITH_FLAGS(StructuralEnumReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:

	inline static const FName EnumCreatedWarmupModuleName = FName(TEXT("HotReloadEnumCreatedWarmupMod"));
	inline static const FString EnumCreatedWarmupFilename = FString(TEXT("HotReloadEnumCreatedWarmupMod.as"));
	inline static const FName EnumCreatedModuleName = FName(TEXT("HotReloadEnumCreatedMod"));
	inline static const FString EnumCreatedFilename = FString(TEXT("HotReloadEnumCreatedMod.as"));
	inline static const FString EnumCreatedName = FString(TEXT("EHotReloadCreatedState"));

	inline static const FName EnumChangedModuleName = FName(TEXT("HotReloadEnumChangedMod"));
	inline static const FString EnumChangedFilename = FString(TEXT("HotReloadEnumChangedMod.as"));
	inline static const FString EnumChangedName = FString(TEXT("EHotReloadChangedState"));
	inline static const FName EnumChangedCarrierClassName = FName(TEXT("UHotReloadEnumChangedCarrier"));

	struct FEnumCreatedObservation
	{
		int32 EnumCreatedCount = 0;
		int32 EnumChangedCount = 0;
		UEnum* EnumCreatedDuringCompile = nullptr;
		FString EnumCreatedNameDuringCompile;
	};

	struct FEnumChangedObservation
	{
		int32 EnumCreatedCount = 0;
		int32 EnumChangedCount = 0;
		int32 FullReloadCount = 0;
		int32 PostReloadCount = 0;
		bool bPostReloadSawFullReload = false;
		bool bEnumVisibleDuringPostReload = false;
		bool bCarrierVisibleDuringPostReload = false;
		UEnum* EnumSeenDuringReload = nullptr;
		TArray<TPair<FName, int64>> OldNamesSeenDuringReload;
	};

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static bool ContainsEnumEntryWithSuffix(const TArray<TPair<FName, int64>>& Entries, const TCHAR* Suffix, const int64 ExpectedValue)
	{
		const FString ExpectedSuffix(Suffix);
		for (const TPair<FName, int64>& Entry : Entries)
		{
			if (Entry.Value == ExpectedValue && Entry.Key.ToString().EndsWith(ExpectedSuffix))
			{
				return true;
			}
		}

		return false;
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

	static asIScriptModule* FindScriptModule(FRuntimeEnumFixture& Engine, FName ModuleName)
	{
		const TSharedPtr<FAngelscriptModuleDesc> ModuleDesc = Engine.GetModule(ModuleName.ToString());
		return ModuleDesc.IsValid() ? ModuleDesc->ScriptModule : nullptr;
	}


    static bool ExecuteIntGlobal(FAutomationTestBase& Test, FRuntimeEnumFixture& Engine,
        FName ModuleName, const TCHAR* Declaration, int32 ExpectedResult, const TCHAR* Context)
    {
        FNoDiscardAsserter LocalAssert(Test);
        asIScriptModule* Module = FindScriptModule(Engine, ModuleName);
        if (!LocalAssert.IsNotNull(Module, TEXT("Enum Runtime disk module must exist"))) return false;
        // Declaration-string parsing is dormant. Match the existing retained
        // executor's supported name lookup, and require this exact no-arg int shape.
        const FString Signature(Declaration);
        if (!LocalAssert.IsTrue(Signature.StartsWith(TEXT("int ")) && Signature.EndsWith(TEXT("()")), TEXT("Enum probe signature must be int Name()"))) return false;
        const FString FunctionName = Signature.Mid(4, Signature.Len() - 6).TrimStartAndEnd();
        asIScriptFunction* Function = Module->GetFunctionByName(TCHAR_TO_UTF8(*FunctionName));
        if (!Function)
        {
            for (asUINT Index = 0; Index < Module->GetFunctionCount(); ++Index)
            {
                asIScriptFunction* Candidate = Module->GetFunctionByIndex(Index);
                if (Candidate && FunctionName.Equals(UTF8_TO_TCHAR(Candidate->GetName())) && Candidate->GetParamCount() == 0 && Candidate->GetReturnTypeId() == asTYPEID_INT32)
                { Function = Candidate; break; }
            }
        }
        if (!LocalAssert.IsNotNull(Function, TEXT("Enum Runtime global probe must exist"))) return false;
        if (!LocalAssert.AreEqual(asUINT(0), Function->GetParamCount(), TEXT("Enum probe must have no arguments"))) return false;
        if (!LocalAssert.AreEqual(int32(asTYPEID_INT32), Function->GetReturnTypeId(), TEXT("Enum probe must return int"))) return false;
        asIScriptEngine* Sdk = Engine.Runtime.GetScriptEngine();
        asIScriptContext* Execution = Sdk->RequestContext();
        if (!LocalAssert.IsNotNull(Execution, TEXT("Enum Runtime execution context must exist"))) return false;
        ON_SCOPE_EXIT { Sdk->ReturnContext(Execution); };
        FAngelscriptEngineScope Scope(Engine.Context());
        if (!LocalAssert.AreEqual(int32(asSUCCESS), Execution->Prepare(Function), TEXT("Enum global probe must prepare"))) return false;
        if (!LocalAssert.AreEqual(int32(asEXECUTION_FINISHED), Execution->Execute(), TEXT("Enum global probe must finish"))) return false;
        return LocalAssert.AreEqual(ExpectedResult, int32(Execution->GetReturnDWord()), Context);
    }

    static UClass* FindGeneratedClass(FRuntimeEnumFixture* Fixture, FName Name)
    { return Fixture->Runtime.FindScriptClass(Name.ToString()); }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeEnumFixture* Fixture, FName Name,
        const FString& Filename, const FString& Source)
    {
        if (FPaths::GetBaseFilename(Filename) != Name.ToString() || !Fixture->Write(Filename, Source)) return false;
        if (!Fixture->Runtime.IsReady()) return Fixture->Start();
        return Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural) == EAngelscriptSourceReloadResult::Applied;
    }
    static bool CompileModuleWithResult(FRuntimeEnumFixture* Fixture, ECompileType Type, FName Name,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (Type != ECompileType::FullReload || FPaths::GetBaseFilename(Filename) != Name.ToString() || !Fixture->Write(Filename, Source)) return false;
        const auto Reload = Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        Result = Reload == EAngelscriptSourceReloadResult::Applied ? ECompileResult::FullyHandled
            : Reload == EAngelscriptSourceReloadResult::RequiresStructuralReload ? ECompileResult::ErrorNeedFullReload : ECompileResult::Error;
        return Result == ECompileResult::FullyHandled;
    }
    static FString FailureCode(bool Changed = false, bool GlobalFailure = false, bool DefaultFailure = false)
    {
        return FString(TEXT("UENUM(BlueprintType)\nenum class EStructuralRetainedState : uint16 { Alpha, Beta = "))
            + (Changed ? TEXT("7, Gamma = 9") : TEXT("4")) + TEXT(" }\n")
            + (Changed ? TEXT("UENUM(BlueprintType)\nenum class EStructuralCandidateOnly : uint8 { Only }\n") : TEXT(""))
            + TEXT("int Zero = 0;\nint Trigger() { return 100 / Zero; }\n")
            + (GlobalFailure ? TEXT("int Candidate = Trigger();\n") : TEXT(""))
            + TEXT("int DefaultSeed() { ") + (DefaultFailure ? TEXT("return Trigger();") : Changed ? TEXT("return 5;") : TEXT("return 3;"))
            + TEXT(" }\nclass UEnumFailureProbe : UObject {\nUPROPERTY() EStructuralRetainedState State;\nUPROPERTY() int Value = 0;\n")
            + (Changed ? TEXT("UPROPERTY() int Added = 5;\n") : TEXT(""))
            + TEXT("UEnumFailureProbe() { State = EStructuralRetainedState::Beta; Value = DefaultSeed(); }\nUFUNCTION() int Read() { return Value + (State == EStructuralRetainedState::Beta ? ")
            + (Changed ? TEXT("7") : TEXT("4")) + TEXT(" : 0); }\n}\n");
    }
    void VerifyFailedEnumReload(bool GlobalFailure)
    {
        FRuntimeEnumFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("EnumFailure.as"), FailureCode())));
        ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Runtime.GetDiagnostic()));
        auto* Sdk = Fixture.Runtime.GetScriptEngine();
        auto BeforeDesc = Fixture.GetEnum(TEXT("EStructuralRetainedState"));
        ASSERT_THAT(IsTrue(BeforeDesc.IsValid()));
        UUserDefinedEnum* Before = Cast<UUserDefinedEnum>(BeforeDesc->Enum);
        ASSERT_THAT(IsNotNull(Before));
        int64 OldBeta = INDEX_NONE;
        ASSERT_THAT(IsTrue(TryFindEnumValueBySuffix(*Before, TEXT("Beta"), OldBeta)));
        ASSERT_THAT(AreEqual(int64(4), OldBeta));
        const FName BetaName = Before->GetNameByValue(4);
        Before->DisplayNameMap.Add(BetaName, FText::FromString(TEXT("Authored before reload")));
        const auto OldDisplayNames = Before->DisplayNameMap;
        const int32 OldEnumCount = Before->NumEnums();
        const FString OldEnumPath = Before->GetPathName();
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("UEnumFailureProbe"));
        ASSERT_THAT(IsNotNull(Class));
        FIntProperty* Value = FindFProperty<FIntProperty>(Class, TEXT("Value"));
        ASSERT_THAT(IsNotNull(Value));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(IsNotNull(Object.Get()));
        Value->SetPropertyValue_InContainer(Object.Get(), 42);
        UFunction* OldRead = Class->FindFunctionByName(TEXT("Read"));
        ASSERT_THAT(IsNotNull(OldRead));
        int32 Created = 0, Changed = 0, Full = 0, Post = 0;
        auto& Context = Fixture.Context();
        FDelegateHandle CreatedHandle = Context.GetOnEnumCreated().AddLambda([&](UEnum*) { ++Created; });
        FDelegateHandle ChangedHandle = Context.GetOnEnumChanged().AddLambda([&](UEnum*, EnumNameList) { ++Changed; });
        FDelegateHandle FullHandle = Context.GetOnFullReload().AddLambda([&]() { ++Full; });
        FDelegateHandle PostHandle = Context.GetOnPostReload().AddLambda([&](bool) { ++Post; });
        ON_SCOPE_EXIT
        {
            Context.GetOnEnumCreated().Remove(CreatedHandle); Context.GetOnEnumChanged().Remove(ChangedHandle);
            Context.GetOnFullReload().Remove(FullHandle); Context.GetOnPostReload().Remove(PostHandle);
        };
        if (!GlobalFailure)
        {
            TestRunner->AddExpectedError(TEXT("Angelscript: Divide by zero"), EAutomationExpectedErrorFlags::Exact, 0);
            TestRunner->AddExpectedError(TEXT("^Angelscript: (EnumFailure|  (int (Trigger|DefaultSeed)\\(\\)|(?:void )?UEnumFailureProbe::UEnumFailureProbe\\(\\)) \\| Line [0-9]+ \\| Col [0-9]+)?$"), EAutomationExpectedErrorFlags::Contains, 0);
        }
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("EnumFailure.as"), FailureCode(true, GlobalFailure, !GlobalFailure))));
        const auto Result = Fixture.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        int64 BetaAfter = INDEX_NONE, GammaAfter = INDEX_NONE;
        const bool HasBeta = TryFindEnumValueBySuffix(*Before, TEXT("Beta"), BetaAfter);
        const bool HasGamma = TryFindEnumValueBySuffix(*Before, TEXT("Gamma"), GammaAfter);
        const FText* DisplayAfter = Before->DisplayNameMap.Find(BetaName);
        TestRunner->AddInfo(FString::Printf(TEXT("Structural enum failure outcome: global=%d result=%d beta=%lld gamma=%d created=%d changed=%d full=%d post=%d display=%s"),
            GlobalFailure, int32(Result), BetaAfter, HasGamma, Created, Changed, Full, Post, DisplayAfter ? *DisplayAfter->ToString() : TEXT("missing")));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed, Result, *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Sdk == Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(IsTrue(Fixture.GetEnum(TEXT("EStructuralRetainedState"))->Enum == Before));
        ASSERT_THAT(AreEqual(OldEnumPath, Before->GetPathName()));
        ASSERT_THAT(IsTrue(HasBeta));
        ASSERT_THAT(AreEqual(int64(4), BetaAfter, TEXT("Rejected candidate must restore the old UE enum value")));
        ASSERT_THAT(IsFalse(HasGamma));
        ASSERT_THAT(AreEqual(OldEnumCount, Before->NumEnums()));
        ASSERT_THAT(AreEqual(OldDisplayNames.Num(), Before->DisplayNameMap.Num()));
        ASSERT_THAT(IsNotNull(DisplayAfter));
        ASSERT_THAT(AreEqual(FString(TEXT("Authored before reload")), DisplayAfter->ToString()));
        ASSERT_THAT(AreEqual(0, Created, TEXT("Rejected enum creation must not notify observers")));
        ASSERT_THAT(AreEqual(0, Changed, TEXT("Rejected enum mutation must not notify observers")));
        ASSERT_THAT(AreEqual(0, Full));
        ASSERT_THAT(AreEqual(0, Post));
        ASSERT_THAT(IsFalse(Fixture.GetEnum(TEXT("EStructuralCandidateOnly")).IsValid()));
        ASSERT_THAT(IsNull(FindObject<UEnum>(Fixture.Context().GetPackageInstance(), TEXT("EStructuralCandidateOnly"))));
        ASSERT_THAT(IsTrue(Class == Fixture.Runtime.FindScriptClass(TEXT("UEnumFailureProbe"))));
        ASSERT_THAT(IsTrue(Class == Object->GetClass()));
        ASSERT_THAT(AreEqual(42, Value->GetPropertyValue_InContainer(Object.Get())));
        ASSERT_THAT(AreEqual(3, Value->GetPropertyValue_InContainer(Class->GetDefaultObject())));
        ASSERT_THAT(IsTrue(OldRead == Class->FindFunctionByName(TEXT("Read"))));
        int32 Read = 0; Object->ProcessEvent(OldRead, &Read);
        ASSERT_THAT(AreEqual(46, Read));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Divide by zero"))));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("EnumFailure.as"), FailureCode(true))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied, Fixture.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural), *Fixture.Runtime.GetDiagnostic()));
        auto AfterDesc = Fixture.GetEnum(TEXT("EStructuralRetainedState"));
        ASSERT_THAT(IsTrue(AfterDesc.IsValid()));
        ASSERT_THAT(IsTrue(AfterDesc->Enum == Before));
        int64 NewBeta = INDEX_NONE, NewGamma = INDEX_NONE;
        ASSERT_THAT(IsTrue(TryFindEnumValueBySuffix(*Before, TEXT("Beta"), NewBeta)));
        ASSERT_THAT(IsTrue(TryFindEnumValueBySuffix(*Before, TEXT("Gamma"), NewGamma)));
        ASSERT_THAT(AreEqual(int64(7), NewBeta));
        ASSERT_THAT(AreEqual(int64(9), NewGamma));
        ASSERT_THAT(AreEqual(1, Created));
        ASSERT_THAT(AreEqual(1, Changed));
        ASSERT_THAT(AreEqual(1, Full));
        ASSERT_THAT(AreEqual(1, Post));
        ASSERT_THAT(IsTrue(Fixture.GetEnum(TEXT("EStructuralCandidateOnly")).IsValid()));
        UClass* NewClass = Fixture.Runtime.FindScriptClass(TEXT("UEnumFailureProbe"));
        ASSERT_THAT(IsNotNull(NewClass));
        TStrongObjectPtr<UObject> Fresh(NewObject<UObject>(GetTransientPackage(), NewClass));
        UFunction* NewRead = NewClass->FindFunctionByName(TEXT("Read"));
        ASSERT_THAT(IsNotNull(Fresh.Get())); ASSERT_THAT(IsNotNull(NewRead));
        Read = 0; Fresh->ProcessEvent(NewRead, &Read);
        ASSERT_THAT(AreEqual(12, Read));
        ASSERT_THAT(IsTrue(Sdk == Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineCreateCount()));
        TestRunner->AddInfo(FString::Printf(TEXT("Structural enum recovery: global=%d oldBeta=4 gammaAbsent=1 displayRetained=1 rejectedEvents=0 oldCode=46 retryBeta=7 retryGamma=9 retryEvents=1,1,1,1 freshCode=12 sameRuntime=1"), GlobalFailure));
    }
public:
	TEST_METHOD(BroadcastEnumCreatedOnFirstCompile)
	{
		FRuntimeEnumFixture Engine;
		{

			FEnumCreatedObservation Observation;
			FDelegateHandle EnumCreatedHandle;
			FDelegateHandle EnumChangedHandle;

			ON_SCOPE_EXIT
			{
				Engine.GetOnEnumCreated().Remove(EnumCreatedHandle);
				Engine.GetOnEnumChanged().Remove(EnumChangedHandle);
				Engine.DiscardModule(*EnumCreatedModuleName.ToString());
				Engine.DiscardModule(*EnumCreatedWarmupModuleName.ToString());
			};

			const FString WarmupSource = ASTEST_AS(R"AS(
				UCLASS()
				class UEnumCreatedWarmupCarrier : UObject
				{
					UPROPERTY()
					int Revision = 1;
				}
				)AS");

			const FString EnumCreatedSource = ASTEST_AS(R"AS(
				UENUM(BlueprintType)
				enum class EHotReloadCreatedState : uint8
				{
					Alpha,
					Beta
				}

				int RunCreatedEnumProbe()
				{
					EHotReloadCreatedState State = EHotReloadCreatedState::Beta;
					int Result = State == EHotReloadCreatedState::Beta ? 2 : 0;
					UE_LOGFMT(HotReloadEnumDelegateTests, Log, "Created V1 RunCreatedEnumProbe State=Beta Result={}", Result);
					return Result;
				}
				)AS");

			ASSERT_THAT(IsTrue(
				CompileAnnotatedModuleFromMemory(&Engine, EnumCreatedWarmupModuleName, EnumCreatedWarmupFilename, WarmupSource),
				TEXT("Enum-created delegate test warmup compile should succeed")));

			ASSERT_THAT(IsTrue(Engine.IsInitialCompileFinished(), TEXT("Warmup compile should mark the initial compile as finished")));

			EnumCreatedHandle = Engine.GetOnEnumCreated().AddLambda(
				[&Observation](UEnum* Enum)
				{
					++Observation.EnumCreatedCount;
					Observation.EnumCreatedDuringCompile = Enum;
					Observation.EnumCreatedNameDuringCompile = Enum != nullptr ? Enum->GetName() : FString();
				});

			EnumChangedHandle = Engine.GetOnEnumChanged().AddLambda(
				[&Observation](UEnum*, EnumNameList)
				{
					++Observation.EnumChangedCount;
				});

			ASSERT_THAT(IsTrue(
				CompileAnnotatedModuleFromMemory(&Engine, EnumCreatedModuleName, EnumCreatedFilename, EnumCreatedSource),
				TEXT("First enum-declaring module compile should succeed")));

			const TSharedPtr<FAngelscriptEnumDesc> CreatedEnumDesc = Engine.GetEnum(EnumCreatedName);
			ASSERT_THAT(IsTrue(CreatedEnumDesc.IsValid(), TEXT("Engine should register the created enum after the first compile")));

			UEnum* CreatedEnumObject = CreatedEnumDesc->Enum;
			ASSERT_THAT(IsNotNull(CreatedEnumObject, TEXT("Engine should expose a live UEnum for the created enum")));

			ASSERT_THAT(IsTrue(ExecuteIntGlobal(
				*TestRunner,
				Engine,
				EnumCreatedModuleName,
				TEXT("int RunCreatedEnumProbe()"),
				2,
				TEXT("Created enum AS probe should execute and log the Beta path"))));

			ASSERT_THAT(AreEqual(1, Observation.EnumCreatedCount, TEXT("OnEnumCreated should broadcast once for the first created enum")));
			ASSERT_THAT(AreEqual(0, Observation.EnumChangedCount, TEXT("OnEnumChanged should not broadcast when the enum is first created")));
			ASSERT_THAT(AreEqual(EnumCreatedName, Observation.EnumCreatedNameDuringCompile, TEXT("OnEnumCreated should broadcast the created enum name")));
			ASSERT_THAT(AreEqual(CreatedEnumObject, Observation.EnumCreatedDuringCompile, TEXT("OnEnumCreated should expose the same enum object registered on the engine")));
		}
        TestRunner->AddInfo(TEXT("Retained structural enum reload: BroadcastEnumCreatedOnFirstCompile originalAssertions=10 originalScripts=2"));
	}

	TEST_METHOD(BroadcastEnumChangedOnFullReload)
	{
		FRuntimeEnumFixture Engine;
		{

			FEnumChangedObservation Observation;
			FDelegateHandle EnumCreatedHandle;
			FDelegateHandle EnumChangedHandle;
			FDelegateHandle FullReloadHandle;
			FDelegateHandle PostReloadHandle;

			ON_SCOPE_EXIT
			{
				Engine.GetOnEnumCreated().Remove(EnumCreatedHandle);
				Engine.GetOnEnumChanged().Remove(EnumChangedHandle);
				Engine.GetOnFullReload().Remove(FullReloadHandle);
				Engine.GetOnPostReload().Remove(PostReloadHandle);
				Engine.DiscardModule(*EnumChangedModuleName.ToString());
			};

			const FString EnumChangedV1Source = ASTEST_AS(R"AS(
				UENUM(BlueprintType)
				enum class EHotReloadChangedState : uint16
				{
					Alpha,
					Beta = 4
				}

				UCLASS()
				class UHotReloadEnumChangedCarrier : UObject
				{
					UPROPERTY()
					EHotReloadChangedState State;

					UHotReloadEnumChangedCarrier()
					{
						State = EHotReloadChangedState::Alpha;
					}
				}

				int RunChangedEnumProbe()
				{
					EHotReloadChangedState State = EHotReloadChangedState::Beta;
					int Result = State == EHotReloadChangedState::Beta ? 4 : 0;
					UE_LOGFMT(HotReloadEnumDelegateTests, Log, "Changed V1 RunChangedEnumProbe State=Beta Result={}", Result);
					return Result;
				}
				)AS");

			ASSERT_THAT(IsTrue(
				CompileAnnotatedModuleFromMemory(&Engine, EnumChangedModuleName, EnumChangedFilename, EnumChangedV1Source),
				TEXT("Initial enum-changed module compile should succeed")));

			const TSharedPtr<FAngelscriptEnumDesc> EnumBeforeReload = Engine.GetEnum(EnumChangedName);
			ASSERT_THAT(IsTrue(EnumBeforeReload.IsValid(), TEXT("Enum metadata should exist before enum-changed reload test")));

			UEnum* EnumObjectBeforeReload = EnumBeforeReload->Enum;
			ASSERT_THAT(IsNotNull(EnumObjectBeforeReload, TEXT("Enum object should exist before enum-changed reload")));

			ASSERT_THAT(IsNotNull(FindGeneratedClass(&Engine, EnumChangedCarrierClassName), TEXT("Enum carrier class should exist before enum-changed reload")));

			ASSERT_THAT(IsTrue(ExecuteIntGlobal(
				*TestRunner,
				Engine,
				EnumChangedModuleName,
				TEXT("int RunChangedEnumProbe()"),
				4,
				TEXT("Changed enum AS V1 probe should execute and log the Beta path"))));

			EnumCreatedHandle = Engine.GetOnEnumCreated().AddLambda(
				[&Observation](UEnum*)
				{
					++Observation.EnumCreatedCount;
				});

			EnumChangedHandle = Engine.GetOnEnumChanged().AddLambda(
				[&Observation](UEnum* Enum, EnumNameList OldNames)
				{
					++Observation.EnumChangedCount;
					Observation.EnumSeenDuringReload = Enum;
					Observation.OldNamesSeenDuringReload = OldNames;
				});

			FullReloadHandle = Engine.GetOnFullReload().AddLambda(
				[&Observation]()
				{
					++Observation.FullReloadCount;
				});

			PostReloadHandle = Engine.GetOnPostReload().AddLambda(
				[&Engine, &Observation](const bool bWasFullReload)
				{
					++Observation.PostReloadCount;
					Observation.bPostReloadSawFullReload = bWasFullReload;
					Observation.bEnumVisibleDuringPostReload = Engine.GetEnum(EnumChangedName).IsValid();
					Observation.bCarrierVisibleDuringPostReload = FindGeneratedClass(&Engine, EnumChangedCarrierClassName) != nullptr;
				});

			const FString EnumChangedV2Source = ASTEST_AS(R"AS(
				UENUM(BlueprintType)
				enum class EHotReloadChangedState : uint16
				{
					Alpha,
					Beta = 4,
					Gamma = 9
				}

				UCLASS()
				class UHotReloadEnumChangedCarrier : UObject
				{
					UPROPERTY()
					EHotReloadChangedState State;

					UHotReloadEnumChangedCarrier()
					{
						State = EHotReloadChangedState::Gamma;
					}
				}

				int RunChangedEnumProbe()
				{
					EHotReloadChangedState State = EHotReloadChangedState::Gamma;
					int Result = State == EHotReloadChangedState::Gamma ? 9 : 0;
					UE_LOGFMT(HotReloadEnumDelegateTests, Log, "Changed V2 RunChangedEnumProbe State=Gamma Result={}", Result);
					return Result;
				}
				)AS");

			ECompileResult ReloadResult = ECompileResult::Error;
			ASSERT_THAT(IsTrue(
				CompileModuleWithResult(&Engine, ECompileType::FullReload, EnumChangedModuleName, EnumChangedFilename, EnumChangedV2Source, ReloadResult),
				TEXT("Enum-changed full reload compile should succeed")));

			ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Enum-changed full reload should stay on a handled reload path")));

			const TSharedPtr<FAngelscriptEnumDesc> EnumAfterReload = Engine.GetEnum(EnumChangedName);
			ASSERT_THAT(IsTrue(EnumAfterReload.IsValid(), TEXT("Enum metadata should still exist after enum-changed full reload")));

			UEnum* EnumObjectAfterReload = EnumAfterReload->Enum;
			ASSERT_THAT(IsNotNull(EnumObjectAfterReload, TEXT("Reloaded enum object should still be queryable")));

			ASSERT_THAT(IsNotNull(FindGeneratedClass(&Engine, EnumChangedCarrierClassName), TEXT("Enum carrier class should still be queryable after full reload")));

			ASSERT_THAT(AreEqual(0, Observation.EnumCreatedCount, TEXT("Enum full reload should not rebroadcast enum-created for an existing enum")));
			ASSERT_THAT(AreEqual(1, Observation.FullReloadCount, TEXT("Enum full reload should broadcast the full-reload delegate exactly once")));
			ASSERT_THAT(AreEqual(1, Observation.EnumChangedCount, TEXT("Enum full reload should broadcast the enum-changed delegate exactly once")));
			ASSERT_THAT(AreEqual(1, Observation.PostReloadCount, TEXT("Enum full reload should broadcast the post-reload delegate exactly once")));
			ASSERT_THAT(IsTrue(Observation.bPostReloadSawFullReload, TEXT("Post-reload delegate should report that the completed reload was a full reload")));
			ASSERT_THAT(IsTrue(Observation.bEnumVisibleDuringPostReload, TEXT("Enum should already be queryable when post-reload broadcasts")));
			ASSERT_THAT(IsTrue(Observation.bCarrierVisibleDuringPostReload, TEXT("Carrier class should already be queryable when post-reload broadcasts")));
			ASSERT_THAT(AreEqual(EnumObjectAfterReload, Observation.EnumSeenDuringReload, TEXT("Enum-changed broadcast should expose the live enum object")));

			ASSERT_THAT(AreEqual(2, Observation.OldNamesSeenDuringReload.Num(), TEXT("Enum-changed broadcast should preserve the old enum member count")));
			ASSERT_THAT(IsTrue(ContainsEnumEntryWithSuffix(Observation.OldNamesSeenDuringReload, TEXT("Alpha"), 0), TEXT("Old enum member list should keep Alpha before reload")));
			ASSERT_THAT(IsTrue(ContainsEnumEntryWithSuffix(Observation.OldNamesSeenDuringReload, TEXT("Beta"), 4), TEXT("Old enum member list should keep Beta before reload")));
			ASSERT_THAT(IsFalse(ContainsEnumEntryWithSuffix(Observation.OldNamesSeenDuringReload, TEXT("Gamma"), 9), TEXT("Old enum member list should not include the new Gamma value")));

			int64 GammaValue = INDEX_NONE;
			ASSERT_THAT(IsTrue(TryFindEnumValueBySuffix(*EnumObjectAfterReload, TEXT("Gamma"), GammaValue), TEXT("Reloaded enum should expose the new Gamma enumerator")));
			ASSERT_THAT(AreEqual(int64(9), GammaValue, TEXT("Reloaded enum should assign the expected value to Gamma")));

			ASSERT_THAT(IsTrue(ExecuteIntGlobal(
				*TestRunner,
				Engine,
				EnumChangedModuleName,
				TEXT("int RunChangedEnumProbe()"),
				9,
				TEXT("Changed enum AS V2 probe should execute and log the Gamma path"))));
		}
        TestRunner->AddInfo(TEXT("Retained structural enum reload: BroadcastEnumChangedOnFullReload originalAssertions=25 originalScripts=2"));
	}

    TEST_METHOD(GlobalInitializerFailureRetainsEnumAndSuppressesNotifications) { VerifyFailedEnumReload(true); }
    TEST_METHOD(DefaultFailureRetainsEnumAndSuppressesNotifications) { VerifyFailedEnumReload(false); }
};
#undef ASTEST_AS
#endif
