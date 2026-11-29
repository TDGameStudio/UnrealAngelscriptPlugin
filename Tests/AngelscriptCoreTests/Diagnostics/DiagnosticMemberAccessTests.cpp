#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "as_definitions.h"
#include "as_objecttype.h"

namespace
{
    using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

    void ExpectDetail(FSessionRun& Run, const TCHAR* Access, const TCHAR* Name)
    {
        CHECK(Run.ResolveDeclarations());
        CHECK_FALSE(Run.Session->AnalyzeBodies(1));
        CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("inaccessible-member")));
        const auto Result = Run.Diagnostics.CaptureResult();
        const asSDiagnosticGroup* Found = nullptr;
        int32 FoundIndex = INDEX_NONE;
        for (int32 Index = 0; Index < Result->GetGroups().Num(); ++Index)
            if (Result->GetGroups()[Index].Primary.DiagnosticID == uint32(asEDiagnosticCatalogID::InaccessibleMember))
            { Found = &Result->GetGroups()[Index]; FoundIndex = Index; }
        REQUIRE((Found) != nullptr);
        if (!Found) return;
        REQUIRE((Found->Notes.Num()) == (1));
        if (Found->Notes.Num() != 1) return;
        const auto& Note = Found->Notes[0];
        // This stable catalog ID is observable before its producer is added.
        CHECK((Note.DiagnosticID) == (6003u));
        CHECK(Note.Severity == asEDiagnosticSeverity::Note);
        REQUIRE((Note.Arguments.Num()) == (2));
        if (Note.Arguments.Num() != 2) return;
        CHECK((Note.Arguments[0].TextValue) == (FString(Access)));
        CHECK((Note.Arguments[1].TextValue) == (FString(Name)));
        TConstArrayView<uint8> Bytes;
        CHECK(Result->GetSources().TryGetBytes(Note.PrimaryRange, Bytes));
        CHECK((FString(AngelscriptNativeEngineTest::MakeUtf8FromBytes(Bytes))) == (FString(Name)));
        const FString Expected = FString::Printf(TEXT("Illegal access to %s property '%s'"), Access, Name);
        const FString Rendered = asCDiagnosticRenderer().Format(*Result, FoundIndex);
        {
        	INFO(TCHAR_TO_UTF8(*Rendered));
        	CHECK(Rendered.Contains(Expected));
        }
    }
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsMemberAccess.PrivatePropertyHasAStableCauseAndNamedDetail", "[Diagnostics][DiagnosticsMemberAccess]")
{
        FSessionRun Run({{TEXT("Private.as"), TEXT("class Vault { private int SecretValue; } int Read(Vault Obj) { return Obj.SecretValue; }")}});
        ExpectDetail(Run, TEXT("private"), TEXT("SecretValue"));
    }

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsMemberAccess.ProtectedPropertyHasAStableCauseAndNamedDetail", "[Diagnostics][DiagnosticsMemberAccess]")
{
        FSessionRun Run({{TEXT("Protected.as"), TEXT("class Vault { protected int ProtectedValue; } int Read(Vault Obj) { return Obj.ProtectedValue; }")}});
        ExpectDetail(Run, TEXT("protected"), TEXT("ProtectedValue"));
    }

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsMemberAccess.InheritedPrivatePropertyIdentifiesItsAccessBoundary", "[Diagnostics][DiagnosticsMemberAccess]")
{
        FSessionRun Run({{TEXT("Inherited.as"), TEXT("class Base { private int BaseSecret; } class Child : Base { int Read() { return BaseSecret; } }")}});
        ExpectDetail(Run, TEXT("inherited private"), TEXT("BaseSecret"));
    }

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsMemberAccess.FrozenBasePropertyKeepsItsCurrentSourceAnchor", "[Diagnostics][DiagnosticsMemberAccess]")
{
        auto Context = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
        auto Host = asCDefinitions::Create();
        CHECK(Host->SetIdentityContext(Context) == asEDefinitionResult::Succeeded);
        asSNominalTypeDescriptor Descriptor;
        Descriptor.StableScope = TEXT("member-access-diagnostic-host");
        Descriptor.Name = TEXT("FrozenBase"); Descriptor.Kind = asETypeDeclKind::Class;
        asSStableKey Key;
        asCObjectType* Type = nullptr;
        asCObjectProperty* Property = nullptr;
        CHECK(Context->GetIdentityRegistry().InternNominalType(Descriptor, Key) == asETypeIdentityStatus::Succeeded);
        CHECK(Host->CreateObjectType(Key, "FrozenBase", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Type) == asEDefinitionResult::Succeeded);
        CHECK(Host->AddProperty(*Type, "FrozenSecret", Host->Primitive(ttInt), Property, true) == asEDefinitionResult::Succeeded);
        CHECK(Host->FinalizeLayouts() == asEDefinitionResult::Succeeded);
        CHECK(Host->Freeze() == asEDefinitionResult::Succeeded);
        FSessionRun Run({{TEXT("FrozenUse.as"), TEXT("class Child : FrozenBase { int Read() { return FrozenSecret; } }")}}, {}, Context);
        CHECK(Run.Session->AddExternalDefinitions(Host.Get()));
        ExpectDetail(Run, TEXT("inherited private"), TEXT("FrozenSecret"));
    }
