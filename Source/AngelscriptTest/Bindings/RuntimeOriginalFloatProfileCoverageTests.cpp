#include "CQTest.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Misc/Crc.h"
#include "Runtime/AngelscriptRuntime.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalFloatProfileCoveragePrivate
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
    const auto Hook=FAngelscriptPreprocessor::OnPostProcessCode.AddLambda([&](FAngelscriptPreprocessor& Processor)
    {for(const auto& File:Processor.GetSummary().Files)if(File.ModuleName==ModuleName.ToString())++TargetPreprocessCalls;});
    ON_SCOPE_EXIT{FAngelscriptPreprocessor::OnPostProcessCode.Remove(Hook);};
    TGuardValue<bool> Imports(Engine->bUseAutomaticImportMethod,false);auto* SDK=Engine->GetScriptEngine();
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

#if 0 // Preserve original declaration-parser plumbing; active lookup uses current exact metadata.
static asIScriptFunction* FindFunctionByDeclExact(asIScriptModule& Module, const FString& Declaration)
{
	FTCHARToUTF8 DeclarationUtf8(*Declaration);
	return Module.GetFunctionByDecl(DeclarationUtf8.Get());
}
#endif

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


static FAngelscriptRuntimeTestOwner CreateCurrentFloatRuntimeForTesting(const FAngelscriptEngineConfig&,const FAngelscriptEngineDependencies&)
{
    FString Diagnostic;auto Owner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
    if(!Owner)UE_LOG(LogTemp,Error,TEXT("OriginalFloatProfileRuntime: %s"),*Diagnostic);
    return Owner;
}
static asIScriptFunction* FindFunctionByDeclExact(asIScriptModule& Module,const FString& Declaration)
{
    const int Expected=Declaration==TEXT("float32 Run()")?asTYPEID_FLOAT:Declaration==TEXT("float64 Run()")?asTYPEID_DOUBLE:0;
    if(!Expected)return nullptr;asIScriptFunction* Found=nullptr;
    for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
    {
        auto* Function=Module.GetFunctionByIndex(Index);
        if(!Function||FCStringAnsi::Strcmp(Function->GetName(),"Run")||Function->GetObjectType()||Function->GetParamCount()!=0||Function->GetReturnTypeId()!=Expected)continue;
        const char* Namespace=Function->GetNamespace();if(Namespace&&*Namespace)continue;
        if(Found)return nullptr;Found=Function;
    }
    return Found;
}
TEST_CLASS_WITH_FLAGS(OriginalFloatProfileCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
#if 0 // Whole old dual-profile contract retained; current live SDK profile is immutable float64.
	TEST_METHOD(Float_ConfigurationModes)
	{
FString Diagnostic;auto RuntimeOwner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(RuntimeOwner),*Diagnostic));if(!RuntimeOwner)return;
        FAngelscriptEngine& Engine=*RuntimeOwner;
		FAngelscriptEngineScope Scope(Engine);
		ON_SCOPE_EXIT
		{
			const TArray<TSharedRef<FAngelscriptModuleDesc>> _ActiveModules = Engine.GetActiveModules();
			for (const TSharedRef<FAngelscriptModuleDesc>& _Module : _ActiveModules)
			{
				Engine.DiscardModule(*_Module->ModuleName);
			}
		};

		UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
		ASSERT_THAT(IsNotNull(Settings, TEXT("Types.Float.ConfigurationModes should access mutable angelscript settings")));

		const bool PreviousFloatIsFloat64 = Settings->bScriptFloatIsFloat64;
		const bool PreviousDeprecateDoubleType = Settings->bDeprecateDoubleType;
		ON_SCOPE_EXIT
		{
			Settings->bScriptFloatIsFloat64 = PreviousFloatIsFloat64;
			Settings->bDeprecateDoubleType = PreviousDeprecateDoubleType;
		};

		auto ApplyFloatSettings = [Settings](const bool bFloatUsesFloat64)
		{
			Settings->bScriptFloatIsFloat64 = bFloatUsesFloat64;
			Settings->bDeprecateDoubleType = false;
		};

		const FAngelscriptEngineConfig Config;
		const FAngelscriptEngineDependencies Dependencies = FAngelscriptEngineDependencies::CreateDefault();

		ApplyFloatSettings(false);
		FAngelscriptRuntimeTestOwner Float32Engine = CreateCurrentFloatRuntimeForTesting(Config, Dependencies);
		ASSERT_THAT(IsNotNull(Float32Engine.Get(), TEXT("Types.Float.ConfigurationModes should create a float32 testing engine")));

		asIScriptEngine* AmbientScriptEngine = Engine.GetScriptEngine();
		asIScriptEngine* Float32ScriptEngine = Float32Engine->GetScriptEngine();
		ASSERT_THAT(IsNotNull(AmbientScriptEngine, TEXT("Types.Float.ConfigurationModes should expose the ambient full engine")));
		ASSERT_THAT(IsNotNull(Float32ScriptEngine, TEXT("Types.Float.ConfigurationModes should expose a float32 script engine")));

		ASSERT_THAT(IsTrue(Float32ScriptEngine != AmbientScriptEngine, TEXT("Types.Float.ConfigurationModes should create a dedicated float32 script engine instead of reusing the ambient full engine")));
		ASSERT_THAT(AreEqual(0, static_cast<int32>(Float32ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64)), TEXT("Types.Float.ConfigurationModes should wire float32 mode to asEP_FLOAT_IS_FLOAT64=0")));

		FScopedAngelscriptModule Float32Module(*TestRunner, *Float32Engine, TEXT("ASTypeFloatConfigurationModes32"), BuildFloatConfigurationModesScript(false));
		ASSERT_THAT(IsTrue(Float32Module.IsValid()));

		asIScriptFunction* Float32Function = FindFunctionByDeclExact(Float32Module.GetModule(), TEXT("float32 Run()"));
		ASSERT_THAT(IsNotNull(Float32Function, TEXT("Types.Float.ConfigurationModes should resolve float32 Run() in float32 mode")));

		ASSERT_THAT(IsNull(FindFunctionByDeclExact(Float32Module.GetModule(), TEXT("float64 Run()")), TEXT("Types.Float.ConfigurationModes should not resolve float64 Run() in float32 mode")));
		ASSERT_THAT(IsTrue(ReadExpectedFloatResult(*TestRunner, *Float32Engine, *Float32Function, 1.25)));
		ASSERT_THAT(AreEqual(0, static_cast<int32>(Float32ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64)), TEXT("Types.Float.ConfigurationModes should keep the float32 engine property stable after float32 compilation")));

		ApplyFloatSettings(true);
		FAngelscriptRuntimeTestOwner Float64Engine = CreateCurrentFloatRuntimeForTesting(Config, Dependencies);
		ASSERT_THAT(IsNotNull(Float64Engine.Get(), TEXT("Types.Float.ConfigurationModes should create a float64 testing engine")));

		asIScriptEngine* Float64ScriptEngine = Float64Engine->GetScriptEngine();
		ASSERT_THAT(IsNotNull(Float64ScriptEngine, TEXT("Types.Float.ConfigurationModes should expose a float64 script engine")));

		ASSERT_THAT(IsTrue(Float64ScriptEngine != AmbientScriptEngine, TEXT("Types.Float.ConfigurationModes should create a dedicated float64 script engine instead of reusing the ambient full engine")));
		ASSERT_THAT(IsTrue(Float32ScriptEngine != Float64ScriptEngine, TEXT("Types.Float.ConfigurationModes should keep the float32 and float64 testing engines independent")));
		ASSERT_THAT(AreEqual(1, static_cast<int32>(Float64ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64)), TEXT("Types.Float.ConfigurationModes should wire float64 mode to asEP_FLOAT_IS_FLOAT64=1")));
		ASSERT_THAT(AreEqual(0, static_cast<int32>(Float32ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64)), TEXT("Types.Float.ConfigurationModes should keep the float32 engine property isolated after creating the float64 engine")));
		ASSERT_THAT(IsTrue(ReadExpectedFloatResult(*TestRunner, *Float32Engine, *Float32Function, 1.25)));

		FScopedAngelscriptModule Float64Module(*TestRunner, *Float64Engine, TEXT("ASTypeFloatConfigurationModes64"), BuildFloatConfigurationModesScript(true));
		ASSERT_THAT(IsTrue(Float64Module.IsValid()));

		asIScriptFunction* Float64Function = FindFunctionByDeclExact(Float64Module.GetModule(), TEXT("float64 Run()"));
		ASSERT_THAT(IsNotNull(Float64Function, TEXT("Types.Float.ConfigurationModes should resolve float64 Run() in float64 mode")));

		ASSERT_THAT(IsNull(FindFunctionByDeclExact(Float64Module.GetModule(), TEXT("float32 Run()")), TEXT("Types.Float.ConfigurationModes should not resolve float32 Run() in float64 mode")));
		ASSERT_THAT(IsTrue(ReadExpectedFloatResult(*TestRunner, *Float64Engine, *Float64Function, 1.25)));
		ASSERT_THAT(AreEqual(1, static_cast<int32>(Float64ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64)), TEXT("Types.Float.ConfigurationModes should keep the float64 engine property stable after float64 compilation")));
		ASSERT_THAT(AreEqual(0, static_cast<int32>(Float32ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64)), TEXT("Types.Float.ConfigurationModes should keep the float32 engine property isolated after switching settings for the float64 engine")));

	}
