#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_module.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptLiteralCoverageFile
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


struct FRuntimeAssetFixture
{
    FAutomationTestBase& Test;
    const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/literal-coverage") / Id);
    FAngelscriptRuntime Runtime;
    FString ModuleName;
    explicit FRuntimeAssetFixture(FAutomationTestBase& InTest) : Test(InTest) {}
    FAngelscriptEngine* Context() const { return FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); }
    bool Load(const FString& Name, const FString& Source)
    {
        ModuleName = Name;
        if (!Test.TestTrue(TEXT("Literal coverage source root exists"), IFileManager::Get().MakeDirectory(*Root, true))
            || !Test.TestTrue(TEXT("Original normalized asset source reaches disk"), FFileHelper::SaveStringToFile(Source, *(Root / (Name + TEXT(".as")))))) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true};
        Request.SourceRoots.Add(Root); Request.ScriptPackageName = TEXT("/Script/ASLiteralCoverage_") + Id;
        Runtime.Start(Request);
        if (!Runtime.IsReady()) Test.AddInfo(TEXT("LiteralCoverageStartupFailure: ") + Runtime.GetDiagnostic());
        return Test.TestTrue(TEXT("Original asset disk Runtime reaches Ready"), Runtime.IsReady())
            && Test.TestNotNull(TEXT("Original asset has a borrowed engine context"), Context())
            && Test.TestNotNull(TEXT("Original asset module is published"), Module());
    }
    asIScriptModule* Module() const
    {
        const auto Desc = Context() ? Context()->GetModuleByModuleName(ModuleName) : nullptr;
        return Desc.IsValid() ? Desc->ScriptModule : nullptr;
    }
    void Stop()
    {
        Runtime.Stop();
        Test.TestEqual(TEXT("Asset Runtime releases every owned SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
    }
    ~FRuntimeAssetFixture() { Stop(); }
};

bool ExpectGlobalInt(FAutomationTestBase& Test, FAngelscriptEngine& Engine,
    asIScriptModule& Module, const TCHAR* FunctionDecl, const TCHAR* CaseLabel, int32 Expected)
{
    // The retained helper also scans module functions. The declaration-string
    // parser is dormant; require the original global, no-argument int signature.
    const FString Declaration(FunctionDecl);
    if (!Test.TestTrue(TEXT("Original asset probe has an int no-argument declaration"), Declaration.StartsWith(TEXT("int ")) && Declaration.EndsWith(TEXT("()")))) return false;
    const FString Name = Declaration.Mid(4, Declaration.Len() - 6);
    asIScriptFunction* Function = nullptr;
    for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
    {
        asIScriptFunction* Candidate = Module.GetFunctionByIndex(Index);
        if (!Candidate || Name != UTF8_TO_TCHAR(Candidate->GetName()) || Candidate->GetParamCount() != 0
            || Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType() != nullptr) continue;
        const char* Namespace = Candidate->GetNamespace();
        if (Namespace && *Namespace) continue;
        if (Function) { Test.AddError(TEXT("Ambiguous original asset return-value probe")); return false; }
        Function = Candidate;
    }
    if (!Test.TestNotNull(CaseLabel, Function)) return false;
    asIScriptContext* Context = Engine.GetScriptEngine()->CreateContext();
    if (!Test.TestNotNull(TEXT("Original global return check has an execution context"), Context)) return false;
    ON_SCOPE_EXIT { Context->Release(); };
    if (!Test.TestTrue(TEXT("Original asset function prepares"), Context->Prepare(Function) >= 0)) return false;
    if (!Test.TestEqual(TEXT("Original asset function actually executes"), Context->Execute(), int32(asEXECUTION_FINISHED))) return false;
    const int32 Actual = int32(Context->GetReturnDWord());
    const bool Good = Test.TestEqual(CaseLabel, Actual, Expected);
    if (Good) Test.AddInfo(FString::Printf(TEXT("LiteralCoverageReturn Decl=%s Actual=%d Expected=%d"), FunctionDecl, Actual, Expected));
    return Good;
}

void VerifyOwnershipAndStop(FRuntimeAssetFixture& Fixture, const TCHAR* CaseName, const TCHAR* AssetName, const TCHAR* ClassName)
{
    FAutomationTestBase& Test = Fixture.Test;
    auto* Owner = Fixture.Context(); if (!Test.TestNotNull(TEXT("Asset owner exists before Stop"), Owner)) return;
    TStrongObjectPtr<UObject> Asset(FindObject<UObject>(Owner->AssetsPackage, AssetName));
    if (!Test.TestNotNull(TEXT("Original asset is canonical before Stop"), Asset.Get())) return;
    bool Good = Test.TestEqual(TEXT("Original asset uses its Runtime class"), Asset->GetClass(), Fixture.Runtime.FindScriptClass(ClassName));
    Good &= Test.TestEqual(TEXT("Original asset has its owning canonical outer"), Asset->GetOuter(), static_cast<UObject*>(Owner->AssetsPackage));
    Good &= Test.TestTrue(TEXT("Active original asset is rooted"), Asset->IsRooted());
    Good &= Test.TestFalse(TEXT("Asset coverage keeps legacy Runtime dormant"), FAngelscriptEngine::IsInitialized());
    Fixture.Stop();
    Good &= Test.TestFalse(TEXT("Stopped original asset loses its root"), Asset->IsRooted());
    Good &= Test.TestNull(TEXT("Stopped asset SDK is released"), Fixture.Runtime.GetScriptEngine());
    Good &= Test.TestEqual(TEXT("Original asset uses one owned SDK"), Fixture.Runtime.GetNativeEngineCreateCount(), uint32(1));
    Good &= Test.TestEqual(TEXT("Original asset releases one owned SDK"), Fixture.Runtime.GetNativeEngineReleaseCount(), uint32(1));
    if (Good) Test.AddInfo(FString::Printf(TEXT("LiteralCoverage Case=%s CanonicalOwner=1 RootReleased=1 SDKReleased=1 LegacyDormant=1"), CaseName));
}

struct FBindFixture_RuntimeLiteralAssetCoverageTests_LiteralAssetCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void AssetDeclarationBasics()
	{

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UBasicAssetCarrier : UObject
			{
				UPROPERTY()
				int Value = 0;

				UPROPERTY()
				FString Name;
			}

			asset MyBasicAsset of UBasicAssetCarrier
			{
				Value = 42;
				Name = "TestAsset";
			}

			int GetAssetValue()
			{
				UBasicAssetCarrier Asset = GetMyBasicAsset();
				return Asset != null ? Asset.Value : -1;
			}

			int CheckAssetName()
			{
				UBasicAssetCarrier Asset = GetMyBasicAsset();
				return (Asset != null && Asset.Name == "TestAsset") ? 1 : 0;
			}
			)AS"));

		FRuntimeAssetFixture Fixture(*TestRunner);
		if (!Fixture.Load(TEXT("ASCoverageLiteralAsset_Basics"), ScriptSource)) return;
		{
		FAngelscriptEngine& Engine = *Fixture.Context();
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule& ScriptModule = *Fixture.Module();
		ExpectGlobalInt(*TestRunner, Engine, ScriptModule, TEXT("int GetAssetValue()"),
			TEXT("asset declaration should initialize Value property"), 42);
		ExpectGlobalInt(*TestRunner, Engine, ScriptModule, TEXT("int CheckAssetName()"),
			TEXT("asset declaration should initialize Name property"), 1);
		}
		VerifyOwnershipAndStop(Fixture, TEXT("AssetDeclarationBasics"), TEXT("MyBasicAsset"), TEXT("UBasicAssetCarrier"));
	}

	void AssetSingletonBehavior()
	{

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class USingletonAssetCarrier : UObject
			{
				UPROPERTY()
				int AccessCount = 0;
			}

			asset MySingletonAsset of USingletonAssetCarrier
			{
				AccessCount = 1;
			}

			int TestSingletonIdentity()
			{
				USingletonAssetCarrier First = GetMySingletonAsset();
				USingletonAssetCarrier Second = GetMySingletonAsset();

				// Should be the same object pointer
				if (First != Second)
					return 0;

				// Should have same access count (not re-initialized)
				if (First.AccessCount != 1)
					return 0;

				// Modify and verify both references see the change
				First.AccessCount = 99;
				return Second.AccessCount == 99 ? 1 : 0;
			}
			)AS"));

		FRuntimeAssetFixture Fixture(*TestRunner);
		if (!Fixture.Load(TEXT("ASCoverageLiteralAsset_Singleton"), ScriptSource)) return;
		{
		FAngelscriptEngine& Engine = *Fixture.Context();
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule& ScriptModule = *Fixture.Module();
		ExpectGlobalInt(*TestRunner, Engine, ScriptModule, TEXT("int TestSingletonIdentity()"),
			TEXT("asset getter should return the same instance every time"), 1);
		}
		VerifyOwnershipAndStop(Fixture, TEXT("AssetSingletonBehavior"), TEXT("MySingletonAsset"), TEXT("USingletonAssetCarrier"));
	}

	void AssetCompileTimeMaterialization()
	{

		static const FName AssetName(TEXT("MyMaterializedAsset"));

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UMaterializedAssetCarrier : UObject
			{
				UPROPERTY()
				bool bInitialized = false;
			}

			asset MyMaterializedAsset of UMaterializedAssetCarrier
			{
				bInitialized = true;
			}
		)AS"));

		FRuntimeAssetFixture Fixture(*TestRunner);
		if (!Fixture.Load(TEXT("ASCoverageLiteralAsset_Materialization"), ScriptSource)) return;
		{
		FAngelscriptEngine& Engine = *Fixture.Context();
		FAngelscriptEngineScope Scope(Engine);

		// Asset should exist in the assets package immediately after compile
		UObject* Asset = FindObject<UObject>(Engine.AssetsPackage, *AssetName.ToString());
		ASSERT_THAT(IsNotNull(Asset, TEXT("asset should be materialized in AssetsPackage after compile")));
		if (!Asset) return;

		// Check that initialization block was executed
		FBoolProperty* InitProp = FindFProperty<FBoolProperty>(Asset->GetClass(), TEXT("bInitialized"));
		ASSERT_THAT(IsNotNull(InitProp, TEXT("asset class should have bInitialized property")));
		if (!InitProp) return;

		bool bInitValue = InitProp->GetPropertyValue_InContainer(Asset);
		ASSERT_THAT(IsTrue(bInitValue, TEXT("asset initialization block should have executed at compile time")));
		}
		VerifyOwnershipAndStop(Fixture, TEXT("AssetCompileTimeMaterialization"), TEXT("MyMaterializedAsset"), TEXT("UMaterializedAssetCarrier"));
	}

	void AssetEmptyDeclaration()
	{

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UEmptyAssetCarrier : UObject
			{
				UPROPERTY()
				int DefaultValue = 123;
			}

			asset MyEmptyAsset of UEmptyAssetCarrier
			{
			}

			int GetEmptyAssetDefaultValue()
			{
				UEmptyAssetCarrier Asset = GetMyEmptyAsset();
				return Asset != null ? Asset.DefaultValue : -1;
			}
			)AS"));

		FRuntimeAssetFixture Fixture(*TestRunner);
		if (!Fixture.Load(TEXT("ASCoverageLiteralAsset_Empty"), ScriptSource)) return;
		{
		FAngelscriptEngine& Engine = *Fixture.Context();
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule& ScriptModule = *Fixture.Module();
		ExpectGlobalInt(*TestRunner, Engine, ScriptModule, TEXT("int GetEmptyAssetDefaultValue()"),
			TEXT("empty asset declaration should still use class default values"), 123);
		}
		VerifyOwnershipAndStop(Fixture, TEXT("AssetEmptyDeclaration"), TEXT("MyEmptyAsset"), TEXT("UEmptyAssetCarrier"));
	}

	void AssetComplexInitialization()
	{

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UComplexAssetCarrier : UObject
			{
				UPROPERTY()
				int Sum = 0;

				UPROPERTY()
				bool Condition = false;

				UPROPERTY()
				FVector Position;
			}

			asset MyComplexAsset of UComplexAssetCarrier
			{
				Sum = 10 + 20 + 30;
				Condition = (Sum > 50);
				Position = FVector(1.0, 2.0, 3.0);
			}

			int TestComplexInitialization()
			{
				UComplexAssetCarrier Asset = GetMyComplexAsset();
				if (Asset == null)
					return 0;

				if (Asset.Sum != 60)
					return 0;

				if (!Asset.Condition)
					return 0;

				if (!Asset.Position.Equals(FVector(1.0, 2.0, 3.0), 0.001))
					return 0;

				return 1;
			}
			)AS"));

		FRuntimeAssetFixture Fixture(*TestRunner);
		if (!Fixture.Load(TEXT("ASCoverageLiteralAsset_Complex"), ScriptSource)) return;
		{
		FAngelscriptEngine& Engine = *Fixture.Context();
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule& ScriptModule = *Fixture.Module();
		ExpectGlobalInt(*TestRunner, Engine, ScriptModule, TEXT("int TestComplexInitialization()"),
			TEXT("asset initialization should support complex expressions"), 1);
		}
		VerifyOwnershipAndStop(Fixture, TEXT("AssetComplexInitialization"), TEXT("MyComplexAsset"), TEXT("UComplexAssetCarrier"));
	}

	void AssetNullSafety()
	{

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UNullSafeAssetCarrier : UObject
			{
				UPROPERTY()
				int Value = 777;
			}

			asset MyNullSafeAsset of UNullSafeAssetCarrier
			{
			}

			int TestAssetNullCheck()
			{
				UNullSafeAssetCarrier Asset = GetMyNullSafeAsset();

				// Asset should never be null after successful compilation
				if (Asset == null)
					return 0;

				// Should be able to access properties
				if (Asset.Value != 777)
					return 0;

				return 1;
			}
			)AS"));

		FRuntimeAssetFixture Fixture(*TestRunner);
		if (!Fixture.Load(TEXT("ASCoverageLiteralAsset_NullSafety"), ScriptSource)) return;
		{
		FAngelscriptEngine& Engine = *Fixture.Context();
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule& ScriptModule = *Fixture.Module();
		ExpectGlobalInt(*TestRunner, Engine, ScriptModule, TEXT("int TestAssetNullCheck()"),
			TEXT("asset getter should never return null for successfully compiled asset"), 1);
		}
		VerifyOwnershipAndStop(Fixture, TEXT("AssetNullSafety"), TEXT("MyNullSafeAsset"), TEXT("UNullSafeAssetCarrier"));
	}

	void AssetIncrementalInitialization()
	{

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UIncrementalAssetCarrier : UObject
			{
				UPROPERTY()
				int Counter = 0;
			}

			asset MyIncrementalAsset of UIncrementalAssetCarrier
			{
				Counter += 10;
				Counter += 20;
				Counter += 30;
			}

			int GetIncrementalCounter()
			{
				UIncrementalAssetCarrier Asset = GetMyIncrementalAsset();
				return Asset != null ? Asset.Counter : -1;
			}
			)AS"));

		FRuntimeAssetFixture Fixture(*TestRunner);
		if (!Fixture.Load(TEXT("ASCoverageLiteralAsset_Incremental"), ScriptSource)) return;
		{
		FAngelscriptEngine& Engine = *Fixture.Context();
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule& ScriptModule = *Fixture.Module();
		ExpectGlobalInt(*TestRunner, Engine, ScriptModule, TEXT("int GetIncrementalCounter()"),
			TEXT("asset initialization should support incremental operations"), 60);
		}
		VerifyOwnershipAndStop(Fixture, TEXT("AssetIncrementalInitialization"), TEXT("MyIncrementalAsset"), TEXT("UIncrementalAssetCarrier"));
	}

};

