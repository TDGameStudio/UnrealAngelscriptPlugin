#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectIterator.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptLiteralAssetReloadFile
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


    struct FRuntimeLiteralAssetFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/literal-asset-reload") / Id);
        FAngelscriptRuntime Runtime;
        asIScriptEngine* SDK = nullptr;
        FString SourceFile;
        UClass* ActiveClass = nullptr;
        TArray<TStrongObjectPtr<UObject>> Pins;
        FOnAngelscriptLiteralAssetReload InactiveReload;
        bool bStopped = false;
        explicit FRuntimeLiteralAssetFixture(FAutomationTestBase& InTest) : Test(InTest) {}
        FAngelscriptEngine* Context() const { return FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); }
        UPackage* AssetsPackage() const { auto* C = Context(); return C ? C->AssetsPackage : nullptr; }
        FOnAngelscriptLiteralAssetReload& GetOnLiteralAssetReload() { auto* C = Context(); return C ? C->GetOnLiteralAssetReload() : InactiveReload; }
        bool Write(FName Module, const FString& Filename, const FString& Source)
        {
            if (FPaths::GetBaseFilename(Filename) != Module.ToString()) return false;
            SourceFile = FPaths::ConvertRelativePathToFull(Root / Filename); FPaths::NormalizeFilename(SourceFile);
            return FPaths::IsUnderDirectory(SourceFile, Root) && IFileManager::Get().MakeDirectory(*Root, true) && FFileHelper::SaveStringToFile(Source, *SourceFile);
        }
        bool SameOwner()
        {
            return Test.TestTrue(TEXT("Literal asset reload keeps one ready Runtime SDK"), Runtime.IsReady() && SDK && Runtime.GetScriptEngine() == SDK)
                && Test.TestEqual(TEXT("Literal SDK creates"), Runtime.GetNativeEngineCreateCount(), uint32(1))
                && Test.TestEqual(TEXT("Literal SDK remains live"), Runtime.GetNativeEngineReleaseCount(), uint32(0))
                && Test.TestFalse(TEXT("Legacy Runtime remains dormant"), FAngelscriptEngine::IsInitialized());
        }
        void RetainOldObjects()
        {
            if (ActiveClass) { Pins.Emplace(ActiveClass); if (UObject* CDO = ActiveClass->GetDefaultObject(false)) Pins.Emplace(CDO); }
            if (UPackage* Package = AssetsPackage())
                if (UObject* Asset = FindObject<UObject>(Package, TEXT("ReloadExampleAsset"))) Pins.Emplace(Asset);
        }
        void DiscardModule(const TCHAR*)
        {
            if (bStopped) return; bStopped = true; Pins.Reset(); Runtime.Stop();
            Test.TestEqual(TEXT("Literal owner releases every SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.AddInfo(FString::Printf(TEXT("LiteralAssetStopped Creates=%u Releases=%u"), Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
        ~FRuntimeLiteralAssetFixture() { DiscardModule(nullptr); }
    };
    static UClass* FindGeneratedClass(FRuntimeLiteralAssetFixture* Fixture, FName Name)
    { Fixture->ActiveClass = Fixture->Runtime.FindScriptClass(Name.ToString()); return Fixture->ActiveClass; }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeLiteralAssetFixture* Fixture, FName Module, const FString& Filename, const FString& Source)
    {
        if (!Fixture || !Fixture->Write(Module, Filename, Source)) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Fixture->Root);
        Request.ScriptPackageName = TEXT("/Script/ASLiteralAsset_") + Fixture->Id;
        Fixture->Runtime.Start(Request); Fixture->SDK = Fixture->Runtime.GetScriptEngine();
        if (!Fixture->Runtime.IsReady()) { Fixture->Test.AddInfo(TEXT("LiteralAssetStartupFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        if (!Fixture->SameOwner()) return false;
        Fixture->Test.AddInfo(FString::Printf(TEXT("LiteralAssetInitial SourceFile=%s PackageReady=%d Sources=1 Modules=1 Creates=1"), *Fixture->SourceFile, Fixture->AssetsPackage() != nullptr)); return true;
    }
    static bool CompileModuleWithResult(FRuntimeLiteralAssetFixture* Fixture, ECompileType Type, FName Module, const FString& Filename,
        const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (!Fixture || Type != ECompileType::FullReload || !Fixture->Write(Module, Filename, Source)) return false;
        Fixture->RetainOldObjects();
        if (Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural) != EAngelscriptSourceReloadResult::Applied)
        { Fixture->Test.AddInfo(TEXT("LiteralAssetReloadFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        if (!Fixture->SameOwner()) return false;
        Result = ECompileResult::FullyHandled; Fixture->Test.AddInfo(TEXT("LiteralAssetApplied Structural=1 SameSDK=1")); return true;
    }
    template<typename PropertyType, typename ValueType>
    static bool ReadPropertyValue(FAutomationTestBase& Test, UObject* Object, FName Name, ValueType& Out)
    {
        if (!Test.TestNotNull(TEXT("Test object should be valid for reflected property reads"), Object)) return false;
        PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), Name);
        if (!Test.TestNotNull(*FString::Printf(TEXT("Test property '%s' should exist"), *Name.ToString()), Property)) return false;
        Out = Property->GetPropertyValue_InContainer(Object); return true;
    }
}
using namespace Helpers;
#define ASTEST_AS(SourceLiteral) Helpers::NormalizeInlineASSource(TEXT(SourceLiteral))
TEST_CLASS_WITH_FLAGS(LiteralAssetReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName LiteralAssetReloadModuleName = FName(TEXT("HotReloadLiteralAssetMod"));
	inline static const FString LiteralAssetReloadFilename = FString(TEXT("HotReloadLiteralAssetMod.as"));
	inline static const FName LiteralAssetClassName = FName(TEXT("ULiteralReloadAsset"));
	inline static const FName LiteralAssetObjectName = FName(TEXT("ReloadExampleAsset"));

	struct FLiteralAssetReloadObservation
	{
		int32 ReloadCount = 0;
		UObject* OldAsset = nullptr;
		UObject* NewAsset = nullptr;
		UClass* OldAssetClass = nullptr;
		UClass* NewAssetClass = nullptr;
		FString OldAssetName;
		UObject* OldAssetOuter = nullptr;
	};

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static UObject* FindLiteralAsset(FRuntimeLiteralAssetFixture& Engine)
	{
		UPackage* Package = Engine.AssetsPackage();
		return Package ? FindObject<UObject>(Package, *LiteralAssetObjectName.ToString()) : nullptr;
	}

public:
	TEST_METHOD(BroadcastsReloadedObjectReplacement)
	{
		FRuntimeLiteralAssetFixture Engine(*TestRunner);

		// The retained Legacy/HotReload/AngelscriptHotReloadLiteralAssetTests.cpp
		// expected two invalid-CDO errors. CDOs now finish before literal getters;
		// keep all original behavior assertions and require clean native creation.

		FLiteralAssetReloadObservation Observation;
		FDelegateHandle LiteralAssetReloadHandle;

		ON_SCOPE_EXIT
		{
			Engine.GetOnLiteralAssetReload().Remove(LiteralAssetReloadHandle);
			Engine.DiscardModule(*LiteralAssetReloadModuleName.ToString());
		};

		const FString LiteralAssetReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class ULiteralReloadAsset : UObject
			{
			}

			asset ReloadExampleAsset of ULiteralReloadAsset
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, LiteralAssetReloadModuleName, LiteralAssetReloadFilename, LiteralAssetReloadV1Source),
			TEXT("Initial literal-asset module compile should succeed")));

		UClass* OldAssetClass = FindGeneratedClass(&Engine, LiteralAssetClassName);
		ASSERT_THAT(IsNotNull(OldAssetClass, TEXT("Literal-asset class should exist before full reload")));

		UObject* AssetBeforeReload = FindLiteralAsset(Engine);
		ASSERT_THAT(IsNotNull(AssetBeforeReload, TEXT("Literal asset should be created in the assets package after the initial compile")));

		ASSERT_THAT(AreEqual(OldAssetClass, AssetBeforeReload->GetClass(), TEXT("Initial literal asset should use the initial generated class")));
		ASSERT_THAT(AreEqual(LiteralAssetObjectName, AssetBeforeReload->GetFName(), TEXT("Initial literal asset should keep the canonical asset name")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(OldAssetClass, TEXT("ExtraValue")), TEXT("Initial literal-asset class should not expose the future ExtraValue property")));

		LiteralAssetReloadHandle = Engine.GetOnLiteralAssetReload().AddLambda(
			[&Observation](UObject* OldObject, UObject* NewObject)
			{
				++Observation.ReloadCount;
				Observation.OldAsset = OldObject;
				Observation.NewAsset = NewObject;
				Observation.OldAssetClass = OldObject != nullptr ? OldObject->GetClass() : nullptr;
				Observation.NewAssetClass = NewObject != nullptr ? NewObject->GetClass() : nullptr;
				Observation.OldAssetName = OldObject != nullptr ? OldObject->GetName() : FString();
				Observation.OldAssetOuter = OldObject != nullptr ? OldObject->GetOuter() : nullptr;
			});

		const FString LiteralAssetReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class ULiteralReloadAsset : UObject
			{
				UPROPERTY()
				int ExtraValue = 2;
			}

			asset ReloadExampleAsset of ULiteralReloadAsset
			{
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, LiteralAssetReloadModuleName, LiteralAssetReloadFilename, LiteralAssetReloadV2Source, ReloadResult),
			TEXT("Literal-asset full reload compile should succeed")));

		ASSERT_THAT(IsTrue(
			IsHandledReloadResult(ReloadResult),
			TEXT("Literal-asset structural reload should stay on a handled full-reload path")));

		UClass* NewAssetClass = FindGeneratedClass(&Engine, LiteralAssetClassName);
		ASSERT_THAT(IsNotNull(NewAssetClass, TEXT("Literal-asset class should still be queryable after full reload")));

		UObject* AssetAfterReload = FindLiteralAsset(Engine);
		ASSERT_THAT(IsNotNull(AssetAfterReload, TEXT("Canonical literal asset should still be queryable after full reload")));

		FIntProperty* ExtraValueProperty = FindFProperty<FIntProperty>(NewAssetClass, TEXT("ExtraValue"));
		ASSERT_THAT(IsNotNull(ExtraValueProperty, TEXT("Reloaded literal-asset class should expose the new ExtraValue property")));

		ASSERT_THAT(AreNotEqual(OldAssetClass, NewAssetClass, TEXT("Full reload should replace the generated asset class object")));
		ASSERT_THAT(IsTrue(OldAssetClass->HasAnyClassFlags(CLASS_NewerVersionExists), TEXT("Old literal-asset class should be marked as having a newer version")));
		ASSERT_THAT(IsFalse(NewAssetClass->HasAnyClassFlags(CLASS_NewerVersionExists), TEXT("Reloaded literal-asset class should remain the live canonical class")));
		ASSERT_THAT(AreEqual(1, Observation.ReloadCount, TEXT("Literal-asset full reload should broadcast exactly once")));
		ASSERT_THAT(AreEqual(AssetBeforeReload, Observation.OldAsset, TEXT("Literal-asset reload callback should expose the old asset object")));
		ASSERT_THAT(AreEqual(AssetAfterReload, Observation.NewAsset, TEXT("Literal-asset reload callback should expose the new canonical asset object")));
		ASSERT_THAT(AreNotEqual(Observation.OldAsset, Observation.NewAsset, TEXT("Literal-asset reload callback should expose distinct old/new asset objects")));
		ASSERT_THAT(AreEqual(OldAssetClass, Observation.OldAssetClass, TEXT("Literal-asset reload callback should capture the old asset class before replacement")));
		ASSERT_THAT(AreEqual(NewAssetClass, Observation.NewAssetClass, TEXT("Literal-asset reload callback should capture the new asset class before replacement")));
		ASSERT_THAT(AreEqual(NewAssetClass, AssetAfterReload->GetClass(), TEXT("New canonical asset should use the reloaded generated class")));
		ASSERT_THAT(IsTrue(!Observation.OldAssetName.IsEmpty() && Observation.OldAssetName != LiteralAssetObjectName.ToString(), TEXT("Old literal asset should lose the canonical asset name after replacement")));
		ASSERT_THAT(IsTrue(Observation.OldAssetName.StartsWith(TEXT("REPLACED_ASSET_ReloadExampleAsset_")), TEXT("Old literal asset should be renamed to the REPLACED_ASSET_* pattern")));
		ASSERT_THAT(IsTrue(Observation.OldAssetOuter != nullptr && Observation.OldAssetOuter != Engine.AssetsPackage(), TEXT("Old literal asset should move out of the canonical assets package")));
		ASSERT_THAT(AreEqual(LiteralAssetObjectName, AssetAfterReload->GetFName(), TEXT("Reloaded literal asset should keep the canonical asset name")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(OldAssetClass, TEXT("ExtraValue")), TEXT("Old generated asset class should keep its pre-reload reflected layout")));

		int32 NewAssetExtraValue = 0;
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty>(*TestRunner, AssetAfterReload, TEXT("ExtraValue"), NewAssetExtraValue)));
		ASSERT_THAT(AreEqual(2, NewAssetExtraValue, TEXT("Reloaded literal asset should expose the new ExtraValue default")));
		TestRunner->AddInfo(FString::Printf(TEXT("LiteralAssetReplaced Events=%d DistinctObject=%d NewClass=%d OldNameReplaced=%d OldOuterMoved=%d CanonicalName=%d ExtraValue=%d"), Observation.ReloadCount, AssetBeforeReload != AssetAfterReload, AssetAfterReload->GetClass() == NewAssetClass, Observation.OldAssetName.StartsWith(TEXT("REPLACED_ASSET_ReloadExampleAsset_")), Observation.OldAssetOuter != Engine.AssetsPackage(), AssetAfterReload->GetFName() == LiteralAssetObjectName, NewAssetExtraValue));
		TStrongObjectPtr<UObject> RetainedOldAsset(AssetBeforeReload), RetainedNewAsset(AssetAfterReload);
		Engine.GetOnLiteralAssetReload().Remove(LiteralAssetReloadHandle);
		LiteralAssetReloadHandle.Reset();
		Engine.DiscardModule(nullptr);
		ASSERT_THAT(IsFalse(RetainedOldAsset->IsRooted()));
		ASSERT_THAT(IsFalse(RetainedNewAsset->IsRooted()));
		ASSERT_THAT(IsFalse(RetainedOldAsset->HasAnyFlags(RF_Standalone)));
		ASSERT_THAT(IsFalse(RetainedNewAsset->HasAnyFlags(RF_Standalone)));
		TestRunner->AddInfo(TEXT("LiteralAssetRootsReleased Old=1 New=1"));
	}
};

