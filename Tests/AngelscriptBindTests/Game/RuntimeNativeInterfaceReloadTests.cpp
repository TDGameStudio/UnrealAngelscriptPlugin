#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Framework/RuntimeReloadNativeInterfaceTestTypes.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptNativeInterfaceReloadFile
{
namespace Helpers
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


    struct FRuntimeNativeInterfaceFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/native-interface-reload") / Id);
        FAngelscriptRuntime Runtime;
        asIScriptEngine* SDK = nullptr;
        FString Filename, SourceFile;
        TWeakObjectPtr<AActor> FirstActor;
        UClass* FirstClass = nullptr;
        bool bStopped = false;
        explicit FRuntimeNativeInterfaceFixture(FAutomationTestBase& InTest) : Test(InTest) {}
        bool Write(FName Module, const FString& InFilename, const FString& Source)
        {
            if (FPaths::GetBaseFilename(InFilename) != Module.ToString()) return false;
            Filename = InFilename; SourceFile = FPaths::ConvertRelativePathToFull(Root / Filename); FPaths::NormalizeFilename(SourceFile);
            return FPaths::IsUnderDirectory(SourceFile, Root) && IFileManager::Get().MakeDirectory(*FPaths::GetPath(SourceFile), true)
                && FFileHelper::SaveStringToFile(Source, *SourceFile);
        }
        bool SameOwner()
        {
            return Test.TestTrue(TEXT("The interface fixture keeps one ready Runtime SDK"), Runtime.IsReady() && SDK && Runtime.GetScriptEngine() == SDK)
                && Test.TestEqual(TEXT("Interface SDK creates"), Runtime.GetNativeEngineCreateCount(), uint32(1))
                && Test.TestEqual(TEXT("Interface SDK remains alive"), Runtime.GetNativeEngineReleaseCount(), uint32(0))
                && Test.TestFalse(TEXT("Legacy Runtime remains dormant"), FAngelscriptEngine::IsInitialized());
        }
        void DiscardModule(const TCHAR*)
        {
            if (bStopped) return; bStopped = true; Runtime.Stop();
            Test.TestEqual(TEXT("The native-interface owner releases its SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.AddInfo(FString::Printf(TEXT("NativeInterfaceStopped Creates=%u Releases=%u"), Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
        ~FRuntimeNativeInterfaceFixture() { DiscardModule(nullptr); }
    };
    struct FObservedInterfaceSpawner
    {
        FRuntimeNativeInterfaceFixture& Owner;
        TUniquePtr<FActorTestSpawner> Native = MakeUnique<FActorTestSpawner>();
        explicit FObservedInterfaceSpawner(FRuntimeNativeInterfaceFixture& InOwner) : Owner(InOwner) {}
        operator FActorTestSpawner&() { return *Native; }
        void InitializeGameSubsystems() { Native->InitializeGameSubsystems(); }
        ~FObservedInterfaceSpawner()
        {
            UWorld* World = &Native->GetWorld();
            Owner.Test.TestTrue(TEXT("The interface fixture uses a native Game World"), World && World->WorldType == EWorldType::Game);
            Native.Reset();
            bool bContextRemains = false;
            if (GEngine) for (const FWorldContext& Context : GEngine->GetWorldContexts()) bContextRemains |= Context.World() == World;
            Owner.Test.TestFalse(TEXT("Interface World context is removed before Runtime Stop"), bContextRemains);
            if (Owner.SameOwner()) Owner.Test.AddInfo(TEXT("NativeInterfaceWorldDestroyed GameWorld=1 ContextRemoved=1 SDKAlive=1"));
        }
    };
    static UClass* FindGeneratedClass(FRuntimeNativeInterfaceFixture* Fixture, FName Name)
    { return Fixture->Runtime.FindScriptClass(Name.ToString()); }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeNativeInterfaceFixture* Fixture, FName Module, const FString& Filename, const FString& Source)
    {
        if (!Fixture || !Fixture->Write(Module, Filename, Source)) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Fixture->Root);
        Request.ScriptPackageName = TEXT("/Script/ASNativeInterfaceReload_") + Fixture->Id;
        Fixture->Runtime.Start(Request); Fixture->SDK = Fixture->Runtime.GetScriptEngine();
        if (!Fixture->Runtime.IsReady()) { Fixture->Test.AddInfo(TEXT("NativeInterfaceStartupFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        if (!Fixture->SameOwner()) return false;
        Fixture->Test.AddInfo(FString::Printf(TEXT("NativeInterfaceInitial SourceFile=%s Sources=1 Modules=1 Creates=1"), *Fixture->SourceFile)); return true;
    }
    static bool CompileModuleWithResult(FRuntimeNativeInterfaceFixture* Fixture, ECompileType Type, FName Module, const FString& Filename,
        const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (!Fixture || Type != ECompileType::SoftReloadOnly || !Fixture->Write(Module, Filename, Source)) return false;
        if (Fixture->Runtime.ReloadSources() != EAngelscriptSourceReloadResult::Applied)
        { Fixture->Test.AddInfo(TEXT("NativeInterfaceReloadFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        if (!Fixture->SameOwner()) return false;
        Result = ECompileResult::FullyHandled; Fixture->Test.AddInfo(TEXT("NativeInterfaceApplied Compatible=1 SameSDK=1")); return true;
    }
    namespace AngelscriptFunctionalTestUtils
    {
        inline AActor* SpawnScriptActor(FAutomationTestBase& Test, FActorTestSpawner& Spawner, UClass* Class)
        {
            if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), Class)) return nullptr;
            return &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), Class);
        }
        template<typename PropertyType, typename ValueType>
        inline bool ReadPropertyValue(FAutomationTestBase& Test, UObject* Object, FName Name, ValueType& Out)
        {
            if (!Test.TestNotNull(TEXT("Test object should be valid for reflected property reads"), Object)) return false;
            PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), Name);
            if (!Test.TestNotNull(*FString::Printf(TEXT("Test property '%s' should exist"), *Name.ToString()), Property)) return false;
            Out = Property->GetPropertyValue_InContainer(Object); return true;
        }
    }
}
using namespace Helpers;
#define ASTEST_AS(SourceLiteral) Helpers::NormalizeInlineASSource(TEXT(SourceLiteral))
// Preserve the exact original native interface and C++ Execute_ dispatch contract.
struct FBindFixture_RuntimeNativeInterfaceReloadTests_NativeInterfaceSoftReload_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeInterfaceSoftReload = FBindFixture_RuntimeNativeInterfaceReloadTests_NativeInterfaceSoftReload_0;

