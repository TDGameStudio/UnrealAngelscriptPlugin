#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Misc/Crc.h"
#if WITH_ANGELSCRIPT_TESTS
namespace OriginalPrimitiveTypeCoveragePrivate
{
using FAngelscriptCompileTraceDiagnosticSummary=FAngelscriptEngine::FDiagnostic;
struct FAngelscriptCompileTraceSummary
{
    bool bUsedPreprocessor=false,bCompileSucceeded=false;ECompileType CompileType=ECompileType::Initial;ECompileResult CompileResult=ECompileResult::Error;
    int32 ModuleDescCount=0,CompiledModuleCount=0;TArray<FString> ModuleNames;TArray<FAngelscriptCompileTraceDiagnosticSummary> Diagnostics;
};
static bool CompileModuleWithSummary(FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors=false)
{
    Summary={};Summary.CompileType=Type;if(!Engine)return false;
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
    TArray<TSharedRef<FAngelscriptModuleDesc>> Inputs={Module};Summary.ModuleDescCount=Inputs.Num();for(const auto& Input:Inputs)Summary.ModuleNames.Add(Input->ModuleName);
    const auto Verbosity=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Verbosity);};
    Summary.CompileResult=Engine->CompileModules(Type,Inputs,Compiled);Summary.CompiledModuleCount=Compiled.Num();
    Summary.bUsedPreprocessor=TargetPreprocessCalls>0;
    Summary.bCompileSucceeded=Summary.CompileResult==ECompileResult::FullyHandled||Summary.CompileResult==ECompileResult::PartiallyHandled;
    for(const auto& Pair:Engine->Diagnostics)Summary.Diagnostics.Append(Pair.Value.Diagnostics);
    return Summary.bCompileSucceeded;
}
struct FScopedAngelscriptModule
{
    FAngelscriptEngine& Engine;FString Name;asIScriptModule* Module=nullptr;
    FScopedAngelscriptModule(FAutomationTestBase& Test,FAngelscriptEngine& InEngine,const TCHAR* InName,const FString& Source)
        :Engine(InEngine),Name(InName)
    {
        FAngelscriptCompileTraceSummary Summary;
        if(!Test.TestTrue(TEXT("Whole original primitive source actually compiles"),CompileModuleWithSummary(&Engine,ECompileType::SoftReloadOnly,FName(InName),Name+TEXT(".as"),Source,false,Summary)))return;
        const auto Published=Engine.GetModuleByModuleName(Name);
        if(Test.TestTrue(TEXT("Original primitive module is published"),Published.IsValid()&&Published->ScriptModule))Module=Published->ScriptModule;
    }
    ~FScopedAngelscriptModule(){Engine.DiscardModule(*Name);}
    bool IsValid()const{return Module!=nullptr;}
    asIScriptModule& GetModule()const{check(Module);return *Module;}
};
struct FAngelscriptTestExecutor : AngelscriptBoundValueTest::FBoundValueVmInvoker
{
    FAngelscriptTestExecutor(FAutomationTestBase& Test,FAngelscriptEngine& Engine,asIScriptModule& Module,const TCHAR* Declaration)
        :FBoundValueVmInvoker(Test,Module,Declaration)
    {Test.TestTrue(TEXT("Original primitive execution uses its exact Runtime SDK"),Engine.GetScriptEngine()==Module.GetEngine());}
    template<typename T>T ExecuteAndGet(T Fallback){return CallAndReturn<T>(Fallback);}
};
inline bool ExecuteAndExpectInt(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	int32 Expected)
{
	Test.AddInfo(FString(CaseLabel));
	FAngelscriptTestExecutor Executor(Test, Engine, Module, FunctionDecl);
	if (!Executor.IsValid())
	{
		return false;
	}
	const int32 Actual = Executor.ExecuteAndGet<int32>(INDEX_NONE);
	return Test.TestEqual(
		*FString::Printf(TEXT("%s (decl=%s)"), *FString(CaseLabel), FunctionDecl),
		Actual,
		Expected);
}

