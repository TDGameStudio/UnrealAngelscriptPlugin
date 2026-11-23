#include "CQTest.h"
#include "RuntimeCompilerNamespaceExecutionUtils.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerBytecodeRoundtripCoveragePrivate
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
        const int ReturnType=(Declaration==TEXT("int Entry()")||Declaration==TEXT("int Entry(int)"))?asTYPEID_INT32:0;
        if(!Test.TestTrue(TEXT("Pipeline keeps its exact original Entry signature"),ReturnType!=0))return nullptr;
        asIScriptFunction* Found=nullptr;
        for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
        {
            auto* Function=Module.GetFunctionByIndex(Index);if(!Function||FCStringAnsi::Strcmp(Function->GetName(),"Entry")||Function->GetObjectType()
                ||Function->GetParamCount()!=(Declaration==TEXT("int Entry(int)")?1u:0u)||Function->GetReturnTypeId()!=ReturnType)continue;
            if(Function->GetParamCount()){int Type=0;asDWORD Flags=0;if(Function->GetParam(0,&Type,&Flags)!=asSUCCESS||Type!=asTYPEID_INT32||(Flags&~asDWORD(asTM_CONST)))continue;}
            const char* NS=Function->GetNamespace();if(NS&&*NS)continue;if(Found){Test.AddError(TEXT("Original pipeline Entry signature is ambiguous"));return nullptr;}Found=Function;
        }
        Test.TestNotNull(TEXT("Original pipeline Entry metadata exists"),Found);return Found;
    }
	static bool FindLastBytecodeOpcode(const asDWORD* Bytecode, asUINT BytecodeLength, asBYTE& OutOpcode)
	{
		if (Bytecode == nullptr || BytecodeLength == 0)
		{
			return false;
		}

		asUINT Cursor = 0;
		asBYTE LastOpcode = 0;
		while (Cursor < BytecodeLength)
		{
			const asBYTE Opcode = *reinterpret_cast<const asBYTE*>(&Bytecode[Cursor]);
			const int InstructionSize = asBCTypeSize[asBCInfo[Opcode].type];
			if (InstructionSize <= 0 || Cursor + static_cast<asUINT>(InstructionSize) > BytecodeLength)
			{
				return false;
			}

			LastOpcode = Opcode;
			Cursor += static_cast<asUINT>(InstructionSize);
		}

		OutOpcode = LastOpcode;
		return true;
	}
TEST_CLASS_WITH_FLAGS(CompilerBytecodeRoundtripCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(BytecodeGeneration)
	{
		FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler bytecode fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		asIScriptModule* Module = BuildPipelineModule(
			*TestRunner,
			Runtime,
			"CompilerBytecodeGeneration",
			TEXT("int Entry() { int A = 1; int B = 2; return A + B; }"));
		if (Module == nullptr)
		{
			return;
		}

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, *Module, TEXT("int Entry()"));
		if (Function == nullptr)
		{
			return;
		}

		asUINT BytecodeLength = 0;
		asDWORD* Bytecode = Function->GetByteCode(&BytecodeLength);
		ASSERT_THAT(IsNotNull(Bytecode, TEXT("Compiled function should expose a bytecode buffer")));
		ASSERT_THAT(IsTrue(BytecodeLength > 0, TEXT("Compiled function should emit at least one bytecode instruction")));
		}
	}

	TEST_METHOD(BytecodeExecutionAndRetBoundary)
	{
		FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler bytecode fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		asIScriptModule* Module = BuildPipelineModule(
			*TestRunner,
			Runtime,
			"CompilerBytecodeExecutionAndRetBoundary",
			TEXT("int Entry(int A) { int B = 2; return A + B; }"));
		if (Module == nullptr)
		{
			return;
		}

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, *Module, TEXT("int Entry(int)"));
		if (Function == nullptr)
		{
			return;
		}

		asIScriptContext* Context = Engine.CreateContext();
		ASSERT_THAT(IsNotNull(Context, TEXT("Compiler bytecode boundary test should create a script context")));

		const int PrepareResult = Context->Prepare(Function);
		const int SetArgResult = PrepareResult == asSUCCESS ? Context->SetArgDWord(0, 1) : PrepareResult;
		const int ExecuteResult = SetArgResult == asSUCCESS ? Context->Execute() : SetArgResult;
		const int32 Result = ExecuteResult == asEXECUTION_FINISHED ? static_cast<int32>(Context->GetReturnDWord()) : 0;
		Context->Release();

		ASSERT_THAT(AreEqual(asSUCCESS, PrepareResult, TEXT("Compiler bytecode boundary test should prepare successfully")));
		ASSERT_THAT(AreEqual(asSUCCESS, SetArgResult, TEXT("Compiler bytecode boundary test should accept the integer argument")));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, ExecuteResult, TEXT("Compiler bytecode boundary test should execute successfully")));
		ASSERT_THAT(AreEqual(3, Result, TEXT("Compiler bytecode boundary test should execute the compiled arithmetic function")));

		asUINT BytecodeLength = 0;
		asDWORD* Bytecode = Function->GetByteCode(&BytecodeLength);
		ASSERT_THAT(IsNotNull(Bytecode, TEXT("Compiler bytecode boundary test should expose a bytecode buffer")));
		ASSERT_THAT(IsTrue(BytecodeLength > 1, TEXT("Compiler bytecode boundary test should emit more than one dword")));

		const asBYTE FirstOpcode = *reinterpret_cast<const asBYTE*>(&Bytecode[0]);
		ASSERT_THAT(AreNotEqual(static_cast<int32>(asBC_RET), static_cast<int32>(FirstOpcode), TEXT("Compiler bytecode boundary test should not begin with RET")));

		asBYTE LastOpcode = 0;
		ASSERT_THAT(IsTrue(FindLastBytecodeOpcode(Bytecode, BytecodeLength, LastOpcode), TEXT("Compiler bytecode boundary test should walk the bytecode to a valid end boundary")));
		ASSERT_THAT(AreEqual(static_cast<int32>(asBC_RET), static_cast<int32>(LastOpcode), TEXT("Compiler bytecode boundary test should end with RET")));
		}
	}
};
}
#endif
