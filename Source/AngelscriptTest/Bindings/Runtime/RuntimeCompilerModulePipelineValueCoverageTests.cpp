#include "CQTest.h"
#include "RuntimeCompilerNamespaceExecutionUtils.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerModulePipelineValueCoveragePrivate
{
using namespace CompilerNamespaceExecutionUtils;
    static asIScriptModule* BuildPipelineModule(FAutomationTestBase& Test,FCurrentCompilerSurfaceRuntime& Runtime,const char* Name,const FString& Source)
    {
        const FName ModuleName(UTF8_TO_TCHAR(Name));FAngelscriptCompileTraceSummary Summary;
        if(!CompileModuleWithSummary(&Runtime,ECompileType::FullReload,ModuleName,ModuleName.ToString()+TEXT(".as"),Source,true,Summary))return nullptr;
        if(!Test.TestEqual(TEXT("Exactly one original pipeline module compiles"),Summary.CompiledModuleCount,1))return nullptr;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Runtime.Runtime.CompiledOwner->GetScriptEngine());
        const auto Module=Owner->GetModuleByModuleName(ModuleName.ToString());auto* Backing=Module.IsValid()?Module->ScriptModule:nullptr;
        Test.TestNotNull(TEXT("Original pipeline module owns actual SDK code"),Backing);return Backing;
    }
    static asIScriptFunction* GetFunctionByDecl(FAutomationTestBase& Test,asIScriptModule& Module,const FString& Declaration)
    {
        const int ReturnType=Declaration==TEXT("int Entry()")?asTYPEID_INT32:Declaration==TEXT("float32 Entry()")?asTYPEID_FLOAT:0;
        if(!Test.TestTrue(TEXT("Pipeline keeps its exact original Entry signature"),ReturnType!=0))return nullptr;
        asIScriptFunction* Found=nullptr;
        for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
        {
            auto* Function=Module.GetFunctionByIndex(Index);if(!Function||FCStringAnsi::Strcmp(Function->GetName(),"Entry")||Function->GetObjectType()
                ||Function->GetParamCount()!=0||Function->GetReturnTypeId()!=ReturnType)continue;
            const char* NS=Function->GetNamespace();if(NS&&*NS)continue;if(Found){Test.AddError(TEXT("Original pipeline Entry signature is ambiguous"));return nullptr;}Found=Function;
        }
        Test.TestNotNull(TEXT("Original pipeline Entry metadata exists"),Found);return Found;
    }
inline bool ExecuteIntFunction(FAutomationTestBase& Test, FAngelscriptEngine& Engine, asIScriptFunction& Function, int32& OutValue)
{
	FAngelscriptEngineScope EngineScope(Engine);
	asIScriptContext* Context = Engine.CreateContext();
	if (Context == nullptr)
	{
		Test.AddError(TEXT("Failed to create Angelscript execution context"));
		return false;
	}

	const int PrepareResult = Context->Prepare(&Function);
	const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
	if (PrepareResult != asSUCCESS)
	{
		Test.AddError(FString::Printf(TEXT("Failed to prepare function (code %d)"), PrepareResult));
	}
	if (ExecuteResult != asEXECUTION_FINISHED)
	{
		Test.AddError(FString::Printf(TEXT("Failed to execute function (code %d)"), ExecuteResult));
	}

	if (PrepareResult == asSUCCESS && ExecuteResult == asEXECUTION_FINISHED)
	{
		OutValue = static_cast<int32>(Context->GetReturnDWord());
	}

	Context->Release();
	return PrepareResult == asSUCCESS && ExecuteResult == asEXECUTION_FINISHED;
}
TEST_CLASS_WITH_FLAGS(CompilerModulePipelineValueCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(CompilerModulePipelineVariableScopes)
	{
		FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler pipeline fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		asIScriptModule* Module = BuildPipelineModule(
			*TestRunner,
			Runtime,
			"CompilerVariableScopes",
			TEXT("int Entry() { int Outer = 1; { int Inner = 2; Outer += Inner; } return Outer; }"));
		if (Module == nullptr)
		{
			return;
		}

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, *Module, TEXT("int Entry()"));
		if (Function == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(Function->GetVarCount() >= 2, TEXT("Compiled function should report local variables for scoped declarations")));

		const char* FirstVarName = nullptr;
		Function->GetVar(0, &FirstVarName, nullptr);
		ASSERT_THAT(IsNotNull(FirstVarName, TEXT("Compiler should record the first local variable name")));
		}
	}

	TEST_METHOD(CompilerModulePipelineFunctionCalls)
	{
		FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler pipeline fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		asIScriptModule* Module = BuildPipelineModule(
			*TestRunner,
			Runtime,
			"CompilerFunctionCalls",
			TEXT("int Add(int A, int B) { return A + B; } int Entry() { return Add(7, 5); }"));
		if (Module == nullptr)
		{
			return;
		}

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, *Module, TEXT("int Entry()"));
		if (Function == nullptr)
		{
			return;
		}

		int32 Result = 0;
		if (!ExecuteIntFunction(*TestRunner, Engine, *Function, Result))
		{
			return;
		}

		ASSERT_THAT(AreEqual(12, Result, TEXT("Compiler should generate callable bytecode for function invocations")));
		}
	}

	TEST_METHOD(CompilerModulePipelineTypeConversions)
	{
		FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler pipeline fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		asIScriptModule* Module = BuildPipelineModule(
			*TestRunner,
			Runtime,
			"CompilerTypeConversions",
			TEXT("float32 Entry() { int Value = 7; return float32(Value); }"));
		if (Module == nullptr)
		{
			return;
		}

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, *Module, TEXT("float32 Entry()"));
		if (Function == nullptr)
		{
			return;
		}

		asIScriptContext* Context = Engine.CreateContext();
		ASSERT_THAT(IsNotNull(Context, TEXT("Compiler conversion test should create a script context")));

		const int PrepareResult = Context->Prepare(Function);
		const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
		const float Result = Context->GetReturnFloat();
		Context->Release();

		ASSERT_THAT(AreEqual(asSUCCESS, PrepareResult, TEXT("Compiler conversion test should prepare successfully")));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, ExecuteResult, TEXT("Compiler conversion test should execute successfully")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, 7.0f), TEXT("Compiler should emit a numeric conversion that preserves the value")));
		}
	}

	TEST_METHOD(NegativeAndFloat64ConversionsProduceExecutableBytecode)
	{
		FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler pipeline fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		asIScriptModule* Module = BuildPipelineModule(
			*TestRunner,
			Runtime,
			"CompilerTypeConversionsNegativeAndFloat64Conversions",
			TEXT("int Entry() { float32 A = -3.75f; float64 B = 9.25; int FromA = int(A); int FromB = int(B); return (FromA + 10) * 100 + FromB; }"));
		if (Module == nullptr)
		{
			return;
		}

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, *Module, TEXT("int Entry()"));
		if (Function == nullptr)
		{
			return;
		}

		int32 Result = 0;
		if (!ExecuteIntFunction(*TestRunner, Engine, *Function, Result))
		{
			return;
		}

		ASSERT_THAT(AreEqual(709, Result, TEXT("Compiler type conversion test should truncate both float32 negatives and float64 positives toward zero")));

		asUINT BytecodeLength = 0;
		asDWORD* Bytecode = Function->GetByteCode(&BytecodeLength);
		ASSERT_THAT(IsNotNull(Bytecode, TEXT("Compiler type conversion test should expose generated bytecode")));
		ASSERT_THAT(IsTrue(BytecodeLength > 0, TEXT("Compiler type conversion test should emit at least one bytecode instruction")));

		}
	}
};
}
#endif
