#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Engine/CollisionProfile.h"
#include "StartAngelscriptHeaders.h"
#include "as_definitions.h"
#include "as_property.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
using namespace AngelscriptPreprocessorTestUtils;
TEST_CLASS_WITH_FLAGS(NativeCollisionProfileConstantContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    static FString Identifier(const FName& Name)
    {
        FString Result=Name.ToString();
        for(int32 Index=Result.Len()-1;Index>=0;--Index)
            if(!FAngelscriptEngine::IsValidIdentifierCharacter(Result[Index]))Result[Index]='_';
        if(!Result.IsEmpty() && Result[0]>='0' && Result[0]<='9')Result=TEXT("_")+Result;
        return Result;
    }
    static TMap<FString,FName> NativeProfiles()
    {
        TArray<TSharedPtr<FName>> Profiles;UCollisionProfile::GetProfileNames(Profiles);
        TMap<FString,FName> Result;
        for(const auto& Name:Profiles)
        {
            const FString Key=Identifier(*Name);
            if(!Key.IsEmpty() && !Result.Contains(Key))Result.Add(Key,*Name);
        }
        return Result;
    }
    static FString Program()
    {
        FString Source=TEXT("int Run(){");int32 Index=0;
        for(const auto& Entry:NativeProfiles())
        {
            FString Literal=Entry.Value.ToString().Replace(TEXT("\\"),TEXT("\\\\")).Replace(TEXT("\""),TEXT("\\\""));
            Source+=FString::Printf(TEXT("if(UCollisionProfile::%s!=FName(\"%s\"))return -%d;"),*Entry.Key,*Literal,++Index);
        }
        return Source+TEXT("return 1;}");
    }
    static asIScriptModule* Compile(FAutomationTestBase& Test,FRuntimeLiteralFixture& Fixture,const TCHAR* Name,const FString& Source)
    {
        FCompileObservation Observation;
        if(!Test.TestTrue(TEXT("Collision profile constants compile through real disk Runtime"),Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),Source,Observation)))return nullptr;
        auto* Module=Fixture.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
        Test.TestNotNull(TEXT("Collision profile constant module published"),Module);return Module;
    }
    static bool Execute(FAutomationTestBase& Test,asIScriptModule& Module)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test,Module,TEXT("int Run()"));
        return Invoke.IsValid() && Test.TestEqual(TEXT("Every profile constant matches native UCollisionProfile FName"),Invoke.CallAndReturn<int32>(INDEX_NONE),1);
    }
    static TMap<FString,void*> CheckMetadata(FAutomationTestBase& Test,asIScriptEngine& SDK)
    {
        TMap<FString,void*> Addresses;const auto Native=NativeProfiles();
        auto& Engine=static_cast<asCScriptEngine&>(SDK);
        const auto* FNameType=Engine.FindType("","FName");
        if(!Test.TestNotNull(TEXT("Native FName exists in frozen Host"),FNameType))return Addresses;
        const auto* Host=FNameType->GetDefinitions();
        if(!Test.TestNotNull(TEXT("Borrowed native FName owns actual Host definitions"),Host))return Addresses;
        Test.TestTrue(TEXT("Profile constants are borrowed from an immutable Host"),Host->GetState()==asEDefinitionState::Frozen);
        for(const auto* Global:Host->GetGlobals())
        {
            if(!Global->nameSpace || Global->nameSpace->name!="UCollisionProfile")continue;
            const FString Key(UTF8_TO_TCHAR(Global->name.AddressOf()));
            const bool IsConst=Global->type.IsReadOnly();
            void* Address=Global->GetRegisteredAddress();
            const auto* Type=Global->type.GetTypeInfo();
            Test.TestTrue(TEXT("Runtime resolves exact borrowed Host profile global"),Engine.FindGlobalProperty("UCollisionProfile",Global->name.AddressOf())==Global);
            Test.TestTrue(TEXT("CollisionProfile global is a configured native profile"),Native.Contains(Key));
            Test.TestFalse(TEXT("Sanitized collision profile identifiers are unique"),Addresses.Contains(Key));
            Test.TestTrue(TEXT("Published native profile global is const"),IsConst);
            if(Test.TestNotNull(TEXT("Profile global has native FName type"),Type))
                Test.TestEqual(TEXT("Profile constant retains native FName ABI/type"),FString(UTF8_TO_TCHAR(Type->GetName())),FString(TEXT("FName")));
            if(Test.TestNotNull(TEXT("Profile constant has actual native storage"),Address) && Native.Contains(Key))
                Test.TestEqual(TEXT("Profile backing value matches configured native name"),*static_cast<FName*>(Address),Native.FindChecked(Key));
            Addresses.Add(Key,Address);
        }
        Test.TestEqual(TEXT("Every distinct configured native profile has one published constant"),Addresses.Num(),Native.Num());
        for(const auto& Entry:Native)Test.TestTrue(*Entry.Key,Addresses.Contains(Entry.Key));
        return Addresses;
    }
public:
    TEST_METHOD(AllConfiguredProfileNamesMatchNativeValuesInRealScript)
    {
        ASSERT_THAT(IsTrue(NativeProfiles().Num()>0));
        FRuntimeLiteralFixture Fixture(*TestRunner);auto* Module=Compile(*TestRunner,Fixture,TEXT("ASNativeProfileConstants"),Program());
        ASSERT_THAT(IsNotNull(Module));if(Module)ASSERT_THAT(IsTrue(Execute(*TestRunner,*Module)));
    }
    TEST_METHOD(AllConfiguredGlobalsAreUniqueConstNativeFNames)
    {
        FRuntimeLiteralFixture Fixture(*TestRunner);auto* Module=Compile(*TestRunner,Fixture,TEXT("ASNativeProfileMetadata"),TEXT("int Run(){return 1;}"));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        const auto Addresses=CheckMetadata(*TestRunner,*Module->GetEngine());
        ASSERT_THAT(IsTrue(Addresses.Contains(TEXT("BlockAllDynamic"))));
    }
    TEST_METHOD(AnotherRuntimeStoppingPreservesFirstRuntimeConstantStorageAndExecution)
    {
        FRuntimeLiteralFixture First(*TestRunner);auto* A=Compile(*TestRunner,First,TEXT("ASNativeProfileLifetimeA"),Program());
        ASSERT_THAT(IsNotNull(A));if(!A)return;
        ASSERT_THAT(IsTrue(Execute(*TestRunner,*A)));const auto Before=CheckMetadata(*TestRunner,*A->GetEngine());
        {
            FRuntimeLiteralFixture Second(*TestRunner);auto* B=Compile(*TestRunner,Second,TEXT("ASNativeProfileLifetimeB"),Program());
            ASSERT_THAT(IsNotNull(B));if(!B)return;ASSERT_THAT(IsTrue(Execute(*TestRunner,*B)));
            const auto During=CheckMetadata(*TestRunner,*B->GetEngine());
            ASSERT_THAT(AreEqual(Before.Num(),During.Num()));
            for(const auto& Entry:Before)ASSERT_THAT(IsTrue(During.Contains(Entry.Key) && During.FindChecked(Entry.Key)==Entry.Value));
            Second.StopCompiled();
        }
        const auto After=CheckMetadata(*TestRunner,*A->GetEngine());
        for(const auto& Entry:Before)ASSERT_THAT(IsTrue(After.Contains(Entry.Key) && After.FindChecked(Entry.Key)==Entry.Value));
        ASSERT_THAT(IsTrue(Execute(*TestRunner,*A)));
    }
};
#endif
