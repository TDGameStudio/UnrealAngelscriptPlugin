#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "GameFramework/Actor.h"
#include "Components/SceneComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_context.h"
#include "as_module.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptLiteralPostInitFile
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



    struct FRuntimeLiteralPostInitFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/literal-postinit") / Id);
        FAngelscriptRuntime Runtime;
        bool bStopped = false;
        explicit FRuntimeLiteralPostInitFixture(FAutomationTestBase& InTest) : Test(InTest) {}
        UPackage* AssetsPackage() const
        { auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); return Owner ? Owner->AssetsPackage : nullptr; }
        bool Compile(FName Module, const FString& Filename, const FString& Source)
        {
            if (Runtime.GetState() != EAngelscriptRuntimeState::Stopped || FPaths::GetBaseFilename(Filename) != Module.ToString()) return false;
            const FString File = FPaths::ConvertRelativePathToFull(Root / Filename);
            if (!FPaths::IsUnderDirectory(File, Root) || !IFileManager::Get().MakeDirectory(*Root, true) || !FFileHelper::SaveStringToFile(Source, *File)) return false;
            FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASLiteralPostInit_") + Id;
            Runtime.Start(Request);
            if (!Runtime.IsReady()) { Test.AddInfo(TEXT("LiteralPostInitFailure: ") + Runtime.GetDiagnostic()); return false; }
            if (!Test.TestNotNull(TEXT("Literal post-init owns an assets package"), AssetsPackage())
                || !Test.TestEqual(TEXT("Literal post-init SDK creates"), Runtime.GetNativeEngineCreateCount(), uint32(1))
                || !Test.TestEqual(TEXT("Literal post-init SDK remains live"), Runtime.GetNativeEngineReleaseCount(), uint32(0))
                || !Test.TestFalse(TEXT("Legacy runtime remains dormant"), FAngelscriptEngine::IsInitialized())) return false;
            Test.AddInfo(FString::Printf(TEXT("LiteralPostInitInitial Module=%s Sources=%d Modules=%d Creates=1"), *Module.ToString(), Runtime.GetDiscoveredSourceCount(), Runtime.GetPublishedModuleCount()));
            return true;
        }
        void DiscardModule(const TCHAR*)
        {
            if (bStopped) return; bStopped = true; Runtime.Stop();
            Test.TestEqual(TEXT("Literal post-init releases every owned SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.AddInfo(FString::Printf(TEXT("LiteralPostInitStopped Creates=%u Releases=%u"), Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
        ~FRuntimeLiteralPostInitFixture() { DiscardModule(nullptr); }
    };
    static UClass* FindGeneratedClass(FRuntimeLiteralPostInitFixture* Fixture, FName Name)
    { return Fixture->Runtime.FindScriptClass(Name.ToString()); }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeLiteralPostInitFixture* Fixture, FName Module, const FString& Filename, const FString& Source)
    { return Fixture && Fixture->Compile(Module, Filename, Source); }
    static bool CompileModuleWithResult(FRuntimeLiteralPostInitFixture* Fixture, ECompileType Type, FName Module, const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (!Fixture || Type != ECompileType::FullReload || !Fixture->Compile(Module, Filename, Source)) return false;
        Result = ECompileResult::FullyHandled; return true;
    }
    static bool ExecuteIntFunction(FRuntimeLiteralPostInitFixture* Fixture, FName Module, const FString& Declaration, int32& Out)
    {
        asIScriptEngine* SDK = Fixture->Runtime.GetScriptEngine();
        auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
        asIScriptModule* ScriptModule = SDK ? SDK->GetModule(TCHAR_TO_ANSI(*Module.ToString())) : nullptr;
        asIScriptFunction* Function = ScriptModule ? ScriptModule->GetFunctionByDecl(TCHAR_TO_ANSI(*Declaration)) : nullptr;
		// The retained helper also falls back to names: the declaration-string
		// parser remains dormant. Require the original no-argument int signature.
		if (!Function && ScriptModule)
		{
			int32 OpenParen = INDEX_NONE, Separator = INDEX_NONE;
			if (Declaration.FindChar(TEXT('('), OpenParen))
			{
				const FString Prefix = Declaration.Left(OpenParen).TrimStartAndEnd();
				if (Prefix.FindLastChar(TEXT(' '), Separator))
				{
					const FString Name = Prefix.Mid(Separator + 1).TrimStartAndEnd();
					for (asUINT Index = 0; Index < ScriptModule->GetFunctionCount(); ++Index)
					{
						asIScriptFunction* Candidate = ScriptModule->GetFunctionByIndex(Index);
						if (!Candidate || Name != UTF8_TO_TCHAR(Candidate->GetName()) || Candidate->GetParamCount() != 0
							|| Candidate->GetReturnTypeId() != asTYPEID_INT32) continue;
						if (Function) { Fixture->Test.AddError(TEXT("Ambiguous literal post-init getter probe")); return false; }
						Function = Candidate;
					}
				}
			}
		}
        if (!Owner || !Function) return false;
        FAngelscriptEngineScope Scope(*Owner);
        asIScriptContext* Context = SDK->CreateContext(); if (!Context) return false;
        ON_SCOPE_EXIT { Context->Release(); };
        if (Context->Prepare(Function) < 0) return false;
        const int State = Context->Execute();
        if (State != asEXECUTION_FINISHED)
        { Fixture->Test.AddInfo(FString::Printf(TEXT("LiteralPostInitGetterFailure State=%d Exception=%s"), State, ANSI_TO_TCHAR(Context->GetExceptionString()))); return false; }
        Out = int32(Context->GetReturnDWord()); return true;
    }
}
using namespace Helpers;
namespace AngelscriptFunctionalTestUtils
{
    static UClass* CompileScriptModule(FAutomationTestBase& Test, FRuntimeLiteralPostInitFixture& Engine, FName ModuleName,
        const FString& Filename, const FString& Source, FName ClassName)
    {
        if (!Test.TestTrue(*FString::Printf(TEXT("Test module '%s' should compile"), *ModuleName.ToString()),
            Helpers::CompileAnnotatedModuleFromMemory(&Engine, ModuleName, Filename, Source))) return nullptr;
        UClass* Class = Helpers::FindGeneratedClass(&Engine, ClassName);
        Test.TestNotNull(*FString::Printf(TEXT("Test class '%s' should be generated"), *ClassName.ToString()), Class); return Class;
    }
	template <typename PropertyType, typename ValueType>
	inline bool ReadPropertyValue(
		FAutomationTestBase& Test,
		UObject* Object,
		FName PropertyName,
		ValueType& OutValue)
	{
		if (!Test.TestNotNull(TEXT("Test object should be valid for reflected property reads"), Object))
		{
			return false;
		}

		PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), PropertyName);
		if (!Test.TestNotNull(
			*FString::Printf(TEXT("Test property '%s' should exist"), *PropertyName.ToString()),
			Property))
		{
			return false;
		}

		OutValue = Property->GetPropertyValue_InContainer(Object);
		return true;
	}

}
#define ASTEST_AS(SourceLiteral) Helpers::NormalizeInlineASSource(TEXT(SourceLiteral))
struct FBindFixture_RuntimeLiteralAssetPostInitTests_LiteralAssetPostInit_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
	struct FPostInitCase
	{
	inline static const FName ModuleName = FName(TEXT("ASLiteralAssetPostInit"));
	inline static const FString ScriptFilename = FString(TEXT("ASLiteralAssetPostInit.as"));
	inline static const FName GeneratedClassName = FName(TEXT("ULiteralPostInitAsset"));
	inline static const FName AssetName = FName(TEXT("ExampleAsset"));
	inline static const FName WasPostInitPropertyName = FName(TEXT("bWasPostInit"));
	inline static const FName PostInitCallsPropertyName = FName(TEXT("PostInitCalls"));
	inline static const FName InitMarkerPropertyName = FName(TEXT("InitMarker"));
	static constexpr int32 ExpectedInitMarker = 1337;

	struct FLiteralAssetSnapshot
	{
		bool bWasPostInit = false;
		int32 PostInitCalls = INDEX_NONE;
		int32 InitMarker = INDEX_NONE;
	};

	static UObject* FindLiteralAsset(FRuntimeLiteralPostInitFixture& Engine)
	{
		return FindObject<UObject>(Engine.AssetsPackage(), *AssetName.ToString());
	}

	static UClass* CompileLiteralAssetCarrier(
		FAutomationTestBase& Test,
		FRuntimeLiteralPostInitFixture& Engine)
	{
		const FString ScriptSource = ASTEST_AS(R"AS(
			UCLASS()
			class ULiteralPostInitAsset : UObject
			{
				UPROPERTY()
				bool bWasPostInit = false;

				UPROPERTY()
				int PostInitCalls = 0;

				UPROPERTY()
				int InitMarker = 0;
			}

			asset ExampleAsset of ULiteralPostInitAsset
			{
				bWasPostInit = true;
				PostInitCalls += 1;
				InitMarker = 1337;
			}

			int TouchExampleAssetAgain()
			{
				ULiteralPostInitAsset ExampleAsset = GetExampleAsset();
				if (ExampleAsset == null)
					return -1;

				return ExampleAsset.InitMarker;
			}
			)AS");

		return AngelscriptFunctionalTestUtils::CompileScriptModule(
			Test,
			Engine,
			ModuleName,
			ScriptFilename,
			ScriptSource,
			GeneratedClassName);
	}

	static bool ReadLiteralAssetSnapshot(
		FAutomationTestBase& Test,
		UObject* Object,
		FLiteralAssetSnapshot& OutSnapshot)
	{
		if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FBoolProperty>(Test, Object, WasPostInitPropertyName, OutSnapshot.bWasPostInit))
		{
			return false;
		}

		if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(Test, Object, PostInitCallsPropertyName, OutSnapshot.PostInitCalls))
		{
			return false;
		}

		if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(Test, Object, InitMarkerPropertyName, OutSnapshot.InitMarker))
		{
			return false;
		}

		return true;
	}

	static bool ExecuteModuleInt(
		FAutomationTestBase& Test,
		FRuntimeLiteralPostInitFixture& Engine,
		const FString& Declaration,
		const TCHAR* Context,
		int32& OutResult)
	{
		const bool bExecuted = Helpers::ExecuteIntFunction(&Engine, ModuleName, Declaration, OutResult);
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(bExecuted, Context);
	}
	};

	struct FMultipleCoexistCase
	{
	inline static const FName ModuleName = FName(TEXT("ASLiteralAssetMultipleCoexist"));
	inline static const FString ScriptFilename = FString(TEXT("ASLiteralAssetMultipleCoexist.as"));
	};

	struct FWithComponentCase
	{
	inline static const FName ModuleName = FName(TEXT("ASLiteralAssetWithComponent"));
	inline static const FString ScriptFilename = FString(TEXT("ASLiteralAssetWithComponent.as"));
	};

