#include "CQTest.h"
#include "NativeEngine/NativeEngineTestSupport.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace GeneratedDefaultsContextTests
{
    using FSessionRun=AngelscriptNativeEngineTest::FFrontendSessionRun;
    TEST_CLASS_WITH_FLAGS(GeneratedDefaultsContext,"Angelscript.UnitTest.NativeEngine.Sema",
        EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
    {
        TEST_METHOD(LoweredDefaultsRejectUnsafeCalls)
        {
            for(const TCHAR* Source:{
                TEXT("void Unsafe() unsafe_during_construction; class Item { void __InitDefaults() { Unsafe(); } }"),
                TEXT("void Unsafe() unsafe_during_construction; struct Item { void __InitDefaults() { Unsafe(); } }"),
                TEXT("void Unsafe() unsafe_during_construction; class Item { default Unsafe(); }"),
                TEXT("void Unsafe() unsafe_during_construction; class Item { Item() { Unsafe(); } }")})
            {
                FSessionRun Run({{TEXT("DefaultsConstruction.as"),Source}});ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));
                const bool Analyzed=Run.Session->AnalyzeBodies(1);TestRunner->AddInfo(Run.Session->SerializeStableBodyDiagnostics());
                ASSERT_THAT(IsFalse(Analyzed,Source));ASSERT_THAT(IsFalse(Run.Session->VerifyAST()));
            }
        }
        TEST_METHOD(RejectedCallsPublishSpecificContextDiagnostics)
        {
            for(const bool Unsafe:{false,true})
            {
                FSessionRun Run({{TEXT("ContextDiagnostic.as"),Unsafe
                    ?TEXT("void Restricted() unsafe_during_construction; class Item { Item() { Restricted(); } }")
                    :TEXT("void Restricted() defaults; void F() { Restricted(); }")}});
                ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));ASSERT_THAT(IsFalse(Run.Session->AnalyzeBodies(1)));
                const auto Result=Run.Diagnostics.CaptureResult();
                const auto Expected=Unsafe?AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnsafeCallDuringConstruction
                    :AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::DefaultsOnlyCallOutsideDefaults;
                bool Found=false;for(const auto& Group:Result->GetGroups())Found|=Group.Primary.DiagnosticID==static_cast<asUINT>(Expected);
                ASSERT_THAT(IsTrue(Found,TEXT("Rejected calls retain their actual semantic diagnostic ID")));
            }
        }
        TEST_METHOD(AllowedOverloadsRemainCallable)
        {
            for(const TCHAR* Source:{
                TEXT("void Pick(int Value) defaults; void Pick() {} void F() { Pick(); }"),
                TEXT("void Pick(int Value) unsafe_during_construction; void Pick() {} class Item { Item() { Pick(); } }")})
            {
                FSessionRun Run({{TEXT("AllowedOverload.as"),Source}});ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));
                ASSERT_THAT(IsTrue(Run.Session->AnalyzeBodies(1),Run.Session->SerializeStableBodyDiagnostics()));
                ASSERT_THAT(AreEqual(0,Run.Diagnostics.CaptureResult()->GetGroups().Num()));
                ASSERT_THAT(IsTrue(Run.Session->VerifyAST()));
            }
        }
        TEST_METHOD(OrdinaryAndEditorPermissionContextsRemainCallable)
        {
            for(const TCHAR* Source:{
                TEXT("void Unsafe() unsafe_during_construction; void F() { Unsafe(); }"),
                TEXT("void Unsafe() unsafe_during_construction; void __InitDefaults() { Unsafe(); }"),
                TEXT("void Unsafe() unsafe_during_construction; class Item { void Editor_Paint() { Unsafe(); } }"),
                TEXT("void Unsafe() unsafe_during_construction; class Item { void Build() defaults { Unsafe(); } }")})
            {
                FSessionRun Run({{TEXT("OrdinaryUnsafe.as"),Source}});ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));
                ASSERT_THAT(IsTrue(Run.Session->AnalyzeBodies(1),Run.Session->SerializeStableBodyDiagnostics()));
                const bool Verified=Run.Session->VerifyAST();ASSERT_THAT(IsTrue(Verified,Run.Session->GetVerificationError()));
            }
        }
        TEST_METHOD(DefaultsOnlyPermissionRemainsSeparateFromConstruction)
        {
            for(const TCHAR* Source:{
                TEXT("void Only() defaults; void F() { Only(); }"),
                TEXT("class Item { int Only() defaults { return 1; } Item() { Only(); } }")})
            {
                FSessionRun Run({{TEXT("DefaultsPermissionDenied.as"),Source}});ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));
                ASSERT_THAT(IsFalse(Run.Session->AnalyzeBodies(1)));TestRunner->AddInfo(Run.Session->SerializeStableBodyDiagnostics());
            }
            for(const TCHAR* Source:{
                TEXT("class Item { int Only() defaults { return 1; } void __InitDefaults() { Only(); } }"),
                TEXT("class Item { int Value; int Only() defaults { return 1; } default Value=Only(); }")})
            {
                FSessionRun Run({{TEXT("DefaultsPermissionAllowed.as"),Source}});ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));
                ASSERT_THAT(IsTrue(Run.Session->AnalyzeBodies(1),Run.Session->SerializeStableBodyDiagnostics()));
                const bool Verified=Run.Session->VerifyAST();ASSERT_THAT(IsTrue(Verified,Run.Session->GetVerificationError()));
            }
        }
    };
}
#endif
