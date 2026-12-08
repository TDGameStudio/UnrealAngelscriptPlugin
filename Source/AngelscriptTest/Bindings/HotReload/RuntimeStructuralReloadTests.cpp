#include "CQTest.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#define ASTEST_AS(Source) AngelscriptRuntimeStructuralReloadTests::NormalizeInlineASSource(TEXT(Source))
#define ASTEST_RESET_ENGINE(Engine) (Engine).Runtime.Stop()
namespace AngelscriptRuntimeStructuralReloadTests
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


    struct FRuntimeStructuralFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/structural-reload") / Id);
        FAngelscriptEngine Runtime;
        bool Write(const FString& Filename, const FString& Source)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename));
        }
        bool Start()
        {
            FAngelscriptEngineStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASStructuralReload_") + Id;
            Runtime.Start(Request);
            return Runtime.IsReady();
        }
        void DiscardModule(const TCHAR*) { Runtime.Stop(); }
    };
}
using namespace AngelscriptRuntimeStructuralReloadTests;

// Retains the original full-reload scenario's scripts and assertions. Only the
// dormant engine factory and in-memory transport become this disk Runtime.
TEST_CLASS_WITH_FLAGS(StructuralReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName BasicModuleName = FName(TEXT("HotReloadPropertyFullBasic"));
	inline static const FString BasicFilename = FString(TEXT("HotReloadPropertyFullBasic.as"));
	inline static const FName BasicClassName = FName(TEXT("UFullReloadTarget"));
    static bool IsHandledReloadResult(ECompileResult Result)
    {
        return Result == ECompileResult::FullyHandled || Result == ECompileResult::PartiallyHandled;
    }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeStructuralFixture* Fixture, FName Name,
        const FString& Filename, const FString& Source)
    {
        return FPaths::GetBaseFilename(Filename) == Name.ToString()
            && Fixture->Write(Filename, Source) && Fixture->Start();
    }
    static bool CompileModuleWithResult(FRuntimeStructuralFixture* Fixture, ECompileType Type, FName Name,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (Type != ECompileType::FullReload || FPaths::GetBaseFilename(Filename) != Name.ToString()
            || !Fixture->Write(Filename, Source)) return false;
        const auto Reload = Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        Result = Reload == EAngelscriptSourceReloadResult::Applied || Reload == EAngelscriptSourceReloadResult::NoChanges
            ? ECompileResult::FullyHandled : Reload == EAngelscriptSourceReloadResult::RequiresStructuralReload
            ? ECompileResult::ErrorNeedFullReload : ECompileResult::Error;
        return Result == ECompileResult::FullyHandled;
    }
    static UClass* FindGeneratedClass(FRuntimeStructuralFixture* Fixture, FName Name)
    {
        return Fixture->Runtime.FindScriptClass(Name.ToString());
    }
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name)
    {
        return Class ? Class->FindFunctionByName(Name) : nullptr;
    }
    static UObject* GetTransientPackageAsObject() { return GetTransientPackage(); }