TEST_CLASS_WITH_FLAGS(LiteralAssetOwnership, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(IdenticalAssetsStayWithTheirRuntimeOwner)
    {
        const FString Source = TEXT(
            "class ULiteralOwnerAsset { UPROPERTY() int Value = 7; UFUNCTION() int ReadValue() { return Value; } }\n"
            "asset ReloadExampleAsset of ULiteralOwnerAsset\n{}\n");
        FRuntimeLiteralAssetFixture A(*TestRunner), B(*TestRunner);
        ASSERT_THAT(IsTrue(CompileAnnotatedModuleFromMemory(&A, TEXT("Owner"), TEXT("Owner.as"), Source)));
        ASSERT_THAT(IsTrue(CompileAnnotatedModuleFromMemory(&B, TEXT("Owner"), TEXT("Owner.as"), Source)));
        TStrongObjectPtr<UPackage> PackageA(A.AssetsPackage()), PackageB(B.AssetsPackage());
        ASSERT_THAT(IsNotNull(PackageA.Get())); ASSERT_THAT(IsNotNull(PackageB.Get()));
        ASSERT_THAT(AreNotEqual(PackageA.Get(), PackageB.Get()));
        const FString NameA = PackageA->GetName();
        TStrongObjectPtr<UObject> AssetA(FindObject<UObject>(PackageA.Get(), TEXT("ReloadExampleAsset")));
        TStrongObjectPtr<UObject> AssetB(FindObject<UObject>(PackageB.Get(), TEXT("ReloadExampleAsset")));
        ASSERT_THAT(IsNotNull(AssetA.Get())); ASSERT_THAT(IsNotNull(AssetB.Get()));
        ASSERT_THAT(AreNotEqual(AssetA.Get(), AssetB.Get()));
        ASSERT_THAT(AreNotEqual(AssetA->GetClass(), AssetB->GetClass()));
        ASSERT_THAT(IsTrue(AssetA->IsRooted())); ASSERT_THAT(IsTrue(AssetB->IsRooted()));
        A.DiscardModule(nullptr);
        ASSERT_THAT(IsFalse(AssetA->IsRooted()));
        ASSERT_THAT(IsFalse(AssetA->HasAnyFlags(RF_Standalone)));
        ASSERT_THAT(IsFalse(PackageA->IsRooted()));
        ASSERT_THAT(IsNull(FindPackage(nullptr, *NameA)));
        ASSERT_THAT(IsTrue(PackageA->GetName().StartsWith(NameA + TEXT("_Retired_"))));
        ASSERT_THAT(IsTrue(B.SameOwner())); ASSERT_THAT(IsTrue(AssetB->IsRooted()));
        ASSERT_THAT(AreEqual(AssetB.Get(), FindObject<UObject>(PackageB.Get(), TEXT("ReloadExampleAsset"))));
        UFunction* Read = AssetB->FindFunction(TEXT("ReadValue")); ASSERT_THAT(IsNotNull(Read));
        struct FParameters { int32 ReturnValue = 0; } Parameters;
        AssetB->ProcessEvent(Read, &Parameters); ASSERT_THAT(AreEqual(7, Parameters.ReturnValue));
        B.DiscardModule(nullptr);
        ASSERT_THAT(IsFalse(AssetB->IsRooted())); ASSERT_THAT(IsFalse(PackageB->IsRooted()));
        TestRunner->AddInfo(TEXT("LiteralAssetOwnership DistinctPackages=1 DistinctClasses=1 StopIsolated=1 SurvivingCall=7 RootsReleased=1"));
    }

    TEST_METHOD(FailedPublicationReleasesMaterializedCandidateAssets)
    {
        FRuntimeLiteralAssetFixture Fixture(*TestRunner);
        Fixture.Runtime.FailTypePublicationForTesting(TEXT("literal owner failure after materialization"));
        const FString Source = TEXT(
            "class ULiteralRejectedAsset { UPROPERTY() int Value = 19; }\n"
            "asset ReloadExampleAsset of ULiteralRejectedAsset\n{}\n");
        ASSERT_THAT(IsFalse(CompileAnnotatedModuleFromMemory(&Fixture, TEXT("Rejected"), TEXT("Rejected.as"), Source)));
        ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Fixture.Runtime.GetState()));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("literal owner failure after materialization"))));
        ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineCreateCount()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineReleaseCount()));
        const FString Name = TEXT("/Script/ASLiteralAsset_") + Fixture.Id + TEXT("Assets");
        ASSERT_THAT(IsNull(FindPackage(nullptr, *Name)));
        int32 MaterializedAssets = 0;
        for (UObject* Object : TObjectRange<UObject>())
        {
            if (Object->GetFName() != FName(TEXT("ReloadExampleAsset"))
                || !Object->GetOutermost()->GetName().StartsWith(Name + TEXT("_Candidate_"))) continue;
            ++MaterializedAssets;
            ASSERT_THAT(IsFalse(Object->IsRooted()));
            ASSERT_THAT(IsFalse(Object->HasAnyFlags(RF_Standalone)));
            ASSERT_THAT(IsFalse(Object->GetOutermost()->IsRooted()));
            auto* Class = Cast<UASClass>(Object->GetClass()); ASSERT_THAT(IsNotNull(Class));
            ASSERT_THAT(IsNull(Class->OwnerScriptEngine)); ASSERT_THAT(IsNull(Class->ScriptTypePtr));
            int32 Value = 0;
            ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty>(*TestRunner, Object, TEXT("Value"), Value)));
            ASSERT_THAT(AreEqual(19, Value));
        }
        ASSERT_THAT(AreEqual(1, MaterializedAssets, TEXT("Failure must follow actual literal object construction")));
        TestRunner->AddInfo(TEXT("LiteralAssetRejected Materialized=1 PublicPackage=0 AssetRoot=0 PackageRoot=0 SDKReleases=1"));
    }
};

#undef ASTEST_AS
}
#endif
