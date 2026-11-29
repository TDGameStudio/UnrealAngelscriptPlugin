#include "RuntimePreprocessorTestUtils.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "as_definitions.h"
#include "as_property.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptGlobalOnlyReloadFile
{
using namespace AngelscriptPreprocessorTestUtils;

struct FReloadOwner
{
    FAutomationTestBase& Test;
    const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/global-only-reload") / Id);
    FAngelscriptRuntime Runtime;
    explicit FReloadOwner(FAutomationTestBase& InTest) : Test(InTest) {}
    bool WriteProvider(const FString& Code)
    {
        return Test.TestTrue(TEXT("Global-only source root exists"), IFileManager::Get().MakeDirectory(*Root, true))
            && Test.TestTrue(TEXT("Global-only Provider reaches disk"), FFileHelper::SaveStringToFile(Code, *(Root / TEXT("Provider.as"))));
    }
    bool Start()
    {
        if (!WriteProvider(TEXT("const int Multiplier = 3;\n"))) return false;
        const FString Consumer = TEXT(R"AS(
import Provider;
UCLASS()
class UGlobalOnlyReloadConsumer : UObject
{
    UPROPERTY() int Initial = Multiplier;
    UFUNCTION() int GetValue() { return Multiplier * 7; }
}
)AS");
        if (!Test.TestTrue(TEXT("Global-only Consumer reaches disk"), FFileHelper::SaveStringToFile(Consumer, *(Root / TEXT("Consumer.as"))))) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASGlobalOnlyReload_") + Id;
        TGuardValue<bool> Imports(GetMutableDefault<UAngelscriptSettings>()->bAutomaticImports, false);
        Runtime.Start(Request);
        if (!Runtime.IsReady()) Test.AddInfo(TEXT("GlobalOnlyReloadStartupDiagnostic ") + Runtime.GetDiagnostic());
        if (!Test.TestTrue(TEXT("Global-only initial program reaches Runtime Ready"), Runtime.IsReady())) return false;
        auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
        const auto Provider = Context ? Context->GetModuleByModuleName(TEXT("Provider")) : nullptr;
        if (!Test.TestTrue(TEXT("Global-only Provider has a real published module"), Provider.IsValid() && Provider->ScriptModule)) return false;
        Test.TestEqual(TEXT("Provider has no class owner to infer"), Provider->Classes.Num(), 0);
        Test.TestEqual(TEXT("Provider has no enum owner to infer"), Provider->Enums.Num(), 0);
        Test.TestEqual(TEXT("Provider has no function owner to infer"), Provider->GlobalFunctions.Num(), 0);
        return true;
    }
    UClass* Class() const { return Runtime.FindScriptClass(TEXT("UGlobalOnlyReloadConsumer")); }
    int32 Value(UObject* Object)
    {
        UFunction* Function = Object ? Object->FindFunction(TEXT("GetValue")) : nullptr;
        if (!Test.TestNotNull(TEXT("Global-only consumer method is reflected"), Function)) return MIN_int32;
        struct FParameters { int32 ReturnValue = MIN_int32; } Parameters;
        Object->ProcessEvent(Function, &Parameters);
        return Parameters.ReturnValue;
    }
    int32 Initial(UObject* Object)
    {
        FIntProperty* Property = Object ? FindFProperty<FIntProperty>(Object->GetClass(), TEXT("Initial")) : nullptr;
        return Test.TestNotNull(TEXT("Global-only consumer state property exists"), Property) ? Property->GetPropertyValue_InContainer(Object) : MIN_int32;
    }
    bool SetInitial(UObject* Object, int32 Value)
    {
        FIntProperty* Property = Object ? FindFProperty<FIntProperty>(Object->GetClass(), TEXT("Initial")) : nullptr;
        if (!Test.TestNotNull(TEXT("Override state property exists"), Property)) return false;
        Property->SetPropertyValue_InContainer(Object, Value);
        return Test.TestEqual(TEXT("Instance override is established before reload"), Property->GetPropertyValue_InContainer(Object), Value);
    }
    EAngelscriptSourceReloadResult Reload(const TCHAR* Label)
    {
        const auto Result = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
        Test.AddInfo(FString::Printf(TEXT("GlobalOnlyReloadResult Label=%s Result=%d Diagnostic=%s"), Label, int32(Result), *Runtime.GetDiagnostic()));
        return Result;
    }
    ~FReloadOwner() { Runtime.Stop(); Test.TestEqual(TEXT("Global-only reload balances SDK ownership"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount()); }
};

struct FBindFixture_RuntimeGlobalOnlyReloadTests_GlobalOnlyReload_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void GlobalOnlyModuleLeaseRetainsMetadataAfterRuntimeStop()
    {
        FReloadOwner Owner(*TestRunner);
        if (!Owner.Start()) return;
        auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Owner.Runtime.GetScriptEngine());
        auto Provider = Context ? Context->GetModuleByModuleName(TEXT("Provider")) : nullptr;
        if (!TestRunner->TestTrue(TEXT("Global-only descriptor retains exact definition lease"), Provider.IsValid() && Provider->RuntimeDefinitions.IsValid())) return;
        auto* Definitions = Provider->RuntimeDefinitions->Get();
        if (!TestRunner->TestNotNull(TEXT("Global-only definition owner is present"), Definitions)) return;
        Owner.Runtime.Stop();
        bool Good = TestRunner->TestNull(TEXT("Stopped Runtime releases SDK despite descriptor lease"), Owner.Runtime.GetScriptEngine());
        Good &= TestRunner->TestEqual(TEXT("Stopped Runtime releases its one SDK"), Owner.Runtime.GetNativeEngineReleaseCount(), uint32(1));
        Good &= TestRunner->TestEqual(TEXT("Leased global-only metadata remains readable"), Definitions->GetGlobals().Num(), 1);
        if (Definitions->GetGlobals().Num() == 1)
        {
            const auto* Global = Definitions->GetGlobals()[0];
            Good &= TestRunner->TestTrue(TEXT("Leased provider constant keeps its identity"), FCStringAnsi::Strcmp(Global->name.AddressOf(), "Multiplier") == 0);
            Good &= TestRunner->TestTrue(TEXT("Leased provider constant is immutable"), Global->isPureConstant && Global->type.IsReadOnly());
            Good &= TestRunner->TestEqual(TEXT("Leased provider constant keeps3 after SDK release"), Global->storage, asQWORD(3));
        }
        if (Good) TestRunner->AddInfo(TEXT("GlobalOnlyOwnerLease MetadataAfterStop=1 Constant3=1 SdkReleased1=1"));
    }

    void ProviderConstantChangeUpdatesExistingConsumer()
    {
        FReloadOwner Owner(*TestRunner);
        if (!Owner.Start()) return;
        UClass* Class = Owner.Class(); if (!TestRunner->TestNotNull(TEXT("Global-only consumer class is published"), Class)) return;
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        if (!TestRunner->TestNotNull(TEXT("Global-only consumer object exists"), Object.Get())) return;
        TestRunner->TestEqual(TEXT("Initial imported constant executes21"), Owner.Value(Object.Get()), 21);
        TestRunner->TestEqual(TEXT("Initial imported constant initializes state3"), Owner.Initial(Object.Get()), 3);
        TStrongObjectPtr<UObject> Untouched(NewObject<UObject>(GetTransientPackage(), Class));
        if (!TestRunner->TestNotNull(TEXT("Untouched default instance exists"), Untouched.Get()) || !Owner.SetInitial(Object.Get(), 77)) return;
        const auto* SDK = Owner.Runtime.GetScriptEngine();
        if (!Owner.WriteProvider(TEXT("const int Multiplier = 6;\n"))) return;
        const auto Result = Owner.Reload(TEXT("constant-change"));
        const bool Applied = Result == EAngelscriptSourceReloadResult::Applied;
        bool Good = TestRunner->TestTrue(TEXT("Global-only provider change applies compatible reload"), Applied);
        Good &= TestRunner->TestTrue(TEXT("Global-only reload keeps usable Runtime"), Owner.Runtime.IsReady());
        Good &= TestRunner->TestTrue(TEXT("Global-only reload preserves SDK owner"), Owner.Runtime.GetScriptEngine() == SDK);
        const int32 Actual = Owner.Value(Object.Get());
        Good &= TestRunner->TestEqual(TEXT("Consumer uses new constant or retains old on failure"), Actual, Applied ? 42 : 21);
        Good &= TestRunner->TestEqual(TEXT("Compatible reload retains explicit instance override"), Owner.Initial(Object.Get()), 77);
        Good &= TestRunner->TestEqual(TEXT("Untouched instance follows new default"), Owner.Initial(Untouched.Get()), Applied ? 6 : 3);
        TestRunner->AddInfo(FString::Printf(TEXT("GlobalOnlyReloadObserved Applied=%d Value=%d Initial=%d SameSdk=%d"), Applied, Actual, Owner.Initial(Object.Get()), Owner.Runtime.GetScriptEngine() == SDK));
        if (Good) TestRunner->AddInfo(TEXT("GlobalOnlyReloadChanged Initial21=1 Reload42=1 UntouchedDefault6=1 Override77=1 SameSdk=1"));
    }

    void RejectedProviderRetainsValueAndCorrectedRetryApplies()
    {
        FReloadOwner Owner(*TestRunner);
        if (!Owner.Start()) return;
        UClass* Class = Owner.Class(); if (!TestRunner->TestNotNull(TEXT("Retry consumer class is published"), Class)) return;
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        if (!TestRunner->TestNotNull(TEXT("Retry consumer object exists"), Object.Get())) return;
        const auto* SDK = Owner.Runtime.GetScriptEngine();
        bool Good = TestRunner->TestEqual(TEXT("Retry initial value is21"), Owner.Value(Object.Get()), 21);
        if (!Owner.SetInitial(Object.Get(), 77)) return;
        if (!Owner.WriteProvider(TEXT("const int Multiplier = ;\n"))) return;
        TestRunner->AddExpectedError(TEXT("Hot reload failed due to script compile errors. Keeping all old script code."), EAutomationExpectedErrorFlags::Contains, 1);
        Good &= TestRunner->TestTrue(TEXT("Invalid global-only source rejects candidate"), Owner.Reload(TEXT("invalid-provider")) == EAngelscriptSourceReloadResult::Failed);
        Good &= TestRunner->TestEqual(TEXT("Rejected global-only source retains old execution"), Owner.Value(Object.Get()), 21);
        Good &= TestRunner->TestTrue(TEXT("Rejected global-only source retains diagnostic"), !Owner.Runtime.GetDiagnostic().IsEmpty());
        if (!Owner.WriteProvider(TEXT("const int Multiplier = 6;\n"))) return;
        const auto Result = Owner.Reload(TEXT("corrected-provider"));
        const bool Applied = Result == EAngelscriptSourceReloadResult::Applied;
        Good &= TestRunner->TestTrue(TEXT("Corrected global-only source applies without restart"), Applied);
        Good &= TestRunner->TestEqual(TEXT("Corrected retry executes new value or retains old on failure"), Owner.Value(Object.Get()), Applied ? 42 : 21);
        Good &= TestRunner->TestEqual(TEXT("Corrected retry retains explicit existing state"), Owner.Initial(Object.Get()), 77);
        Good &= TestRunner->TestTrue(TEXT("Corrected retry preserves SDK owner"), Owner.Runtime.GetScriptEngine() == SDK);
        if (Good) TestRunner->AddInfo(TEXT("GlobalOnlyReloadRetry Rejected=1 Retained21=1 Corrected42=1 Override77=1 SameSdk=1"));
    }
};

TEST_CASE("AngelscriptBind.Bindings.GlobalOnlyReload.GlobalOnlyModuleLeaseRetainsMetadataAfterRuntimeStop", "[Bindings][GlobalOnlyReload]")
{
	FBindFixture_RuntimeGlobalOnlyReloadTests_GlobalOnlyReload_0 FixtureInstance;
	FixtureInstance.GlobalOnlyModuleLeaseRetainsMetadataAfterRuntimeStop();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalOnlyReload.ProviderConstantChangeUpdatesExistingConsumer", "[Bindings][GlobalOnlyReload]")
{
	FBindFixture_RuntimeGlobalOnlyReloadTests_GlobalOnlyReload_0 FixtureInstance;
	FixtureInstance.ProviderConstantChangeUpdatesExistingConsumer();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalOnlyReload.RejectedProviderRetainsValueAndCorrectedRetryApplies", "[Bindings][GlobalOnlyReload]")
{
	FBindFixture_RuntimeGlobalOnlyReloadTests_GlobalOnlyReload_0 FixtureInstance;
	FixtureInstance.RejectedProviderRetainsValueAndCorrectedRetryApplies();
}

}
#endif
