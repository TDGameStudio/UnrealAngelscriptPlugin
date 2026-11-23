#include "CQTest.h"
#include "RuntimeCompilerNamespaceExecutionUtils.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerModuleInspectionCoveragePrivate
{
using namespace CompilerNamespaceExecutionUtils;
    static asIScriptModule* BuildOriginalInspectionModule(FAutomationTestBase& Test,FCurrentCompilerSurfaceRuntime& Runtime,const char* Name,const FString& Source)
    {
        const FName ModuleName(UTF8_TO_TCHAR(Name));const FString Filename=ModuleName.ToString()+TEXT(".as");
        FAngelscriptCompileTraceSummary Summary;
        if(!CompileModuleWithSummary(&Runtime,ECompileType::FullReload,ModuleName,Filename,Source,true,Summary))return nullptr;
        if(!Test.TestEqual(TEXT("Exactly one requested inspection module compiles"),Summary.CompiledModuleCount,1))return nullptr;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Runtime.Runtime.CompiledOwner->GetScriptEngine());
        const auto Module=Owner->GetModuleByModuleName(ModuleName.ToString());
        auto* Backing=Module.IsValid()?Module->ScriptModule:nullptr;
        Test.TestNotNull(TEXT("Original inspection module owns actual SDK code"),Backing);return Backing;
    }
    static asIScriptFunction* FindOriginalInspectionFunction(FAutomationTestBase& Test,asIScriptModule& Module,const FString& Declaration)
    {
        if(!Test.TestEqual(TEXT("Inspection preserves its original requested signature"),Declaration,FString(TEXT("int SumWithDefault(int, int)"))))return nullptr;
        asIScriptFunction* Found=nullptr;
        for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
        {
            auto* Candidate=Module.GetFunctionByIndex(Index);
            if(!Candidate||FCStringAnsi::Strcmp(Candidate->GetName(),"SumWithDefault")||Candidate->GetObjectType()
                ||Candidate->GetReturnTypeId()!=asTYPEID_INT32||Candidate->GetParamCount()!=2)continue;
            const char* NS=Candidate->GetNamespace();if(NS&&*NS)continue;
            int First=0,Second=0;asDWORD FirstFlags=0,SecondFlags=0;
            if(Candidate->GetParam(0,&First,&FirstFlags)<0||Candidate->GetParam(1,&Second,&SecondFlags)<0
                ||First!=asTYPEID_INT32||Second!=asTYPEID_INT32||(FirstFlags&~asDWORD(asTM_CONST))||(SecondFlags&~asDWORD(asTM_CONST)))continue;
            Test.AddInfo(FString::Printf(TEXT("ActualInspectionValueParameters: first=%d;second=%d;firstFlags=%u;secondFlags=%u"),First,Second,FirstFlags,SecondFlags));
            if(Found){Test.AddError(TEXT("Original inspection signature is ambiguous"));return nullptr;}Found=Candidate;
        }
        Test.TestNotNull(TEXT("Original inspection exact int signature is published"),Found);return Found;
    }
TEST_CLASS_WITH_FLAGS(CompilerModuleInspectionCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ModuleFunctionInspection)
	{
        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler module-inspection fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
	{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		asIScriptModule* Module = BuildOriginalInspectionModule(
			*TestRunner,
			Runtime,
			"CompilerModuleFunctionInspection",
			TEXT(R"(
	int SumWithDefault(int Value = 21, int Extra = 21)
	{
		return Value + Extra;
	}

	int Entry()
	{
		return SumWithDefault();
	}
	)"));
		if (!this->Assert.IsNotNull(Module, TEXT("Fallback compiler inspection module should build")))
		{
			return;
		}

		asIScriptFunction* SumWithDefault = FindOriginalInspectionFunction(*TestRunner, *Module, TEXT("int SumWithDefault(int, int)"));
		if (!this->Assert.IsNotNull(SumWithDefault, TEXT("Compiled module should expose SumWithDefault")))
		{
			return;
		}

		ASSERT_THAT(AreEqual(2, static_cast<int32>(SumWithDefault->GetParamCount()), TEXT("Compiled module should expose exactly two parameters for SumWithDefault")));

		int32 Result = 0;
		if (!this->Assert.IsTrue(ExecuteIntFunction(&Runtime, TEXT("CompilerModuleFunctionInspection"), TEXT("int Entry()"), Result), TEXT("Compiled inspection module entry should execute")))
		{
			return;
		}

		ASSERT_THAT(AreEqual(42, Result, TEXT("Compiled inspection module should preserve executable default values")));
	}
	}
};
}
#endif
