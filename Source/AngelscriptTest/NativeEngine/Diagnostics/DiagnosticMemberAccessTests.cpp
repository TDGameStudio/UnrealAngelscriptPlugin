#include "CQTest.h"
#include "NativeEngine/NativeEngineTestSupport.h"
#include "as_definitions.h"
#include "as_objecttype.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

TEST_CLASS_WITH_FLAGS(DiagnosticsMemberAccess, "Angelscript.UnitTest.NativeEngine.Diagnostics",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

    void ExpectDetail(FSessionRun& Run, const TCHAR* Access, const TCHAR* Name)
    {
        ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));
        ASSERT_THAT(IsFalse(Run.Session->AnalyzeBodies(1)));
        ASSERT_THAT(IsTrue(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("inaccessible-member"))));
        const auto Result = Run.Diagnostics.CaptureResult();
        const asSDiagnosticGroup* Found = nullptr;
        int32 FoundIndex = INDEX_NONE;
        for (int32 Index = 0; Index < Result->GetGroups().Num(); ++Index)
            if (Result->GetGroups()[Index].Primary.DiagnosticID == uint32(asEDiagnosticCatalogID::InaccessibleMember))
            { Found = &Result->GetGroups()[Index]; FoundIndex = Index; }
        ASSERT_THAT(IsNotNull(Found));
        if (!Found) return;
        ASSERT_THAT(AreEqual(1, Found->Notes.Num()));
        if (Found->Notes.Num() != 1) return;
        const auto& Note = Found->Notes[0];
        // This stable catalog ID is observable before its producer is added.
        ASSERT_THAT(AreEqual(6003u, Note.DiagnosticID));
        ASSERT_THAT(IsTrue(Note.Severity == asEDiagnosticSeverity::Note));
        ASSERT_THAT(AreEqual(2, Note.Arguments.Num()));
        if (Note.Arguments.Num() != 2) return;
        ASSERT_THAT(AreEqual(FString(Access), Note.Arguments[0].TextValue));
        ASSERT_THAT(AreEqual(FString(Name), Note.Arguments[1].TextValue));
        TConstArrayView<uint8> Bytes;
        ASSERT_THAT(IsTrue(Result->GetSources().TryGetBytes(Note.PrimaryRange, Bytes)));
        ASSERT_THAT(AreEqual(FString(Name), FString(AngelscriptNativeEngineTest::MakeUtf8FromBytes(Bytes))));
        const FString Expected = FString::Printf(TEXT("Illegal access to %s property '%s'"), Access, Name);
        const FString Rendered = asCDiagnosticRenderer().Format(*Result, FoundIndex);
        ASSERT_THAT(IsTrue(Rendered.Contains(Expected), *Rendered));
    }

    TEST_METHOD(PrivatePropertyHasAStableCauseAndNamedDetail)
    {
        FSessionRun Run({{TEXT("Private.as"), TEXT("class Vault { private int SecretValue; } int Read(Vault Obj) { return Obj.SecretValue; }")}});
        ExpectDetail(Run, TEXT("private"), TEXT("SecretValue"));
    }

    TEST_METHOD(ProtectedPropertyHasAStableCauseAndNamedDetail)
    {
        FSessionRun Run({{TEXT("Protected.as"), TEXT("class Vault { protected int ProtectedValue; } int Read(Vault Obj) { return Obj.ProtectedValue; }")}});
        ExpectDetail(Run, TEXT("protected"), TEXT("ProtectedValue"));
    }

    TEST_METHOD(InheritedPrivatePropertyIdentifiesItsAccessBoundary)
    {
        FSessionRun Run({{TEXT("Inherited.as"), TEXT("class Base { private int BaseSecret; } class Child : Base { int Read() { return BaseSecret; } }")}});
        ExpectDetail(Run, TEXT("inherited private"), TEXT("BaseSecret"));
    }

    TEST_METHOD(FrozenBasePropertyKeepsItsCurrentSourceAnchor)
    {
        auto Context = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
        auto Host = asCDefinitions::Create();
        ASSERT_THAT(IsTrue(Host->SetIdentityContext(Context) == asEDefinitionResult::Succeeded));
        asSNominalTypeDescriptor Descriptor;
        Descriptor.StableScope = TEXT("member-access-diagnostic-host");
        Descriptor.Name = TEXT("FrozenBase"); Descriptor.Kind = asETypeDeclKind::Class;
        asSStableKey Key;
        asCObjectType* Type = nullptr;
        asCObjectProperty* Property = nullptr;
        ASSERT_THAT(IsTrue(Context->GetIdentityRegistry().InternNominalType(Descriptor, Key) == asETypeIdentityStatus::Succeeded));
        ASSERT_THAT(IsTrue(Host->CreateObjectType(Key, "FrozenBase", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Type) == asEDefinitionResult::Succeeded));
        ASSERT_THAT(IsTrue(Host->AddProperty(*Type, "FrozenSecret", Host->Primitive(ttInt), Property, true) == asEDefinitionResult::Succeeded));
        ASSERT_THAT(IsTrue(Host->FinalizeLayouts() == asEDefinitionResult::Succeeded));
        ASSERT_THAT(IsTrue(Host->Freeze() == asEDefinitionResult::Succeeded));
        FSessionRun Run({{TEXT("FrozenUse.as"), TEXT("class Child : FrozenBase { int Read() { return FrozenSecret; } }")}}, {}, Context);
        ASSERT_THAT(IsTrue(Run.Session->AddExternalDefinitions(Host.Get())));
        ExpectDetail(Run, TEXT("inherited private"), TEXT("FrozenSecret"));
    }
};

#endif
