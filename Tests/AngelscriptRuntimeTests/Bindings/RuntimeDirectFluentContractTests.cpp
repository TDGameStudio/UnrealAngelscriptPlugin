#include "BindTestHarness.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "StaticJIT/BytecodeJIT/StaticJITBinds.h"
#include "Misc/Guid.h"
#include "StartAngelscriptHeaders.h"
#include "as_callfunc.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace DirectFluentContractsPrivate
{
    struct FValue { int32 Value=0;int32 Read()const{return Value;} };
    struct FCurrentRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FCurrentRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int FluentContractSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };
    static FString Unique(const TCHAR* Prefix){return FString(Prefix)+FGuid::NewGuid().ToString(EGuidFormats::Digits);}
    static FAngelscriptBoundFunction RegisterRead(FAngelscriptEngine& Owner,const FString& TypeName)
    {
        FAngelscriptBinds Binds(Owner);FBindFlags Flags;Flags.bPOD=true;
        return Binds.ValueClassForTarget<FValue>(TypeName,Flags).Method("int Read() const",&FValue::Read);
    }
    struct FBindFixture_RuntimeDirectFluentContractTests_DirectFluentContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
#if AS_CAN_GENERATE_JIT
        void NativeFormStateIsOptInOwnerLocalAndReleasedWithoutStartingJit()
        {
            const int32 Before=FScriptFunctionNativeForm::NumNativeForms();
            FCurrentRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);auto* A=RuntimeA.Start(TEXT("ASFluentMetadataA")),*B=RuntimeB.Start(TEXT("ASFluentMetadataB"));ASSERT_THAT(IsTrue(A!=nullptr&&B!=nullptr));
            ASSERT_THAT(IsNull(A->GetNativeFormState()));ASSERT_THAT(IsNull(B->GetNativeFormState()));
            ASSERT_THAT(IsNull(A->GetScriptEngine()->GetJITCompiler()));ASSERT_THAT(IsNull(B->GetScriptEngine()->GetJITCompiler()));
            const FString Name=Unique(TEXT("FluentOwner"));auto First=RegisterRead(*A,Name),Other=RegisterRead(*B,Name);ASSERT_THAT(IsTrue(First.IsValid()&&Other.IsValid()));
            First.NativeMethod("Disabled",true);ASSERT_THAT(IsNull(A->GetNativeFormState()));ASSERT_THAT(AreEqual(Before,FScriptFunctionNativeForm::NumNativeForms()));
            A->bCollectStaticJITCompatibilityBinds=true;First.NativeMethod("First",true);
            ASSERT_THAT(IsNotNull(A->GetNativeFormState()));ASSERT_THAT(IsNull(B->GetNativeFormState()));ASSERT_THAT(AreEqual(Before+1,FScriptFunctionNativeForm::NumNativeForms()));
            FScriptFunctionNativeForm::BindNativeMethod(*A,Other.GetFunction(),"ForeignMustNotAttach",false);
            ASSERT_THAT(IsNull(FScriptFunctionNativeForm::GetNativeForm(Other.GetFunction())));ASSERT_THAT(AreEqual(Before+1,FScriptFunctionNativeForm::NumNativeForms()));
            First.NativeMethod("Replacement",false);ASSERT_THAT(AreEqual(Before+1,FScriptFunctionNativeForm::NumNativeForms()));
            ASSERT_THAT(AreEqual(FString(TEXT("Replacement")),FScriptFunctionNativeForm::GetNativeForm(First.GetFunction())->Describe().Name));
            B->bCollectStaticJITCompatibilityBinds=true;Other.NativeMethod("Other",false);auto* OtherForm=FScriptFunctionNativeForm::GetNativeForm(Other.GetFunction());ASSERT_THAT(IsNotNull(OtherForm));ASSERT_THAT(AreEqual(Before+2,FScriptFunctionNativeForm::NumNativeForms()));
            ASSERT_THAT(IsNull(A->GetScriptEngine()->GetJITCompiler()));ASSERT_THAT(IsNull(B->GetScriptEngine()->GetJITCompiler()));
            RuntimeA.Fixture.StopCompiled();A=nullptr;ASSERT_THAT(AreEqual(Before+1,FScriptFunctionNativeForm::NumNativeForms()));
            ASSERT_THAT(IsTrue(FScriptFunctionNativeForm::GetNativeForm(Other.GetFunction())==OtherForm));
            RuntimeB.Fixture.StopCompiled();B=nullptr;ASSERT_THAT(AreEqual(Before,FScriptFunctionNativeForm::NumNativeForms()));
        }
