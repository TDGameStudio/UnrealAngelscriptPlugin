#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "Core/AngelscriptEngine.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"
#include "Misc/ScopeExit.h"
#include "Containers/StringConv.h"
#include "StartAngelscriptHeaders.h"
#include "as_module.h"
#include "as_scriptengine.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace CompilerVirtualPathCoveragePrivate
{
static bool CompilePreparedModules(FAngelscriptEngine* Engine,ECompileType Type,const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules,ECompileResult& Result,int32& Count,bool)
{
    if(!Engine)return false;TArray<TSharedRef<FAngelscriptModuleDesc>> Compiled;
    auto* SDK=Engine->GetScriptEngine();const auto Previous=SDK->GetEngineProperty(asEP_AUTOMATIC_IMPORTS);
    SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,0);ON_SCOPE_EXIT{SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,Previous);};
    Result=Engine->CompileModules(Type,Modules,Compiled);Count=Compiled.Num();return Result==ECompileResult::FullyHandled||Result==ECompileResult::PartiallyHandled;
}
static asIScriptFunction* FindOriginalEntryByDecl(asIScriptModule& Module,const char* Declaration)
{
    if(!Declaration||FCStringAnsi::Strcmp(Declaration,"int Entry()"))return nullptr;asIScriptFunction* Found=nullptr;
    for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
    {
        auto* Function=Module.GetFunctionByIndex(Index);if(!Function||FCStringAnsi::Strcmp(Function->GetName(),"Entry")||Function->GetObjectType()||Function->GetParamCount()!=0||Function->GetReturnTypeId()!=asTYPEID_INT32)continue;
        const char* NS=Function->GetNamespace();if(NS&&*NS)continue;if(Found)return nullptr;Found=Function;
    }
    return Found;
}
static bool ExecuteIntFunction(FAngelscriptEngine* Engine,FName ModuleName,const FString& Declaration,int32& Out)
{
    if(!Engine||Declaration!=TEXT("int Entry()"))return false;const auto Module=Engine->GetModuleByModuleName(ModuleName.ToString());
    if(!Module.IsValid()||!Module->ScriptModule)return false;auto* Function=FindOriginalEntryByDecl(*Module->ScriptModule,"int Entry()");if(!Function)return false;
    auto* Context=Engine->GetScriptEngine()->CreateContext();if(!Context)return false;ON_SCOPE_EXIT{Context->Release();};
    if(Context->Prepare(Function)!=asSUCCESS||Context->Execute()!=asEXECUTION_FINISHED)return false;Out=int32(Context->GetReturnDWord());return true;
}
bool CompileMemorySource(FAngelscriptEngine* Engine, const FString& VirtualPath, FString Script)
{
	if (Engine == nullptr)
	{
		return false;
	}

	const FAngelscriptSource Source = FAngelscriptSource::FromMemorySource(VirtualPath, MoveTemp(Script));
	const FAngelscriptRawModuleBuildInput Inputs[] = { {&Source, false} };
	TArray<TSharedRef<FAngelscriptModuleDesc>> ModulesToCompile;
	FString BuildError;
	if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
		Inputs, nullptr, ModulesToCompile, BuildError))
	{
		return false;
	}
	if (ModulesToCompile.Num() == 0)
	{
		return false;
	}

	ECompileResult CompileResult = ECompileResult::Error;
	int32 CompiledModuleCount = 0;
	return CompilePreparedModules(
		Engine,
		ECompileType::SoftReloadOnly,
		ModulesToCompile,
		CompileResult,
		CompiledModuleCount,
		/*bSuppressCompileErrorLogs=*/ false);
}
struct FBindFixture_CompilerVirtualPathCoverageTests_CompilerVirtualPathCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void MemorySourceCompilesWithFullVirtualPathIdentity()
	{
		FString StartupDiagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(StartupDiagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*StartupDiagnostic));
        FAngelscriptEngine& Engine=*RuntimeOwner;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FString VirtualPath = TEXT("/Angelscript/Memory/Immediate/CompilerFullName.as");
		const FString ModuleName = TEXT("Angelscript.Memory.Immediate.CompilerFullName");

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName);
		};

		const bool bCompiled = CompileMemorySource(
			&Engine,
			VirtualPath,
			TEXT(R"(
int Entry()
		{
			return 37;
		}
)"));
		ASSERT_THAT(IsTrue(bCompiled, TEXT("Memory source with a full virtual path should compile")));

		TSharedPtr<FAngelscriptModuleDesc> Module = Engine.GetModule(ModuleName);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("Compiled memory source should publish a module descriptor")));

		ASSERT_THAT(AreEqual(ModuleName, Module->ModuleName, TEXT("Memory source module should use the full virtual path derived module name")));
		ASSERT_THAT(AreEqual(1, Module->Code.Num(), TEXT("Memory source module should contain one code section")));
		ASSERT_THAT(AreEqual(
			VirtualPath,
			Module->Code[0].VirtualPath,
			TEXT("Compiled memory source section should keep the full virtual path")));
		ASSERT_THAT(AreEqual(
			FString(),
			Module->Code[0].AbsoluteFilename,
			TEXT("Compiled memory source section should have no physical absolute filename")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("CompilerFullName.as")),
			Module->Code[0].RelativeFilename,
			TEXT("Compiled memory source section should keep provider-relative filename")));

		ASSERT_THAT(IsNotNull(Module->ScriptModule, TEXT("Compiled memory source should publish a backing AS module")));
		const auto EntryDeclarationUtf8 = StringCast<ANSICHAR>(TEXT("int Entry()"));
		asIScriptFunction* EntryFunction = FindOriginalEntryByDecl(*Module->ScriptModule,EntryDeclarationUtf8.Get());
		ASSERT_THAT(IsNotNull(EntryFunction, TEXT("Compiled memory source should expose Entry()")));
        TestRunner->AddInfo(FString::Printf(TEXT("ActualVirtualFunctionSection: boundEngine=%d;section=%s"),EntryFunction->GetEngine()!=nullptr,EntryFunction->GetScriptSectionName()?UTF8_TO_TCHAR(EntryFunction->GetScriptSectionName()):TEXT("<null>")));
		ASSERT_THAT(AreEqual(
			VirtualPath,
			FString(UTF8_TO_TCHAR(EntryFunction->GetScriptSectionName())),
			TEXT("AS compiler section name should use the full virtual path when no physical file exists")));

		int32 EntryResult = 0;
		const bool bExecuted = ExecuteIntFunction(&Engine, FName(*ModuleName), TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Compiled memory source should execute by module name")));
		ASSERT_THAT(AreEqual(37, EntryResult, TEXT("Compiled memory source should return the expected value")));

		}
	}
    void CurrentMemorySectionsStayWithTheirBoundRuntime()
    {
        FString Diagnostic;auto Alpha=FAngelscriptRuntimeTestOwner::Create(Diagnostic);ASSERT_THAT(IsTrue(bool(Alpha),*Diagnostic));if(!Alpha)return;
        auto Beta=FAngelscriptRuntimeTestOwner::Create(Diagnostic);ASSERT_THAT(IsTrue(bool(Beta),*Diagnostic));if(!Beta)return;
        const FString A=TEXT("/Angelscript/Memory/SectionAlpha/Answer.as"),B=TEXT("/Angelscript/Memory/SectionBeta/Answer.as");
        {
            FAngelscriptEngineScope Scope(*Alpha);
            ASSERT_THAT(IsTrue(CompileMemorySource(Alpha.Get(),TEXT("/Angelscript/Memory/SectionAlpha/Padding.as"),TEXT("int Entry(){return 1;}"))));
            ASSERT_THAT(IsTrue(CompileMemorySource(Alpha.Get(),A,TEXT("int Entry(){return 21;}"))));
        }
        {FAngelscriptEngineScope Scope(*Beta);ASSERT_THAT(IsTrue(CompileMemorySource(Beta.Get(),B,TEXT("int Entry(){return 22;}"))));}
        const auto MA=Alpha->GetModuleByModuleName(TEXT("Angelscript.Memory.SectionAlpha.Answer"));
        const auto MB=Beta->GetModuleByModuleName(TEXT("Angelscript.Memory.SectionBeta.Answer"));
        ASSERT_THAT(IsTrue(MA.IsValid()&&MA->ScriptModule&&MB.IsValid()&&MB->ScriptModule));if(!MA.IsValid()||!MB.IsValid())return;
        auto* FA=FindOriginalEntryByDecl(*MA->ScriptModule,"int Entry()");auto* FB=FindOriginalEntryByDecl(*MB->ScriptModule,"int Entry()");
        ASSERT_THAT(IsNotNull(FA));ASSERT_THAT(IsNotNull(FB));if(!FA||!FB)return;
        ASSERT_THAT(IsTrue(FA->GetEngine()==Alpha->GetScriptEngine()&&FB->GetEngine()==Beta->GetScriptEngine()));
        {FAngelscriptEngineScope Scope(*Beta);ASSERT_THAT(AreEqual(A,FString(UTF8_TO_TCHAR(FA->GetScriptSectionName()))));}
        {FAngelscriptEngineScope Scope(*Alpha);ASSERT_THAT(AreEqual(B,FString(UTF8_TO_TCHAR(FB->GetScriptSectionName()))));}
    }
    void CurrentMemoryExceptionKeepsVirtualPathAndAuthoredLine()
    {
        FString Diagnostic;auto Runtime=FAngelscriptRuntimeTestOwner::Create(Diagnostic);ASSERT_THAT(IsTrue(bool(Runtime),*Diagnostic));if(!Runtime)return;
        FAngelscriptEngineScope Scope(*Runtime);const FString Path=TEXT("/Angelscript/Memory/SectionException/Failure.as");
        ASSERT_THAT(IsTrue(CompileMemorySource(Runtime.Get(),Path,TEXT("int Entry()\n{\n int Zero=0;\n return 1/Zero;\n}\n"))));
        const auto Module=Runtime->GetModuleByModuleName(TEXT("Angelscript.Memory.SectionException.Failure"));ASSERT_THAT(IsTrue(Module.IsValid()&&Module->ScriptModule));if(!Module.IsValid())return;
        auto* Function=FindOriginalEntryByDecl(*Module->ScriptModule,"int Entry()");ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        auto* Context=Runtime->GetScriptEngine()->CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context)return;ON_SCOPE_EXIT{Context->Release();};
        ASSERT_THAT(AreEqual(asSUCCESS,Context->Prepare(Function)));ASSERT_THAT(AreEqual(asEXECUTION_EXCEPTION,Context->Execute()));
        int Column=0;const char* Section=nullptr;const int Row=Context->GetExceptionLineNumber(&Column,&Section);
        ASSERT_THAT(IsNotNull(Section));if(!Section)return;
        ASSERT_THAT(AreEqual(Path,FString(UTF8_TO_TCHAR(Section))));ASSERT_THAT(AreEqual(4,Row));ASSERT_THAT(IsTrue(Column>0));
    }
};

TEST_CASE("AngelscriptBind.NativeEngine.CompilerVirtualPathCoverage.MemorySourceCompilesWithFullVirtualPathIdentity", "[NativeEngine][CompilerVirtualPathCoverage]")
{
	FBindFixture_CompilerVirtualPathCoverageTests_CompilerVirtualPathCoverage_0 FixtureInstance;
	FixtureInstance.MemorySourceCompilesWithFullVirtualPathIdentity();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompilerVirtualPathCoverage.CurrentMemorySectionsStayWithTheirBoundRuntime", "[NativeEngine][CompilerVirtualPathCoverage]")
{
	FBindFixture_CompilerVirtualPathCoverageTests_CompilerVirtualPathCoverage_0 FixtureInstance;
	FixtureInstance.CurrentMemorySectionsStayWithTheirBoundRuntime();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompilerVirtualPathCoverage.CurrentMemoryExceptionKeepsVirtualPathAndAuthoredLine", "[NativeEngine][CompilerVirtualPathCoverage]")
{
	FBindFixture_CompilerVirtualPathCoverageTests_CompilerVirtualPathCoverage_0 FixtureInstance;
	FixtureInstance.CurrentMemoryExceptionKeepsVirtualPathAndAuthoredLine();
}

}
#endif