TEST_CASE("AngelscriptBind.Bindings.LiteralAssetCoverage.AssetDeclarationBasics", "[Bindings][LiteralAssetCoverage]")
{
	FBindFixture_RuntimeLiteralAssetCoverageTests_LiteralAssetCoverage_0 FixtureInstance;
	FixtureInstance.AssetDeclarationBasics();
}
TEST_CASE("AngelscriptBind.Bindings.LiteralAssetCoverage.AssetSingletonBehavior", "[Bindings][LiteralAssetCoverage]")
{
	FBindFixture_RuntimeLiteralAssetCoverageTests_LiteralAssetCoverage_0 FixtureInstance;
	FixtureInstance.AssetSingletonBehavior();
}
TEST_CASE("AngelscriptBind.Bindings.LiteralAssetCoverage.AssetCompileTimeMaterialization", "[Bindings][LiteralAssetCoverage]")
{
	FBindFixture_RuntimeLiteralAssetCoverageTests_LiteralAssetCoverage_0 FixtureInstance;
	FixtureInstance.AssetCompileTimeMaterialization();
}
TEST_CASE("AngelscriptBind.Bindings.LiteralAssetCoverage.AssetEmptyDeclaration", "[Bindings][LiteralAssetCoverage]")
{
	FBindFixture_RuntimeLiteralAssetCoverageTests_LiteralAssetCoverage_0 FixtureInstance;
	FixtureInstance.AssetEmptyDeclaration();
}
TEST_CASE("AngelscriptBind.Bindings.LiteralAssetCoverage.AssetComplexInitialization", "[Bindings][LiteralAssetCoverage]")
{
	FBindFixture_RuntimeLiteralAssetCoverageTests_LiteralAssetCoverage_0 FixtureInstance;
	FixtureInstance.AssetComplexInitialization();
}
TEST_CASE("AngelscriptBind.Bindings.LiteralAssetCoverage.AssetNullSafety", "[Bindings][LiteralAssetCoverage]")
{
	FBindFixture_RuntimeLiteralAssetCoverageTests_LiteralAssetCoverage_0 FixtureInstance;
	FixtureInstance.AssetNullSafety();
}
TEST_CASE("AngelscriptBind.Bindings.LiteralAssetCoverage.AssetIncrementalInitialization", "[Bindings][LiteralAssetCoverage]")
{
	FBindFixture_RuntimeLiteralAssetCoverageTests_LiteralAssetCoverage_0 FixtureInstance;
	FixtureInstance.AssetIncrementalInitialization();
}

}
#endif