private:
	inline static const FName NativeInterfaceModuleName = FName(TEXT("HotReloadInterfaceNativeBridge"));
	inline static const FString NativeInterfaceFilename = FString(TEXT("HotReloadInterfaceNativeBridge.as"));
	inline static const FName NativeInterfaceClassName = FName(TEXT("AHotReloadInterfaceNativeBridgeActor"));

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static bool ReadMarker(FAutomationTestBase& Test, UObject* Object, FName& OutMarker, const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		const bool bRead = AngelscriptFunctionalTestUtils::ReadPropertyValue<FNameProperty>(Test, Object, TEXT("NativeMarker"), OutMarker);
		return LocalAssert.IsTrue(bRead, *FString::Printf(TEXT("%s should read NativeMarker"), Context));
	}

public:
	void NativeInterfaceDispatchUsesReloadedSoftBody()
	{
		FRuntimeNativeInterfaceFixture Engine(*TestRunner);


		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*NativeInterfaceModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class AHotReloadInterfaceNativeBridgeActor : AActor, UAngelscriptNativeParentInterface
			{
				UPROPERTY()
				int NativeValue = 10;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UFUNCTION()
				int GetNativeValue() const
				{
					return NativeValue + 1;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
					NativeMarker = Marker;
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, int& Value)
				{
					Value += Delta;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, NativeInterfaceModuleName, NativeInterfaceFilename, ReloadV1Source),
			TEXT("Initial native-interface hot reload module should compile")));

		UClass* ClassBeforeReload = FindGeneratedClass(&Engine, NativeInterfaceClassName);
		ASSERT_THAT(IsNotNull(ClassBeforeReload, TEXT("Native-interface class should exist before reload")));
		ASSERT_THAT(IsTrue(ClassBeforeReload->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass()), TEXT("Native-interface class should implement the parent interface before reload")));

		FObservedInterfaceSpawner Spawner(Engine);
		Spawner.InitializeGameSubsystems();
		AActor* Actor = AngelscriptFunctionalTestUtils::SpawnScriptActor(*TestRunner, Spawner, ClassBeforeReload);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Native-interface actor should spawn before reload")));

		ASSERT_THAT(AreEqual(11, IAngelscriptNativeParentInterface::Execute_GetNativeValue(Actor), TEXT("C++ interface Execute_ should dispatch to V1 GetNativeValue")));

		int32 AdjustedValueBeforeReload = 5;
		IAngelscriptNativeParentInterface::Execute_AdjustNativeValue(Actor, 3, AdjustedValueBeforeReload);
		ASSERT_THAT(AreEqual(8, AdjustedValueBeforeReload, TEXT("C++ interface Execute_ should dispatch to V1 ref parameter body")));

		IAngelscriptNativeParentInterface::Execute_SetNativeMarker(Actor, TEXT("BeforeReload"));
		FName MarkerBeforeReload = NAME_None;
		ASSERT_THAT(IsTrue(ReadMarker(*TestRunner, Actor, MarkerBeforeReload, TEXT("Native-interface V1"))));
		ASSERT_THAT(AreEqual(FName(TEXT("BeforeReload")), MarkerBeforeReload, TEXT("C++ interface Execute_ should dispatch to V1 setter")));
		Engine.FirstActor = Actor; Engine.FirstClass = ClassBeforeReload;
		TestRunner->AddInfo(FString::Printf(TEXT("NativeInterfaceBefore Getter=%d Ref=%d Marker=%s"), IAngelscriptNativeParentInterface::Execute_GetNativeValue(Actor), AdjustedValueBeforeReload, *MarkerBeforeReload.ToString()));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class AHotReloadInterfaceNativeBridgeActor : AActor, UAngelscriptNativeParentInterface
			{
				UPROPERTY()
				int NativeValue = 10;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UFUNCTION()
				int GetNativeValue() const
				{
					return NativeValue + 25;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
					NativeMarker = n"Reloaded";
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, int& Value)
				{
					Value += Delta * 2;
				}
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, NativeInterfaceModuleName, NativeInterfaceFilename, ReloadV2Source, ReloadResult),
			TEXT("Native-interface soft reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Native-interface soft reload should be handled")));

		UClass* ClassAfterReload = FindGeneratedClass(&Engine, NativeInterfaceClassName);
		ASSERT_THAT(IsNotNull(ClassAfterReload, TEXT("Native-interface class should exist after reload")));
		ASSERT_THAT(AreEqual(ClassBeforeReload, ClassAfterReload, TEXT("Soft reload should preserve native-interface UClass identity")));
		ASSERT_THAT(IsTrue(ClassAfterReload->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass()), TEXT("Native-interface class should still implement the parent interface after reload")));

		ASSERT_THAT(AreEqual(35, IAngelscriptNativeParentInterface::Execute_GetNativeValue(Actor), TEXT("Existing actor should dispatch interface GetNativeValue to the reloaded body")));

		int32 AdjustedValueAfterReload = 5;
		IAngelscriptNativeParentInterface::Execute_AdjustNativeValue(Actor, 3, AdjustedValueAfterReload);
		ASSERT_THAT(AreEqual(11, AdjustedValueAfterReload, TEXT("Existing actor should dispatch interface ref parameter call to the reloaded body")));

		IAngelscriptNativeParentInterface::Execute_SetNativeMarker(Actor, TEXT("Ignored"));
		FName MarkerAfterReload = NAME_None;
		ASSERT_THAT(IsTrue(ReadMarker(*TestRunner, Actor, MarkerAfterReload, TEXT("Native-interface V2"))));
		ASSERT_THAT(AreEqual(FName(TEXT("Reloaded")), MarkerAfterReload, TEXT("Existing actor should dispatch interface setter to the reloaded body")));
		if (!TestRunner->TestTrue(TEXT("The same native-interface Actor and SDK survive the body edit"), Engine.FirstActor.Get() == Actor && Engine.FirstClass == Actor->GetClass() && Engine.SameOwner())) return;
		TestRunner->AddInfo(FString::Printf(TEXT("NativeInterfaceAfter Getter=%d Ref=%d Marker=%s SameActor=1 SameClass=1 SameSDK=1"), IAngelscriptNativeParentInterface::Execute_GetNativeValue(Actor), AdjustedValueAfterReload, *MarkerAfterReload.ToString()));
	}
};

TEST_CASE("AngelscriptBind.Game.NativeInterfaceSoftReload.NativeInterfaceDispatchUsesReloadedSoftBody", "[Game][NativeInterfaceSoftReload]")
{
	FBindFixture_RuntimeNativeInterfaceReloadTests_NativeInterfaceSoftReload_0 FixtureInstance;
	FixtureInstance.NativeInterfaceDispatchUsesReloadedSoftBody();
}


#undef ASTEST_AS
}
#endif
