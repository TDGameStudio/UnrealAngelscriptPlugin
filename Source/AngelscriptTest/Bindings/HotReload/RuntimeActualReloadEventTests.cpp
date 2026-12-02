#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeActualReloadEvents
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


    struct FRuntimeReloadEventFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/actual-reload-events") / Id);
        FAngelscriptRuntime Runtime;
        asIScriptEngine* SDK = nullptr;
        FString Filename;
        FString SourceFile;
        UClass* ActiveClass = nullptr;
        TArray<TStrongObjectPtr<UObject>> Pins;
        FOnAngelscriptPostReload InactivePost;
        FOnAngelscriptClassReload InactiveClass;
        FOnAngelscriptFullReload InactiveFull;
        bool bStopped = false;
        explicit FRuntimeReloadEventFixture(FAutomationTestBase& InTest) : Test(InTest) {}
        FAngelscriptEngine* Context() const { return FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); }
        FOnAngelscriptPostReload& GetOnPostReload() { auto* C = Context(); return C ? C->GetOnPostReload() : InactivePost; }
        FOnAngelscriptClassReload& GetOnClassReload() { auto* C = Context(); return C ? C->GetOnClassReload() : InactiveClass; }
        FOnAngelscriptFullReload& GetOnFullReload() { auto* C = Context(); return C ? C->GetOnFullReload() : InactiveFull; }
        bool Write(FName Module, const FString& InFilename, const FString& Source)
        {
            if (FPaths::GetBaseFilename(InFilename) != Module.ToString()) return false;
            Filename = InFilename; SourceFile = FPaths::ConvertRelativePathToFull(Root / Filename); FPaths::NormalizeFilename(SourceFile);
            return FPaths::IsUnderDirectory(SourceFile, Root) && IFileManager::Get().MakeDirectory(*FPaths::GetPath(SourceFile), true)
                && FFileHelper::SaveStringToFile(Source, *SourceFile);
        }
        bool SameOwner()
        {
            return Test.TestTrue(TEXT("Reload events keep one ready Runtime SDK"), Runtime.IsReady() && SDK && Runtime.GetScriptEngine() == SDK)
                && Test.TestEqual(TEXT("Reload event SDK creates"), Runtime.GetNativeEngineCreateCount(), uint32(1))
                && Test.TestEqual(TEXT("Reload event SDK remains live"), Runtime.GetNativeEngineReleaseCount(), uint32(0))
                && Test.TestFalse(TEXT("Legacy Runtime stays dormant"), FAngelscriptEngine::IsInitialized());
        }
        void DiscardModule(const TCHAR*)
        {
            if (bStopped) return;
            bStopped = true; Pins.Reset(); Runtime.Stop();
            Test.TestEqual(TEXT("The event owner releases every created SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.AddInfo(FString::Printf(TEXT("ActualReloadStopped File=%s Creates=%u Releases=%u"), *Filename, Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
        ~FRuntimeReloadEventFixture() { DiscardModule(nullptr); }
    };
    static UClass* FindGeneratedClass(FRuntimeReloadEventFixture* Fixture, FName Name)
    { Fixture->ActiveClass = Fixture->Runtime.FindScriptClass(Name.ToString()); return Fixture->ActiveClass; }
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name)
    { return Class ? Class->FindFunctionByName(FName(Name)) : nullptr; }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeReloadEventFixture* Fixture, FName Module, const FString& Filename, const FString& Source)
    {
        if (!Fixture || !Fixture->Write(Module, Filename, Source)) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Fixture->Root);
        Request.ScriptPackageName = TEXT("/Script/ASReloadEvent_") + Fixture->Id;
        Fixture->Runtime.Start(Request); Fixture->SDK = Fixture->Runtime.GetScriptEngine();
        if (!Fixture->Runtime.IsReady()) { Fixture->Test.AddInfo(TEXT("ActualReloadStartupFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        Fixture->Test.AddInfo(FString::Printf(TEXT("ActualReloadInitial File=%s SourceFile=%s Sources=1 Modules=1 Creates=1"), *Filename, *Fixture->SourceFile));
        return Fixture->SameOwner();
    }
    static bool CompileModuleWithResult(FRuntimeReloadEventFixture* Fixture, ECompileType Type, FName Module,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (!Fixture || !Fixture->Write(Module, Filename, Source)) return false;
        if (Type == ECompileType::FullReload && Fixture->ActiveClass)
        {
            Fixture->Pins.Emplace(Fixture->ActiveClass);
            if (UObject* CDO = Fixture->ActiveClass->GetDefaultObject(false)) Fixture->Pins.Emplace(CDO);
        }
        const auto Mode = Type == ECompileType::FullReload ? EAngelscriptSourceReloadMode::Structural : EAngelscriptSourceReloadMode::Compatible;
        const auto Actual = Fixture->Runtime.ReloadSources(Mode);
        Fixture->Test.AddInfo(FString::Printf(TEXT("ActualReloadResult File=%s Structural=%d Result=%d Diagnostic=%s"), *Filename,
            Mode == EAngelscriptSourceReloadMode::Structural, int32(Actual), *Fixture->Runtime.GetDiagnostic()));
        if (Actual == EAngelscriptSourceReloadResult::Failed && Filename == TEXT("HotReloadFailedReloadEventMod.as"))
        {
            // The canonical compiler stores structured source/type diagnostics;
            // keep the retained rejection checks without fabricating old logs.
            const FString& Diagnostic = Fixture->Runtime.GetDiagnostic();
            const bool bPath = Diagnostic.Contains(Fixture->SourceFile + TEXT(":"));
            const bool bReturn = Diagnostic.Contains(TEXT("unresolved-return:UFailedReloadEventTarget::GetValue"));
            const bool bUnknown = Diagnostic.Contains(TEXT("unknown type 'unresolved-type'"));
            Fixture->Test.TestTrue(TEXT("Rejected reload retains the exact source path"), bPath);
            Fixture->Test.TestTrue(TEXT("Rejected reload identifies the unresolved function return"), bReturn);
            Fixture->Test.TestTrue(TEXT("Rejected reload retains the unknown-type reason"), bUnknown);
            Fixture->Test.AddInfo(FString::Printf(TEXT("ActualReloadDiagnostic SourcePath=%d UnresolvedReturn=%d UnknownType=%d"), bPath, bReturn, bUnknown));
        }
        if (Actual == EAngelscriptSourceReloadResult::RequiresStructuralReload) Result = ECompileResult::ErrorNeedFullReload;
        if (Actual != EAngelscriptSourceReloadResult::Applied) return false;
        if (!Fixture->SameOwner()) return false;
        Result = ECompileResult::FullyHandled; return true;
    }
    static bool ExecuteGeneratedIntEventOnGameThread(FRuntimeReloadEventFixture* Fixture, UObject* Object, UFunction* Function, int32& Out)
    {
        if (!IsInGameThread() || !Fixture || !Object || !Function || !Fixture->SameOwner()) return false;
        auto* Context = Fixture->Context(); auto* Return = CastField<FIntProperty>(Function->GetReturnProperty());
        if (!Context || !Return) return false;
        FStructOnScope Parameters(Function); FAngelscriptEngineScope Scope(*Context, Object);
        Object->ProcessEvent(Function, Parameters.GetStructMemory()); Out = Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
        Fixture->Test.AddInfo(FString::Printf(TEXT("ActualReloadValue File=%s Value=%d SameSDK=1"), *Fixture->Filename, Out));
        return true;
    }
}
using namespace AngelscriptRuntimeActualReloadEvents;
#define ASTEST_AS(SourceLiteral) AngelscriptRuntimeActualReloadEvents::NormalizeInlineASSource(TEXT(SourceLiteral))

// Retained actual compiler/reload event checks, with new disk Runtime ownership.
TEST_CLASS_WITH_FLAGS(ActualReloadEvents, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName PostReloadModeModuleName = FName(TEXT("HotReloadPostReloadModeMod"));
	inline static const FString PostReloadModeFilename = FString(TEXT("HotReloadPostReloadModeMod.as"));
	inline static const FName PostReloadModeClassName = FName(TEXT("UPostReloadModeTarget"));

	inline static const FName FailedReloadModuleName = FName(TEXT("HotReloadFailedReloadEventMod"));
	inline static const FString FailedReloadFilename = FString(TEXT("HotReloadFailedReloadEventMod.as"));
	inline static const FName FailedReloadClassName = FName(TEXT("UFailedReloadEventTarget"));

	struct FPostReloadObservation
	{
		bool bWasFullReload = false;
		UClass* VisibleClass = nullptr;
	};

	struct FClassReloadObservation
	{
		UClass* OldClass = nullptr;
		UClass* NewClass = nullptr;
	};

	struct FReloadEventObservation
	{
		TArray<FPostReloadObservation> PostReloads;
		TArray<FClassReloadObservation> ClassReloads;
		int32 FullReloadCount = 0;
	};

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static bool IsFailedReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::Error || ReloadResult == ECompileResult::ErrorNeedFullReload;
	}

	static bool ExecuteGetValue(
		FAutomationTestBase& Test,
		FRuntimeReloadEventFixture& Engine,
		UClass* Class,
		const int32 ExpectedValue,
		const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(Class, *FString::Printf(TEXT("%s should expose the generated class"), Context)))
		{
			return false;
		}

		UFunction* GetValueFunction = FindGeneratedFunction(Class, TEXT("GetValue"));
		if (!LocalAssert.IsNotNull(GetValueFunction, *FString::Printf(TEXT("%s should expose GetValue"), Context)))
		{
			return false;
		}

		UObject* RuntimeObject = NewObject<UObject>(GetTransientPackage(), Class);
		if (!LocalAssert.IsNotNull(RuntimeObject, *FString::Printf(TEXT("%s should instantiate the generated class"), Context)))
		{
			return false;
		}

		int32 Result = 0;
		if (!LocalAssert.IsTrue(
				ExecuteGeneratedIntEventOnGameThread(&Engine, RuntimeObject, GetValueFunction, Result),
				*FString::Printf(TEXT("%s should execute GetValue on the game thread"), Context)))
		{
			return false;
		}

		return LocalAssert.AreEqual(
			ExpectedValue,
			Result,
			*FString::Printf(TEXT("%s should surface the expected GetValue result"), Context));
	}

	static void RegisterFailedReloadExpectedErrors(FAutomationTestBase& Test)
	{
		Test.AddExpectedError(TEXT("Hot reload failed due to script compile errors. Keeping all old script code."), EAutomationExpectedErrorFlags::Contains, 1);
	}

