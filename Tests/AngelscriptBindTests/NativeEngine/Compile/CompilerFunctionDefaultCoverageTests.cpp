#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "Core/AngelscriptEngine.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Containers/StringConv.h"
#include "StartAngelscriptHeaders.h"
#include "as_module.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace CompilerFunctionDefaultCoveragePrivate
{
struct FAngelscriptCompileTraceSummary
{
    bool bUsedPreprocessor=false,bCompileSucceeded=false;ECompileResult CompileResult=ECompileResult::Error;
    TArray<FAngelscriptEngine::FDiagnostic> Diagnostics;
};
static bool CompileModuleWithSummary(FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary)
{
    Summary={};if(!Engine)return false;
    if(Type!=ECompileType::SoftReloadOnly||UsePreprocessor)return false;
    Engine->ResetDiagnostics();auto Module=MakeShared<FAngelscriptModuleDesc>();Module->ModuleName=ModuleName.ToString();
    auto& Section=Module->Code.AddDefaulted_GetRef();Section.RelativeFilename=FPaths::Combine(TEXT("Automation"),Filename);
    Section.AbsoluteFilename=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("AgentTemp/ue-integration/native-function-defaults"),Filename);
    Section.Code=Source;Section.CodeHash=static_cast<int64>(FCrc::StrCrc32(*Source));Module->CodeHash=Section.CodeHash;
    int32 TargetPreprocessCalls=0;
    const auto Hook=FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
    {if(Event.Type!=EAngelscriptCompilationEventType::PreprocessPostProcessCode)return;for(const auto& File:Event.PreprocessorSummary.Files)if(File.ModuleName==ModuleName.ToString())++TargetPreprocessCalls;});
    ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
    auto* SDK=Engine->GetScriptEngine();
    const auto Previous=SDK->GetEngineProperty(asEP_AUTOMATIC_IMPORTS);SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,0);
    ON_SCOPE_EXIT{SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,Previous);};
    TArray<TSharedRef<FAngelscriptModuleDesc>> Compiled;
    Summary.CompileResult=Engine->CompileModules(Type,{Module},Compiled);
    Summary.bUsedPreprocessor=TargetPreprocessCalls>0;
    Summary.bCompileSucceeded=Summary.CompileResult==ECompileResult::FullyHandled||Summary.CompileResult==ECompileResult::PartiallyHandled;
    for(const auto& Pair:Engine->Diagnostics)Summary.Diagnostics.Append(Pair.Value.Diagnostics);
    return Summary.bCompileSucceeded;
}
static asIScriptFunction* FindPlainIntSignature(asIScriptModule& Module,const char* Name,asUINT Count)
{
    asIScriptFunction* Found=nullptr;
    for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
    {
        auto* Function=Module.GetFunctionByIndex(Index);if(!Function||FCStringAnsi::Strcmp(Function->GetName(),Name)
            ||Function->GetObjectType()||Function->GetReturnTypeId()!=asTYPEID_INT32||Function->GetParamCount()!=Count)continue;
        const char* NS=Function->GetNamespace();if(NS&&*NS)continue;bool Matches=true;
        for(asUINT Param=0;Param<Count;++Param){int Type=0;asDWORD Flags=0;Matches&=Function->GetParam(Param,&Type,&Flags)==asSUCCESS&&Type==asTYPEID_INT32&&!(Flags&~asDWORD(asTM_CONST));}
        if(!Matches)continue;if(Found)return nullptr;Found=Function;
    }
    return Found;
}
static asIScriptFunction* GetFunctionByDecl(FAutomationTestBase& Test,asIScriptModule& Module,const FString& Declaration)
{
    if(!Test.TestEqual(TEXT("Original default metadata exact declaration"),Declaration,FString(TEXT("int SumWithDefaults(int, int, int)"))))return nullptr;
    auto* Function=FindPlainIntSignature(Module,"SumWithDefaults",3);Test.TestNotNull(TEXT("Original three-int function metadata is published"),Function);return Function;
}
static bool ExecuteIntFunction(FAngelscriptEngine* Engine,FName ModuleName,const FString& Declaration,int32& Out)
{
    if(!Engine||Declaration!=TEXT("int Entry()"))return false;const auto Module=Engine->GetModuleByModuleName(ModuleName.ToString());
    if(!Module.IsValid()||!Module->ScriptModule)return false;auto* Function=FindPlainIntSignature(*Module->ScriptModule,"Entry",0);if(!Function)return false;
    auto* Context=Engine->GetScriptEngine()->CreateContext();if(!Context)return false;ON_SCOPE_EXIT{Context->Release();};
    if(Context->Prepare(Function)!=asSUCCESS||Context->Execute()!=asEXECUTION_FINISHED)return false;Out=int32(Context->GetReturnDWord());return true;
}
namespace CompilerFunctionDefaultTest
{
	static const FName ModuleName(TEXT("Tests.Compiler.FunctionDefaultMetadataRoundTrip"));
	static const FString ScriptFilename(TEXT("Tests/Compiler/FunctionDefaultMetadataRoundTrip.as"));

