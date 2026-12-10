#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASFunction.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#if WITH_ANGELSCRIPT_TESTS
namespace ASFunctionVirtualDispatchContractsPrivate
{
    struct FFixture
    {
        FAutomationTestBase& Test;
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FFixture(FAutomationTestBase& InTest):Test(InTest),Runtime(InTest){}
        bool Compile(int32 ChildOffset)
        {
            const FString Source=FString::Printf(TEXT(R"AS(
class UDispatchContractParent : UObject
{
    UFUNCTION(BlueprintEvent) int Compute(int Value) { return Value+10; }
    UFUNCTION(BlueprintEvent) int Mutate(int& Value) { Value+=1; return Value; }
    UFUNCTION() int Stable(int Value) { return Value+30; }
}
class UDispatchContractChild : UDispatchContractParent
{
    UFUNCTION(BlueprintOverride) int Compute(int Value) { return Value+%d; }
    UFUNCTION(BlueprintOverride) int Mutate(int& Value) { Value+=11; return Value; }
}
class UDispatchContractGrandchild : UDispatchContractChild {}
)AS"),ChildOffset);
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            return Runtime.Compile(TEXT("ASVirtualDispatchContracts"),TEXT("ASVirtualDispatchContracts.as"),Source,Observation);
        }
        FAngelscriptEngine* Context()const
        {
            return Runtime.CompiledOwner?FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()):nullptr;
        }
        UClass* Class(const TCHAR* Name)const
        {
            return Runtime.CompiledOwner?Runtime.CompiledOwner->FindScriptClass(Name):nullptr;
        }
        bool Invoke(UASFunction* Function,UObject* Object,int32 Input,bool ProcessEvent,int32& Output,int32& WrittenBack)
        {
            if(!Test.TestNotNull(TEXT("Reflected invocation has the exact original parent handle"),Function)
                ||!Test.TestNotNull(TEXT("Reflected invocation has a real instance"),Object)
                ||!Test.TestNotNull(TEXT("Invocation has an owning current Runtime context"),Context()))return false;
            FStructOnScope Parameters(Function);
            auto* Value=FindFProperty<FIntProperty>(Function,TEXT("Value"));
            auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
            if(!Test.TestNotNull(TEXT("Parent reflected parameter is int Value"),Value)
                ||!Test.TestNotNull(TEXT("Parent reflected return property is int"),Return))return false;
            Value->SetPropertyValue_InContainer(Parameters.GetStructMemory(),Input);
            {
                FAngelscriptEngineScope Scope(*Context(),Object);
                if(ProcessEvent)Object->ProcessEvent(Function,Parameters.GetStructMemory());
                else Function->RuntimeCallEvent(Object,Parameters.GetStructMemory());
            }
            Output=Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
            WrittenBack=Value->GetPropertyValue_InContainer(Parameters.GetStructMemory());
            return true;
        }
    };
    struct FBindFixture_RuntimeASFunctionVirtualDispatchContractTests_ASFunctionVirtualDispatchContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
        void ParentHandlesDispatchChildAndInheritedGrandchildWithArgumentsAndReferenceWriteback()
        {
            FFixture Fixture(*TestRunner);ASSERT_THAT(IsTrue(Fixture.Compile(200)));
            auto* Parent=Fixture.Class(TEXT("UDispatchContractParent"));
            auto* Child=Fixture.Class(TEXT("UDispatchContractChild"));
            auto* Grandchild=Fixture.Class(TEXT("UDispatchContractGrandchild"));
            ASSERT_THAT(IsNotNull(Parent));ASSERT_THAT(IsNotNull(Child));ASSERT_THAT(IsNotNull(Grandchild));
            auto* Compute=Cast<UASFunction>(Parent->FindFunctionByName(TEXT("Compute")));
            auto* Mutate=Cast<UASFunction>(Parent->FindFunctionByName(TEXT("Mutate")));
            auto* Stable=Cast<UASFunction>(Parent->FindFunctionByName(TEXT("Stable")));
            ASSERT_THAT(IsNotNull(Compute));ASSERT_THAT(IsNotNull(Mutate));ASSERT_THAT(IsNotNull(Stable));
            TStrongObjectPtr<UObject> ParentObject(NewObject<UObject>(GetTransientPackage(),Parent));
            TStrongObjectPtr<UObject> ChildObject(NewObject<UObject>(GetTransientPackage(),Child));
            TStrongObjectPtr<UObject> GrandchildObject(NewObject<UObject>(GetTransientPackage(),Grandchild));
            for(const bool ViaProcessEvent:{false,true})
            {
                int32 Result=0,Written=0;
                ASSERT_THAT(IsTrue(Fixture.Invoke(Compute,ParentObject.Get(),17,ViaProcessEvent,Result,Written)));
                TestRunner->TestEqual(TEXT("Parent instance retains its own implementation"),Result,27);
                ASSERT_THAT(IsTrue(Fixture.Invoke(Compute,ChildObject.Get(),17,ViaProcessEvent,Result,Written)));
                TestRunner->TestEqual(TEXT("Parent handle selects child implementation with the original argument"),Result,217);
                TestRunner->TestEqual(TEXT("By-value argument storage is preserved"),Written,17);
                ASSERT_THAT(IsTrue(Fixture.Invoke(Compute,GrandchildObject.Get(),17,ViaProcessEvent,Result,Written)));
                TestRunner->TestEqual(TEXT("Grandchild inherits the child override through the parent handle"),Result,217);
                ASSERT_THAT(IsTrue(Fixture.Invoke(Mutate,ChildObject.Get(),31,ViaProcessEvent,Result,Written)));
                TestRunner->TestEqual(TEXT("Child override returns the updated reference value"),Result,42);
                TestRunner->TestEqual(TEXT("Parent reflected buffer receives child reference writeback"),Written,42);
                ASSERT_THAT(IsTrue(Fixture.Invoke(Mutate,ParentObject.Get(),31,ViaProcessEvent,Result,Written)));
                TestRunner->TestEqual(TEXT("Parent reference implementation remains independent"),Result,32);
                TestRunner->TestEqual(TEXT("Parent reference writeback remains32"),Written,32);
                ASSERT_THAT(IsTrue(Fixture.Invoke(Stable,ChildObject.Get(),17,ViaProcessEvent,Result,Written)));
                TestRunner->TestEqual(TEXT("Inherited ordinary function retains its original implementation"),Result,47);
            }
        }
        void SameNamedRuntimeOwnersKeepTheirOwnOverrideBeforeAndAfterOtherOwnerStops()
        {
            FFixture A(*TestRunner),B(*TestRunner);ASSERT_THAT(IsTrue(A.Compile(200)));ASSERT_THAT(IsTrue(B.Compile(400)));
            ASSERT_THAT(IsTrue(A.Context()!=B.Context()));
            auto* ParentA=A.Class(TEXT("UDispatchContractParent"));auto* ParentB=B.Class(TEXT("UDispatchContractParent"));
            auto* ChildA=A.Class(TEXT("UDispatchContractChild"));auto* ChildB=B.Class(TEXT("UDispatchContractChild"));
            ASSERT_THAT(IsNotNull(ParentA));ASSERT_THAT(IsNotNull(ParentB));ASSERT_THAT(IsNotNull(ChildA));ASSERT_THAT(IsNotNull(ChildB));
            auto* FunctionA=Cast<UASFunction>(ParentA->FindFunctionByName(TEXT("Compute")));
            auto* FunctionB=Cast<UASFunction>(ParentB->FindFunctionByName(TEXT("Compute")));
            TStrongObjectPtr<UObject> ObjectA(NewObject<UObject>(GetTransientPackage(),ChildA));
            TStrongObjectPtr<UObject> ObjectB(NewObject<UObject>(GetTransientPackage(),ChildB));
            int32 Result=0,Written=0;
            ASSERT_THAT(IsTrue(A.Invoke(FunctionA,ObjectA.Get(),17,false,Result,Written)));
            TestRunner->TestEqual(TEXT("Runtime A parent handle uses Runtime A child override"),Result,217);
            ASSERT_THAT(IsTrue(B.Invoke(FunctionB,ObjectB.Get(),17,false,Result,Written)));
            TestRunner->TestEqual(TEXT("Runtime B same-named handle uses its own child override"),Result,417);
            ObjectA.Reset();A.Runtime.StopCompiled();
            for(const bool ViaProcessEvent:{false,true})
            {
                ASSERT_THAT(IsTrue(B.Invoke(FunctionB,ObjectB.Get(),17,ViaProcessEvent,Result,Written)));
                TestRunner->TestEqual(TEXT("Surviving Runtime keeps its override after the other owner stops"),Result,417);
            }
        }
    };

TEST_CASE("AngelscriptBind.Bindings.ASFunctionVirtualDispatchContracts.ParentHandlesDispatchChildAndInheritedGrandchildWithArgumentsAndReferenceWriteback", "[Bindings][ASFunctionVirtualDispatchContracts]")
{
	FBindFixture_RuntimeASFunctionVirtualDispatchContractTests_ASFunctionVirtualDispatchContracts_0 FixtureInstance;
	FixtureInstance.ParentHandlesDispatchChildAndInheritedGrandchildWithArgumentsAndReferenceWriteback();
}
TEST_CASE("AngelscriptBind.Bindings.ASFunctionVirtualDispatchContracts.SameNamedRuntimeOwnersKeepTheirOwnOverrideBeforeAndAfterOtherOwnerStops", "[Bindings][ASFunctionVirtualDispatchContracts]")
{
	FBindFixture_RuntimeASFunctionVirtualDispatchContractTests_ASFunctionVirtualDispatchContracts_0 FixtureInstance;
	FixtureInstance.SameNamedRuntimeOwnersKeepTheirOwnOverrideBeforeAndAfterOtherOwnerStops();
}

}
#endif