inline bool ExpectGlobalInt(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	int32 Expected)
{
	return ExecuteAndExpectInt(
		Test, Engine, Module, FunctionDecl, CaseLabel, Expected);
}
struct FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void PrimitiveAndEnum()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypePrimitiveAndEnum"),
			TEXT("enum EState { Idle = 2, Running = 4 } int Run() { bool bFlag = true; float Value = 1.5f + 2.5f; return (bFlag ? 1 : 0) + int(Value) + int(EState::Running); }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Primitive and enum math should preserve the expected result"), 9);
	}

	void Bool()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeBool"),
			TEXT("int Run() { bool A = true; bool B = false; return (A && !B) ? 1 : 0; }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Bool expressions should preserve logical truthiness"), 1);
	}

	void Bool_LogicMatrix()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeBoolLogicMatrix"),
			TEXT("int Run() { bool A = true; bool B = false; return (A && B ? 1000 : 0) + (A || B ? 100 : 0) + (!A ? 10 : 0) + (!B ? 1 : 0); }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Bool logic matrix should preserve &&, ||, and ! semantics across the false path"), 101);
	}

	void Int8()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeInt8"),
			TEXT("int Run() { int8 A = 100; int8 B = 50; return int(A + B); }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Int8 arithmetic should survive promotion back to int"), 150);
	}

	void Int8_SignAndBounds()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeInt8SignAndBounds"),
			TEXT("int Run() { int8 Negative = -1; int8 MinValue = -128; int8 MaxValue = 127; return (Negative < 0 ? 1000 : 0) + (int(Negative) == -1 ? 100 : 0) + (int(MinValue) == -128 ? 10 : 0) + (int(MaxValue) == 127 ? 1 : 0); }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Int8 negative literals and boundary promotions should preserve signed semantics"), 1111);
	}

	void Bits()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeBits"),
			TEXT("int Run() { int A = 0x0F; int B = 0xF0; return ((A | B) == 0xFF && (A & B) == 0 && (A ^ B) == 0xFF) ? 1 : 0; }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Bitwise operations should preserve expected masks"), 1);
	}

	void Enum()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeEnum"),
			TEXT("enum Color { Red, Green, Blue } int Run() { Color Value = Color::Green; return int(Value); }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Enums should preserve ordinal values"), 1);
	}

	void Enum_ExplicitValueMatrix()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeEnumExplicitValueMatrix"),
			TEXT("enum Status { Negative = -4, Sparse = 20, SparsePlusOne = 21, AliasSparse = 20, FlagA = 1, FlagB = 4 } int Run() { return (int(Status::Sparse) + int(Status::SparsePlusOne) - int(Status::Negative)) * 100 + int(Status::AliasSparse) + (int(Status::FlagA) | int(Status::FlagB)); }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Explicit enum values should preserve negative, sparse, alias, and bitwise-composed constants"), 4525);
	}

	void Auto()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeAuto"),
			TEXT("int Run() { auto Value = 42; return Value; }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Auto should infer integer literal types"), 42);
	}
};

TEST_CASE("AngelscriptBind.Bindings.OriginalPrimitiveTypeCoverage.PrimitiveAndEnum", "[Bindings][OriginalPrimitiveTypeCoverage]")
{
	FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 FixtureInstance;
	FixtureInstance.PrimitiveAndEnum();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalPrimitiveTypeCoverage.Bool", "[Bindings][OriginalPrimitiveTypeCoverage]")
{
	FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 FixtureInstance;
	FixtureInstance.Bool();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalPrimitiveTypeCoverage.Bool_LogicMatrix", "[Bindings][OriginalPrimitiveTypeCoverage]")
{
	FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 FixtureInstance;
	FixtureInstance.Bool_LogicMatrix();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalPrimitiveTypeCoverage.Int8", "[Bindings][OriginalPrimitiveTypeCoverage]")
{
	FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 FixtureInstance;
	FixtureInstance.Int8();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalPrimitiveTypeCoverage.Int8_SignAndBounds", "[Bindings][OriginalPrimitiveTypeCoverage]")
{
	FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 FixtureInstance;
	FixtureInstance.Int8_SignAndBounds();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalPrimitiveTypeCoverage.Bits", "[Bindings][OriginalPrimitiveTypeCoverage]")
{
	FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 FixtureInstance;
	FixtureInstance.Bits();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalPrimitiveTypeCoverage.Enum", "[Bindings][OriginalPrimitiveTypeCoverage]")
{
	FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 FixtureInstance;
	FixtureInstance.Enum();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalPrimitiveTypeCoverage.Enum_ExplicitValueMatrix", "[Bindings][OriginalPrimitiveTypeCoverage]")
{
	FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 FixtureInstance;
	FixtureInstance.Enum_ExplicitValueMatrix();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalPrimitiveTypeCoverage.Auto", "[Bindings][OriginalPrimitiveTypeCoverage]")
{
	FBindFixture_RuntimeOriginalPrimitiveTypeCoverageTests_OriginalPrimitiveTypeCoverage_0 FixtureInstance;
	FixtureInstance.Auto();
}

}
#endif