#endif
    TEST_METHOD(MismatchedFloatRequestFailsWithoutPublishingOrDisturbingExistingRuntime)
    {
        FString Diagnostic;auto Existing=FAngelscriptRuntimeTestOwner::Create(Diagnostic);
        ASSERT_THAT(IsTrue(bool(Existing),*Diagnostic));if(!Existing)return;
        auto* SDK=Existing->GetScriptEngine();ASSERT_THAT(IsNotNull(SDK));if(!SDK)return;
        ASSERT_THAT(AreEqual(asPWORD(1),SDK->GetEngineProperty(asEP_FLOAT_IS_FLOAT64)));
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/float-profile-mismatch")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(TEXT("int Run(){return 42;}"),*(Root/TEXT("Mismatch.as")))));
        FAngelscriptRuntime Candidate;FAngelscriptRuntimeStartupRequest Request{true,true};
        Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASFloatMismatch_")+Id;
        {
            auto* Settings=GetMutableDefault<UAngelscriptSettings>();
            TGuardValue<bool> FloatMode(Settings->bScriptFloatIsFloat64,false);
            TGuardValue<bool> DoubleMode(Settings->bDeprecateDoubleType,false);
            Candidate.Start(Request);
        }
        TestRunner->AddInfo(FString::Printf(TEXT("FloatMismatchObserved: state=%d;ready=%d;published=%d;created=%u;released=%u;diagnostic=%s"),
            int(Candidate.GetState()),Candidate.IsReady(),Candidate.GetPublishedModuleCount(),Candidate.GetNativeEngineCreateCount(),Candidate.GetNativeEngineReleaseCount(),*Candidate.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Candidate.GetState()==EAngelscriptRuntimeState::Failed));
        ASSERT_THAT(IsFalse(Candidate.IsReady()));
        ASSERT_THAT(IsTrue(Candidate.GetStartupFailureStage()==EAngelscriptRuntimeState::PreparingHost));
        ASSERT_THAT(IsTrue(Candidate.GetDiagnostic().Contains(TEXT("immutable native Engine float profile"))));
        ASSERT_THAT(AreEqual(0,Candidate.GetDiscoveredSourceCount()));
        ASSERT_THAT(AreEqual(0,Candidate.GetPublishedModuleCount()));
        ASSERT_THAT(IsNull(Candidate.GetScriptEngine()));
        ASSERT_THAT(AreEqual(uint32(1),Candidate.GetNativeEngineCreateCount()));
        ASSERT_THAT(AreEqual(uint32(1),Candidate.GetNativeEngineReleaseCount()));
        Candidate.Stop();Candidate.Stop();
        ASSERT_THAT(AreEqual(uint32(1),Candidate.GetNativeEngineReleaseCount()));
        ASSERT_THAT(IsTrue(Existing->GetScriptEngine()==SDK));
        ASSERT_THAT(AreEqual(asPWORD(1),SDK->GetEngineProperty(asEP_FLOAT_IS_FLOAT64)));
        ASSERT_THAT(AreEqual(asNOT_SUPPORTED,SDK->SetEngineProperty(asEP_FLOAT_IS_FLOAT64,0)));
        const auto Anchor=Existing->GetModuleByModuleName(TEXT("RuntimeCompilationAnchor"));
        ASSERT_THAT(IsTrue(Anchor.IsValid()&&Anchor->ScriptModule));
        TestRunner->AddInfo(TEXT("FloatProfileMismatch: failedPreparingHost=1;noSourceDiscovery=1;noPublication=1;balancedSDK=1;existingRuntimeRetained=1"));
    }

};
}
#endif