public:
	TEST_METHOD(PostReloadModeFlagMatchesReloadPath)
	{
		FRuntimeReloadEventFixture Engine(*TestRunner);
		{

			TArray<FPostReloadObservation> PostReloadObservations;
			FDelegateHandle PostReloadHandle;

			ON_SCOPE_EXIT
			{
				Engine.GetOnPostReload().Remove(PostReloadHandle);
				Engine.DiscardModule(*PostReloadModeModuleName.ToString());
			};

			const FString ScriptV1 = ASTEST_AS(R"AS(
				UCLASS()
				class UPostReloadModeTarget : UObject
				{
					UFUNCTION()
					int GetValue()
					{
						int Result = 1;
						Log(n"HotReloadEventTests", "PostReloadMode V1 GetValue Result=" + Result);
						return Result;
					}
				}
				)AS");

			const FString ScriptV2 = ASTEST_AS(R"AS(
				UCLASS()
				class UPostReloadModeTarget : UObject
				{
					UFUNCTION()
					int GetValue()
					{
						int Result = 2;
						Log(n"HotReloadEventTests", "PostReloadMode V2 GetValue Result=" + Result);
						return Result;
					}
				}
				)AS");

			const FString ScriptV3 = ASTEST_AS(R"AS(
				UCLASS()
				class UPostReloadModeTarget : UObject
				{
					UPROPERTY()
					int Epoch = 3;

					UFUNCTION()
					int GetValue()
					{
						Log(n"HotReloadEventTests", "PostReloadMode V3 GetValue Epoch=" + Epoch);
						return Epoch;
					}
				}
				)AS");

			ASSERT_THAT(IsTrue(
				CompileAnnotatedModuleFromMemory(&Engine, PostReloadModeModuleName, PostReloadModeFilename, ScriptV1),
				TEXT("Post-reload mode-flag test should compile the initial module")));

			UClass* InitialClass = FindGeneratedClass(&Engine, PostReloadModeClassName);
			ASSERT_THAT(IsTrue(ExecuteGetValue(*TestRunner, Engine, InitialClass, 1, TEXT("Initial post-reload mode-flag baseline"))));

			PostReloadHandle = Engine.GetOnPostReload().AddLambda(
				[&Engine, &PostReloadObservations](const bool bWasFullReload)
				{
					FPostReloadObservation& Observation = PostReloadObservations.AddDefaulted_GetRef();
					Observation.bWasFullReload = bWasFullReload;
					Observation.VisibleClass = FindGeneratedClass(&Engine, PostReloadModeClassName);
					Engine.Test.AddInfo(FString::Printf(TEXT("ActualReloadPost File=%s Full=%d Visible=%d"), *Engine.Filename, bWasFullReload, Observation.VisibleClass != nullptr));
				});

			ECompileResult SoftReloadResult = ECompileResult::Error;
			ASSERT_THAT(IsTrue(
				CompileModuleWithResult(
					&Engine,
					ECompileType::SoftReloadOnly,
					PostReloadModeModuleName,
					PostReloadModeFilename,
					ScriptV2,
					SoftReloadResult),
				TEXT("Post-reload mode-flag test should compile the body-only update on the soft reload path")));

			ASSERT_THAT(IsTrue(IsHandledReloadResult(SoftReloadResult), TEXT("Soft reload should stay on a handled reload path")));

			UClass* ClassAfterSoftReload = FindGeneratedClass(&Engine, PostReloadModeClassName);
			ASSERT_THAT(IsNotNull(ClassAfterSoftReload, TEXT("Soft reload should keep the generated class visible")));
			ASSERT_THAT(AreEqual(InitialClass, ClassAfterSoftReload, TEXT("Soft reload should preserve the live UClass object")));

			ASSERT_THAT(AreEqual(1, PostReloadObservations.Num(), TEXT("Soft reload should trigger exactly one post-reload event")));
			if (PostReloadObservations.Num() >= 1)
			{
				ASSERT_THAT(IsFalse(PostReloadObservations[0].bWasFullReload, TEXT("Soft reload should be reported as soft reload by the post-reload event")));
				ASSERT_THAT(AreEqual(ClassAfterSoftReload, PostReloadObservations[0].VisibleClass, TEXT("Soft reload should already expose the canonical class when post-reload broadcasts")));
			}

			ASSERT_THAT(IsTrue(ExecuteGetValue(*TestRunner, Engine, ClassAfterSoftReload, 2, TEXT("Soft reload post-reload mode-flag baseline"))));

			ECompileResult FullReloadResult = ECompileResult::Error;
			ASSERT_THAT(IsTrue(
				CompileModuleWithResult(
					&Engine,
					ECompileType::FullReload,
					PostReloadModeModuleName,
					PostReloadModeFilename,
					ScriptV3,
					FullReloadResult),
				TEXT("Post-reload mode-flag test should compile the structural update on the full reload path")));

			ASSERT_THAT(IsTrue(IsHandledReloadResult(FullReloadResult), TEXT("Full reload should stay on a handled reload path")));

			UClass* ClassAfterFullReload = FindGeneratedClass(&Engine, PostReloadModeClassName);
			ASSERT_THAT(IsNotNull(ClassAfterFullReload, TEXT("Full reload should keep the generated class visible")));

			ASSERT_THAT(AreEqual(2, PostReloadObservations.Num(), TEXT("Full reload should append a second post-reload event")));
			if (PostReloadObservations.Num() >= 2)
			{
				ASSERT_THAT(IsTrue(PostReloadObservations[1].bWasFullReload, TEXT("Full reload should be reported as full reload by the post-reload event")));
				ASSERT_THAT(AreEqual(ClassAfterFullReload, PostReloadObservations[1].VisibleClass, TEXT("Full reload should already expose the canonical class when post-reload broadcasts")));
			}

			ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ClassAfterFullReload, TEXT("Epoch")), TEXT("Full reload should expose the newly added Epoch property")));
			ASSERT_THAT(IsTrue(ExecuteGetValue(*TestRunner, Engine, ClassAfterFullReload, 3, TEXT("Full reload post-reload mode-flag baseline"))));
			if (PostReloadObservations.Num() >= 2) TestRunner->AddInfo(FString::Printf(TEXT("ActualReloadModes PostCount=%d SoftFlag=%d FullFlag=%d SoftCanonical=%d FullCanonical=%d"), PostReloadObservations.Num(), PostReloadObservations[0].bWasFullReload, PostReloadObservations[1].bWasFullReload, PostReloadObservations[0].VisibleClass == ClassAfterSoftReload, PostReloadObservations[1].VisibleClass == ClassAfterFullReload));
		}
	}

	TEST_METHOD(FailedReloadDoesNotBroadcastReloadDelegates)
	{
		RegisterFailedReloadExpectedErrors(*TestRunner);

		FRuntimeReloadEventFixture Engine(*TestRunner);
		{

			FReloadEventObservation ReloadEvents;
			FDelegateHandle PostReloadHandle;
			FDelegateHandle ClassReloadHandle;
			FDelegateHandle FullReloadHandle;

			ON_SCOPE_EXIT
			{
				Engine.GetOnPostReload().Remove(PostReloadHandle);
				Engine.GetOnClassReload().Remove(ClassReloadHandle);
				Engine.GetOnFullReload().Remove(FullReloadHandle);
				Engine.DiscardModule(*FailedReloadModuleName.ToString());
			};

			const FString ScriptV1 = ASTEST_AS(R"AS(
				UCLASS()
				class UFailedReloadEventTarget : UObject
				{
					UFUNCTION()
					int GetValue()
					{
						int Result = 5;
						Log(n"HotReloadEventTests", "FailedReload V1 GetValue Result=" + Result);
						return Result;
					}
				}
				)AS");

			const FString BrokenScript = ASTEST_AS(R"AS(
				UCLASS()
				class UFailedReloadEventTarget : UObject
				{
					UFUNCTION()
					MissingType GetValue()
					{
						MissingType Value;
						return Value;
					}
				}
				)AS");

			ASSERT_THAT(IsTrue(
				CompileAnnotatedModuleFromMemory(&Engine, FailedReloadModuleName, FailedReloadFilename, ScriptV1),
				TEXT("Failed-reload event test should compile the initial module")));

			UClass* ClassBeforeFailure = FindGeneratedClass(&Engine, FailedReloadClassName);
			ASSERT_THAT(IsNotNull(ClassBeforeFailure, TEXT("Failed-reload event test should expose the generated class before reload failure")));
			ASSERT_THAT(IsTrue(ExecuteGetValue(*TestRunner, Engine, ClassBeforeFailure, 5, TEXT("Failed-reload event baseline"))));

			PostReloadHandle = Engine.GetOnPostReload().AddLambda(
				[&ReloadEvents](const bool bWasFullReload)
				{
					FPostReloadObservation& Observation = ReloadEvents.PostReloads.AddDefaulted_GetRef();
					Observation.bWasFullReload = bWasFullReload;
				});

			ClassReloadHandle = Engine.GetOnClassReload().AddLambda(
				[&ReloadEvents](UClass* OldClass, UClass* NewClass)
				{
					FClassReloadObservation& Observation = ReloadEvents.ClassReloads.AddDefaulted_GetRef();
					Observation.OldClass = OldClass;
					Observation.NewClass = NewClass;
				});

			FullReloadHandle = Engine.GetOnFullReload().AddLambda(
				[&ReloadEvents]()
				{
					++ReloadEvents.FullReloadCount;
				});

			ECompileResult ReloadResult = ECompileResult::FullyHandled;
			const bool bCompiled = CompileModuleWithResult(
				&Engine,
				ECompileType::SoftReloadOnly,
				FailedReloadModuleName,
				FailedReloadFilename,
				BrokenScript,
				ReloadResult);

			ASSERT_THAT(IsFalse(bCompiled, TEXT("Failed-reload event test should fail the broken hot reload compile")));
			ASSERT_THAT(IsTrue(IsFailedReloadResult(ReloadResult), TEXT("Failed-reload event test should report an error reload state")));
			ASSERT_THAT(AreEqual(0, ReloadEvents.PostReloads.Num(), TEXT("Failed-reload event test should not broadcast post-reload when compilation fails")));
			ASSERT_THAT(AreEqual(0, ReloadEvents.ClassReloads.Num(), TEXT("Failed-reload event test should not broadcast class-reload when compilation fails")));
			ASSERT_THAT(AreEqual(0, ReloadEvents.FullReloadCount, TEXT("Failed-reload event test should not broadcast full-reload when compilation fails")));

			UClass* ClassAfterFailure = FindGeneratedClass(&Engine, FailedReloadClassName);
			ASSERT_THAT(AreEqual(ClassBeforeFailure, ClassAfterFailure, TEXT("Failed-reload event test should keep the old generated class visible after the failed reload")));
			ASSERT_THAT(IsTrue(ExecuteGetValue(*TestRunner, Engine, ClassAfterFailure, 5, TEXT("Failed-reload event fallback"))));
			TestRunner->AddInfo(FString::Printf(TEXT("ActualReloadRejected Post=%d Class=%d Full=%d SameClass=%d"), ReloadEvents.PostReloads.Num(), ReloadEvents.ClassReloads.Num(), ReloadEvents.FullReloadCount, ClassAfterFailure == ClassBeforeFailure));
		}
	}
};

#undef ASTEST_AS
#endif
