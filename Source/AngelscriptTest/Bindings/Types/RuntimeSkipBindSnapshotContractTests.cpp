#include "CQTest.h"
#include "Core/AngelscriptBindsInternal.h"
#include "RuntimePreprocessorTestUtils.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(SkipBindSnapshotContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;FAngelscriptEngine* Owner=nullptr;
        FProgram(FAutomationTestBase& Test,const TCHAR* Name):Fixture(Test)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int SkipSeed(){return 1;}"),Observation))return;
            Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());Test.TestNotNull(TEXT("Actual isolated skip Runtime"),Owner);
        }
    };
public:
    TEST_METHOD(RuntimeSkipCopiesMatchHostAndMutationsStayOwnerLocal)
    {
        FProgram A(*TestRunner,TEXT("ASSkipCopyA")),B(*TestRunner,TEXT("ASSkipCopyB"));ASSERT_THAT(IsNotNull(A.Owner));ASSERT_THAT(IsNotNull(B.Owner));if(!A.Owner || !B.Owner)return;
        const auto* Host=FAngelscriptBind::GetSharedDefinitionsCollection();ASSERT_THAT(IsNotNull(Host));if(!Host)return;
        auto* StateA=A.Owner->GetBindState();auto* StateB=B.Owner->GetBindState();ASSERT_THAT(IsNotNull(StateA));ASSERT_THAT(IsNotNull(StateB));if(!StateA || !StateB)return;
        const auto Entries=Host->GetHostSkipFunctionNames();const auto Classes=Host->GetHostSkipClasses();
        ASSERT_THAT(AreEqual(Entries.Num(),StateA->SkipBindNames.Num()));ASSERT_THAT(AreEqual(Classes.Num(),StateA->SkipBindClasses.Num()));
        for(const auto& Pair:Entries){ASSERT_THAT(IsTrue(StateA->SkipBindNames.Contains(Pair)));ASSERT_THAT(IsTrue(StateB->SkipBindNames.Contains(Pair)));}
        for(const auto& Class:Classes){ASSERT_THAT(IsTrue(StateA->SkipBindClasses.Contains(Class)));ASSERT_THAT(IsTrue(StateB->SkipBindClasses.Contains(Class)));}
        const auto Existing=MakeTuple(FName(TEXT("StaticMesh")),FName(TEXT("GetMinLODForQualityLevels")));const FName ExistingClass(TEXT("NiagaraPreviewGrid"));
        ASSERT_THAT(IsTrue(Entries.Contains(Existing)));ASSERT_THAT(IsTrue(Classes.Contains(ExistingClass)));
        StateA->SkipBindNames.Remove(Existing);StateA->SkipBindClasses.Remove(ExistingClass);
        const auto Added=MakeTuple(FName(TEXT("OnlyRuntimeA")),FName(TEXT("OnlyFunctionA")));const FName AddedClass(TEXT("OnlyClassA"));StateA->SkipBindNames.Add(Added);StateA->SkipBindClasses.Add(AddedClass);
        ASSERT_THAT(IsTrue(StateB->SkipBindNames.Contains(Existing)));ASSERT_THAT(IsTrue(StateB->SkipBindClasses.Contains(ExistingClass)));ASSERT_THAT(IsFalse(StateB->SkipBindNames.Contains(Added)));ASSERT_THAT(IsFalse(StateB->SkipBindClasses.Contains(AddedClass)));
        ASSERT_THAT(IsTrue(Host->GetHostSkipFunctionNames().Contains(Existing)));ASSERT_THAT(IsTrue(Host->GetHostSkipClasses().Contains(ExistingClass)));ASSERT_THAT(IsFalse(Host->GetHostSkipFunctionNames().Contains(Added)));ASSERT_THAT(IsFalse(Host->GetHostSkipClasses().Contains(AddedClass)));
        {FAngelscriptEngineScope Scope(*A.Owner);ASSERT_THAT(IsFalse(FAngelscriptBinds::CheckForSkipEntry(TEXT("StaticMesh"),TEXT("GetMinLODForQualityLevels"))));ASSERT_THAT(IsTrue(FAngelscriptBinds::CheckForSkipEntry(TEXT("OnlyRuntimeA"),TEXT("OnlyFunctionA"))));ASSERT_THAT(IsFalse(FAngelscriptBinds::CheckForSkipClass(ExistingClass)));}
        {FAngelscriptEngineScope Scope(*B.Owner);ASSERT_THAT(IsTrue(FAngelscriptBinds::CheckForSkipEntry(TEXT("StaticMesh"),TEXT("GetMinLODForQualityLevels"))));ASSERT_THAT(IsFalse(FAngelscriptBinds::CheckForSkipEntry(TEXT("OnlyRuntimeA"),TEXT("OnlyFunctionA"))));ASSERT_THAT(IsTrue(FAngelscriptBinds::CheckForSkipClass(ExistingClass)));}
    }
    TEST_METHOD(BindingOnlyContextCopiesCustomFrozenCollectionConfiguration)
    {
        UE::Angelscript::Private::FAngelscriptBindCollection Collection;
        FAngelscriptBind Configure(Collection,TEXT("CustomSkipConfiguration"),EAngelscriptBindPhase::ExplicitBindings,+[](FAngelscriptBinds& Binds)
        {Binds.AddSkipFunctionEffect(TEXT("CustomClass"),TEXT("CustomFunction"));Binds.AddSkipClassEffect(TEXT("CustomSkippedClass"));});
        FString Diagnostic;ASSERT_THAT(IsTrue(Collection.Finalize(Diagnostic),*Diagnostic));ASSERT_THAT(IsTrue(Collection.ExecuteToHost(Diagnostic),*Diagnostic));
        FAngelscriptBindingDiagnostic AError,BError;auto A=FAngelscriptEngine::CreateForBindings(Collection,AError);auto B=FAngelscriptEngine::CreateForBindings(Collection,BError);
        ASSERT_THAT(IsNotNull(A.Get()));ASSERT_THAT(IsNotNull(B.Get()));if(!A || !B)return;
        const auto Pair=MakeTuple(FName(TEXT("CustomClass")),FName(TEXT("CustomFunction")));const FName Class(TEXT("CustomSkippedClass"));
        ASSERT_THAT(IsTrue(A->GetBindState()->SkipBindNames.Contains(Pair)));ASSERT_THAT(IsTrue(B->GetBindState()->SkipBindNames.Contains(Pair)));ASSERT_THAT(IsTrue(A->GetBindState()->SkipBindClasses.Contains(Class)));ASSERT_THAT(IsTrue(B->GetBindState()->SkipBindClasses.Contains(Class)));
        A->GetBindState()->SkipBindNames.Reset();A->GetBindState()->SkipBindClasses.Reset();
        ASSERT_THAT(IsTrue(B->GetBindState()->SkipBindNames.Contains(Pair)));ASSERT_THAT(IsTrue(B->GetBindState()->SkipBindClasses.Contains(Class)));ASSERT_THAT(IsTrue(Collection.GetHostSkipFunctionNames().Contains(Pair)));ASSERT_THAT(IsTrue(Collection.GetHostSkipClasses().Contains(Class)));
    }
};
#endif
