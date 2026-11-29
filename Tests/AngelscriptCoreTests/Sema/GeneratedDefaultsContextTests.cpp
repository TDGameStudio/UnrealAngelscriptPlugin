#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
namespace GeneratedDefaultsContextTests
{
    using FSessionRun=AngelscriptNativeEngineTest::FFrontendSessionRun;
    TEST_CASE("AngelscriptCore.Sema.GeneratedDefaultsContext.LoweredDefaultsRejectUnsafeCalls", "[Sema][GeneratedDefaultsContext]")
{
            for(const TCHAR* Source:{
                TEXT("void Unsafe() unsafe_during_construction; class Item { void __InitDefaults() { Unsafe(); } }"),
                TEXT("void Unsafe() unsafe_during_construction; struct Item { void __InitDefaults() { Unsafe(); } }"),
                TEXT("void Unsafe() unsafe_during_construction; class Item { default Unsafe(); }"),
                TEXT("void Unsafe() unsafe_during_construction; class Item { Item() { Unsafe(); } }")})
            {
                FSessionRun Run({{TEXT("DefaultsConstruction.as"),Source}});CHECK(Run.ResolveDeclarations());
                const bool Analyzed=Run.Session->AnalyzeBodies(1);INFO(TCHAR_TO_UTF8(*FString(Run.Session->SerializeStableBodyDiagnostics())));
                {
                	INFO(TCHAR_TO_UTF8(*FString(Source)));
                	CHECK_FALSE(Analyzed);
                }CHECK_FALSE(Run.Session->VerifyAST());
            }
        }

    TEST_CASE("AngelscriptCore.Sema.GeneratedDefaultsContext.RejectedCallsPublishSpecificContextDiagnostics", "[Sema][GeneratedDefaultsContext]")
{
            for(const bool Unsafe:{false,true})
            {
                FSessionRun Run({{TEXT("ContextDiagnostic.as"),Unsafe
                    ?TEXT("void Restricted() unsafe_during_construction; class Item { Item() { Restricted(); } }")
                    :TEXT("void Restricted() defaults; void F() { Restricted(); }")}});
                CHECK(Run.ResolveDeclarations());CHECK_FALSE(Run.Session->AnalyzeBodies(1));
                const auto Result=Run.Diagnostics.CaptureResult();
                const auto Expected=Unsafe?AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnsafeCallDuringConstruction
                    :AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::DefaultsOnlyCallOutsideDefaults;
                bool Found=false;for(const auto& Group:Result->GetGroups())Found|=Group.Primary.DiagnosticID==static_cast<asUINT>(Expected);
                {
                	INFO(TCHAR_TO_UTF8(TEXT("Rejected calls retain their actual semantic diagnostic ID")));
                	CHECK(Found);
                }
            }
        }

    TEST_CASE("AngelscriptCore.Sema.GeneratedDefaultsContext.AllowedOverloadsRemainCallable", "[Sema][GeneratedDefaultsContext]")
{
            for(const TCHAR* Source:{
                TEXT("void Pick(int Value) defaults; void Pick() {} void F() { Pick(); }"),
                TEXT("void Pick(int Value) unsafe_during_construction; void Pick() {} class Item { Item() { Pick(); } }")})
            {
                FSessionRun Run({{TEXT("AllowedOverload.as"),Source}});CHECK(Run.ResolveDeclarations());
                {
                	INFO(TCHAR_TO_UTF8(*FString(Run.Session->SerializeStableBodyDiagnostics())));
                	CHECK(Run.Session->AnalyzeBodies(1));
                }
                REQUIRE((Run.Diagnostics.CaptureResult()->GetGroups().Num()) == (0));
                CHECK(Run.Session->VerifyAST());
            }
        }

    TEST_CASE("AngelscriptCore.Sema.GeneratedDefaultsContext.OrdinaryAndEditorPermissionContextsRemainCallable", "[Sema][GeneratedDefaultsContext]")
{
            for(const TCHAR* Source:{
                TEXT("void Unsafe() unsafe_during_construction; void F() { Unsafe(); }"),
                TEXT("void Unsafe() unsafe_during_construction; void __InitDefaults() { Unsafe(); }"),
                TEXT("void Unsafe() unsafe_during_construction; class Item { void Editor_Paint() { Unsafe(); } }"),
                TEXT("void Unsafe() unsafe_during_construction; class Item { void Build() defaults { Unsafe(); } }")})
            {
                FSessionRun Run({{TEXT("OrdinaryUnsafe.as"),Source}});CHECK(Run.ResolveDeclarations());
                {
                	INFO(TCHAR_TO_UTF8(*FString(Run.Session->SerializeStableBodyDiagnostics())));
                	CHECK(Run.Session->AnalyzeBodies(1));
                }
                const bool Verified=Run.Session->VerifyAST();{
                	INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
                	CHECK(Verified);
                }
            }
        }

    TEST_CASE("AngelscriptCore.Sema.GeneratedDefaultsContext.DefaultsOnlyPermissionRemainsSeparateFromConstruction", "[Sema][GeneratedDefaultsContext]")
{
            for(const TCHAR* Source:{
                TEXT("void Only() defaults; void F() { Only(); }"),
                TEXT("class Item { int Only() defaults { return 1; } Item() { Only(); } }")})
            {
                FSessionRun Run({{TEXT("DefaultsPermissionDenied.as"),Source}});CHECK(Run.ResolveDeclarations());
                CHECK_FALSE(Run.Session->AnalyzeBodies(1));INFO(TCHAR_TO_UTF8(*FString(Run.Session->SerializeStableBodyDiagnostics())));
            }
            for(const TCHAR* Source:{
                TEXT("class Item { int Only() defaults { return 1; } void __InitDefaults() { Only(); } }"),
                TEXT("class Item { int Value; int Only() defaults { return 1; } default Value=Only(); }")})
            {
                FSessionRun Run({{TEXT("DefaultsPermissionAllowed.as"),Source}});CHECK(Run.ResolveDeclarations());
                {
                	INFO(TCHAR_TO_UTF8(*FString(Run.Session->SerializeStableBodyDiagnostics())));
                	CHECK(Run.Session->AnalyzeBodies(1));
                }
                const bool Verified=Run.Session->VerifyAST();{
                	INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
                	CHECK(Verified);
                }
            }
        }

}
