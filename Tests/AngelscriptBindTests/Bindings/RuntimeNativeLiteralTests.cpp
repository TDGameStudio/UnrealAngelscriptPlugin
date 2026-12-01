#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Curves/CurveFloat.h"
#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"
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
    bool Load(const FString& Code, const FString& FileName = TEXT("NativeLiteral.as"))
    {
        if (!IFileManager::Get().MakeDirectory(*Root, true) || !FFileHelper::SaveStringToFile(Code, *(Root / FileName))) return false;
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

    bool AssertNoLiteralExpansion(FAutomationTestBase& Test, const FString& Source, const FString& FileName, const FString& AssetName)
    {
        FNativeLiteralFixture Owner(Test);
        if (!Test.TestTrue(TEXT("Boundary preprocessing has a real Runtime owner"), Owner.Bootstrap())) return false;
        FAngelscriptEngineScope Scope(*Owner.Context());
        FFixtureFile File(FileName, Source);
        const auto Session = RunPreprocessSession(*Owner.Context(), File);
        bool Good = Test.TestTrue(TEXT("Unsupported literal syntax survives preprocessing for compiler rejection"), Session.Result.bSuccess);
        Good &= Test.TestEqual(TEXT("Boundary preprocessing has one module"), Session.Result.Modules.Num(), 1);
        if (Session.Result.Modules.Num() != 1) return false;
        const auto& Module = Session.Result.Modules[0].Get();
        Good &= Test.TestTrue(TEXT("Unsupported asset declaration remains authored text"), Session.Result.JoinedCode(Module).Contains(TEXT("asset ") + AssetName + TEXT(" of")));
        Good &= Test.TestEqual(TEXT("Unsupported asset creates no post-init registration"), Module.PostInitFunctions.Num(), 0);
        Good &= Test.TestEqual(TEXT("Unsupported asset creates no literal metadata"), Module.LiteralAssetFunctions.Num(), 0);
        int32 GeneratedLiteralRanges = 0;
        for (const auto& Section : Module.Code)
            for (const auto& Range : Section.SourceProvenance)
                if (Range.GeneratedKind == EAngelscriptGeneratedSourceKind::LiteralAsset) ++GeneratedLiteralRanges;
        Good &= Test.TestEqual(TEXT("Unsupported asset creates no generated literal provenance"), GeneratedLiteralRanges, 0);
        return Good;
    }
}