public:
	void PostInitMaterializesAssetOnce()
	{
		FRuntimeLiteralPostInitFixture Engine(*TestRunner);
		// Original expected one invalid-CDO error; the accepted CDO-order repair requires clean creation.

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*FPostInitCase::ModuleName.ToString());
		};

		UClass* GeneratedClass = FPostInitCase::CompileLiteralAssetCarrier(*TestRunner, Engine);
		ASSERT_THAT(IsNotNull(GeneratedClass, TEXT("Literal-asset post-init test case should compile the generated asset carrier class")));
		if (GeneratedClass == nullptr)
		{
			return;
		}

		UObject* LiteralAssetBeforeTouch = FPostInitCase::FindLiteralAsset(Engine);
		ASSERT_THAT(IsNotNull(LiteralAssetBeforeTouch, TEXT("Literal-asset post-init test case should materialize the asset object before any explicit getter call")));
		if (LiteralAssetBeforeTouch == nullptr)
		{
			return;
		}

		FPostInitCase::FLiteralAssetSnapshot SnapshotBeforeTouch;
		if (!FPostInitCase::ReadLiteralAssetSnapshot(*TestRunner, LiteralAssetBeforeTouch, SnapshotBeforeTouch))
		{
			return;
		}

		if (!this->Assert.AreEqual(
				GeneratedClass,
				LiteralAssetBeforeTouch->GetClass(),
				TEXT("Literal-asset post-init test case should keep the generated literal asset on the expected script class"))
			|| !this->Assert.AreEqual(
				1,
				SnapshotBeforeTouch.PostInitCalls,
				TEXT("Literal-asset post-init test case should execute __Init_ExampleAsset exactly once during compile teardown"))
			|| !this->Assert.IsTrue(
				SnapshotBeforeTouch.bWasPostInit,
				TEXT("Literal-asset post-init test case should preserve the bool flag written by __Init_ExampleAsset"))
			|| !this->Assert.AreEqual(
				FPostInitCase::ExpectedInitMarker,
				SnapshotBeforeTouch.InitMarker,
				TEXT("Literal-asset post-init test case should preserve the init marker written by __Init_ExampleAsset")))
		{
			return;
		}

		int32 TouchResult = INDEX_NONE;
		if (!FPostInitCase::ExecuteModuleInt(
				*TestRunner,
				Engine,
				TEXT("int TouchExampleAssetAgain()"),
				TEXT("Literal-asset post-init test should execute TouchExampleAssetAgain()"),
				TouchResult))
		{
			return;
		}

		UObject* LiteralAssetAfterTouch = FPostInitCase::FindLiteralAsset(Engine);
		ASSERT_THAT(IsNotNull(LiteralAssetAfterTouch, TEXT("Literal-asset post-init test case should still expose the canonical asset after repeated getter access")));
		if (LiteralAssetAfterTouch == nullptr)
		{
			return;
		}

		FPostInitCase::FLiteralAssetSnapshot SnapshotAfterTouch;
		if (!FPostInitCase::ReadLiteralAssetSnapshot(*TestRunner, LiteralAssetAfterTouch, SnapshotAfterTouch))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			FPostInitCase::ExpectedInitMarker,
			TouchResult,
			TEXT("Literal-asset post-init test should return the initialized marker when the generated getter is touched again")));
		ASSERT_THAT(IsTrue(
			LiteralAssetAfterTouch == LiteralAssetBeforeTouch,
			TEXT("Literal-asset post-init test should keep returning the same materialized asset on repeated getter access")));
		ASSERT_THAT(AreEqual(
			1,
			SnapshotAfterTouch.PostInitCalls,
			TEXT("Literal-asset post-init test should not rerun __Init_ExampleAsset when the generated getter is touched again")));
		ASSERT_THAT(IsTrue(
			SnapshotAfterTouch.bWasPostInit,
			TEXT("Literal-asset post-init test should preserve the bool flag after repeated getter access")));
		ASSERT_THAT(AreEqual(
			FPostInitCase::ExpectedInitMarker,
			SnapshotAfterTouch.InitMarker,
			TEXT("Literal-asset post-init test should preserve the init marker after repeated getter access")));
		TestRunner->AddInfo(TEXT("LiteralPostInitOnce BeforeCalls=1 AfterCalls=1 Marker=1337 GetterResult=1337 SameAsset=1 Flag=1"));
	}

	// PostInitResolvesGeneratedGetterInsteadOfNameCollision:
	// Removed in 2026-05-22 alongside the autoaccessor refactor. The test relied on
	// the AS-side autoaccessor `obj.X ↔ GetX()` rewriting to prefer an asset-framework
	// generated `GetCollisionExampleAsset()` over a same-short-name namespaced user
	// function. With AS_PROPERTY_ACCESSOR_MODE forced to 0 (see openspec change
	// archive/2026-05-22-refactor-as-remove-autoaccessor), there is no longer any
	// auto-promotion, so the resolution behaviour the test was guarding no longer
	// exists in this fork. Asset getter wiring continues to be exercised by
	// PostInitMaterializesAssetOnce above.

	void MultipleAssetsInSameClassCoexist()
	{
		FRuntimeLiteralPostInitFixture Engine(*TestRunner);
		// Original expected one invalid-CDO error; the accepted CDO-order repair requires clean creation.
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*FMultipleCoexistCase::ModuleName.ToString());
		};

		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Engine,
			ECompileType::FullReload,
			FMultipleCoexistCase::ModuleName,
			FMultipleCoexistCase::ScriptFilename,
			ASTEST_AS(R"AS(
				UCLASS()
				class UMultiAssetOwner : UObject
				{
					UPROPERTY()
					int Marker = 0;
				}

				asset FirstAsset of UMultiAssetOwner
				{
					Marker = 10;
				}

				asset SecondAsset of UMultiAssetOwner
				{
					Marker = 20;
				}
				)AS"),
			CompileResult);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Multiple assets in same class should compile")));
		if (!bCompiled)
			return;

		UClass* GeneratedClass = Helpers::FindGeneratedClass(&Engine, TEXT("UMultiAssetOwner"));
		ASSERT_THAT(IsNotNull(GeneratedClass, TEXT("Class should be materialized")));
		if (GeneratedClass == nullptr)
			return;

		UObject* FirstAsset = FindObject<UObject>(Engine.AssetsPackage(), TEXT("FirstAsset"));
		UObject* SecondAsset = FindObject<UObject>(Engine.AssetsPackage(), TEXT("SecondAsset"));
		ASSERT_THAT(IsNotNull(FirstAsset, TEXT("FirstAsset should be materialized")));
		ASSERT_THAT(IsNotNull(SecondAsset, TEXT("SecondAsset should be materialized")));
		if (FirstAsset && SecondAsset)
		{
			ASSERT_THAT(IsTrue(FirstAsset != SecondAsset, TEXT("Assets should be independent objects")));
            int32 FirstMarker = 0, SecondMarker = 0;
            if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(*TestRunner, FirstAsset, TEXT("Marker"), FirstMarker)
                || !AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(*TestRunner, SecondAsset, TEXT("Marker"), SecondMarker)) return;
            TestRunner->TestEqual(TEXT("First asset initializer value"), FirstMarker, 10);
            TestRunner->TestEqual(TEXT("Second asset initializer value"), SecondMarker, 20);
            TestRunner->AddInfo(FString::Printf(TEXT("LiteralPostInitMultiple Count=2 Distinct=%d First=%d Second=%d"), FirstAsset != SecondAsset, FirstMarker, SecondMarker));

		}

	}

	void AssetWithDefaultComponentCoexist()
	{
		FRuntimeLiteralPostInitFixture Engine(*TestRunner);
		// Original expected one invalid-CDO error; the accepted CDO-order repair requires clean creation.
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*FWithComponentCase::ModuleName.ToString());
		};

		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Engine,
			ECompileType::FullReload,
			FWithComponentCase::ModuleName,
			FWithComponentCase::ScriptFilename,
			ASTEST_AS(R"AS(
				UCLASS()
				class UAssetCarrier : UObject
				{
					UPROPERTY()
					int CoexistMarker = 0;
				}

				UCLASS()
				class AAssetAndComponentActor : AActor
				{
					UPROPERTY(DefaultComponent, RootComponent)
					USceneComponent RootScene;
				}

				asset MyCoexistAsset of UAssetCarrier
				{
					CoexistMarker = 99;
				}
				)AS"),
			CompileResult);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Asset + DefaultComponent coexistence should compile")));
		if (!bCompiled)
			return;

		UClass* ActorClass = Helpers::FindGeneratedClass(&Engine, TEXT("AAssetAndComponentActor"));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("Actor class should be materialized")));

		UClass* CarrierClass = Helpers::FindGeneratedClass(&Engine, TEXT("UAssetCarrier"));
		ASSERT_THAT(IsNotNull(CarrierClass, TEXT("Carrier class should be materialized")));

		UObject* AssetObj = FindObject<UObject>(Engine.AssetsPackage(), TEXT("MyCoexistAsset"));
		ASSERT_THAT(IsNotNull(AssetObj, TEXT("Asset should coexist with component-bearing actor")));
        if (!ActorClass || !AssetObj) return;
        int32 Marker = 0;
        if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(*TestRunner, AssetObj, TEXT("CoexistMarker"), Marker)) return;
        TestRunner->TestEqual(TEXT("Coexisting asset initializer value"), Marker, 99);
        AActor* CDO = ActorClass->GetDefaultObject<AActor>();
        if (!TestRunner->TestNotNull(TEXT("Component-bearing actor CDO"), CDO)) return;
        auto* RootProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("RootScene"));
        if (!TestRunner->TestNotNull(TEXT("RootScene reflection"), RootProperty)) return;
        auto* Root = Cast<USceneComponent>(RootProperty->GetObjectPropertyValue_InContainer(CDO));
        if (!TestRunner->TestNotNull(TEXT("Materialized CDO default component"), Root)) return;
        TestRunner->TestEqual(TEXT("Reflected default component is the Actor root"), CDO->GetRootComponent(), Root);
        TestRunner->AddInfo(FString::Printf(TEXT("LiteralPostInitComponent Marker=%d RootComponent=%d Class=1"), Marker, CDO->GetRootComponent() == Root));


	}
};

TEST_CASE("AngelscriptBind.Bindings.LiteralAssetPostInit.PostInitMaterializesAssetOnce", "[Bindings][LiteralAssetPostInit]")
{
	FBindFixture_RuntimeLiteralAssetPostInitTests_LiteralAssetPostInit_0 FixtureInstance;
	FixtureInstance.PostInitMaterializesAssetOnce();
}
TEST_CASE("AngelscriptBind.Bindings.LiteralAssetPostInit.MultipleAssetsInSameClassCoexist", "[Bindings][LiteralAssetPostInit]")
{
	FBindFixture_RuntimeLiteralAssetPostInitTests_LiteralAssetPostInit_0 FixtureInstance;
	FixtureInstance.MultipleAssetsInSameClassCoexist();
}
TEST_CASE("AngelscriptBind.Bindings.LiteralAssetPostInit.AssetWithDefaultComponentCoexist", "[Bindings][LiteralAssetPostInit]")
{
	FBindFixture_RuntimeLiteralAssetPostInitTests_LiteralAssetPostInit_0 FixtureInstance;
	FixtureInstance.AssetWithDefaultComponentCoexist();
}

#undef ASTEST_AS
}
#endif