	bool VerifyParamMetadata(
		FAutomationTestBase& Test,
		asIScriptFunction& Function,
		const asUINT ParamIndex,
		const TCHAR* ExpectedName,
		const TCHAR* ExpectedDefaultArg)
	{
		const char* RawName = nullptr;
		const char* RawDefaultArg = reinterpret_cast<const char*>(1);
		const int Result = Function.GetParam(ParamIndex, nullptr, nullptr, &RawName, &RawDefaultArg);

		FNoDiscardAsserter LocalAssert(Test);
		bool bPassed = true;
		bPassed &= LocalAssert.AreEqual(
			static_cast<int32>(asSUCCESS),
			Result,
			*FString::Printf(TEXT("Function default metadata round-trip should inspect parameter %u successfully"), static_cast<uint32>(ParamIndex)));

		const FString ActualName = RawName != nullptr ? FString(UTF8_TO_TCHAR(RawName)) : FString();
		bPassed &= LocalAssert.AreEqual(
			FString(ExpectedName),
			ActualName,
			*FString::Printf(TEXT("Function default metadata round-trip should preserve parameter %u name"), static_cast<uint32>(ParamIndex)));

		if (ExpectedDefaultArg == nullptr)
		{
			bPassed &= LocalAssert.IsTrue(
				RawDefaultArg == nullptr,
				*FString::Printf(TEXT("Function default metadata round-trip should keep parameter %u without a defaultArg"), static_cast<uint32>(ParamIndex)));
		}
		else
		{
			bPassed &= LocalAssert.IsNotNull(
				RawDefaultArg,
				*FString::Printf(TEXT("Function default metadata round-trip should expose a defaultArg for parameter %u"), static_cast<uint32>(ParamIndex)));
			if (RawDefaultArg != nullptr)
			{
				bPassed &= LocalAssert.AreEqual(
					FString(ExpectedDefaultArg),
					FString(UTF8_TO_TCHAR(RawDefaultArg)),
					*FString::Printf(TEXT("Function default metadata round-trip should preserve parameter %u defaultArg text"), static_cast<uint32>(ParamIndex)));
			}
		}

		return bPassed;
	}
}
struct FBindFixture_CompilerFunctionDefaultCoverageTests_CompilerFunctionDefaultCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void FunctionDefaultMetadataRoundTrip()
	{


		const FString ScriptSource = TEXT(R"AS(
	int SumWithDefaults(int Required, int Value = 21, int Extra = 7)
	{
		return Required + Value + Extra;
	}

	int Entry()
	{
		return SumWithDefaults(14);
	}
	)AS");

        FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*CompilerFunctionDefaultTest::ModuleName.ToString());
		};

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			CompilerFunctionDefaultTest::ModuleName,
			CompilerFunctionDefaultTest::ScriptFilename,
			ScriptSource,
			false,
			Summary);

		ASSERT_THAT(IsTrue(
			bCompiled,
			TEXT("Function default metadata round-trip should compile successfully")));
		ASSERT_THAT(IsFalse(
			Summary.bUsedPreprocessor,
			TEXT("Function default metadata round-trip should stay on the plain-source path without the preprocessor")));
		ASSERT_THAT(IsTrue(
			Summary.bCompileSucceeded,
			TEXT("Function default metadata round-trip should mark compile succeeded in the summary")));
		ASSERT_THAT(AreEqual(
			0,
			Summary.Diagnostics.Num(),
			TEXT("Function default metadata round-trip should keep diagnostics empty")));
		if (!bCompiled)
		{
			return;
		}

		int32 EntryResult = 0;
		const bool bExecuted = ExecuteIntFunction(
			&Engine,
			CompilerFunctionDefaultTest::ModuleName,
			TEXT("int Entry()"),
			EntryResult);
		ASSERT_THAT(IsTrue(
			bExecuted,
			TEXT("Function default metadata round-trip should execute Entry successfully")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(
				42,
				EntryResult,
				TEXT("Function default metadata round-trip should honor omitted default arguments at runtime")));
		}

		const TSharedPtr<FAngelscriptModuleDesc> ModuleDesc = Engine.GetModuleByModuleName(
			CompilerFunctionDefaultTest::ModuleName.ToString());
		if (!this->Assert.IsTrue(
				ModuleDesc.IsValid(),
				TEXT("Function default metadata round-trip should register the module by name")))
		{
			return;
		}

		if (!this->Assert.IsNotNull(
				ModuleDesc->ScriptModule,
				TEXT("Function default metadata round-trip should expose the compiled script module")))
		{
			return;
		}

		asIScriptFunction* SumWithDefaults = GetFunctionByDecl(
			*TestRunner,
			*ModuleDesc->ScriptModule,
			TEXT("int SumWithDefaults(int, int, int)"));
		if (!this->Assert.IsNotNull(
				SumWithDefaults,
				TEXT("Function default metadata round-trip should resolve SumWithDefaults by its exact declaration")))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			3,
			static_cast<int32>(SumWithDefaults->GetParamCount()),
			TEXT("Function default metadata round-trip should keep the exact parameter count")));
		CompilerFunctionDefaultTest::VerifyParamMetadata(
			*TestRunner,
			*SumWithDefaults,
			0,
			TEXT("Required"),
			nullptr);
		CompilerFunctionDefaultTest::VerifyParamMetadata(
			*TestRunner,
			*SumWithDefaults,
			1,
			TEXT("Value"),
			TEXT("21"));
		CompilerFunctionDefaultTest::VerifyParamMetadata(
			*TestRunner,
			*SumWithDefaults,
			2,
			TEXT("Extra"),
			TEXT("7"));

		}

	}
};

TEST_CASE("AngelscriptBind.NativeEngine.CompilerFunctionDefaultCoverage.FunctionDefaultMetadataRoundTrip", "[NativeEngine][CompilerFunctionDefaultCoverage]")
{
	FBindFixture_CompilerFunctionDefaultCoverageTests_CompilerFunctionDefaultCoverage_0 FixtureInstance;
	FixtureInstance.FunctionDefaultMetadataRoundTrip();
}

}
#endif
