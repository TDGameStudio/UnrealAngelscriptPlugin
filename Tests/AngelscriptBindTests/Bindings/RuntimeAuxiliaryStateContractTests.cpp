#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "Binds/Helper_ToString.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Misc/Guid.h"
#if WITH_ANGELSCRIPT_TESTS
namespace AuxiliaryStateContractsPrivate
{
    struct FCurrentRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FCurrentRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int AuxiliaryStateSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };
    static void AppendMarker(void* Value,FString& Out)
    {
        Out+=FString::Printf(TEXT("%d"),*static_cast<int32*>(Value));
    }
    struct FBindFixture_RuntimeAuxiliaryStateContractTests_AuxiliaryStateContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using AuxiliaryStateContracts = FBindFixture_RuntimeAuxiliaryStateContractTests_AuxiliaryStateContracts_0;

        void MutableStoresRemainUsableAcrossOtherOwnerTeardownAndRecreation()
        {
            FCurrentRuntime RuntimeB(*TestRunner);auto* B=RuntimeB.Start(TEXT("ASAuxiliarySurvivor"));ASSERT_THAT(IsNotNull(B));
            FAngelscriptBinds BindsB(*B);
            auto* TypeDatabase=&BindsB.GetTargetTypeDatabase();auto* BindDatabase=&BindsB.GetTargetBindDatabase();
            auto* Formatters=&BindsB.GetTargetToStringList();auto* Interfaces=&BindsB.GetTargetBlueprintEventSignatureRegistry();
            const auto* Host=FAngelscriptBind::GetProcessHostCollection();ASSERT_THAT(IsNotNull(Host));
            const auto* Graph=Host->GetHostDefinitions();ASSERT_THAT(IsNotNull(Graph));
            asITypeInfo* SharedArray=B->GetScriptEngine()->GetTypeInfoByName("TArray");
            ASSERT_THAT(IsTrue(SharedArray!=nullptr&&SharedArray==Graph->FindType("TArray")));ASSERT_THAT(IsNull(SharedArray->GetEngine()));
            const FString Name=TEXT("AuxiliarySurvivor_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString TemporaryName=TEXT("AuxiliaryTemporary_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
            FToStringHelper::Register(BindsB,Name,&AppendMarker);
            const auto Has=[&](const TArray<FToStringType>& List,const FString& Key){return List.ContainsByPredicate([&](const FToStringType& Entry){return Entry.TypeName==Key;});};
            ASSERT_THAT(IsTrue(Has(*Formatters,Name)));
            {
                FCurrentRuntime RuntimeA(*TestRunner);auto* A=RuntimeA.Start(TEXT("ASAuxiliaryTemporary"));ASSERT_THAT(IsNotNull(A));
                FAngelscriptBinds BindsA(*A);
                ASSERT_THAT(IsTrue(&BindsA.GetTargetTypeDatabase()!=TypeDatabase&&&BindsA.GetTargetBindDatabase()!=BindDatabase));
                ASSERT_THAT(IsTrue(&BindsA.GetTargetToStringList()!=Formatters&&&BindsA.GetTargetBlueprintEventSignatureRegistry()!=Interfaces));
                ASSERT_THAT(IsTrue(A->GetScriptEngine()->GetTypeInfoByName("TArray")==SharedArray));
                ASSERT_THAT(IsFalse(Has(BindsA.GetTargetToStringList(),Name)));
                FToStringHelper::Register(BindsA,TemporaryName,&AppendMarker);
                ASSERT_THAT(IsFalse(Has(*Formatters,TemporaryName)));
            }
            ASSERT_THAT(IsTrue(&BindsB.GetTargetTypeDatabase()==TypeDatabase&&&BindsB.GetTargetBindDatabase()==BindDatabase));
            ASSERT_THAT(IsTrue(&BindsB.GetTargetToStringList()==Formatters&&&BindsB.GetTargetBlueprintEventSignatureRegistry()==Interfaces));
            const auto InvokeSurvivor=[&]()
            {
                const auto* Entry=Formatters->FindByPredicate([&](const FToStringType& Value){return Value.TypeName==Name;});
                if(!Entry||!Entry->ToString)return FString();
                int32 Value=73;FString Out=TEXT("survivor:");Entry->ToString(&Value,Out);return Out;
            };
            ASSERT_THAT(AreEqual(FString(TEXT("survivor:73")),InvokeSurvivor()));
            FCurrentRuntime RuntimeC(*TestRunner);auto* C=RuntimeC.Start(TEXT("ASAuxiliaryRecreated"));ASSERT_THAT(IsNotNull(C));FAngelscriptBinds BindsC(*C);
            ASSERT_THAT(IsTrue(&BindsC.GetTargetTypeDatabase()!=TypeDatabase&&&BindsC.GetTargetBindDatabase()!=BindDatabase));
            ASSERT_THAT(IsTrue(&BindsC.GetTargetToStringList()!=Formatters&&&BindsC.GetTargetBlueprintEventSignatureRegistry()!=Interfaces));
            ASSERT_THAT(IsTrue(C->GetScriptEngine()->GetTypeInfoByName("TArray")==SharedArray&&Host->GetHostDefinitions()==Graph));
            ASSERT_THAT(IsFalse(Has(BindsC.GetTargetToStringList(),Name)));ASSERT_THAT(IsFalse(Has(BindsC.GetTargetToStringList(),TemporaryName)));
            ASSERT_THAT(IsFalse(Has(*Formatters,TemporaryName)));ASSERT_THAT(AreEqual(FString(TEXT("survivor:73")),InvokeSurvivor()));
            ASSERT_THAT(AreEqual(0,B->GetBindState()->DirectCallbackExecutionCountForTesting));ASSERT_THAT(AreEqual(0,C->GetBindState()->DirectCallbackExecutionCountForTesting));
        }
    };

TEST_CASE("AngelscriptBind.Bindings.AuxiliaryStateContracts.MutableStoresRemainUsableAcrossOtherOwnerTeardownAndRecreation", "[Bindings][AuxiliaryStateContracts]")
{
	FBindFixture_RuntimeAuxiliaryStateContractTests_AuxiliaryStateContracts_0 FixtureInstance;
	FixtureInstance.MutableStoresRemainUsableAcrossOtherOwnerTeardownAndRecreation();
}

}
#endif
