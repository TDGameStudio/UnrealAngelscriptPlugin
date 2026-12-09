#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "frontend/AST/as_type_context.h"
#include "as_property.h"

#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeClassValueHostTests_ClassValueHostControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void OwnedGlobalStorageSurvivesBothInjectedEngines()
    {
        TWeakPtr<int32, ESPMode::ThreadSafe> Weak;
        asCDefinitionGraphLease Host;
        asSStableKey Key;
        void* Address = nullptr;
        {
            asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
            auto Definitions = asCDefinitions::Create(Options);
            auto Types = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Definitions->SetIdentityContext(Types)));
            FAngelscriptBindState State;
            FAngelscriptBinds Binds(*Definitions, State);
            {
                auto Cell = MakeShared<int32, ESPMode::ThreadSafe>(73);
                Weak = Cell; Address = &Cell.Get();
                Binds.BindOwnedHostGlobalVariable("const int32 OwnedMarker", Address, Cell);
            }
            ASSERT_THAT(IsTrue(Weak.IsValid()));
            ASSERT_THAT(AreEqual(1, Definitions->GetGlobals().Num()));
            auto* Global = Definitions->GetGlobals()[0]; Key = Global->GetStableKey();
            ASSERT_THAT(IsTrue(Global->GetRegisteredAddress() == Address));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Definitions->FinalizeLayouts()));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Definitions->Freeze()));
            Host = asCDefinitions::AdoptGraph(MoveTemp(Definitions));
        }
        FNativeEngineOwner A, B;
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, A.Ptr->InjectDefinitions(*Host)));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, B.Ptr->InjectDefinitions(*Host)));
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, A.Ptr->BindGlobalStorage(Key, Address)));
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, B.Ptr->BindGlobalStorage(Key, Address)));
        Host = asCDefinitionGraphLease{};
        ASSERT_THAT(IsTrue(Weak.IsValid()));
        ASSERT_THAT(AreEqual(73, *static_cast<const int32*>(A.Ptr->FindBoundGlobalStorage(Key))));
        A.Ptr->ShutDownAndRelease(); A.Ptr = nullptr;
        ASSERT_THAT(IsTrue(Weak.IsValid()));
        ASSERT_THAT(AreEqual(73, *static_cast<const int32*>(B.Ptr->FindBoundGlobalStorage(Key))));
        B.Ptr->ShutDownAndRelease(); B.Ptr = nullptr;
        ASSERT_THAT(IsFalse(Weak.IsValid()));
    }

    void ClassAndSubclassStringsPreserveNamesAndNull()
    {
        using namespace AngelscriptPreprocessorTestUtils;
        FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("ClassStringValues"), TEXT("ClassStringValues.as"), TEXT(R"AS(
            int Probe()
            {
                UClass Type = AActor::StaticClass();
                TSubclassOf<AActor> Value = ACameraActor::StaticClass();
                UClass Empty;
                TSubclassOf<AActor> EmptyValue;
                FString A = "Type:" + Type;
                FString B = "Subclass:" + Value;
                FString C = "Null:" + Empty;
                FString D = "NullSubclass:" + EmptyValue;
                return A.Contains("Actor") && B.Contains("CameraActor")
                    && C.Contains("nullptr") && D.Contains("nullptr") ? 1 : 0;
            }
        )AS"), Observation);
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        auto* Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule("ClassStringValues");
        ASSERT_THAT(IsNotNull(Module)); if (!Module) return;
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(*TestRunner, *Module, TEXT("int Probe()"));
        ASSERT_THAT(IsTrue(Invoke.IsValid()));
        ASSERT_THAT(AreEqual(1, Invoke.CallAndReturn<int32>(0)));
    }
    void SharedStaticCellsRetainPreciseClassUse()
    {
        using namespace AngelscriptPreprocessorTestUtils;
        FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("SharedStaticClassUse"), TEXT("SharedStaticClassUse.as"), TEXT(R"AS(
            int Probe()
            {
                TSubclassOf<AActor> Named = AActor;
                TSubclassOf<AActor> Direct = __StaticType_AActor;
                UTexture2D First = NewObject(GetTransientPackage(), UTexture2D, FName("SharedStaticFirst"));
                UTexture2D Second = NewObject(GetTransientPackage(), __StaticType_UTexture2D, FName("SharedStaticSecond"));
                return Named.Get() == AActor::StaticClass() && Direct.Get() == Named.Get()
                    && First != nullptr && Second != nullptr ? 1 : 0;
            }
        )AS"), Observation);
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        auto* SDK = static_cast<asCScriptEngine*>(Runtime.CompiledOwner->GetScriptEngine());
        auto* Template = SDK->FindType("", "TSubclassOf");
        ASSERT_THAT(IsNotNull(Template)); if (!Template) return;
        TSet<const asCTypeInfo*> CellTypes; int32 CellCount = 0;
        for (const auto* Global : Template->GetDefinitions()->GetGlobals())
        {
            if (!Global->name.StartsWith("__StaticType_")) continue;
            ++CellCount; CellTypes.Add(Global->type.GetTypeInfo());
        }
        ASSERT_THAT(IsTrue(CellCount > 0));
        ASSERT_THAT(AreEqual(1, CellTypes.Num()));
        auto* Module = SDK->GetModule("SharedStaticClassUse");
        ASSERT_THAT(IsNotNull(Module)); if (!Module) return;
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(*TestRunner, *Module, TEXT("int Probe()"));
        ASSERT_THAT(IsTrue(Invoke.IsValid()));
        ASSERT_THAT(AreEqual(1, Invoke.CallAndReturn<int32>(0)));
    }

};

TEST_CASE("AngelscriptBind.Bindings.ClassValueHostControls.OwnedGlobalStorageSurvivesBothInjectedEngines", "[Bindings][ClassValueHostControls]")
{
	FBindFixture_RuntimeClassValueHostTests_ClassValueHostControls_0 FixtureInstance;
	FixtureInstance.OwnedGlobalStorageSurvivesBothInjectedEngines();
}
TEST_CASE("AngelscriptBind.Bindings.ClassValueHostControls.ClassAndSubclassStringsPreserveNamesAndNull", "[Bindings][ClassValueHostControls]")
{
	FBindFixture_RuntimeClassValueHostTests_ClassValueHostControls_0 FixtureInstance;
	FixtureInstance.ClassAndSubclassStringsPreserveNamesAndNull();
}
TEST_CASE("AngelscriptBind.Bindings.ClassValueHostControls.SharedStaticCellsRetainPreciseClassUse", "[Bindings][ClassValueHostControls]")
{
	FBindFixture_RuntimeClassValueHostTests_ClassValueHostControls_0 FixtureInstance;
	FixtureInstance.SharedStaticCellsRetainPreciseClassUse();
}

#endif