#endif
        void FirstParameterMetadataTargetsOnlyCurrentPrivateInterface()
        {
            FCurrentRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);auto* A=RuntimeA.Start(TEXT("ASFluentInterfaceA")),*B=RuntimeB.Start(TEXT("ASFluentInterfaceB"));ASSERT_THAT(IsTrue(A!=nullptr&&B!=nullptr));
            const FString Name=Unique(TEXT("FluentInterface"));auto First=RegisterRead(*A,Name),Other=RegisterRead(*B,Name);ASSERT_THAT(IsTrue(First.IsValid()&&Other.IsValid()));
            const auto FirstInterface=static_cast<asCScriptFunction*>(First.GetFunction())->GetProcessInterface(),OtherInterface=static_cast<asCScriptFunction*>(Other.GetFunction())->GetProcessInterface();
            ASSERT_THAT(IsTrue(FirstInterface&&OtherInterface&&FirstInterface!=OtherInterface));
            {FAngelscriptEngineScope Scope(*B);First.PassScriptFunctionAsFirstParam();}
            ASSERT_THAT(IsTrue(FirstInterface->passFirstParamMetaData==asEFirstParamMetaData::ScriptFunction));ASSERT_THAT(IsTrue(OtherInterface->passFirstParamMetaData==asEFirstParamMetaData::None));
            Other.PassScriptObjectTypeAsFirstParam();ASSERT_THAT(IsTrue(OtherInterface->passFirstParamMetaData==asEFirstParamMetaData::ScriptObjectType));
            ASSERT_THAT(IsTrue(FirstInterface->passFirstParamMetaData==asEFirstParamMetaData::ScriptFunction));
            const auto* Host=FAngelscriptBind::GetSharedDefinitionsCollection();ASSERT_THAT(IsNotNull(Host));auto* SharedType=Host->GetSharedDefinitions()->FindType("FString");ASSERT_THAT(IsNotNull(SharedType));
            asCScriptFunction* Shared=nullptr;for(asUINT Index=0;Index<SharedType->GetMethodCount();++Index){auto* Candidate=static_cast<asCScriptFunction*>(SharedType->GetMethodByIndex(Index));if(Candidate&&Candidate->GetProcessInterface()){Shared=Candidate;break;}}
            ASSERT_THAT(IsNotNull(Shared));const auto SharedInterface=Shared->GetProcessInterface();const auto Before=SharedInterface->passFirstParamMetaData;
            FAngelscriptBoundFunction SharedView(A,Shared->GetId());SharedView.PassScriptFunctionAsFirstParam().PassScriptObjectTypeAsFirstParam();
            ASSERT_THAT(IsTrue(SharedInterface->passFirstParamMetaData==Before));
            FAngelscriptBoundFunction Invalid;Invalid.PassScriptFunctionAsFirstParam().PassScriptObjectTypeAsFirstParam();ASSERT_THAT(IsFalse(Invalid.IsValid()));
        }
        void ConsecutivePropertyHandlesKeepExactIndicesValuesAndOwners()
        {
            FCurrentRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);auto* A=RuntimeA.Start(TEXT("ASFluentPropertyA")),*B=RuntimeB.Start(TEXT("ASFluentPropertyB"));ASSERT_THAT(IsTrue(A!=nullptr&&B!=nullptr));
            FAngelscriptBinds BindsA(*A),BindsB(*B);int32 FirstValue=10,SecondValue=20,OtherValue=30;const FString Space=Unique(TEXT("FluentProperties"));
            FAngelscriptBoundProperty First,Second,Other;
            {FAngelscriptBinds::FNamespace Scope(*A,Space);First=BindsA.BindGlobalVariableForTarget("int First",&FirstValue);Second=BindsA.BindGlobalVariableForTarget("int Second",&SecondValue);}
            {FAngelscriptBinds::FNamespace Scope(*B,Space);Other=BindsB.BindGlobalVariableForTarget("int Second",&OtherValue);}
            ASSERT_THAT(IsTrue(First.IsValid()&&Second.IsValid()&&Other.IsValid()));ASSERT_THAT(IsTrue(First.GetPropertyId()!=Second.GetPropertyId()));
            ASSERT_THAT(IsTrue(&First.GetTargetEngine()==A&&&Second.GetTargetEngine()==A&&&Other.GetTargetEngine()==B));
            const char* Name=nullptr;const char* Namespace=nullptr;void* Address=nullptr;
            ASSERT_THAT(AreEqual(0,A->GetScriptEngine()->GetGlobalPropertyByIndex(Second.GetPropertyId(),&Name,&Namespace,nullptr,nullptr,nullptr,&Address)));
            ASSERT_THAT(AreEqual(FString(TEXT("Second")),FString(UTF8_TO_TCHAR(Name))));ASSERT_THAT(AreEqual(Space,FString(UTF8_TO_TCHAR(Namespace))));ASSERT_THAT(IsTrue(Address==&SecondValue));
            auto* ActualFirst=A->Engine->FindGlobalProperty(TCHAR_TO_UTF8(*Space),"First"),*ActualSecond=A->Engine->FindGlobalProperty(TCHAR_TO_UTF8(*Space),"Second"),*ActualOther=B->Engine->FindGlobalProperty(TCHAR_TO_UTF8(*Space),"Second");ASSERT_THAT(IsTrue(ActualFirst!=nullptr&&ActualSecond!=nullptr&&ActualOther!=nullptr));
            Second.PureConstant(77);ASSERT_THAT(IsTrue(ActualSecond->isPureConstant&&ActualSecond->storage==77));ASSERT_THAT(IsFalse(ActualFirst->isPureConstant));ASSERT_THAT(IsFalse(ActualOther->isPureConstant));
            auto Copied=Second;Copied.PureConstant(99);ASSERT_THAT(IsTrue(ActualSecond->storage==99));
            FAngelscriptBoundProperty Invalid;Invalid.PureConstant(666);ASSERT_THAT(IsFalse(Invalid.IsValid()));ASSERT_THAT(IsTrue(ActualSecond->storage==99));
            ASSERT_THAT(AreEqual(10,FirstValue));ASSERT_THAT(AreEqual(20,SecondValue));ASSERT_THAT(AreEqual(30,OtherValue));
        }
    };