public:
	TEST_METHOD(FullReloadAddsPropertyAndUpdatesDefaults)
	{
		FRuntimeStructuralFixture Engine;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*BasicModuleName.ToString());
			ASTEST_RESET_ENGINE(Engine);
		};

		const FString ScriptV1 = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadTarget : UObject
			{
				UPROPERTY()
				int Version;

				UFullReloadTarget()
				{
					Version = 1;
				}

				UFUNCTION()
				int GetVersion()
				{
					return Version;
				}
			}
			)AS");

		const FString ScriptV2 = ASTEST_AS(R"AS(
			UCLASS()
			class UFullReloadTarget : UObject
			{
				UPROPERTY()
				int Version;

				UPROPERTY()
				int Mana;

				UFullReloadTarget()
				{
					Version = 2;
					Mana = 5;
				}

				UFUNCTION()
				int GetVersion()
				{
					return Version;
				}

				UFUNCTION()
				int GetMana()
				{
					return Mana;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, BasicModuleName, BasicFilename, ScriptV1),
			TEXT("Initial full-reload module compile should succeed")));

		UClass* ClassV1 = FindGeneratedClass(&Engine, BasicClassName);
		ASSERT_THAT(IsNotNull(ClassV1, TEXT("Full reload target class should exist before reload")));

		FIntProperty* OldVersionProperty = FindFProperty<FIntProperty>(ClassV1, TEXT("Version"));
		ASSERT_THAT(IsNotNull(OldVersionProperty, TEXT("Version property should exist before full reload")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(ClassV1, TEXT("Mana")), TEXT("Old class should not expose Mana before full reload")));

		UObject* ObjV1 = NewObject<UObject>(GetTransientPackageAsObject(), ClassV1);
		ASSERT_THAT(IsNotNull(ObjV1, TEXT("Full reload target object should instantiate before reload")));
		const int32 PreReloadOldVersion = OldVersionProperty->GetPropertyValue_InContainer(ObjV1);
		ASSERT_THAT(AreEqual(1, PreReloadOldVersion, TEXT("Old class default should be v1 before full reload")));

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, BasicModuleName, BasicFilename, ScriptV2, ReloadResult),
			TEXT("Full reload compile wrapper should succeed")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Full reload compile should be handled without fatal compile error")));

		UClass* ClassV2 = FindGeneratedClass(&Engine, BasicClassName);
		ASSERT_THAT(IsNotNull(ClassV2, TEXT("Full reload target class should exist after reload")));
		ASSERT_THAT(AreNotEqual(ClassV1, ClassV2, TEXT("Full reload should replace the generated UClass instance")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(ClassV1, TEXT("Mana")), TEXT("Old class should keep its original reflected layout")));

		FIntProperty* VersionProperty = FindFProperty<FIntProperty>(ClassV2, TEXT("Version"));
		FIntProperty* ManaProperty = FindFProperty<FIntProperty>(ClassV2, TEXT("Mana"));
		UFunction* GetVersionFunction = FindGeneratedFunction(ClassV2, TEXT("GetVersion"));
		UFunction* GetManaFunction = FindGeneratedFunction(ClassV2, TEXT("GetMana"));
		ASSERT_THAT(IsNotNull(VersionProperty, TEXT("Version property should exist after full reload")));
		ASSERT_THAT(IsNotNull(ManaProperty, TEXT("Mana property should exist after full reload")));
		ASSERT_THAT(IsNotNull(GetVersionFunction, TEXT("GetVersion should exist after full reload")));
		ASSERT_THAT(IsNotNull(GetManaFunction, TEXT("GetMana should exist after full reload")));

		UObject* ObjV2 = NewObject<UObject>(GetTransientPackageAsObject(), ClassV2);
		ASSERT_THAT(IsNotNull(ObjV2, TEXT("Full reload target object should instantiate after reload")));

		ASSERT_THAT(AreEqual(2, VersionProperty->GetPropertyValue_InContainer(ObjV2), TEXT("Version default should update after full reload")));
		ASSERT_THAT(AreEqual(5, ManaProperty->GetPropertyValue_InContainer(ObjV2), TEXT("Mana default should be introduced after full reload")));
        TestRunner->AddInfo(TEXT("Retained structural reload: FullReloadAddsPropertyAndUpdatesDefaults originalAssertions=18 originalScripts=2 oldLayoutUnchanged=1 newDefaults=2,5"));
	}
    TEST_METHOD(ExistingActorAndNativeOwnerReferenceFollowReplacement)
    {
        FRuntimeStructuralFixture Fixture;
        const FString Before = TEXT("class AStructuralLiveActor : AActor { UPROPERTY() int Value = 10; UPROPERTY() int BeginPlayCount = 0; UFUNCTION(BlueprintOverride) void BeginPlay() { BeginPlayCount += 1; } UFUNCTION() int Read() { return Value; } }");
        const FString After = TEXT("class AStructuralLiveActor : AActor { UPROPERTY() int Value = 20; UPROPERTY() int Bonus = 5; UPROPERTY() int BeginPlayCount = 0; UFUNCTION(BlueprintOverride) void BeginPlay() { BeginPlayCount += 1; } UFUNCTION() int Read() { return Value + Bonus; } }");
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("LiveActor.as"), Before)));
        ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Runtime.GetDiagnostic()));
        UClass* OldClass = Fixture.Runtime.FindScriptClass(TEXT("AStructuralLiveActor"));
        ASSERT_THAT(IsNotNull(OldClass));
        auto* Sdk = Fixture.Runtime.GetScriptEngine();
        FActorTestSpawner Spawner;
        Spawner.InitializeGameSubsystems();
        AActor* OldActor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), OldClass);
        AActor& Holder = Spawner.SpawnActor<AActor>();
        ASSERT_THAT(IsNotNull(OldActor));
        Holder.SetOwner(OldActor);
        ASSERT_THAT(IsTrue(Holder.GetOwner() == OldActor));
        FIntProperty* Value = FindFProperty<FIntProperty>(OldClass, TEXT("Value"));
        ASSERT_THAT(IsNotNull(Value));
        Value->SetPropertyValue_InContainer(OldActor, 42);
        {
            FAngelscriptEngine* Context = FAngelscriptEngine::TryGetByScriptEngine(Sdk);
            ASSERT_THAT(IsNotNull(Context));
            FAngelscriptEngineScope Scope(*Context, OldActor);
            OldActor->DispatchBeginPlay();
        }
        ASSERT_THAT(IsTrue(OldActor->HasActorBegunPlay()));
        auto ReadField = [](UObject* Object, const TCHAR* Name)
        {
            FIntProperty* Property = Object ? FindFProperty<FIntProperty>(Object->GetClass(), Name) : nullptr;
            return Property ? Property->GetPropertyValue_InContainer(Object) : -999;
        };
        ASSERT_THAT(AreEqual(1, ReadField(OldActor, TEXT("BeginPlayCount"))));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("LiveActor.as"), After)));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied,
            Fixture.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural), *Fixture.Runtime.GetDiagnostic()));
        UClass* NewClass = Fixture.Runtime.FindScriptClass(TEXT("AStructuralLiveActor"));
        ASSERT_THAT(IsNotNull(NewClass));
        ASSERT_THAT(IsTrue(OldClass != NewClass));
        ASSERT_THAT(IsTrue(Sdk == Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineCreateCount()));
        AActor* Migrated = Holder.GetOwner();
        ASSERT_THAT(IsNotNull(Migrated, TEXT("UE replacement must update a native UPROPERTY reference to the live Actor")));
        ASSERT_THAT(IsTrue(Migrated != OldActor));
        ASSERT_THAT(IsTrue(Migrated->GetClass() == NewClass));
        ASSERT_THAT(IsTrue(Migrated->GetWorld() == &Spawner.GetWorld()));
        ASSERT_THAT(AreEqual(42, ReadField(Migrated, TEXT("Value"))));
        ASSERT_THAT(AreEqual(5, ReadField(Migrated, TEXT("Bonus"))));
        // UE replaces this Actor with a new instance and restores its gameplay
        // state through FActorReplacementHelper::Finalize, including BeginPlay.
        ASSERT_THAT(IsTrue(Migrated->HasActorBegunPlay()));
        ASSERT_THAT(AreEqual(2, ReadField(Migrated, TEXT("BeginPlayCount"))));
        UFunction* Read = Migrated->FindFunction(TEXT("Read"));
        ASSERT_THAT(IsNotNull(Read));
        int32 Result = 0;
        Migrated->ProcessEvent(Read, &Result);
        ASSERT_THAT(AreEqual(47, Result));
        AActor* Fresh = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), NewClass);
        ASSERT_THAT(IsNotNull(Fresh));
        ASSERT_THAT(AreEqual(20, ReadField(Fresh, TEXT("Value"))));
        ASSERT_THAT(AreEqual(5, ReadField(Fresh, TEXT("Bonus"))));
        TestRunner->AddInfo(TEXT("Retained structural reload: liveActorReplaced=1 nativeOwnerReferenceFixed=1 userValue=42 newField=5 newBody=47 freshDefaults=20,5 sameRuntime=1 nativeBeginPlayRedispatched=1 beginPlayCount=2"));
    }
};
#undef ASTEST_RESET_ENGINE
#undef ASTEST_AS
#endif
