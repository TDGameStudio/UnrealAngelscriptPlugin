#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Curves/CurveFloat.h"
#include "Preprocessor/AngelscriptPreprocessor.h"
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

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptNativeLiteralFile
{
struct FNativeLiteralFixture
{
    FAutomationTestBase& Test;
    const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/native-literal") / Id);
    FAngelscriptRuntime Runtime;
    explicit FNativeLiteralFixture(FAutomationTestBase& InTest) : Test(InTest) {}
    FAngelscriptEngine* Context() const { return FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); }
    bool Load(const FString& Code)
    {
        if (!IFileManager::Get().MakeDirectory(*Root, true) || !FFileHelper::SaveStringToFile(Code, *(Root / TEXT("NativeLiteral.as")))) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASNativeLiteral_") + Id;
        Runtime.Start(Request);
        if (!Runtime.IsReady()) Test.AddInfo(TEXT("NativeLiteralStartupFailure: ") + Runtime.GetDiagnostic());
        return Runtime.IsReady();
    }
    bool Bootstrap() { return Load(TEXT("class UNativeLiteralPreprocessOwner : UObject {}")); }
    asIScriptFunction* Function(const char* Name)
    {
        auto Desc = Context() ? Context()->GetModuleByModuleName(TEXT("NativeLiteral")) : nullptr;
        if (!Desc.IsValid() || !Desc->ScriptModule) return nullptr;
        for (asUINT Index = 0; Index < Desc->ScriptModule->GetFunctionCount(); ++Index)
        { auto* Candidate = Desc->ScriptModule->GetFunctionByIndex(Index); if (Candidate && FCStringAnsi::Strcmp(Candidate->GetName(), Name) == 0 && Candidate->GetParamCount() == 0) return Candidate; }
        return nullptr;
    }
    bool Execute(const char* Name, int32* IntResult, UObject** ObjectResult)
    {
        asIScriptFunction* Fn = Function(Name); if (!Fn || !Context()) return false;
        FAngelscriptEngineScope Scope(*Context());
        asIScriptContext* C = Runtime.GetScriptEngine()->CreateContext(); if (!C) return false;
        ON_SCOPE_EXIT { C->Release(); };
        if (C->Prepare(Fn) < 0 || C->Execute() != asEXECUTION_FINISHED) return false;
        if (IntResult) *IntResult = int32(C->GetReturnDWord());
        if (ObjectResult) *ObjectResult = static_cast<UObject*>(C->GetReturnObject());
        return true;
    }
    void Stop()
    {
        Runtime.Stop();
        Test.TestEqual(TEXT("Native literal SDK releases match creates"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
    }
    ~FNativeLiteralFixture() { Stop(); }
};

namespace PreprocessorTestHelpers
{
    struct FFixtureFile
    {
        FString RelativePath, AbsolutePath;
        FFixtureFile(const FString& Relative, const FString& Source) : RelativePath(Relative)
        {
            const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/native-literal-preprocess") / FGuid::NewGuid().ToString(EGuidFormats::Digits));
            AbsolutePath = FPaths::ConvertRelativePathToFull(Root / Relative); FPaths::NormalizeFilename(AbsolutePath);
            FString Text = Source;
            if (Text.StartsWith(TEXT("\r\n"))) Text.RightChopInline(2); else if (Text.StartsWith(TEXT("\n"))) Text.RightChopInline(1);
            check(FPaths::IsUnderDirectory(AbsolutePath, Root));
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(AbsolutePath), true); check(FFileHelper::SaveStringToFile(Text, *AbsolutePath));
        }
    };
    struct FResult
    {
        bool bSuccess = false;
        TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
        TArray<FAngelscriptEngine::FDiagnostic> AllDiagnostics;
        FAngelscriptModuleDesc* FindModule(const FString& Name) const
        { for (const auto& M : Modules) if (M->ModuleName == Name) return &M.Get(); return nullptr; }
        FString JoinedCode(const FAngelscriptModuleDesc& Module) const
        { FString Out; for (const auto& S : Module.Code) { if (!Out.IsEmpty()) Out += TEXT("\n"); Out += S.Code; } return Out; }
    };
    struct FSession { FResult Result; };
    FSession RunPreprocessSession(FAngelscriptEngine& Engine, const FFixtureFile& File)
    {
        Engine.ResetDiagnostics(); TGuardValue<bool> AutomaticImports(Engine.bUseAutomaticImportMethod, false);
        FAngelscriptPreprocessor P(FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext()); P.AddFile(File.RelativePath, File.AbsolutePath);
        FSession S; S.Result.bSuccess = P.Preprocess(); S.Result.Modules = P.GetModulesToCompile();
        if (const auto* Diagnostics = Engine.Diagnostics.Find(File.AbsolutePath)) S.Result.AllDiagnostics = Diagnostics->Diagnostics;
        return S;
    }
    bool AssertPreprocessSucceeded(FAutomationTestBase& Test, const FResult& R) { return Test.TestTrue(TEXT("Preprocessing should succeed"), R.bSuccess); }
    bool AssertNoDiagnostics(FAutomationTestBase& Test, const FResult& R) { return Test.TestEqual(TEXT("Should emit no diagnostics"), R.AllDiagnostics.Num(), 0); }
    bool AssertModuleCount(FAutomationTestBase& Test, const FResult& R, int32 Count) { return Test.TestEqual(TEXT("Module count should match expected"), R.Modules.Num(), Count); }
    FAngelscriptModuleDesc* AssertModuleExists(FAutomationTestBase& Test, const FResult& R, const FString& Name)
    { auto* M = R.FindModule(Name); Test.TestNotNull(*FString::Printf(TEXT("Module '%s' should exist"), *Name), M); return M; }
}

TEST_CLASS_WITH_FLAGS(NativeLiterals, "Angelscript.UnitTest.Runtime", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(LiteralAsset_GenerateGetterAndPostInitRegistration)
	{
		using namespace PreprocessorTestHelpers;

		FNativeLiteralFixture Fixture(*TestRunner);
        if (!TestRunner->TestTrue(TEXT("Preprocessor fixture starts a real Runtime"), Fixture.Bootstrap())) return;
        FAngelscriptEngine& Engine = *Fixture.Context();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		FFixtureFile File(TEXT("Tests/Preprocessor/LiteralAssets/GenerateGetterAndPostInitRegistration.as"), TEXT(R"(
asset PreviewAsset of UObject
{
}

int Entry()
{
    return 7;
}
)"));

		auto Session = RunPreprocessSession(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertModuleCount(*TestRunner, Session.Result, 1);
		AssertNoDiagnostics(*TestRunner, Session.Result);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Session.Result,
			TEXT("Tests.Preprocessor.LiteralAssets.GenerateGetterAndPostInitRegistration"));
		if (Module != nullptr)
		{
			const FString Code = Session.Result.JoinedCode(*Module);

			ASSERT_THAT(IsFalse(Code.Contains(TEXT("asset PreviewAsset of UObject")), TEXT("Should strip original asset declaration")));
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("int Entry()")), TEXT("Should keep Entry function")));
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("UObject __Asset_PreviewAsset;")), TEXT("Should generate backing field")));
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("UObject GetPreviewAsset()")), TEXT("Should generate explicit asset getter")));
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("__CreateLiteralAsset(UObject, \"PreviewAsset\")")), TEXT("Should generate __CreateLiteralAsset call")));
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("__PostLiteralAssetSetup(__Asset_PreviewAsset, \"PreviewAsset\");")), TEXT("Should generate __PostLiteralAssetSetup call")));
			ASSERT_THAT(AreEqual(1, Module->PostInitFunctions.Num(), TEXT("Should register one PostInitFunction")));
			if (Module->PostInitFunctions.Num() == 1)
			{
				ASSERT_THAT(AreEqual(FString(TEXT("GetPreviewAsset")), Module->PostInitFunctions[0], TEXT("PostInitFunction should be GetPreviewAsset")));
			}

			ASSERT_THAT(AreEqual(1, Module->LiteralAssetFunctions.Num(), TEXT("Should retain one authoritative literal-asset function pair")));
			if (Module->LiteralAssetFunctions.Num() == 1)
			{
				const FAngelscriptLiteralAssetFunctionDesc& LiteralAsset = Module->LiteralAssetFunctions[0];
				ASSERT_THAT(AreEqual(FString(TEXT("PreviewAsset")), LiteralAsset.AssetName, TEXT("Should retain the literal-asset source name")));
				ASSERT_THAT(AreEqual(FString(TEXT("UObject")), LiteralAsset.DeclaredTypeName, TEXT("Should retain the declared literal-asset type")));
				ASSERT_THAT(AreEqual(FString(TEXT("GetPreviewAsset")), LiteralAsset.GetterFunctionName, TEXT("Should retain the exact generated getter")));
				ASSERT_THAT(AreEqual(FString(TEXT("__Init_PreviewAsset")), LiteralAsset.InitializerFunctionName, TEXT("Should retain the exact generated initializer")));
				ASSERT_THAT(AreEqual(0, LiteralAsset.PostInitFunctionIndex, TEXT("Should retain the exact PostInitFunctions index")));
			}
		}

		}
	}


    TEST_METHOD(NativeCurveAssetLoadsAndGetterReturnsCanonicalObject)
    {
        FNativeLiteralFixture Fixture(*TestRunner);
        TestRunner->TestFalse(TEXT("Native curve fixture class is concrete"), UCurveFloat::StaticClass()->HasAnyClassFlags(CLASS_Abstract));
        if (!TestRunner->TestTrue(TEXT("Native curve asset disk Runtime is ready"), Fixture.Load(TEXT("asset PreviewAsset of UCurveFloat\n{}\nint Entry() { return 7; }")))) return;
        auto* Owner = Fixture.Context(); if (!TestRunner->TestNotNull(TEXT("Explicit native literal owner"), Owner)) return;
        TStrongObjectPtr<UObject> Asset(FindObject<UObject>(Owner->AssetsPackage, TEXT("PreviewAsset")));
        if (!TestRunner->TestNotNull(TEXT("Native literal is materialized"), Asset.Get())) return;
        TestRunner->TestEqual(TEXT("Native asset exact class"), Asset->GetClass(), UCurveFloat::StaticClass());
        TestRunner->TestEqual(TEXT("Native asset canonical outer"), Asset->GetOuter(), static_cast<UObject*>(Owner->AssetsPackage));
        int32 Value = 0; TestRunner->TestTrue(TEXT("Native literal module Entry executes"), Fixture.Execute("Entry", &Value, nullptr));
        TestRunner->TestEqual(TEXT("Native literal module return"), Value, 7);
        UObject* First = nullptr; UObject* Second = nullptr;
        TestRunner->TestTrue(TEXT("First native asset getter call"), Fixture.Execute("GetPreviewAsset", nullptr, &First));
        TestRunner->TestTrue(TEXT("Second native asset getter call"), Fixture.Execute("GetPreviewAsset", nullptr, &Second));
        TestRunner->TestEqual(TEXT("First getter canonical object"), First, Asset.Get());
        TestRunner->TestEqual(TEXT("Repeated getter reuses object"), Second, Asset.Get());
        TestRunner->TestFalse(TEXT("Native literals do not start legacy Runtime"), FAngelscriptEngine::IsInitialized());
        Fixture.Stop(); TestRunner->TestFalse(TEXT("Stopped native asset loses root"), Asset->IsRooted());
        TestRunner->AddInfo(TEXT("NativeLiteralRuntime Class=UCurveFloat Entry=7 SameCanonicalGetter=1 RootReleased=1"));
    }
    TEST_METHOD(AbstractNativeClassRejectsAssetBeforeAllocation)
    {
        FNativeLiteralFixture Fixture(*TestRunner);
        TestRunner->TestTrue(TEXT("UObject native fixture is abstract"), UObject::StaticClass()->HasAnyClassFlags(CLASS_Abstract));
        TestRunner->AddExpectedError(TEXT("Angelscript: Literal asset PreviewAsset cannot instantiate abstract class UObject."), EAutomationExpectedErrorFlags::Exact, 1);
        TestRunner->AddExpectedError(TEXT("^Angelscript: (?:.*NativeLiteral.*|\\s+.*GetPreviewAsset\\(.*|\\s*)$"), EAutomationExpectedErrorFlags::Contains, 0);
        const bool Ready = Fixture.Load(TEXT("asset PreviewAsset of UObject\n{}\n"));
        bool Good = TestRunner->TestFalse(TEXT("Abstract native asset is rejected"), Ready);
        Good &= TestRunner->TestEqual(TEXT("Abstract asset startup failure state"), Fixture.Runtime.GetState(), EAngelscriptRuntimeState::Failed);
        Good &= TestRunner->TestTrue(TEXT("Abstract rejection explains class restriction"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("abstract class UObject")));
        Good &= TestRunner->TestTrue(TEXT("Abstract rejection identifies literal"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("PreviewAsset")));
        Good &= TestRunner->TestNull(TEXT("Abstract rejected SDK released"), Fixture.Runtime.GetScriptEngine());
        Good &= TestRunner->TestEqual(TEXT("Abstract rejected owner releases one SDK"), Fixture.Runtime.GetNativeEngineReleaseCount(), uint32(1));
        const FString Package = TEXT("/Script/ASNativeLiteral_") + Fixture.Id;
        Good &= TestRunner->TestNull(TEXT("Abstract literal publishes no asset package"), FindPackage(nullptr, *(Package + TEXT("Assets"))));
        if (Good) TestRunner->AddInfo(TEXT("NativeLiteralAbstract Rejected=1 Reason=UObject Asset=PreviewAsset SDKReleased=1 PackagePublished=0"));
    }
    TEST_METHOD(ScriptClassNameValueUsesItsOwningRuntimeClass)
    {
        FNativeLiteralFixture Fixture(*TestRunner);
        if (!TestRunner->TestTrue(TEXT("Script class-name value Runtime is ready"), Fixture.Load(TEXT(
            "class UTypeNameProduct { UPROPERTY() int Value = 37; } "
            "class UTypeNameFactory { UFUNCTION() UObject Create() { return NewObject(nullptr, UTypeNameProduct); } }")))) return;
        UClass* FactoryClass = Fixture.Runtime.FindScriptClass(TEXT("UTypeNameFactory")); UClass* ProductClass = Fixture.Runtime.FindScriptClass(TEXT("UTypeNameProduct"));
        if (!TestRunner->TestNotNull(TEXT("Type-name factory class"), FactoryClass) || !TestRunner->TestNotNull(TEXT("Type-name product class"), ProductClass)) return;
        TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), FactoryClass));
        UFunction* Create = FactoryClass->FindFunctionByName(TEXT("Create")); if (!TestRunner->TestNotNull(TEXT("Type-name Create function"), Create)) return;
        struct FParameters { UObject* ReturnValue = nullptr; } Params; Factory->ProcessEvent(Create, &Params);
        if (!TestRunner->TestNotNull(TEXT("Class-name value creates object"), Params.ReturnValue)) return;
        TStrongObjectPtr<UObject> Product(Params.ReturnValue); TestRunner->TestEqual(TEXT("Type-name value selects owner class"), Product->GetClass(), ProductClass);
        auto* Value = FindFProperty<FIntProperty>(ProductClass, TEXT("Value")); if (!TestRunner->TestNotNull(TEXT("Product Value"), Value)) return;
        TestRunner->TestEqual(TEXT("Product native reflected default"), Value->GetPropertyValue_InContainer(Product.Get()), 37);
        TestRunner->AddInfo(TEXT("ScriptClassNameValue OwnerClass=1 ProductValue=37"));
    }
    TEST_METHOD(IdenticalTypeNameValuesStayWithTheirRuntimeOwner)
    {
        const FString Source = TEXT("class UTypeOwnerProduct { UPROPERTY() int Value = 37; } "
            "class UTypeOwnerFactory { UFUNCTION() UObject Create() { return NewObject(nullptr, UTypeOwnerProduct); } }");
        FNativeLiteralFixture A(*TestRunner), B(*TestRunner);
        if (!TestRunner->TestTrue(TEXT("First type-name owner ready"), A.Load(Source)) || !TestRunner->TestTrue(TEXT("Second type-name owner ready"), B.Load(Source))) return;
        UClass* ClassA = A.Runtime.FindScriptClass(TEXT("UTypeOwnerProduct")); UClass* ClassB = B.Runtime.FindScriptClass(TEXT("UTypeOwnerProduct"));
        if (!TestRunner->TestNotNull(TEXT("First owner class"), ClassA) || !TestRunner->TestNotNull(TEXT("Second owner class"), ClassB)) return;
        TestRunner->TestNotEqual(TEXT("Identical source has distinct owner classes"), ClassA, ClassB);
        auto Create = [&](FNativeLiteralFixture& F) -> UObject*
        {
            UClass* FactoryClass = F.Runtime.FindScriptClass(TEXT("UTypeOwnerFactory")); if (!FactoryClass) return nullptr;
            TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), FactoryClass));
            UFunction* Fn = FactoryClass->FindFunctionByName(TEXT("Create")); if (!Fn) return nullptr;
            struct FParameters { UObject* ReturnValue = nullptr; } Params; Factory->ProcessEvent(Fn, &Params); return Params.ReturnValue;
        };
        TStrongObjectPtr<UObject> ProductA(Create(A)), ProductB(Create(B));
        if (!TestRunner->TestNotNull(TEXT("First owner product"), ProductA.Get()) || !TestRunner->TestNotNull(TEXT("Second owner product"), ProductB.Get())) return;
        TestRunner->TestEqual(TEXT("First class-name value belongs to first owner"), ProductA->GetClass(), ClassA);
        TestRunner->TestEqual(TEXT("Second class-name value belongs to second owner"), ProductB->GetClass(), ClassB);
        A.Stop(); TStrongObjectPtr<UObject> SurvivingProduct(Create(B));
        if (!TestRunner->TestNotNull(TEXT("Surviving owner can still create by name"), SurvivingProduct.Get())) return;
        TestRunner->TestEqual(TEXT("Surviving class-name value remains isolated"), SurvivingProduct->GetClass(), ClassB);
        TestRunner->AddInfo(TEXT("TypeNameOwners DistinctClasses=1 CorrectProducts=1 SurvivingOwnerCreate=1"));
    }
    TEST_METHOD(QualifiedTypeNameValueUsesTheDeclaredNamespace)
    {
        FNativeLiteralFixture Fixture(*TestRunner);
        if (!TestRunner->TestTrue(TEXT("Qualified class value Runtime ready"), Fixture.Load(TEXT(
            "namespace NativeLiteralTypes { class UQualifiedTypeProduct { UPROPERTY() int Value = 73; } } "
            "class UQualifiedTypeFactory { UFUNCTION() UObject Create() { return NewObject(nullptr, NativeLiteralTypes::UQualifiedTypeProduct); } }")))) return;
        UClass* FactoryClass = Fixture.Runtime.FindScriptClass(TEXT("UQualifiedTypeFactory")); if (!TestRunner->TestNotNull(TEXT("Qualified factory class"), FactoryClass)) return;
        TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), FactoryClass));
        UFunction* Create = FactoryClass->FindFunctionByName(TEXT("Create")); if (!TestRunner->TestNotNull(TEXT("Qualified factory method"), Create)) return;
        struct FParameters { UObject* ReturnValue = nullptr; } Params; Factory->ProcessEvent(Create, &Params);
        TStrongObjectPtr<UObject> Product(Params.ReturnValue); if (!TestRunner->TestNotNull(TEXT("Qualified class-name value product"), Product.Get())) return;
        auto* Value = FindFProperty<FIntProperty>(Product->GetClass(), TEXT("Value")); if (!TestRunner->TestNotNull(TEXT("Qualified product value"), Value)) return;
        TestRunner->TestEqual(TEXT("Qualified product declared value"), Value->GetPropertyValue_InContainer(Product.Get()), 73);
        TestRunner->TestEqual(TEXT("Qualified product class belongs to current Runtime package"), Product->GetClass()->GetOutermost(), Fixture.Context()->GetPackageInstance());
        TestRunner->AddInfo(TEXT("QualifiedTypeName Namespace=NativeLiteralTypes ProductValue=73 OwnerPackage=1"));
    }
    TEST_METHOD(LocalValueNameKeepsPriorityOverNativeClassName)
    {
        FNativeLiteralFixture Fixture(*TestRunner);
        if (!TestRunner->TestTrue(TEXT("Class-name shadowing Runtime is ready"), Fixture.Load(TEXT("int Entry() { int UObject = 9; return UObject; }")))) return;
        int32 Value = 0; TestRunner->TestTrue(TEXT("Shadowed native type name executes as local"), Fixture.Execute("Entry", &Value, nullptr));
        TestRunner->TestEqual(TEXT("Local UObject name stays integer"), Value, 9);
        TestRunner->AddInfo(TEXT("NativeClassNameShadow LocalValue=9"));
    }
};
}
#endif