struct FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void LiteralAsset_GenerateGetterAndPostInitRegistration()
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


    void NativeCurveAssetLoadsAndGetterReturnsCanonicalObject()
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
    void AbstractNativeClassRejectsAssetBeforeAllocation()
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
    void ScriptClassNameValueUsesItsOwningRuntimeClass()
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
    void IdenticalTypeNameValuesStayWithTheirRuntimeOwner()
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
    void QualifiedTypeNameValueUsesTheDeclaredNamespace()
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
    void LocalValueNameKeepsPriorityOverNativeClassName()
    {
        FNativeLiteralFixture Fixture(*TestRunner);
        if (!TestRunner->TestTrue(TEXT("Class-name shadowing Runtime is ready"), Fixture.Load(TEXT("int Entry() { int UObject = 9; return UObject; }")))) return;
        int32 Value = 0; TestRunner->TestTrue(TEXT("Shadowed native type name executes as local"), Fixture.Execute("Entry", &Value, nullptr));
        TestRunner->TestEqual(TEXT("Local UObject name stays integer"), Value, 9);
        TestRunner->AddInfo(TEXT("NativeClassNameShadow LocalValue=9"));
    }
    void OnlyDeclarationScopesCreateLiteralMetadata()
    {
        using namespace PreprocessorTestHelpers;
        FNativeLiteralFixture Fixture(*TestRunner);
        if (!TestRunner->TestTrue(TEXT("Literal scope owner starts"), Fixture.Bootstrap())) return;
        FAngelscriptEngineScope Scope(*Fixture.Context());
        FFixtureFile File(TEXT("Tests/Preprocessor/LiteralAssets/DeclarationScopes.as"), TEXT(R"(
void Before()
{
    FString Braces = "} { namespace Fake {";
    /* } asset CommentAsset of UObject
       { */
    asset FunctionAsset of UObject
}
class UScopeOwner : UObject
{
    asset MemberAsset of UObject
    void Method()
    {
        asset MethodAsset of UObject
    }
}
asset GlobalAsset of UCurveFloat
{}
namespace LiteralScope
{
    void NestedBefore() { FString Braces = "}"; }
    namespace Nested
    {
        asset NamespaceAsset of UCurveFloat
        {}
    }
}
asset AfterNamespaceAsset of UCurveFloat
{}
)"));
        const auto Session = RunPreprocessSession(*Fixture.Context(), File);
        if (!TestRunner->TestTrue(TEXT("Scope boundary preprocessing succeeds"), Session.Result.bSuccess)
            || !TestRunner->TestEqual(TEXT("Scope boundary module count"), Session.Result.Modules.Num(), 1)) return;
        const auto& Module = Session.Result.Modules[0].Get();
        const FString Code = Session.Result.JoinedCode(Module);
        bool Good = TestRunner->TestEqual(TEXT("Only declaration scope assets register"), Module.LiteralAssetFunctions.Num(), 3);
        Good &= TestRunner->TestEqual(TEXT("Only declaration scope getters run post-init"), Module.PostInitFunctions.Num(), 3);
        for (const FString Name : {TEXT("FunctionAsset"), TEXT("MemberAsset"), TEXT("MethodAsset")})
        {
            Good &= TestRunner->TestTrue(TEXT("Local asset text remains for rejection"), Code.Contains(TEXT("asset ") + Name + TEXT(" of UObject")));
            Good &= TestRunner->TestFalse(TEXT("Local asset creates no backing global"), Code.Contains(TEXT("__Asset_") + Name));
        }
        Good &= TestRunner->TestFalse(TEXT("Comment asset creates no backing global"), Code.Contains(TEXT("__Asset_CommentAsset")));
        const TArray<FString> Names = {TEXT("GlobalAsset"), TEXT("NamespaceAsset"), TEXT("AfterNamespaceAsset")};
        if (Module.LiteralAssetFunctions.Num() == Names.Num() && Module.PostInitFunctions.Num() == Names.Num())
            for (int32 Index = 0; Index < Names.Num(); ++Index)
            {
                Good &= TestRunner->TestEqual(TEXT("Exact declaration scope literal identity"), Module.LiteralAssetFunctions[Index].AssetName, Names[Index]);
                Good &= TestRunner->TestEqual(TEXT("Exact declaration scope getter identity"), Module.PostInitFunctions[Index], TEXT("Get") + Names[Index]);
            }
        int32 LiteralRanges = 0;
        for (const auto& Section : Module.Code)
            for (const auto& Range : Section.SourceProvenance)
                if (Range.GeneratedKind == EAngelscriptGeneratedSourceKind::LiteralAsset)
                {
                    ++LiteralRanges;
                    Good &= TestRunner->TestTrue(TEXT("Declaration scope literal retains authored anchor"), Range.bHasGeneratedAuthoredAnchor);
                }
        Good &= TestRunner->TestEqual(TEXT("Only declaration scope literals have generated provenance"), LiteralRanges, 3);
        if (Good) TestRunner->AddInfo(TEXT("LiteralScopes Global=2 NestedNamespace=1 Function=0 Member=0 Method=0 GeneratedOrigins=3"));
    }

    void TopLevelAssetAfterFunctionKeepsRuntimeCreation()
    {
        FNativeLiteralFixture Fixture(*TestRunner);
        if (!TestRunner->TestTrue(TEXT("Top-level asset after a function reaches Ready"), Fixture.Load(TEXT(
            "FString Braces() { return \"}{\"; }\n"
            "/* { asset CommentAsset of UObject\n } */\n"
            "asset AfterFunction of UCurveFloat\n{}\n"
            "int Entry() { return Braces().Len(); }\n")))) return;
        int32 Value = 0;
        bool Good = TestRunner->TestTrue(TEXT("Function before literal remains executable"), Fixture.Execute("Entry", &Value, nullptr));
        Good &= TestRunner->TestEqual(TEXT("Quoted braces are ordinary text"), Value, 2);
        UObject* Returned = nullptr;
        Good &= TestRunner->TestTrue(TEXT("Asset getter after function executes"), Fixture.Execute("GetAfterFunction", nullptr, &Returned));
        TStrongObjectPtr<UObject> Asset(Returned);
        if (!TestRunner->TestNotNull(TEXT("Asset after function is materialized"), Asset.Get())) return;
        Good &= TestRunner->TestEqual(TEXT("After-function asset has concrete native class"), Asset->GetClass(), UCurveFloat::StaticClass());
        Good &= TestRunner->TestEqual(TEXT("After-function asset has canonical owner"), Asset->GetOuter(), static_cast<UObject*>(Fixture.Context()->AssetsPackage));
        Fixture.Stop();
        Good &= TestRunner->TestFalse(TEXT("After-function asset root released on Stop"), Asset->IsRooted());
        if (Good) TestRunner->AddInfo(TEXT("LiteralScopeRuntime AfterFunction=1 Entry=2 CanonicalAsset=1 RootReleased=1"));
    }

	void LiteralAsset_SkipStringAndCommentDecoys()
	{
		using namespace PreprocessorTestHelpers;

		FNativeLiteralFixture Fixture(*TestRunner);
        if (!TestRunner->TestTrue(TEXT("Decoy preprocessing owner starts"), Fixture.Bootstrap())) return;
        FAngelscriptEngine& Engine = *Fixture.Context();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		FFixtureFile File(TEXT("Tests/Preprocessor/LiteralAssets/SkipStringAndCommentDecoys.as"), TEXT(R"(
asset RealAsset of UObject

FString BuildAssetText()
{
    return "asset FakeAsset of UObject";
}

// asset CommentAsset of UObject
int Entry()
{
    return BuildAssetText().Len();
}
)"));

		auto Session = RunPreprocessSession(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertNoDiagnostics(*TestRunner, Session.Result);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Session.Result,
			TEXT("Tests.Preprocessor.LiteralAssets.SkipStringAndCommentDecoys"));
		if (Module != nullptr)
		{
			const FString Code = Session.Result.JoinedCode(*Module);

			// Real asset should expand
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("UObject __Asset_RealAsset;")), TEXT("Should generate real asset field")));
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("UObject GetRealAsset()")), TEXT("Should generate real asset getter")));

			// Fake/comment assets should NOT expand
			ASSERT_THAT(IsFalse(Code.Contains(TEXT("__Asset_FakeAsset")), TEXT("Should not generate fake asset field")));
			ASSERT_THAT(IsFalse(Code.Contains(TEXT("GetFakeAsset()")), TEXT("Should not generate fake asset getter")));
			ASSERT_THAT(IsFalse(Code.Contains(TEXT("__Asset_CommentAsset")), TEXT("Should not generate comment asset field")));
			ASSERT_THAT(IsFalse(Code.Contains(TEXT("GetCommentAsset()")), TEXT("Should not generate comment asset getter")));

			// String literal should be preserved
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("\"asset FakeAsset of UObject\"")), TEXT("Should preserve string literal text")));

			// Only one PostInitFunction
			ASSERT_THAT(AreEqual(1, Module->PostInitFunctions.Num(), TEXT("Should register one PostInitFunction")));
			if (Module->PostInitFunctions.Num() == 1)
			{
				ASSERT_THAT(AreEqual(FString(TEXT("GetRealAsset")), Module->PostInitFunctions[0], TEXT("PostInitFunction should be GetRealAsset")));
			}
		}

		}
	}

	void LiteralAsset_MissingTypeFails()
	{

        using namespace PreprocessorTestHelpers;
        const FString Source = TEXT("UCLASS()\nclass UMissingTypeAssetOwner : UObject\n{\n\tasset BrokenAsset of\n}\n");

        const bool NoExpansion = AssertNoLiteralExpansion(*TestRunner, Source, TEXT("ASLiteralAssetMissingType.as"), TEXT("BrokenAsset"));

        FNativeLiteralFixture Fixture(*TestRunner);
        const bool bCompiled = Fixture.Load(Source, TEXT("ASLiteralAssetMissingType.as"));
		ASSERT_THAT(IsFalse(bCompiled, TEXT("asset with missing type should fail")));

        bool Good = TestRunner->TestFalse(TEXT("Malformed literal is not published"), bCompiled);
        Good &= TestRunner->TestEqual(TEXT("Malformed literal runtime fails"), Fixture.Runtime.GetState(), EAngelscriptRuntimeState::Failed);
        Good &= TestRunner->TestTrue(TEXT("Literal compile failure identifies original source"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("ASLiteralAssetMissingType.as")));
        Good &= TestRunner->TestTrue(TEXT("Missing type rejects the authored asset syntax"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("asset-syntax-removed")));
        Good &= TestRunner->TestTrue(TEXT("Missing type diagnostic keeps the authored row and column"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("ASLiteralAssetMissingType:4:2:")));

        Good &= TestRunner->TestNull(TEXT("Failed literal SDK is released"), Fixture.Runtime.GetScriptEngine());
        Good &= TestRunner->TestEqual(TEXT("Failed literal has no published module"), Fixture.Runtime.GetPublishedModuleCount(), 0);
        Good &= TestRunner->TestNull(TEXT("Failed literal has no published package"), FindPackage(nullptr, *(TEXT("/Script/ASNativeLiteral_") + Fixture.Id)));
        TestRunner->AddInfo(TEXT("LiteralBoundaryDiagnostic ASLiteralAssetMissingType: ") + Fixture.Runtime.GetDiagnostic());
        if (Good && NoExpansion) TestRunner->AddInfo(TEXT("LiteralBoundary BrokenAsset CompileRejected=1 NoExpansion=1 NoPublication=1"));
	}

	void LiteralAsset_InsideFunctionBodyIgnored()
	{

        using namespace PreprocessorTestHelpers;
        const FString Source = TEXT("UCLASS()\nclass UFunctionBodyAssetOwner : UObject\n{\n\tUFUNCTION()\n\tvoid TryDeclareAsset()\n\t{\n\t\tasset LocalAsset of UObject\n\t}\n}\n");

        const bool NoExpansion = AssertNoLiteralExpansion(*TestRunner, Source, TEXT("ASLiteralAssetInsideFunction.as"), TEXT("LocalAsset"));

        FNativeLiteralFixture Fixture(*TestRunner);
        const bool bCompiled = Fixture.Load(Source, TEXT("ASLiteralAssetInsideFunction.as"));
		ASSERT_THAT(IsFalse(bCompiled, TEXT("asset inside function body should fail")));

        bool Good = TestRunner->TestFalse(TEXT("Malformed literal is not published"), bCompiled);
        Good &= TestRunner->TestEqual(TEXT("Malformed literal runtime fails"), Fixture.Runtime.GetState(), EAngelscriptRuntimeState::Failed);
        Good &= TestRunner->TestTrue(TEXT("Literal compile failure identifies original source"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("ASLiteralAssetInsideFunction.as")));
        Good &= TestRunner->TestTrue(TEXT("Function-local asset is rejected as authored syntax"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("unresolved-local-type:asset")));
        Good &= TestRunner->TestTrue(TEXT("Function-local diagnostic keeps the authored row and column"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("ASLiteralAssetInsideFunction:7:3:")));
        Good &= TestRunner->TestFalse(TEXT("Function-local diagnostic never refers to a generated initializer"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("__Init_LocalAsset")));

        Good &= TestRunner->TestNull(TEXT("Failed literal SDK is released"), Fixture.Runtime.GetScriptEngine());
        Good &= TestRunner->TestEqual(TEXT("Failed literal has no published module"), Fixture.Runtime.GetPublishedModuleCount(), 0);
        Good &= TestRunner->TestNull(TEXT("Failed literal has no published package"), FindPackage(nullptr, *(TEXT("/Script/ASNativeLiteral_") + Fixture.Id)));
        TestRunner->AddInfo(TEXT("LiteralBoundaryDiagnostic ASLiteralAssetInsideFunction: ") + Fixture.Runtime.GetDiagnostic());
        if (Good && NoExpansion) TestRunner->AddInfo(TEXT("LiteralBoundary LocalAsset CompileRejected=1 NoExpansion=1 NoPublication=1"));
	}

};

TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.LiteralAsset_GenerateGetterAndPostInitRegistration", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.LiteralAsset_GenerateGetterAndPostInitRegistration();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.NativeCurveAssetLoadsAndGetterReturnsCanonicalObject", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.NativeCurveAssetLoadsAndGetterReturnsCanonicalObject();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.AbstractNativeClassRejectsAssetBeforeAllocation", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.AbstractNativeClassRejectsAssetBeforeAllocation();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.ScriptClassNameValueUsesItsOwningRuntimeClass", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.ScriptClassNameValueUsesItsOwningRuntimeClass();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.IdenticalTypeNameValuesStayWithTheirRuntimeOwner", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.IdenticalTypeNameValuesStayWithTheirRuntimeOwner();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.QualifiedTypeNameValueUsesTheDeclaredNamespace", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.QualifiedTypeNameValueUsesTheDeclaredNamespace();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.LocalValueNameKeepsPriorityOverNativeClassName", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.LocalValueNameKeepsPriorityOverNativeClassName();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.OnlyDeclarationScopesCreateLiteralMetadata", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.OnlyDeclarationScopesCreateLiteralMetadata();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.TopLevelAssetAfterFunctionKeepsRuntimeCreation", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.TopLevelAssetAfterFunctionKeepsRuntimeCreation();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.LiteralAsset_SkipStringAndCommentDecoys", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.LiteralAsset_SkipStringAndCommentDecoys();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.LiteralAsset_MissingTypeFails", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.LiteralAsset_MissingTypeFails();
}
TEST_CASE("AngelscriptBind.Bindings.NativeLiterals.LiteralAsset_InsideFunctionBodyIgnored", "[Bindings][NativeLiterals]")
{
	FBindFixture_RuntimeNativeLiteralTests_NativeLiterals_0 FixtureInstance;
	FixtureInstance.LiteralAsset_InsideFunctionBodyIgnored();
}

}
#endif
