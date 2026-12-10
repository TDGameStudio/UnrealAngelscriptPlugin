#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Misc/Crc.h"
#if WITH_ANGELSCRIPT_TESTS
namespace OriginalNumericTypeCoveragePrivate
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
inline bool ExecuteInt64Function(FAutomationTestBase& Test, FAngelscriptEngine& Engine, asIScriptFunction& Function, int64& OutValue)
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
		Test.AddError(FString::Printf(TEXT("Failed to prepare int64 function (code %d)"), PrepareResult));
	}
	if (ExecuteResult != asEXECUTION_FINISHED)
	{
		Test.AddError(FString::Printf(TEXT("Failed to execute int64 function (code %d)"), ExecuteResult));
	}

	if (PrepareResult == asSUCCESS && ExecuteResult == asEXECUTION_FINISHED)
	{
		OutValue = static_cast<int64>(Context->GetReturnQWord());
	}

	Context->Release();
	return PrepareResult == asSUCCESS && ExecuteResult == asEXECUTION_FINISHED;
}
static asIScriptFunction* GetFunctionByDecl(FAutomationTestBase& Test,asIScriptModule& Module,const FString& Declaration)
{
    int Expected=0;
    if(Declaration==TEXT("int64 Run()"))Expected=asTYPEID_INT64;
    else if(Declaration==TEXT("double Run()"))Expected=asTYPEID_DOUBLE;
    else if(Declaration==TEXT("float Run()"))Expected=Module.GetEngine()->GetEngineProperty(asEP_FLOAT_IS_FLOAT64)?asTYPEID_DOUBLE:asTYPEID_FLOAT;
    else{Test.AddError(TEXT("Unexpected original numeric declaration"));return nullptr;}
    asIScriptFunction* Found=nullptr;
    for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
    {
        auto* Function=Module.GetFunctionByIndex(Index);
        if(!Function||FCStringAnsi::Strcmp(Function->GetName(),"Run")||Function->GetObjectType()
            ||Function->GetReturnTypeId()!=Expected||Function->GetParamCount()!=0)continue;
        const char* Namespace=Function->GetNamespace();if(Namespace&&*Namespace)continue;
        if(!Test.TestNull(TEXT("Unique exact original numeric signature"),Found))return nullptr;Found=Function;
    }
    Test.TestNotNull(TEXT("Original numeric metadata signature exists"),Found);return Found;
}
static FString BuildAutoInferenceMatrixScript(const bool bFloatUsesFloat64)
{
	return bFloatUsesFloat64
		? TEXT(R"AS(
enum EKind
{
A,
B
}

int Which(int Value) { return 1; }
int Which(double Value) { return 2; }
int Which(EKind Value) { return 3; }

int Run()
{
auto IntValue = 42;
auto FloatValue = 1.5;
auto EnumValue = EKind::B;
return Which(IntValue) * 100 + Which(FloatValue) * 10 + Which(EnumValue);
}
)AS")
		: TEXT(R"AS(
enum EKind
{
A,
B
}

int Which(int Value) { return 1; }
int Which(float Value) { return 2; }
int Which(EKind Value) { return 3; }

int Run()
{
auto IntValue = 42;
auto FloatValue = 1.5f;
auto EnumValue = EKind::B;
return Which(IntValue) * 100 + Which(FloatValue) * 10 + Which(EnumValue);
}
)AS");
}

static FString BuildImplicitCastNegativeAndParamWideningScript(const bool bFloatUsesFloat64)
{
	return bFloatUsesFloat64
		? TEXT(R"AS(
double Accept(double Value)
{
return Value;
}

int Run()
{
int Negative = -7;
double Assigned = Negative;
double Forwarded = Accept(Negative);
return (Assigned < 0.0 ? 1 : 0) * 100 + (int(Assigned) == -7 ? 1 : 0) * 10 + (int(Forwarded) == -7 ? 1 : 0);
}
)AS")
		: TEXT(R"AS(
float Accept(float Value)
{
return Value;
}

int Run()
{
int Negative = -7;
float Assigned = Negative;
float Forwarded = Accept(Negative);
return (Assigned < 0.0f ? 1 : 0) * 100 + (int(Assigned) == -7 ? 1 : 0) * 10 + (int(Forwarded) == -7 ? 1 : 0);
}
)AS");
}

static FString BuildNegativeAndFractionalFloatScript(const bool bFloatUsesFloat64)
{
	return bFloatUsesFloat64
		? TEXT(R"AS(
double Run()
{
double A = -1.25;
double B = 0.5;
double C = 2.0;
return (A + B) * C;
}
)AS")
		: TEXT(R"AS(
float Run()
{
float A = -1.25f;
float B = 0.5f;
float C = 2.0f;
return (A + B) * C;
}
)AS");
}

