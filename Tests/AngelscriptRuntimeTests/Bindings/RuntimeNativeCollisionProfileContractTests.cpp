#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Engine/CollisionProfile.h"
#include "Engine/EngineTypes.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeCollisionProfileContractTests_NativeCollisionProfileContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }
    void ExpectRun(const FString& Source)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeCollisionProfileContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native project collision profile mapping"),1)));
    }
public:
    void EveryCollisionChannelMatchesNativeObjectAndTraceMappings()
    {
        UCollisionProfile* Profile=UCollisionProfile::Get();ASSERT_THAT(IsNotNull(Profile));if(!Profile)return;
        FString Source=TEXT("int Run() {");
        for(int32 Index=0;Index<=int32(ECC_MAX);++Index)
        {
            const auto Channel=static_cast<ECollisionChannel>(Index);
            Source+=FString::Printf(TEXT("if(int(UCollisionProfile::ConvertToObjectType(ECollisionChannel(%d)))!=%d || int(UCollisionProfile::ConvertToTraceType(ECollisionChannel(%d)))!=%d) return -%d;"),Index,int32(Profile->ConvertToObjectType(Channel)),Index,int32(Profile->ConvertToTraceType(Channel)),Index+1);
        }
        const auto Invalid=static_cast<ECollisionChannel>(255);
        Source+=FString::Printf(TEXT("if(int(UCollisionProfile::ConvertToObjectType(ECollisionChannel(255)))!=%d || int(UCollisionProfile::ConvertToTraceType(ECollisionChannel(255)))!=%d) return -99;return 1;}"),int32(Profile->ConvertToObjectType(Invalid)),int32(Profile->ConvertToTraceType(Invalid)));
        ExpectRun(Source);
    }
    void AllObjectAndTraceQueryIndicesMatchNativeReverseMappings()
    {
        UCollisionProfile* Profile=UCollisionProfile::Get();ASSERT_THAT(IsNotNull(Profile));if(!Profile)return;
        FString Source=TEXT("int Run() {");
        for(int32 Index=0;Index<=int32(ObjectTypeQuery_MAX);++Index)
            Source+=FString::Printf(TEXT("if(int(UCollisionProfile::ConvertToCollisionChannel(false,%d))!=%d) return -1;"),Index,int32(Profile->ConvertToCollisionChannel(false,Index)));
        for(int32 Index=0;Index<=int32(TraceTypeQuery_MAX);++Index)
            Source+=FString::Printf(TEXT("if(int(UCollisionProfile::ConvertToCollisionChannel(true,%d))!=%d) return -2;"),Index,int32(Profile->ConvertToCollisionChannel(true,Index)));
        Source+=TEXT("return 1;}");ExpectRun(Source);
    }
    void InvalidIndicesMatchNativeSentinelsAndKeepLaterLookupsStable()
    {
        UCollisionProfile* Profile=UCollisionProfile::Get();ASSERT_THAT(IsNotNull(Profile));if(!Profile)return;
        FString Source=TEXT("int Run() {");const int32 Indices[]={MIN_int32,-17,-1,100000,MAX_int32};
        for(const int32 Index:Indices)
        {
            const FString Literal=Index==MIN_int32?TEXT("(-2147483647-1)"):LexToString(Index);
            Source+=FString::Printf(TEXT("if(int(UCollisionProfile::ConvertToCollisionChannel(false,%s))!=%d || int(UCollisionProfile::ConvertToCollisionChannel(true,%s))!=%d) return -1;"),*Literal,int32(Profile->ConvertToCollisionChannel(false,Index)),*Literal,int32(Profile->ConvertToCollisionChannel(true,Index)));
        }
        Source+=FString::Printf(TEXT("return int(UCollisionProfile::ConvertToObjectType(ECollisionChannel::ECC_WorldStatic))==%d && int(UCollisionProfile::ConvertToTraceType(ECollisionChannel::ECC_Visibility))==%d?1:0;}"),int32(Profile->ConvertToObjectType(ECC_WorldStatic)),int32(Profile->ConvertToTraceType(ECC_Visibility)));
        ExpectRun(Source);
    }
    void ConfiguredAliasesAndEnumIdentitiesMatchNativeProjectProfileValues()
    {
        UCollisionProfile* Profile=UCollisionProfile::Get();ASSERT_THAT(IsNotNull(Profile));if(!Profile)return;
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeCollisionProfileAliases"),TEXT("int Run(){return 1;}"));
        ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Actual config enum Runtime"),1)));
        auto& SDK=*Module.GetModule().GetEngine();
        const auto Check=[&](const ANSICHAR* EnumName,const FString& Alias,int32 Expected)
        {
            auto* Info=SDK.GetTypeInfoByName(EnumName);
            if(!TestRunner->TestNotNull(TEXT("Configured public enum identity"),Info))return false;
            bool Good=TestRunner->TestTrue(TEXT("Configured collision mapping type remains an enum"),(Info->GetFlags()&asOBJ_ENUM)!=0);
            Good&=TestRunner->TestEqual(TEXT("Configured public enum retains int32 ABI"),Info->GetSize(),asUINT(sizeof(int32)));
            bool Found=false;
            for(asUINT Index=0;Index<Info->GetEnumValueCount();++Index)
            {
                int32 Value=0;const ANSICHAR* Name=Info->GetEnumValueByIndex(Index,&Value);
                if(Name && Alias==UTF8_TO_TCHAR(Name))
                {Found=true;Good&=TestRunner->TestEqual(*FString::Printf(TEXT("%s::%s matches native project mapping"),UTF8_TO_TCHAR(EnumName),*Alias),Value,Expected);}
            }
            return TestRunner->TestTrue(*FString::Printf(TEXT("%s contains configured alias %s"),UTF8_TO_TCHAR(EnumName),*Alias),Found) && Good;
        };
        for(int32 Index=0;Index<Profile->GetNumOfProfiles();++Index)
        {
            const FCollisionResponseTemplate* Entry=Profile->GetProfileByIndex(Index);ASSERT_THAT(IsNotNull(Entry));if(!Entry)return;
            const FString Alias=Entry->Name.ToString().Replace(TEXT(" "),TEXT("_"));
            ASSERT_THAT(IsTrue(Check("ECollisionChannel",Alias,int32(Entry->ObjectType))));
            if(Entry->CollisionEnabled==ECollisionEnabled::QueryOnly)
            {
                ASSERT_THAT(IsTrue(Check("ETraceTypeQuery",Alias,int32(Profile->ConvertToTraceType(Entry->ObjectType)))));
            }
            else
            {
                ASSERT_THAT(IsTrue(Check("EObjectTypeQuery",Alias,int32(Profile->ConvertToObjectType(Entry->ObjectType)))));
            }
        }
        ASSERT_THAT(IsTrue(Check("ETraceTypeQuery",TEXT("Visibility"),int32(Profile->ConvertToTraceType(ECC_Visibility)))));
        ASSERT_THAT(IsTrue(Check("ETraceTypeQuery",TEXT("Camera"),int32(Profile->ConvertToTraceType(ECC_Camera)))));
        ASSERT_THAT(IsTrue(Check("EObjectTypeQuery",TEXT("WorldStatic"),int32(Profile->ConvertToObjectType(ECC_WorldStatic)))));
        ASSERT_THAT(IsTrue(Check("EObjectTypeQuery",TEXT("WorldDynamic"),int32(Profile->ConvertToObjectType(ECC_WorldDynamic)))));
        ASSERT_THAT(IsTrue(Check("EObjectTypeQuery",TEXT("PhysicsBody"),int32(Profile->ConvertToObjectType(ECC_PhysicsBody)))));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeCollisionProfileContracts.EveryCollisionChannelMatchesNativeObjectAndTraceMappings", "[Bindings][NativeCollisionProfileContracts]")
{
	FBindFixture_RuntimeNativeCollisionProfileContractTests_NativeCollisionProfileContracts_0 FixtureInstance;
	FixtureInstance.EveryCollisionChannelMatchesNativeObjectAndTraceMappings();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionProfileContracts.AllObjectAndTraceQueryIndicesMatchNativeReverseMappings", "[Bindings][NativeCollisionProfileContracts]")
{
	FBindFixture_RuntimeNativeCollisionProfileContractTests_NativeCollisionProfileContracts_0 FixtureInstance;
	FixtureInstance.AllObjectAndTraceQueryIndicesMatchNativeReverseMappings();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionProfileContracts.InvalidIndicesMatchNativeSentinelsAndKeepLaterLookupsStable", "[Bindings][NativeCollisionProfileContracts]")
{
	FBindFixture_RuntimeNativeCollisionProfileContractTests_NativeCollisionProfileContracts_0 FixtureInstance;
	FixtureInstance.InvalidIndicesMatchNativeSentinelsAndKeepLaterLookupsStable();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionProfileContracts.ConfiguredAliasesAndEnumIdentitiesMatchNativeProjectProfileValues", "[Bindings][NativeCollisionProfileContracts]")
{
	FBindFixture_RuntimeNativeCollisionProfileContractTests_NativeCollisionProfileContracts_0 FixtureInstance;
	FixtureInstance.ConfiguredAliasesAndEnumIdentitiesMatchNativeProjectProfileValues();
}

#endif