TEST_CASE("AngelscriptBind.Bindings.DirectFluentContracts.NativeFormStateIsOptInOwnerLocalAndReleasedWithoutStartingJit", "[Bindings][DirectFluentContracts]")
{
	FBindFixture_RuntimeDirectFluentContractTests_DirectFluentContracts_0 FixtureInstance;
	FixtureInstance.NativeFormStateIsOptInOwnerLocalAndReleasedWithoutStartingJit();
}
TEST_CASE("AngelscriptBind.Bindings.DirectFluentContracts.FirstParameterMetadataTargetsOnlyCurrentPrivateInterface", "[Bindings][DirectFluentContracts]")
{
	FBindFixture_RuntimeDirectFluentContractTests_DirectFluentContracts_0 FixtureInstance;
	FixtureInstance.FirstParameterMetadataTargetsOnlyCurrentPrivateInterface();
}
TEST_CASE("AngelscriptBind.Bindings.DirectFluentContracts.ConsecutivePropertyHandlesKeepExactIndicesValuesAndOwners", "[Bindings][DirectFluentContracts]")
{
	FBindFixture_RuntimeDirectFluentContractTests_DirectFluentContracts_0 FixtureInstance;
	FixtureInstance.ConsecutivePropertyHandlesKeepExactIndicesValuesAndOwners();
}

}
#endif