static FString BuildFloatConfigurationModesScript(const bool bFloatUsesFloat64)
{
	return bFloatUsesFloat64
		? TEXT(R"AS(
float Run()
{
float A = -1.25;
float B = 2.5;
return A + B;
}
)AS")
		: TEXT(R"AS(
float Run()
{
float A = -1.25f;
float B = 2.5f;
return A + B;
}
)AS");
}

static asIScriptFunction* FindFunctionByDeclExact(asIScriptModule& Module, const FString& Declaration)
{
	FTCHARToUTF8 DeclarationUtf8(*Declaration);
	return Module.GetFunctionByDecl(DeclarationUtf8.Get());
}

static bool ReadExpectedFloatResult(FAutomationTestBase& Test, FAngelscriptEngine& Engine, asIScriptFunction& Function, double ExpectedValue)
{
	asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
	if (!Test.TestNotNull(TEXT("Float helper should expose a script engine"), ScriptEngine))
	{
		return false;
	}

	asIScriptContext* Context = Engine.CreateContext();
	if (!Test.TestNotNull(TEXT("Float helper should create an execution context"), Context))
	{
		return false;
	}

	const int PrepareResult = Context->Prepare(&Function);
	const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
	if (!Test.TestEqual(TEXT("Float helper should prepare the function"), PrepareResult, static_cast<int32>(asSUCCESS)) ||
		!Test.TestEqual(TEXT("Float helper should execute the function"), ExecuteResult, static_cast<int32>(asEXECUTION_FINISHED)))
	{
		Context->Release();
		return false;
	}

	const bool bFloatUsesFloat64 = ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
	bool bMatches = false;
	if (bFloatUsesFloat64)
	{
		double ReturnValue = 0.0;
		const asQWORD EncodedReturnValue = Context->GetReturnQWord();
		FMemory::Memcpy(&ReturnValue, &EncodedReturnValue, sizeof(ReturnValue));
		bMatches = FMath::IsNearlyEqual(ReturnValue, ExpectedValue, 0.001);
		Test.TestTrue(TEXT("Float helper should preserve float64-compatible return values"), bMatches);
	}
	else
	{
		const float ReturnValue = Context->GetReturnFloat();
		bMatches = FMath::IsNearlyEqual(ReturnValue, static_cast<float>(ExpectedValue), 0.001f);
		Test.TestTrue(TEXT("Float helper should preserve float return values"), bMatches);
	}

	Context->Release();
	return bMatches;
}

