#include "CQTest.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeUhtCoverageTestTypes.h"
#include "Binds/Helper_FunctionSignature.h"
#include "FunctionLibraries/RuntimeFloatCurveMixinLibrary.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace BindConfigAdapterContractsPrivate
{
    struct FCurrentRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FCurrentRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int AdapterSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };
    static int32 InvokeKeys(const FAngelscriptFunctionBinding& Binding,FRuntimeFloatCurve& Curve)
    {
        void* Args[]={&Curve};int32 Result=-1;
        Binding.FunctionCaller.FuncPtr(Binding.FunctionPointer.ptr.f.func,Args,&Result);
        return Result;
    }
    static int32 CustomCallbacks=0;
    static void RegisterCustomMap(FAngelscriptBinds& Binds)
    {
        ++CustomCallbacks;
        FAngelscriptFunctionBinding Binding={ERASE_AUTO_FUNCTION_PTR(URuntimeFloatCurveMixinLibrary::GetNumKeys)};
        Binds.RegisterGeneratedFunctionBindingForTarget(URuntimeFloatCurveMixinLibrary::StaticClass(),TEXT("GetNumKeys"),Binding);
    }
    TEST_CLASS_WITH_FLAGS(BindConfigAdapterContracts,"Angelscript.UnitTest.Bindings",
        EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
    {
        TEST_METHOD(RuntimeMapsStayOwnerLocalAndReinjectionPreservesOverrides)
        {
            FCurrentRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);
            FAngelscriptEngine* A=RuntimeA.Start(TEXT("ASAdapterOwnerA")),*B=RuntimeB.Start(TEXT("ASAdapterOwnerB"));
            ASSERT_THAT(IsTrue(A!=nullptr&&B!=nullptr));
            const auto* Host=FAngelscriptBind::GetSharedDefinitionsCollection();ASSERT_THAT(IsNotNull(Host));
            UClass* Class=URuntimeFloatCurveMixinLibrary::StaticClass();
            const auto* HostMap=Host->GetHostClassFunctionBindings().Find(Class);ASSERT_THAT(IsNotNull(HostMap));
            const auto* HostEntry=HostMap->Find(TEXT("GetNumKeys"));ASSERT_THAT(IsNotNull(HostEntry));
            auto* AMap=A->GetBindState()->ClassFunctionBindings.Find(Class);auto* BMap=B->GetBindState()->ClassFunctionBindings.Find(Class);
            ASSERT_THAT(IsTrue(AMap!=nullptr&&BMap!=nullptr&&AMap!=BMap&&AMap!=HostMap&&BMap!=HostMap));
            auto* EntryA=AMap->Find(TEXT("GetNumKeys"));auto* EntryB=BMap->Find(TEXT("GetNumKeys"));
            ASSERT_THAT(IsTrue(EntryA!=nullptr&&EntryB!=nullptr&&EntryA->FunctionPointer.IsBound()&&EntryA->FunctionCaller.IsBound()));
            ASSERT_THAT(IsTrue(EntryA->Origin==EAngelscriptFunctionBindingOrigin::Generated&&EntryB->Origin==HostEntry->Origin));
            FRuntimeFloatCurve Curve;Curve.GetRichCurve()->AddKey(1.f,2.f);Curve.GetRichCurve()->AddKey(3.f,4.f);
            ASSERT_THAT(AreEqual(2,InvokeKeys(*EntryA,Curve)));
            EntryA->Origin=EAngelscriptFunctionBindingOrigin::Manual;
            const int32 FinderCount=A->GetTypeDatabase()->TypeFinders.Num();
            {
                FAngelscriptEngineScope Scope(*A);
                ASSERT_THAT(IsTrue(A->BindScriptTypes()));
            }
            ASSERT_THAT(AreEqual(FinderCount,A->GetTypeDatabase()->TypeFinders.Num()));
            ASSERT_THAT(IsTrue(A->GetBindState()->ClassFunctionBindings.FindChecked(Class).FindChecked(TEXT("GetNumKeys")).Origin==EAngelscriptFunctionBindingOrigin::Manual));
            ASSERT_THAT(IsTrue(EntryB->Origin==EAngelscriptFunctionBindingOrigin::Generated&&HostEntry->Origin==EAngelscriptFunctionBindingOrigin::Generated));
            ASSERT_THAT(AreEqual(0,A->GetBindState()->DirectCallbackExecutionCountForTesting));
            ASSERT_THAT(AreEqual(0,B->GetBindState()->DirectCallbackExecutionCountForTesting));
        }
        TEST_METHOD(ReflectedObjectUsagePreservesConstAndWorldContextShape)
        {
            FCurrentRuntime Runtime(*TestRunner);FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASAdapterProperties"));ASSERT_THAT(IsNotNull(Engine));
            auto& Database=*Engine->GetTypeDatabase();
            UClass* Library=UAngelscriptUhtCoverageTestLibrary::StaticClass();
            UFunction* ConstFunction=Library->FindFunctionByName(TEXT("GetCoverageValue"));
            UFunction* MutableFunction=Library->FindFunctionByName(TEXT("UnsafeDuringConstruction"));
            UFunction* Required=Library->FindFunctionByName(TEXT("RequiresWorldContext"));
            ASSERT_THAT(IsTrue(ConstFunction!=nullptr&&MutableFunction!=nullptr&&Required!=nullptr));
            FProperty* ConstTarget=FindFProperty<FProperty>(ConstFunction,TEXT("Target"));
            FProperty* MutableTarget=FindFProperty<FProperty>(MutableFunction,TEXT("Target"));
            ASSERT_THAT(IsTrue(ConstTarget!=nullptr&&MutableTarget!=nullptr&&ConstTarget->HasMetaData(TEXT("NativeConst"))));
            const auto ConstUsage=FAngelscriptTypeUsage::FromProperty(Database,ConstTarget);
            const auto MutableUsage=FAngelscriptTypeUsage::FromProperty(Database,MutableTarget);
            ASSERT_THAT(IsTrue(ConstUsage.IsValid()&&ConstUsage.bIsConst));
            ASSERT_THAT(IsTrue(MutableUsage.IsValid()&&!MutableUsage.bIsConst));
            auto HostType=FAngelscriptType::GetByClass(Database,UObject::StaticClass());ASSERT_THAT(IsTrue(HostType.IsValid()));
            FAngelscriptFunctionSignature ConstSignature(Database,HostType.ToSharedRef(),ConstFunction);
            FAngelscriptFunctionSignature WorldSignature(Database,HostType.ToSharedRef(),Required);
            ASSERT_THAT(IsTrue(ConstSignature.bAllTypesValid&&ConstSignature.bMixinReceiverMatched&&!ConstSignature.bStaticInScript));
            ASSERT_THAT(IsTrue(ConstSignature.Declaration.Contains(TEXT(") const"))));
            ASSERT_THAT(IsTrue(WorldSignature.bAllTypesValid));
            ASSERT_THAT(AreEqual(int8(0),WorldSignature.WorldContextArgument));
            ASSERT_THAT(AreEqual(2,WorldSignature.ArgumentTypes.Num()));
            ASSERT_THAT(AreEqual(FString(TEXT("__WorldContext()")),WorldSignature.ArgumentDefaults[0]));
        }
        TEST_METHOD(BindingOnlyConsumersCopyCustomFrozenCallableTable)
        {
            CustomCallbacks=0;
            UE::Angelscript::Private::FAngelscriptBindCollection Collection;FString Diagnostic;
            FAngelscriptBindRecord Record;Record.OwnerModule=TEXT("AngelscriptTest");Record.BindName=TEXT("Automation.CustomNativeMap");
            Record.Phase=EAngelscriptBindPhase::GeneratedBindings;Record.SourceFile=__FILE__;Record.SourceLine=__LINE__;Record.Callback=&RegisterCustomMap;
            ASSERT_THAT(IsTrue(Collection.Append(Record,Diagnostic)));ASSERT_THAT(IsTrue(Collection.Finalize(Diagnostic)));ASSERT_THAT(IsTrue(Collection.ExecuteToHost(Diagnostic),*Diagnostic));
            FAngelscriptBindingDiagnostic BindingDiagnostic;
            auto A=FAngelscriptEngine::CreateForBindings(Collection,BindingDiagnostic),B=FAngelscriptEngine::CreateForBindings(Collection,BindingDiagnostic);
            ASSERT_THAT(IsTrue(A.IsValid()&&B.IsValid(),*BindingDiagnostic.Message));
            UClass* Class=URuntimeFloatCurveMixinLibrary::StaticClass();
            const auto* Frozen=Collection.GetHostClassFunctionBindings().Find(Class);ASSERT_THAT(IsNotNull(Frozen));
            const auto* BMap=B->GetBindState()->ClassFunctionBindings.Find(Class);auto* AMap=A->GetBindState()->ClassFunctionBindings.Find(Class);
            ASSERT_THAT(IsTrue(AMap!=nullptr&&BMap!=nullptr&&AMap!=BMap&&AMap!=Frozen&&BMap!=Frozen));
            const auto* Entry=BMap->Find(TEXT("GetNumKeys"));ASSERT_THAT(IsNotNull(Entry));
            ASSERT_THAT(IsTrue(Entry->FunctionPointer.IsBound()&&Entry->FunctionCaller.IsBound()));
            FRuntimeFloatCurve Curve;Curve.GetRichCurve()->AddKey(2.f,8.f);
            ASSERT_THAT(AreEqual(1,InvokeKeys(*Entry,Curve)));
            AMap->Reset();ASSERT_THAT(AreEqual(1,BMap->Num()));ASSERT_THAT(AreEqual(1,Frozen->Num()));
            ASSERT_THAT(AreEqual(1,CustomCallbacks));
            ASSERT_THAT(IsTrue(Collection.ExecuteToHost(Diagnostic)));ASSERT_THAT(AreEqual(1,CustomCallbacks));
        }
    };
}
#endif