struct FBindFixture_RuntimeOriginalNumericTypeCoverageTests_OriginalNumericTypeCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void Int64AndTypedef()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeInt64AndTypedef"),
			TEXT("int64 Run() { int64 Value = 1; Value <<= 40; Value += 7; return Value; }"));
		ASSERT_THAT(IsTrue(Module.IsValid()));

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, Module.GetModule(), TEXT("int64 Run()"));
		ASSERT_THAT(IsNotNull(Function));

		int64 Result = 0;
		ASSERT_THAT(IsTrue(ExecuteInt64Function(*TestRunner, Engine, *Function, Result)));
		ASSERT_THAT(AreEqual(static_cast<int64>(1099511627783LL), Result, TEXT("int64 arithmetic should preserve wide integer precision")));
	}

	void Float()
	{
FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("Types.Float should expose a script engine")));

		const bool bFloatUsesFloat64 = ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
		const FString Script = bFloatUsesFloat64
			? TEXT("double Run() { double A = 3.14; double B = 2.0; return A * B; }")
			: TEXT("float Run() { float A = 3.14f; float B = 2.0f; return A * B; }");
		const FString Declaration = bFloatUsesFloat64 ? TEXT("double Run()") : TEXT("float Run()");

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeFloat"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid()));

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, Module.GetModule(), Declaration);
		ASSERT_THAT(IsNotNull(Function));

		ASSERT_THAT(IsTrue(ReadExpectedFloatResult(*TestRunner, Engine, *Function, 6.28)));
	}

	void Float_NegativeAndFractionalMatrix()
	{
FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("Types.Float.NegativeAndFractionalMatrix should expose a script engine")));

		const bool bFloatUsesFloat64 = ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
		const FString Script = BuildNegativeAndFractionalFloatScript(bFloatUsesFloat64);
		const FString Declaration = bFloatUsesFloat64 ? TEXT("double Run()") : TEXT("float Run()");

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeFloatNegativeAndFractionalMatrix"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid()));

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, Module.GetModule(), Declaration);
		ASSERT_THAT(IsNotNull(Function));

		ASSERT_THAT(IsTrue(ReadExpectedFloatResult(*TestRunner, Engine, *Function, -1.5)));
	}

	void AutoInferenceMatrix()
	{
FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("Types.AutoInferenceMatrix should expose a script engine")));

		const bool bFloatUsesFloat64 = ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
		const FString Script = BuildAutoInferenceMatrixScript(bFloatUsesFloat64);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeAutoInferenceMatrix"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(
			*TestRunner,
			Engine,
			Module.GetModule(),
			TEXT("int Run()"),
			TEXT("Auto inference matrix should route int, float or double, and enum auto variables to the expected overloads"),
			123);
	}

	void Conversion()
	{
		FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("Types.Conversion should expose a script engine")));

		const bool bFloatUsesFloat64 = ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
		const FString Script = bFloatUsesFloat64
			? TEXT("int Run() { double Value = 3.7; return int(Value); }")
			: TEXT("int Run() { float Value = 3.7f; return int(Value); }");

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeConversion"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(*TestRunner, Engine, Module.GetModule(), TEXT("int Run()"), TEXT("Explicit numeric conversion should truncate toward zero"), 3);
	}

	void ImplicitCast()
	{
FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("Types.ImplicitCast should expose a script engine")));

		const bool bFloatUsesFloat64 = ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
		const FString Script = bFloatUsesFloat64
			? TEXT("double Run() { int Value = 42; double Converted = Value; return Converted; }")
			: TEXT("float Run() { int Value = 42; float Converted = Value; return Converted; }");
		const FString Declaration = bFloatUsesFloat64 ? TEXT("double Run()") : TEXT("float Run()");

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeImplicitCast"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid()));

		asIScriptFunction* Function = GetFunctionByDecl(*TestRunner, Module.GetModule(), Declaration);
		ASSERT_THAT(IsNotNull(Function));

		ASSERT_THAT(IsTrue(ReadExpectedFloatResult(*TestRunner, Engine, *Function, 42.0)));
	}

	void ImplicitCast_NegativeAndParamWidening()
	{
FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("Types.ImplicitCast.NegativeAndParamWidening should expose a script engine")));

		const bool bFloatUsesFloat64 = ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
		const FString Script = BuildImplicitCastNegativeAndParamWideningScript(bFloatUsesFloat64);

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASTypeImplicitCastNegativeAndParamWidening"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid()));

		ExpectGlobalInt(
			*TestRunner,
			Engine,
			Module.GetModule(),
			TEXT("int Run()"),
			TEXT("Implicit widening should preserve the negative sign across assignment and parameter forwarding"),
			111);
	}
};

TEST_CASE("AngelscriptBind.Bindings.OriginalNumericTypeCoverage.Int64AndTypedef", "[Bindings][OriginalNumericTypeCoverage]")
{
	FBindFixture_RuntimeOriginalNumericTypeCoverageTests_OriginalNumericTypeCoverage_0 FixtureInstance;
	FixtureInstance.Int64AndTypedef();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalNumericTypeCoverage.Float", "[Bindings][OriginalNumericTypeCoverage]")
{
	FBindFixture_RuntimeOriginalNumericTypeCoverageTests_OriginalNumericTypeCoverage_0 FixtureInstance;
	FixtureInstance.Float();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalNumericTypeCoverage.Float_NegativeAndFractionalMatrix", "[Bindings][OriginalNumericTypeCoverage]")
{
	FBindFixture_RuntimeOriginalNumericTypeCoverageTests_OriginalNumericTypeCoverage_0 FixtureInstance;
	FixtureInstance.Float_NegativeAndFractionalMatrix();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalNumericTypeCoverage.AutoInferenceMatrix", "[Bindings][OriginalNumericTypeCoverage]")
{
	FBindFixture_RuntimeOriginalNumericTypeCoverageTests_OriginalNumericTypeCoverage_0 FixtureInstance;
	FixtureInstance.AutoInferenceMatrix();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalNumericTypeCoverage.Conversion", "[Bindings][OriginalNumericTypeCoverage]")
{
	FBindFixture_RuntimeOriginalNumericTypeCoverageTests_OriginalNumericTypeCoverage_0 FixtureInstance;
	FixtureInstance.Conversion();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalNumericTypeCoverage.ImplicitCast", "[Bindings][OriginalNumericTypeCoverage]")
{
	FBindFixture_RuntimeOriginalNumericTypeCoverageTests_OriginalNumericTypeCoverage_0 FixtureInstance;
	FixtureInstance.ImplicitCast();
}
TEST_CASE("AngelscriptBind.Bindings.OriginalNumericTypeCoverage.ImplicitCast_NegativeAndParamWidening", "[Bindings][OriginalNumericTypeCoverage]")
{
	FBindFixture_RuntimeOriginalNumericTypeCoverageTests_OriginalNumericTypeCoverage_0 FixtureInstance;
	FixtureInstance.ImplicitCast_NegativeAndParamWidening();
}

}
#endif
