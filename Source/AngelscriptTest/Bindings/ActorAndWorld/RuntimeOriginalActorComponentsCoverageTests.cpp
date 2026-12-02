#include "CQTest.h"
#include "Components/BillboardComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SplineComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Framework/RuntimeReloadNativeInterfaceTestTypes.h"
#include "AngelscriptType.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Components/ActorComponent.h"
#include "UObject/Class.h"
#include "UObject/SoftObjectPtr.h"
#include "UObject/GarbageCollection.h"
#include "RuntimeTestPropertyPaths.h"
#include "CoreGlobals.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Math/NumericLimits.h"
#include "RuntimeCompilerStringMetadataUtils.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalActorComponentsCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
static FString FormatIntegerType(asIScriptEngine& Engine,int32 Id)
{
    switch(Id)
    {
    case asTYPEID_INT8:return TEXT("int8");case asTYPEID_INT16:return TEXT("int16");
    case asTYPEID_INT64:return TEXT("int64");case asTYPEID_UINT8:return TEXT("uint8");
    case asTYPEID_UINT16:return TEXT("uint16");case asTYPEID_UINT64:return TEXT("uint64");
    default:return AngelscriptBoundValueTest::FormatType(Engine,Id);
    }
}
	inline asIScriptFunction* FindOriginalIntegerGlobal(asIScriptModule& Module, const TCHAR* Declaration)
	{
		const FString Signature(Declaration);
		int32 Open = INDEX_NONE;
		FString ReturnType, Name;
		if (!Signature.FindChar(TEXT('('), Open) || !Signature.EndsWith(TEXT(")"))) return nullptr;
		const FString Prefix = Signature.Left(Open).TrimStartAndEnd();
		int32 Separator = INDEX_NONE;
		if (!Prefix.FindLastChar(TEXT(' '), Separator)) return nullptr;
		ReturnType = Prefix.Left(Separator).TrimStartAndEnd();
		ReturnType.ReplaceInline(TEXT(" "), TEXT(""));
		Name = Prefix.Mid(Separator + 1);

		TArray<FString> Params;
		const FString Parameters = Signature.Mid(Open + 1, Signature.Len() - Open - 2);
		int32 Depth = 0, Begin = 0;
		for (int32 Index = 0; Index < Parameters.Len(); ++Index)
		{
			if (Parameters[Index] == TEXT('<')) ++Depth;
			else if (Parameters[Index] == TEXT('>')) { if (--Depth < 0) return nullptr; }
			else if (Parameters[Index] == TEXT(',') && Depth == 0)
			{
				const FString Parameter = Parameters.Mid(Begin, Index - Begin).TrimStartAndEnd();
				if (Parameter.IsEmpty()) return nullptr;
				Params.Add(Parameter); Begin = Index + 1;
			}
		}
		if (Depth != 0) return nullptr;
		const FString Last = Parameters.Mid(Begin).TrimStartAndEnd();
		if (!Last.IsEmpty()) Params.Add(Last);
		else if (!Params.IsEmpty()) return nullptr;
		asIScriptEngine& Engine = *Module.GetEngine();
		const TCHAR* FloatType = Engine.GetEngineProperty(asEP_FLOAT_IS_FLOAT64) ? TEXT("float64") : TEXT("float32");
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
		if (ReturnType == TEXT("float")) ReturnType = FloatType;
		if (ReturnType == TEXT("double")) ReturnType = TEXT("float64");
		if (ReturnType == TEXT("int32")) ReturnType = TEXT("int");
		asIScriptFunction* Match = nullptr;
		for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
		{
			auto* Function = Module.GetFunctionByIndex(Index);
			if (!Function || Function->GetObjectType() || *Function->GetNamespace() ||
				Name != UTF8_TO_TCHAR(Function->GetName()) || Function->GetParamCount() != asUINT(Params.Num()) ||
				ReturnType != FormatIntegerType(Engine, Function->GetReturnTypeId())) continue;

			bool bMatches = true;
			for (int32 ParamIndex = 0; ParamIndex < Params.Num(); ++ParamIndex)
			{
				int32 TypeId = 0;
				asDWORD Flags = 0;
				if (Function->GetParam(ParamIndex, &TypeId, &Flags) < 0) { bMatches = false; break; }
				FString Param = FormatIntegerType(Engine, TypeId);
				// The callable metadata preserves which references were authored as values.
				const asDWORD Reference = AngelscriptBoundValueTest::BorrowsAuthoredValue(*Function, ParamIndex) ? 0 : Flags & asTM_INOUTREF;
				if (Reference && (Flags & asTM_CONST)) Param = TEXT("const") + Param;
				switch (Reference)
				{
				case asTM_INREF: Param += TEXT("&in"); break;
				case asTM_OUTREF: Param += TEXT("&out"); break;
				case asTM_INOUTREF: Param += TEXT("&inout"); break;
				default: break;
				}
				if (Param != Params[ParamIndex]) { bMatches = false; break; }
			}
			if (!bMatches) continue;
			if (Match) return nullptr;
			Match = Function;
		}
		return Match;
	}

static asIScriptFunction* ResolveFunctionByDecl(FAutomationTestBase& Test,asIScriptModule& Module,FStringView Declaration)
{
    const FString Signature(Declaration);
    auto* Function=FindOriginalIntegerGlobal(Module,*Signature);
    Test.TestNotNull(TEXT("Exact original function signature resolves through current callable metadata"),Function);
    return Function;
}
static asIScriptModule* BuildModule(FAutomationTestBase& Test,FCurrentScriptClassRuntime& Fixture,const char* ModuleName,const FString& Source)
{
    const FString Name=UTF8_TO_TCHAR(ModuleName);
    const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/(Name+TEXT(".as"));
    if(!Test.TestTrue(TEXT("Full original global function script stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
        ||!Test.TestTrue(TEXT("Full original global function script reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
    auto* Engine=FAngelscriptEngine::TryGetByScriptEngine(Fixture.Runtime.CompiledOwner->GetScriptEngine());
    TGuardValue<bool> Imports(Engine->bUseAutomaticImportMethod,false);
    auto* SDK=Engine->GetScriptEngine();const auto Previous=SDK->GetEngineProperty(asEP_AUTOMATIC_IMPORTS);SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,0);
    ON_SCOPE_EXIT{SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,Previous);};
    const bool Applied=Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
    if(!Applied)Test.AddInfo(Fixture.Runtime.CompiledOwner->GetDiagnostic());
    if(!Test.TestTrue(TEXT("Complete original global function module actually publishes"),Applied))return nullptr;
    auto* Module=SDK->GetModule(ModuleName);Test.TestNotNull(TEXT("Original module has a real owning SDK shell"),Module);return Module;
}
template<typename T>struct TIntegerProperty;
template<>struct TIntegerProperty<int8>{using Type=FInt8Property;};
template<>struct TIntegerProperty<int16>{using Type=FInt16Property;};
template<>struct TIntegerProperty<int32>{using Type=FIntProperty;};
template<>struct TIntegerProperty<int64>{using Type=FInt64Property;};
template<>struct TIntegerProperty<uint8>{using Type=FByteProperty;};
template<>struct TIntegerProperty<uint16>{using Type=FUInt16Property;};
template<>struct TIntegerProperty<uint32>{using Type=FUInt32Property;};
template<>struct TIntegerProperty<uint64>{using Type=FUInt64Property;};
struct FAngelscriptTestExecutor
{
	FAngelscriptTestExecutor(
		FAutomationTestBase& InTest,
		FAngelscriptEngine& InEngine,
		asIScriptFunction& InFunction)
		: Test(InTest)
		, Engine(InEngine)
		, Function(&InFunction)
	{
		EngineScope = MakeUnique<FAngelscriptEngineScope>(Engine);
		Context = Engine.CreateContext();
		if (!Test.TestNotNull(TEXT("AS global invoker should create an execution context"), Context))
		{
			return;
		}

		const int PrepareResult = Context->Prepare(Function);
		if (!Test.TestEqual(
				*FString::Printf(TEXT("AS global invoker should Prepare '%s' (code %d)"),
					UTF8_TO_TCHAR(Function->GetDeclaration()), PrepareResult),
				PrepareResult,
				static_cast<int32>(asSUCCESS)))
		{
			Context->Release();
			Context = nullptr;
			return;
		}

		bValid = true;
	}

	/** Overload that takes a script module + AS declaration for the common case. */
	FAngelscriptTestExecutor(
		FAutomationTestBase& InTest,
		FAngelscriptEngine& InEngine,
		asIScriptModule& Module,
		FStringView Declaration)
		: Test(InTest)
		, Engine(InEngine)
		, Function(ResolveFunctionByDecl(InTest, Module, Declaration))
	{
		if (Function == nullptr)
		{
			return;
		}

		EngineScope = MakeUnique<FAngelscriptEngineScope>(Engine);
		Context = Engine.CreateContext();
		if (!Test.TestNotNull(TEXT("AS global invoker should create an execution context"), Context))
		{
			return;
		}

		const int PrepareResult = Context->Prepare(Function);
		if (!Test.TestEqual(
				*FString::Printf(TEXT("AS global invoker should Prepare '%s' (code %d)"),
					*FString(Declaration), PrepareResult),
				PrepareResult,
				static_cast<int32>(asSUCCESS)))
		{
			Context->Release();
			Context = nullptr;
			return;
		}

		bValid = true;
	}

	~FAngelscriptTestExecutor()
	{
		if (Context != nullptr)
		{
			Context->Release();
			Context = nullptr;
		}
		EngineScope.Reset();
	}

	FAngelscriptTestExecutor(const FAngelscriptTestExecutor&) = delete;
	FAngelscriptTestExecutor& operator=(const FAngelscriptTestExecutor&) = delete;

	bool IsValid() const { return bValid; }
	asIScriptContext* GetContext() const { return Context; }

	// Typed argument setters -- each advances the cursor by one AS slot.
	FAngelscriptTestExecutor& AddArg(bool    Value)    { return SetArg([&]{ return Context->SetArgByte  (NextArgIndex, Value ? 1 : 0); }); }
	FAngelscriptTestExecutor& AddArg(uint8   Value)    { return SetArg([&]{ return Context->SetArgByte  (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(int8    Value)    { return SetArg([&]{ return Context->SetArgByte  (NextArgIndex, static_cast<uint8>(Value)); }); }
	FAngelscriptTestExecutor& AddArg(uint16  Value)    { return SetArg([&]{ return Context->SetArgWord  (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(int16   Value)    { return SetArg([&]{ return Context->SetArgWord  (NextArgIndex, static_cast<uint16>(Value)); }); }
	FAngelscriptTestExecutor& AddArg(uint32  Value)    { return SetArg([&]{ return Context->SetArgDWord (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(int32   Value)    { return SetArg([&]{ return Context->SetArgDWord (NextArgIndex, static_cast<uint32>(Value)); }); }
	FAngelscriptTestExecutor& AddArg(uint64  Value)    { return SetArg([&]{ return Context->SetArgQWord (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(int64   Value)    { return SetArg([&]{ return Context->SetArgQWord (NextArgIndex, static_cast<uint64>(Value)); }); }
	FAngelscriptTestExecutor& AddArg(float   Value)    { return SetArg([&]{ return Context->SetArgFloat (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(double  Value)    { return SetArg([&]{ return Context->SetArgDouble(NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArgObject(void* Obj)  { return SetArg([&]{ return Context->SetArgObject(NextArgIndex, Obj); }); }
	FAngelscriptTestExecutor& AddArgAddress(void* Ptr) { return SetArg([&]{ return Context->SetArgAddress(NextArgIndex, Ptr); }); }

	/**
	 * Bind a reference-style argument (AS `&in` / `&out` / `&inout`) to the
	 * supplied live storage. The caller owns the lifetime and can read out
	 * any modifications after `Execute()` returns.
	 */
	template <typename T>
	FAngelscriptTestExecutor& AddArgRef(T& InOutRef)
	{
		return AddArgAddress(const_cast<std::remove_const_t<T>*>(&InOutRef));
	}

	/**
	 * Bind a value-style struct argument (AS USTRUCT passed by value) by
	 * copying through SetArgObject. The AS engine does NOT destroy the
	 * argument -- our live C++ temporary is torn down by the normal scope.
	 */
	template <typename T>
	FAngelscriptTestExecutor& AddArgStruct(T& LiveValue)
	{
		return AddArgObject(static_cast<void*>(&LiveValue));
	}

	/** Execute the function. Returns true if it ran to completion. */
	bool Execute()
	{
		if (!bValid)
		{
			return false;
		}

		if (!Test.TestEqual(
				*FString::Printf(TEXT("AS global '%s' should receive the declared number of arguments"),
					UTF8_TO_TCHAR(Function->GetDeclaration())),
				NextArgIndex,
				static_cast<uint32>(Function->GetParamCount())))
		{
			return false;
		}

		const int ExecuteResult = Context->Execute();
		if (ExecuteResult != asEXECUTION_FINISHED)
		{
			const char* ExceptionText = Context->GetExceptionString();
			Test.AddError(FString::Printf(
				TEXT("AS global '%s' failed to execute (code %d%s%s)"),
				UTF8_TO_TCHAR(Function->GetDeclaration()),
				ExecuteResult,
				ExceptionText != nullptr ? TEXT(": ") : TEXT(""),
				ExceptionText != nullptr ? UTF8_TO_TCHAR(ExceptionText) : TEXT("")));
			return false;
		}

		bHasRun = true;
		return true;
	}

	/** Execute the function and return the integer-family / pointer return value. */
	template <typename ReturnType>
	ReturnType ExecuteAndGet(const ReturnType& Fallback = ReturnType{})
	{
		if (!Execute())
		{
			return Fallback;
		}
		return ReadReturn<ReturnType>(Fallback);
	}

	/**
	 * Execute the function and read a USTRUCT return value out of the
	 * return register. Caller owns the copy. Returns true if the call ran
	 * and the address was readable.
	 */
	template <typename StructType>
	bool ExecuteAndExtractStruct(StructType& OutValue)
	{
		if (!Execute())
		{
			return false;
		}
		return ReadReturnStructInternal(OutValue);
	}

	/** Return whether `Execute()` has been invoked. */
	bool HasRun() const { return bHasRun; }

	// ---- Permanent inline aliases (legacy method names from Phase 2) ----
	// New code MUST use Execute / ExecuteAndGet / ExecuteAndExtractStruct.
	bool Call() { return Execute(); }

	template <typename ReturnType>
	ReturnType CallAndReturn(const ReturnType& Fallback = ReturnType{})
	{
		return ExecuteAndGet<ReturnType>(Fallback);
	}

	template <typename StructType>
	bool ReadReturnStruct(StructType& OutValue)
	{
		// Legacy semantics: caller had already invoked Call(), so we should
		// NOT execute again -- just read the existing return value off the
		// already-completed context. This preserves the original two-step
		// pattern (Call() + ReadReturnStruct(...)).
		if (!bHasRun)
		{
			Test.AddError(TEXT("ReadReturnStruct called before Call() completed"));
			return false;
		}
		return ReadReturnStructInternal(OutValue);
	}

private:
	template <typename SetArgFn>
	FAngelscriptTestExecutor& SetArg(SetArgFn&& Fn)
	{
		if (!bValid)
		{
			return *this;
		}

		if (NextArgIndex >= Function->GetParamCount())
		{
			Test.AddError(FString::Printf(
				TEXT("AS global '%s' has %u parameters; AddArg cursor out of range at %u"),
				UTF8_TO_TCHAR(Function->GetDeclaration()),
				static_cast<uint32>(Function->GetParamCount()),
				NextArgIndex));
			bValid = false;
			return *this;
		}

		const int Code = Fn();
		if (Code != asSUCCESS)
		{
			Test.AddError(FString::Printf(
				TEXT("AS global '%s' SetArg index %u failed with code %d"),
				UTF8_TO_TCHAR(Function->GetDeclaration()), NextArgIndex, Code));
			bValid = false;
			return *this;
		}
		++NextArgIndex;
		return *this;
	}

	// Return-value extractors. We specialise via if-constexpr so callers
	// just say `ExecuteAndGet<int32>()`.
	template <typename R>
	R ReadReturn(const R& Fallback)
	{
		if constexpr (std::is_same_v<R, bool>)
		{
			return Context->GetReturnByte() != 0;
		}
		else if constexpr (std::is_same_v<R, uint8> || std::is_same_v<R, int8>)
		{
			return static_cast<R>(Context->GetReturnByte());
		}
		else if constexpr (std::is_same_v<R, uint16> || std::is_same_v<R, int16>)
		{
			return static_cast<R>(Context->GetReturnWord());
		}
		else if constexpr (std::is_same_v<R, uint32> || std::is_same_v<R, int32>)
		{
			return static_cast<R>(Context->GetReturnDWord());
		}
		else if constexpr (std::is_same_v<R, uint64> || std::is_same_v<R, int64>)
		{
			return static_cast<R>(Context->GetReturnQWord());
		}
		else if constexpr (std::is_same_v<R, float>)
		{
			return Context->GetReturnFloat();
		}
		else if constexpr (std::is_same_v<R, double>)
		{
			return Context->GetReturnDouble();
		}
		else if constexpr (std::is_pointer_v<R>)
		{
			// Object-pointer return (e.g. UObject*, script-class handle).
			return static_cast<R>(Context->GetReturnObject());
		}
		else
		{
			static_assert(sizeof(R) == 0, "Unsupported return type for FAngelscriptTestExecutor::ExecuteAndGet -- "
				"use ExecuteAndExtractStruct<T>() for USTRUCTs or call through a dedicated helper.");
			return Fallback;
		}
	}

	template <typename StructType>
	bool ReadReturnStructInternal(StructType& OutValue)
	{
		const void* Address = Context->GetAddressOfReturnValue();
		if (!Test.TestNotNull(TEXT("AS global return should provide a value address"), Address))
		{
			return false;
		}
		OutValue = *static_cast<const StructType*>(Address);
		return true;
	}

private:
	FAutomationTestBase& Test;
	FAngelscriptEngine& Engine;
	asIScriptFunction* Function = nullptr;
	asIScriptContext* Context = nullptr;
	TUniquePtr<FAngelscriptEngineScope> EngineScope;
	asUINT NextArgIndex = 0;
	bool bValid = false;
	bool bHasRun = false;
};

/** Legacy alias for FAngelscriptTestExecutor. */
using FASGlobalFunctionInvoker = FAngelscriptTestExecutor;
template<>struct TIntegerProperty<float>{using Type=FFloatProperty;};
template<>struct TIntegerProperty<double>{using Type=FDoubleProperty;};


using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileRejectedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    Summary={};if(!Engine)return false;
    if(!Test.TestEqual(TEXT("Original rejection uses complete compilation"),Type,ECompileType::FullReload)
        ||!Test.TestTrue(TEXT("Original rejection uses actual preprocessing"),UsePreprocessor))return false;
    const auto Previous=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Previous);};
    const FName ActualModule(*FPaths::GetBaseFilename(Filename));
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(Test);
    AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
    Summary.bCompileSucceeded=Candidate.Compile(ActualModule,Filename,Source,Observation);
    Summary.bUsedPreprocessor=Observation.bUsedPreprocessor;
    Summary.CompileResult=Observation.CompileResult;Summary.ModuleDescCount=1;
    Summary.CompiledModuleCount=Observation.CompiledModuleCount;Summary.ModuleNames.Add(ActualModule.ToString());
    for(const auto& D:Observation.Diagnostics)Summary.Diagnostics.Add({Filename,0,0,D.bIsError,false,D.Message});
    return Summary.bCompileSucceeded;
}
inline bool CompileAndExpectFailure(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	const TCHAR* ModuleName,
	const TCHAR* Source,
	const TCHAR* CaseLabel,
	TArrayView<const FString> ExpectedDiagnosticFragments)
{
	Test.AddInfo(FString(CaseLabel));

	for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
	{
		Test.AddExpectedErrorPlain(
			ExpectedFragment,
			EAutomationExpectedErrorFlags::Contains,
			-1);
	}
	Test.AddExpectedErrorPlain(
		TEXT("Hot reload failed due to script compile errors"),
		EAutomationExpectedErrorFlags::Contains,
		-1);
	Test.AddExpectedErrorPlain(
		TEXT("An error was encountered during angelscript hot reload"),
		EAutomationExpectedErrorFlags::Contains,
		-1);

	FAngelscriptCompileTraceSummary Summary;
	const FString ModuleNameString(ModuleName);
	const FString Filename = FString::Printf(TEXT("%s.as"), *ModuleNameString);
	CompileRejectedSource(
		Test, &Engine,
		ECompileType::FullReload,
		FName(*ModuleNameString),
		Filename,
		FString(Source),
		true,
		Summary,
		true);

	bool bPassed = true;
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should fail to compile as an explicit binding boundary"), *FString(CaseLabel)),
		Summary.bCompileSucceeded);
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s compile result should be Error"), *FString(CaseLabel)),
		Summary.CompileResult,
		ECompileResult::Error);

	for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
	{
		bool bFoundFragment = false;
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			if (Diagnostic.bIsError && Diagnostic.Message.Contains(ExpectedFragment))
			{
				bFoundFragment = true;
				break;
			}
		}

		bPassed &= Test.TestTrue(
			*FString::Printf(TEXT("%s diagnostics should contain '%s'"),
				*FString(CaseLabel),
				*ExpectedFragment),
			bFoundFragment);
	}

	if (!bPassed || Summary.Diagnostics.Num() == 0)
	{
		Test.AddInfo(FString::Printf(TEXT("%s compile diagnostics: %d"),
			*FString(CaseLabel),
			Summary.Diagnostics.Num()));
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			Test.AddInfo(FString::Printf(
				TEXT("  %s Row%d:Col%d %s"),
				Diagnostic.bIsError ? TEXT("ERROR") : (Diagnostic.bIsInfo ? TEXT("INFO") : TEXT("WARN")),
				Diagnostic.Row,
				Diagnostic.Column,
				*Diagnostic.Message));
		}
	}

	Engine.DiscardModule(*ModuleNameString);
	return bPassed;
}

inline bool CompileAndExpectFailure(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	const TCHAR* ModuleName,
	const FString& Source,
	const TCHAR* CaseLabel,
	TArrayView<const FString> ExpectedDiagnosticFragments)
{
	return CompileAndExpectFailure(
		Test,
		Engine,
		ModuleName,
		*Source,
		CaseLabel,
		ExpectedDiagnosticFragments);
}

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
inline bool ExecuteAndExpectException(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	const FString& ExpectedExceptionContains)
{
	const FString Label(CaseLabel);
	Test.AddInfo(Label);

	asIScriptFunction* Function = ResolveFunctionByDecl(Test, Module, FunctionDecl);
	if (Function == nullptr)
	{
		return false;
	}

	FAngelscriptEngineScope EngineScope(Engine);
	asIScriptContext* Context = Engine.CreateContext();
	if (!Test.TestNotNull(*FString::Printf(TEXT("%s should create execution context"), *Label), Context))
	{
		return false;
	}
	ON_SCOPE_EXIT { Context->Release(); };

	const int PrepareResult = Context->Prepare(Function);
	const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
	const FString ExceptionString = UTF8_TO_TCHAR(
		Context->GetExceptionString() != nullptr ? Context->GetExceptionString() : "");
	const int32 ExceptionLine = Context->GetExceptionLineNumber();

	bool bPassed = true;
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should Prepare successfully (code=%d)"), *Label, PrepareResult),
		PrepareResult,
		static_cast<int32>(asSUCCESS));
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should raise asEXECUTION_EXCEPTION (got=%d)"), *Label, ExecuteResult),
		ExecuteResult,
		static_cast<int32>(asEXECUTION_EXCEPTION));
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should produce non-empty exception text"), *Label),
		ExceptionString.IsEmpty());
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s exception '%s' should contain '%s'"),
			*Label, *ExceptionString, *ExpectedExceptionContains),
		ExceptionString.Contains(ExpectedExceptionContains));
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s should report a positive exception line (got=%d)"), *Label, ExceptionLine),
		ExceptionLine > 0);

	Test.AddInfo(FString::Printf(TEXT("%s raised at line %d: %s"), *Label, ExceptionLine, *ExceptionString));
	return bPassed;
}
struct FScopedAngelscriptModule
{
	FScopedAngelscriptModule(
		FAutomationTestBase& InTest,
		FCurrentScriptClassRuntime& InFixture,
		const TCHAR* InModuleName,
		const FString& Source)
		: Engine(*FAngelscriptEngine::TryGetByScriptEngine(InFixture.Runtime.CompiledOwner->GetScriptEngine()))
		, ModuleName(InModuleName)
	{
		const FString ModuleNameAnsi = ModuleName;
		const FTCHARToUTF8 ModuleNameUtf8(*ModuleNameAnsi);
		Module = BuildModule(InTest, InFixture, ModuleNameUtf8.Get(), Source);
	}

	~FScopedAngelscriptModule()
	{
		// BuildModule registers the module under `ModuleName` (the AS
		// preprocessor uses the requested filename stem as the module
		// name). Discarding by that same name is idempotent: even if
		// compile failed and Module is null, DiscardModule on a missing
		// name is a no-op in the engine.
		Engine.DiscardModule(*ModuleName);
	}

	FScopedAngelscriptModule(const FScopedAngelscriptModule&) = delete;
	FScopedAngelscriptModule& operator=(const FScopedAngelscriptModule&) = delete;

	bool IsValid() const { return Module != nullptr; }

	/** Resolved AS module. Caller must check IsValid() first. */
	asIScriptModule& GetModule() const
	{
		check(Module != nullptr);
		return *Module;
	}

	/** Composed module name (also queryable for AddExpectedError registrations). */
	const FString& GetModuleName() const { return ModuleName; }

private:
	FAngelscriptEngine& Engine;
	FString ModuleName;
	asIScriptModule* Module = nullptr;
};
struct FCurrentPropertyLeaf
{
    const FProperty* Property=nullptr;const void* Address=nullptr;
    const FProperty* GetProperty()const{return Property;}
    const void* GetPropertyAddress()const{return Address;}
    void* GetMutablePropertyAddress()const{return const_cast<void*>(Address);}
};
static bool ResolvePathOnObject(FAutomationTestBase& Test,UObject* Object,FStringView Path,FCurrentPropertyLeaf& Out)
{
    if(!Test.TestNotNull(TEXT("Reflective access requires a valid UObject"),Object))return false;
    const FString OwnedPath(Path);
    if(!Test.TestTrue(TEXT("Resolve original scalar/container/nested path through actual native reflection"),
        !OwnedPath.IsEmpty()&&AngelscriptTestPropertyPaths::ResolvePropertyPath(Object,*OwnedPath,Out.Property,Out.Address)))return false;
    return Test.TestNotNull(TEXT("Original reflected leaf has real value storage"),Out.Address);
}
template <typename PropertyType, typename ValueType>
bool GetByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, ValueType& OutValue)
{
	FCurrentPropertyLeaf Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const PropertyType* Typed = CastField<const PropertyType>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be %s"), Path.Len(), Path.GetData(), *PropertyType::StaticClass()->GetName()),
			Typed))
	{
		return false;
	}

	OutValue = Typed->GetPropertyValue(Leaf.GetPropertyAddress());
	return true;
}

template <typename PropertyType, typename ValueType>
bool SetByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, const ValueType& InValue)
{
	FCurrentPropertyLeaf Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const PropertyType* Typed = CastField<const PropertyType>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be %s"), Path.Len(), Path.GetData(), *PropertyType::StaticClass()->GetName()),
			Typed))
	{
		return false;
	}

	Typed->SetPropertyValue(Leaf.GetMutablePropertyAddress(), InValue);
	return true;
}

template <typename PropertyType, typename ValueType>
bool VerifyByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, const ValueType& Expected, const TCHAR* What = nullptr)
{
	ValueType Actual{};
	if (!GetByPath<PropertyType, ValueType>(Test, Object, Path, Actual))
	{
		return false;
	}

	const FString Description = What != nullptr
		? FString(What)
		: FString::Printf(TEXT("Property '%.*s' should equal expected value"), Path.Len(), Path.GetData());
	return Test.TestEqual(*Description, Actual, Expected);
}

inline bool GetObjectByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UObject*& OutValue)
{
	FCurrentPropertyLeaf Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FObjectPropertyBase* ObjProp = CastField<const FObjectPropertyBase>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a UObject reference"), Path.Len(), Path.GetData()),
			ObjProp))
	{
		return false;
	}

	OutValue = ObjProp->GetObjectPropertyValue(Leaf.GetPropertyAddress());
	return true;
}
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FAutomationTestBase& Test;
    UFunction* ActualFunction=nullptr;
    TArray<FProperty*> ActualInputs;
    bool ArgumentsValid=true;
    bool Called=false;
    FFunctionInvoker(FAutomationTestBase& InTest,UObject* Object,const TCHAR* Name)
        :FBoundValueUFunctionInvoker(InTest,Object,Name,Object->FindFunction(FName(Name))),Test(InTest),ActualFunction(Object->FindFunction(FName(Name)))
    {
        if(ActualFunction)for(TFieldIterator<FProperty> It(ActualFunction,EFieldIteratorFlags::ExcludeSuper);It;++It)
            if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm))ActualInputs.Add(*It);
    }
    FFunctionInvoker(FAutomationTestBase& InTest,UObject* Object,FName Name):FFunctionInvoker(InTest,Object,*Name.ToString()){}
    bool IsValid()const{return ArgumentsValid&&FBoundValueUFunctionInvoker::IsValid();}
    FObjectPropertyBase* ArrayElementProperty(FArrayProperty* Property)
    {
        auto* Inner=Property?CastField<FObjectPropertyBase>(Property->Inner):nullptr;
        if(!Test.TestNotNull(TEXT("Actual reflected component-array element storage"),Inner))return nullptr;
        if(!Test.TestTrue(TEXT("Component-array element class matches the original native component contract"),Inner->PropertyClass&&Inner->PropertyClass->IsChildOf(UActorComponent::StaticClass())))return nullptr;
        return Inner;
    }
    template<typename T> FFunctionInvoker& AddParam(const T& Value)
    {
        if(!IsValid())return *this;
        if constexpr(std::is_same_v<T,TArray<UActorComponent*>>)
        {
            FProperty* Field=nullptr;void* Memory=nullptr;if(!AddParamSlot(Field,Memory)){ArgumentsValid=false;return *this;}
            auto* Array=CastField<FArrayProperty>(Field);auto* Inner=ArrayElementProperty(Array);if(!Inner){ArgumentsValid=false;return *this;}
            FScriptArrayHelper Helper(Array,Memory);Helper.Resize(Value.Num());
            for(int32 Index=0;Index<Value.Num();++Index)
            {
                auto* Object=Value[Index];if(!Test.TestTrue(TEXT("Original seeded component matches reflected inner class"),!Object||Object->IsA(Inner->PropertyClass))){ArgumentsValid=false;return *this;}
                Inner->SetObjectPropertyValue(Helper.GetRawPtr(Index),Object);
            }
        }
        else FBoundValueUFunctionInvoker::AddParam<T>(Value);
        return *this;
    }
    bool Call(){Called=IsValid()&&FBoundValueUFunctionInvoker::Call();return Called;}
    template<typename T> T CallAndReturn(T Fallback)
    {
        if(!IsValid())return Fallback;
        if constexpr(std::is_pointer_v<T>&&std::is_base_of_v<UObject,std::remove_pointer_t<T>>)
        {
            auto* Property=CastField<FObjectPropertyBase>(ActualFunction->GetReturnProperty());
            if(!Test.TestNotNull(TEXT("Original object return has real reflected storage"),Property)||!Call())return Fallback;
            UObject* Value=Property->GetObjectPropertyValue_InContainer(GetParamsMemory());
            if(!Test.TestTrue(TEXT("Returned native object matches the requested C++ type"),!Value||Value->IsA(std::remove_pointer_t<T>::StaticClass())))return Fallback;
            return Cast<std::remove_pointer_t<T>>(Value);
        }
        else return FBoundValueUFunctionInvoker::CallAndReturn<T>(Fallback);
    }
    template<typename T> bool ReadParamAfterCall(int32 Index,T& Value)
    {
        if constexpr(std::is_same_v<T,TArray<UActorComponent*>>)
        {
            if(!Test.TestTrue(TEXT("Read original output only after a real call with a valid parameter index"),Called&&ActualInputs.IsValidIndex(Index)))return false;
            auto* Array=CastField<FArrayProperty>(ActualInputs[Index]);auto* Inner=ArrayElementProperty(Array);if(!Inner)return false;
            FScriptArrayHelper Helper(Array,Array->ContainerPtrToValuePtr<void>(GetParamsMemory()));Value.Reset(Helper.Num());
            for(int32 I=0;I<Helper.Num();++I)
            {
                UObject* Object=Inner->GetObjectPropertyValue(Helper.GetRawPtr(I));
                if(!Test.TestTrue(TEXT("Actual returned array element is a native component or null"),!Object||Object->IsA(UActorComponent::StaticClass())))return false;
                Value.Add(Cast<UActorComponent>(Object));
            }
            return true;
        }
        else return FBoundValueUFunctionInvoker::ReadParamAfterCall<T>(Index,Value);
    }
};

using FCurrentInterfaceListRuntime=FCurrentScriptClassRuntime;
    namespace AngelscriptNativeInterfaceTestHelpers
    {
        static void EnsureNativeInterfaceBound(FCurrentInterfaceListRuntime& Fixture,UClass* Class)
        {
            auto& Test=Fixture.Runtime.Test;auto* SDK=Fixture.Runtime.CompiledOwner->GetScriptEngine();
            if(!Test.TestNotNull(TEXT("Original native UInterface exists"),Class))return;
            const FString Name=FAngelscriptType::GetBoundClassName(Class);const FTCHARToUTF8 Utf8(*Name);
            Test.TestNotNull(TEXT("Original UInterface is already present in frozen Runtime Host"),SDK->GetTypeInfoByName(Utf8.Get()));
        }
    }
	inline void TickWorld(FAngelscriptEngine& Engine, UWorld& World, float DeltaTime, int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope WorldScope(Engine);
			World.Tick(ELevelTick::LEVELTICK_All, DeltaTime);

			for (TActorIterator<AActor> ActorIt(&World); ActorIt; ++ActorIt)
			{
				if (AActor* Actor = *ActorIt)
				{
					FAngelscriptEngineScope ActorScope(Engine, Actor);
					Actor->Tick(DeltaTime);

					TArray<UActorComponent*> Components;
					Actor->GetComponents(Components);
					for (UActorComponent* Component : Components)
					{
						if (Component != nullptr && Component->IsRegistered() && Component->IsComponentTickEnabled())
						{
							FAngelscriptEngineScope ComponentScope(Engine, Component);
							Component->TickComponent(DeltaTime, ELevelTick::LEVELTICK_All, &Component->PrimaryComponentTick);
						}
					}
				}
			}
		}
	}
	template <typename PropertyType, typename ValueType>
	inline bool ReadPropertyValue(
		FAutomationTestBase& Test,
		UObject* Object,
		FName PropertyName,
		ValueType& OutValue)
	{
		if (!Test.TestNotNull(TEXT("Test object should be valid for reflected property reads"), Object))
		{
			return false;
		}

		PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), PropertyName);
		if (!Test.TestNotNull(
			*FString::Printf(TEXT("Test property '%s' should exist"), *PropertyName.ToString()),
			Property))
		{
			return false;
		}

		OutValue = Property->GetPropertyValue_InContainer(Object);
		return true;
	}

	inline bool ReadIntPropertyChecked(
		FAutomationTestBase& Test,
		UObject* Object,
		FName PropertyName,
		int32& OutValue)
	{
		return ReadPropertyValue<FIntProperty>(Test, Object, PropertyName, OutValue);
	}

inline bool GetArrayNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FCurrentPropertyLeaf Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FArrayProperty* ArrayProp = CastField<const FArrayProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TArray"), Path.Len(), Path.GetData()),
			ArrayProp))
	{
		return false;
	}

	FScriptArrayHelper Helper(ArrayProp, Leaf.GetPropertyAddress());
	OutCount = Helper.Num();
	return true;
}
namespace AngelscriptFunctionalTestUtils
{
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using OriginalActorComponentsCoveragePrivate::TickWorld;
}
struct FAngelscriptTestWorld
{
	FAngelscriptTestWorld(FAutomationTestBase& InTest, FAngelscriptEngine& InEngine)
		: Test(InTest)
		, Engine(InEngine)
		, EngineScope(InEngine)
	{
		Spawner.InitializeGameSubsystems();
		World = &Spawner.GetWorld();
		bIsValid = Test.TestNotNull(TEXT("FAngelscriptTestWorld should create a valid test world"), World);
	}

	FAngelscriptTestWorld(const FAngelscriptTestWorld&) = delete;
	FAngelscriptTestWorld(FAngelscriptTestWorld&&) = delete;
	FAngelscriptTestWorld& operator=(const FAngelscriptTestWorld&) = delete;
	FAngelscriptTestWorld& operator=(FAngelscriptTestWorld&&) = delete;

	bool                IsValid() const   { return bIsValid && World != nullptr; }
	UWorld&             GetWorld() const  { return *World; }
	FAngelscriptEngine& GetEngine() const { return Engine; }
	FActorTestSpawner&  GetSpawner()      { return Spawner; }

	template <typename ActorType = AActor>
	ActorType* SpawnActorOfClass(
		UClass* ActorClass,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		const FVector& Location = FVector::ZeroVector,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		return AngelscriptFunctionalTestUtils::SpawnScriptActor<ActorType>(
			Test, Spawner, ActorClass, SpawnParameters, Location, Rotation);
	}

	void BeginPlay(AActor& Actor) const
	{
		AngelscriptFunctionalTestUtils::BeginPlayActor(Engine, Actor);
	}

	void BeginPlayAll(TArrayView<AActor* const> Actors) const
	{
		for (AActor* Actor : Actors)
		{
			if (Actor != nullptr)
			{
				AngelscriptFunctionalTestUtils::BeginPlayActor(Engine, *Actor);
			}
		}
	}

	void Tick(float DeltaTime, int32 NumTicks) const
	{
		if (IsValid())
		{
			AngelscriptFunctionalTestUtils::TickWorld(Engine, *World, DeltaTime, NumTicks);
		}
	}

	void TickViaManager(float DeltaTime, int32 NumTicks) const
	{
		if (!IsValid())
		{
			return;
		}

		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope WorldScope(Engine);
			World->Tick(ELevelTick::LEVELTICK_All, DeltaTime);
		}
	}

	static void DispatchActorTick(FAngelscriptEngine& InEngine, AActor& Actor, float DeltaTime, int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope ActorScope(InEngine, &Actor);
			Actor.Tick(DeltaTime);
		}
	}

	static void DispatchComponentTick(FAngelscriptEngine& InEngine, UActorComponent& Component, float DeltaTime, int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope ComponentScope(InEngine, &Component);
			Component.TickComponent(DeltaTime, ELevelTick::LEVELTICK_All, &Component.PrimaryComponentTick);
		}
	}

	void DispatchActorTick(AActor& Actor, float DeltaTime, int32 NumTicks) const
	{
		DispatchActorTick(Engine, Actor, DeltaTime, NumTicks);
	}

	void DispatchComponentTick(UActorComponent& Component, float DeltaTime, int32 NumTicks) const
	{
		DispatchComponentTick(Engine, Component, DeltaTime, NumTicks);
	}

	void DestroyAndDrain(AActor& Actor) const
	{
		Actor.Destroy();
		Tick(0.0f, 1);
	}

private:
	FAutomationTestBase&    Test;
	FAngelscriptEngine&     Engine;
	FActorTestSpawner       Spawner;
	FAngelscriptEngineScope EngineScope;
	UWorld*                 World = nullptr;
	bool                    bIsValid = false;
};
TEST_CLASS_WITH_FLAGS(OriginalActorComponentsCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{

private:
static bool CheckTrue(FAutomationTestBase& Test, const TCHAR* Message, bool bActual)
{
	FNoDiscardAsserter LocalAssert(Test);
	return LocalAssert.IsTrue(bActual, Message);
}

template <typename ActualType, typename ExpectedType>
static bool CheckEqual(FAutomationTestBase& Test, const TCHAR* Message, const ActualType& Actual, const ExpectedType& Expected)
{
	FNoDiscardAsserter LocalAssert(Test);
	return LocalAssert.AreEqual(Expected, Actual, Message);
}

template <typename ValueType>
static bool CheckNotNull(FAutomationTestBase& Test, const TCHAR* Message, const ValueType& Value)
{
	FNoDiscardAsserter LocalAssert(Test);
	return LocalAssert.IsNotNull(Value, Message);
}

template <typename ValueType>
static bool CheckNull(FAutomationTestBase& Test, const TCHAR* Message, const ValueType& Value)
{
	FNoDiscardAsserter LocalAssert(Test);
	return LocalAssert.IsNull(Value, Message);
}

static int32 CountComponentsByClass(const AActor* Actor, const UClass* ComponentClass)
{
	if (Actor == nullptr || ComponentClass == nullptr)
	{
		return 0;
	}

	int32 Count = 0;
	for (UActorComponent* Component : Actor->GetComponents())
	{
		if (Component != nullptr && Component->IsA(ComponentClass))
		{
			++Count;
		}
	}
	return Count;
}

template <typename ComponentType>
static ComponentType* FindComponentByName(const AActor* Actor, const FName ComponentName)
{
	if (Actor == nullptr)
	{
		return nullptr;
	}

	for (UActorComponent* Component : Actor->GetComponents())
	{
		if (Component != nullptr && Component->GetFName() == ComponentName)
		{
			return Cast<ComponentType>(Component);
		}
	}
	return nullptr;
}

static bool AreAllComponentsRegistered(const AActor* Actor)
{
	if (Actor == nullptr)
	{
		return false;
	}

	for (UActorComponent* Component : Actor->GetComponents())
	{
		if (Component == nullptr || !Component->IsRegistered())
		{
			return false;
		}
	}
	return true;
}

static FString DescribeComponents(const TArray<UActorComponent*>& Components)
{
	TArray<FString> Entries;
	Entries.Reserve(Components.Num());
	for (const UActorComponent* Component : Components)
	{
		if (Component == nullptr)
		{
			Entries.Add(TEXT("<null>"));
			continue;
		}

		Entries.Add(FString::Printf(TEXT("%s:%s"), *Component->GetName(), *Component->GetClass()->GetName()));
	}
	return FString::Join(Entries, TEXT(", "));
}

static bool InvokeComponentArrayOut(
	FAutomationTestBase& Test,
	UObject* Target,
	FName FunctionName,
	const TArray<UActorComponent*>& SeedComponents,
	TArray<UActorComponent*>& OutComponents)
{
	FFunctionInvoker Invoker(Test, Target, FunctionName);
	if (!Invoker.IsValid())
	{
		return false;
	}

	Invoker.AddParam<TArray<UActorComponent*>>(SeedComponents);
	return Invoker.Call() && Invoker.ReadParamAfterCall<TArray<UActorComponent*>>(0, OutComponents);
}

template <typename ComponentType>
static bool InvokeComponentReturn(
	FAutomationTestBase& Test,
	UObject* Target,
	FName FunctionName,
	ComponentType*& OutComponent)
{
	OutComponent = nullptr;
	FFunctionInvoker Invoker(Test, Target, FunctionName);
	if (!Invoker.IsValid())
	{
		return false;
	}

	OutComponent = Invoker.CallAndReturn<ComponentType*>(nullptr);
	return true;
}

static bool InvokeVoid(FAutomationTestBase& Test, UObject* Target, FName FunctionName)
{
	FFunctionInvoker Invoker(Test, Target, FunctionName);
	return Invoker.IsValid() && Invoker.Call();
}

static bool ReadComponentArrayProperty(
	FAutomationTestBase& Test,
	UObject* Object,
	FName PropertyName,
	TArray<UActorComponent*>& OutComponents)
{
	if (!CheckNotNull(Test, TEXT("Component array property read requires a valid object"), Object))
	{
		return false;
	}

	FArrayProperty* ArrayProperty = FindFProperty<FArrayProperty>(Object->GetClass(), PropertyName);
	if (!CheckNotNull(Test, *FString::Printf(TEXT("%s should be a reflected TArray property"), *PropertyName.ToString()), ArrayProperty))
	{
		return false;
	}

	FObjectPropertyBase* InnerObjectProperty = CastField<FObjectPropertyBase>(ArrayProperty->Inner);
	if (!CheckNotNull(Test, *FString::Printf(TEXT("%s should contain UObject references"), *PropertyName.ToString()), InnerObjectProperty))
	{
		return false;
	}

	void* ArrayAddress = ArrayProperty->ContainerPtrToValuePtr<void>(Object);
	FScriptArrayHelper Helper(ArrayProperty, ArrayAddress);
	OutComponents.Reset(Helper.Num());
	for (int32 Index = 0; Index < Helper.Num(); ++Index)
	{
		UObject* ElementObject = InnerObjectProperty->GetObjectPropertyValue(Helper.GetRawPtr(Index));
		OutComponents.Add(Cast<UActorComponent>(ElementObject));
	}
	return true;
}

public:
	TEST_METHOD(CreateComponent)
	{
FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorCreateComponent"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorCreateComponent.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorCreateComponent : AActor
{
	UFUNCTION()
	USceneComponent CreateDynamicRootForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), n"DynamicRoot"));
	}

	UFUNCTION()
	USceneComponent CreateDynamicChildForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), n"DynamicChild"));
	}

	UFUNCTION()
	UBillboardComponent CreateDynamicBillboardForCpp()
	{
		return Cast<UBillboardComponent>(CreateComponent(UBillboardComponent::StaticClass(), n"DynamicBillboard"));
	}

	UFUNCTION()
	USceneComponent CreateNamedSceneForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), n"CppReturnedNamedScene"));
	}

	UFUNCTION()
	UActorComponent FindDynamicRootForCpp()
	{
		return GetComponent(USceneComponent::StaticClass(), n"DynamicRoot");
	}

	UFUNCTION()
	UActorComponent FindDynamicBillboardForCpp()
	{
		return GetComponent(UBillboardComponent::StaticClass(), n"DynamicBillboard");
	}

	UFUNCTION()
	UActorComponent FindDynamicBillboardAsWrongTypeForCpp()
	{
		return GetComponent(UStaticMeshComponent::StaticClass(), n"DynamicBillboard");
	}
}
)AS"),
			TEXT("ATestActorCreateComponent"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!CheckNotNull(*TestRunner, TEXT("Actor should spawn"), Actor)) return;
		W.BeginPlay(*Actor);

		USceneComponent* DynamicRoot = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("CreateDynamicRootForCpp")), DynamicRoot)) return;
		if (!CheckNotNull(*TestRunner, TEXT("CreateComponent should return the first dynamic scene component to C++"), DynamicRoot)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("CreateComponent dynamic root returned to C++: %s:%s"), *DynamicRoot->GetName(), *DynamicRoot->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(FName(TEXT("DynamicRoot")), DynamicRoot->GetFName(), TEXT("CreateComponent root should preserve the requested object name")));
		ASSERT_THAT(AreEqual(Actor, DynamicRoot->GetOwner(), TEXT("CreateComponent root should be owned by the script actor")));
		ASSERT_THAT(AreEqual(DynamicRoot, Actor->GetRootComponent(), TEXT("CreateComponent should promote the first scene component to root")));

		USceneComponent* DynamicChild = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("CreateDynamicChildForCpp")), DynamicChild)) return;
		if (!CheckNotNull(*TestRunner, TEXT("CreateComponent should return the second dynamic scene component to C++"), DynamicChild)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("CreateComponent dynamic child returned to C++: %s:%s"), *DynamicChild->GetName(), *DynamicChild->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(FName(TEXT("DynamicChild")), DynamicChild->GetFName(), TEXT("CreateComponent child should preserve the requested object name")));
		ASSERT_THAT(AreEqual(Actor, DynamicChild->GetOwner(), TEXT("CreateComponent child should be owned by the script actor")));
		ASSERT_THAT(AreEqual(DynamicRoot, DynamicChild->GetAttachParent(), TEXT("CreateComponent should attach later scene components to the root")));

		UBillboardComponent* DynamicBillboard = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("CreateDynamicBillboardForCpp")), DynamicBillboard)) return;
		if (!CheckNotNull(*TestRunner, TEXT("CreateComponent should return the dynamic billboard component to C++"), DynamicBillboard)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("CreateComponent dynamic billboard returned to C++: %s:%s"), *DynamicBillboard->GetName(), *DynamicBillboard->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(FName(TEXT("DynamicBillboard")), DynamicBillboard->GetFName(), TEXT("CreateComponent billboard should preserve the requested object name")));
		ASSERT_THAT(AreEqual(Actor, DynamicBillboard->GetOwner(), TEXT("CreateComponent billboard should be owned by the script actor")));
		ASSERT_THAT(AreEqual(DynamicRoot, DynamicBillboard->GetAttachParent(), TEXT("CreateComponent should attach later scene-derived components to the root")));

		ASSERT_THAT(IsTrue(AreAllComponentsRegistered(Actor), TEXT("CreateComponent should register every created component")));
		ASSERT_THAT(AreEqual(3, CountComponentsByClass(Actor, USceneComponent::StaticClass()), TEXT("CreateComponent should leave exactly three scene components on this actor")));

		UActorComponent* FoundDynamicRoot = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindDynamicRootForCpp")), FoundDynamicRoot)) return;
		ASSERT_THAT(IsTrue(FoundDynamicRoot == DynamicRoot, TEXT("CreateComponent should make the dynamic root discoverable by name")));

		UActorComponent* FoundDynamicBillboard = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindDynamicBillboardForCpp")), FoundDynamicBillboard)) return;
		ASSERT_THAT(IsTrue(FoundDynamicBillboard == DynamicBillboard, TEXT("CreateComponent should make the dynamic billboard discoverable by name and class")));

		UActorComponent* WrongTypeBillboard = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindDynamicBillboardAsWrongTypeForCpp")), WrongTypeBillboard)) return;
		ASSERT_THAT(IsNull(WrongTypeBillboard, TEXT("CreateComponent should not return a named component through an unrelated class")));

		USceneComponent* ReturnedNamedScene = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("CreateNamedSceneForCpp")), ReturnedNamedScene)) return;
		if (!CheckNotNull(*TestRunner, TEXT("CreateComponent should return the newly created named component to C++"), ReturnedNamedScene)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("CreateComponent returned named component to C++: %s:%s"), *ReturnedNamedScene->GetName(), *ReturnedNamedScene->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(FName(TEXT("CppReturnedNamedScene")), ReturnedNamedScene->GetFName(), TEXT("Returned named component should preserve the requested object name")));
		ASSERT_THAT(AreEqual(Actor, ReturnedNamedScene->GetOwner(), TEXT("Returned named component should be owned by the script actor")));
		ASSERT_THAT(IsTrue(ReturnedNamedScene->IsRegistered(), TEXT("Returned named component should be registered")));
		ASSERT_THAT(AreEqual(DynamicRoot, ReturnedNamedScene->GetAttachParent(), TEXT("Returned named component should attach to the existing dynamic root")));
		ASSERT_THAT(AreEqual(ReturnedNamedScene, FindComponentByName<USceneComponent>(Actor, TEXT("CppReturnedNamedScene")), TEXT("CreateComponent should expose the returned named component in the actor component list")));
	}

	TEST_METHOD(GetComponent)
	{
FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorGetComponent"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorGetComponent.as"),
			TEXT(R"AS(
UCLASS()
class UTestActorGetComponentMissing : UActorComponent
{
}

UCLASS()
class ATestActorGetComponent : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UStaticMeshComponent Mesh;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UBillboardComponent Billboard;

	UFUNCTION()
	UActorComponent FindFirstSceneByClassForCpp()
	{
		return GetComponent(USceneComponent::StaticClass());
	}

	UFUNCTION()
	UActorComponent FindMeshByClassForCpp()
	{
		return GetComponent(UStaticMeshComponent::StaticClass());
	}

	UFUNCTION()
	UActorComponent FindRootByClassAndNameForCpp()
	{
		return GetComponent(USceneComponent::StaticClass(), n"RootScene");
	}

	UFUNCTION()
	UActorComponent FindMeshByParentClassAndNameForCpp()
	{
		return GetComponent(USceneComponent::StaticClass(), n"Mesh");
	}

	UFUNCTION()
	UActorComponent FindBillboardWithWrongClassForCpp()
	{
		return GetComponent(UStaticMeshComponent::StaticClass(), n"Billboard");
	}

	UFUNCTION()
	UActorComponent FindMissingSceneByNameForCpp()
	{
		return GetComponent(USceneComponent::StaticClass(), n"MissingScene");
	}

	UFUNCTION()
	UActorComponent FindMissingComponentByClassForCpp()
	{
		return GetComponent(UTestActorGetComponentMissing::StaticClass());
	}
}
)AS"),
			TEXT("ATestActorGetComponent"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!CheckNotNull(*TestRunner, TEXT("Actor should spawn"), Actor)) return;
		W.BeginPlay(*Actor);

		USceneComponent* RootScene = FindComponentByName<USceneComponent>(Actor, TEXT("RootScene"));
		UStaticMeshComponent* Mesh = FindComponentByName<UStaticMeshComponent>(Actor, TEXT("Mesh"));
		UBillboardComponent* Billboard = FindComponentByName<UBillboardComponent>(Actor, TEXT("Billboard"));
		if (!CheckNotNull(*TestRunner, TEXT("GetComponent fixture should have a root scene component"), RootScene)
			|| !CheckNotNull(*TestRunner, TEXT("GetComponent fixture should have a static mesh component"), Mesh)
			|| !CheckNotNull(*TestRunner, TEXT("GetComponent fixture should have a billboard component"), Billboard))
		{
			return;
		}

		UActorComponent* FirstSceneByClass = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindFirstSceneByClassForCpp")), FirstSceneByClass)) return;
		if (!CheckNotNull(*TestRunner, TEXT("GetComponent should find a scene component by class"), FirstSceneByClass)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetComponent first scene by class returned to C++: %s:%s"), *FirstSceneByClass->GetName(), *FirstSceneByClass->GetClass()->GetName()));
		ASSERT_THAT(IsTrue(FirstSceneByClass->IsA(USceneComponent::StaticClass()), TEXT("GetComponent result should satisfy the requested scene class")));

		UActorComponent* MeshByClass = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindMeshByClassForCpp")), MeshByClass)) return;
		if (!CheckNotNull(*TestRunner, TEXT("GetComponent should find Mesh by static mesh class"), MeshByClass)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetComponent mesh by class returned to C++: %s:%s"), *MeshByClass->GetName(), *MeshByClass->GetClass()->GetName()));
		ASSERT_THAT(IsTrue(MeshByClass == Mesh, TEXT("GetComponent should find Mesh by static mesh class")));

		UActorComponent* RootByName = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindRootByClassAndNameForCpp")), RootByName)) return;
		ASSERT_THAT(IsTrue(RootByName == RootScene, TEXT("GetComponent should find RootScene by class and name")));

		UActorComponent* MeshAsScene = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindMeshByParentClassAndNameForCpp")), MeshAsScene)) return;
		ASSERT_THAT(IsTrue(MeshAsScene == Mesh, TEXT("GetComponent should match a derived component when querying parent class plus name")));

		UActorComponent* WrongTypeByName = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindBillboardWithWrongClassForCpp")), WrongTypeByName)) return;
		ASSERT_THAT(IsNull(WrongTypeByName, TEXT("GetComponent should return null for matching name with wrong class")));

		UActorComponent* MissingByName = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindMissingSceneByNameForCpp")), MissingByName)) return;
		ASSERT_THAT(IsNull(MissingByName, TEXT("GetComponent should return null for a missing component name")));

		UActorComponent* MissingByClass = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("FindMissingComponentByClassForCpp")), MissingByClass)) return;
		ASSERT_THAT(IsNull(MissingByClass, TEXT("GetComponent should return null for an absent component class")));

		ASSERT_THAT(AreEqual(3, CountComponentsByClass(Actor, UActorComponent::StaticClass()), TEXT("GetComponent fixture should not create extra components")));
	}

	TEST_METHOD(GetOrCreateComponent)
	{
FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorGetOrCreateComponent"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorGetOrCreateComponent.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorGetOrCreateComponent : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UFUNCTION()
	UActorComponent GetExistingRootByNameForCpp()
	{
		return GetOrCreateComponent(USceneComponent::StaticClass(), n"RootScene");
	}

	UFUNCTION()
	UActorComponent GetExistingRootByClassForCpp()
	{
		return GetOrCreateComponent(USceneComponent::StaticClass());
	}

	UFUNCTION()
	USceneComponent CreateLazySceneForCpp()
	{
		return Cast<USceneComponent>(GetOrCreateComponent(USceneComponent::StaticClass(), n"LazyScene"));
	}

	UFUNCTION()
	UActorComponent GetLazySceneAgainForCpp()
	{
		return GetOrCreateComponent(USceneComponent::StaticClass(), n"LazyScene");
	}

	UFUNCTION()
	UBillboardComponent CreateLazyBillboardForCpp()
	{
		return Cast<UBillboardComponent>(GetOrCreateComponent(UBillboardComponent::StaticClass(), n"LazyBillboard"));
	}

	UFUNCTION()
	UActorComponent GetLazyBillboardBySceneClassForCpp()
	{
		return GetOrCreateComponent(USceneComponent::StaticClass(), n"LazyBillboard");
	}
}
)AS"),
			TEXT("ATestActorGetOrCreateComponent"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!CheckNotNull(*TestRunner, TEXT("Actor should spawn"), Actor)) return;
		W.BeginPlay(*Actor);

		USceneComponent* RootScene = FindComponentByName<USceneComponent>(Actor, TEXT("RootScene"));
		if (!CheckNotNull(*TestRunner, TEXT("GetOrCreateComponent should keep the original root scene"), RootScene)) return;

		UActorComponent* ExistingRootByName = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("GetExistingRootByNameForCpp")), ExistingRootByName)) return;
		if (!CheckNotNull(*TestRunner, TEXT("GetOrCreateComponent should return the default root by name"), ExistingRootByName)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetOrCreateComponent existing root by name returned to C++: %s:%s"), *ExistingRootByName->GetName(), *ExistingRootByName->GetClass()->GetName()));
		ASSERT_THAT(IsTrue(ExistingRootByName == RootScene, TEXT("GetOrCreateComponent should reuse the default root by name")));

		UActorComponent* ExistingRootByClass = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("GetExistingRootByClassForCpp")), ExistingRootByClass)) return;
		ASSERT_THAT(IsTrue(ExistingRootByClass == RootScene, TEXT("GetOrCreateComponent should reuse the default root by class")));
		ASSERT_THAT(AreEqual(RootScene, Actor->GetRootComponent(), TEXT("GetOrCreateComponent should not replace the root component")));

		USceneComponent* LazyScene = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("CreateLazySceneForCpp")), LazyScene)) return;
		if (!CheckNotNull(*TestRunner, TEXT("GetOrCreateComponent should create one lazy scene component"), LazyScene)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetOrCreateComponent lazy scene returned to C++: %s:%s"), *LazyScene->GetName(), *LazyScene->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(FName(TEXT("LazyScene")), LazyScene->GetFName(), TEXT("GetOrCreateComponent lazy scene should preserve the requested name")));
		ASSERT_THAT(AreEqual(Actor, LazyScene->GetOwner(), TEXT("GetOrCreateComponent lazy scene should be owned by the actor")));
		ASSERT_THAT(AreEqual(RootScene, LazyScene->GetAttachParent(), TEXT("GetOrCreateComponent should attach created scene components to the root")));

		UActorComponent* LazySceneAgain = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("GetLazySceneAgainForCpp")), LazySceneAgain)) return;
		ASSERT_THAT(IsTrue(LazySceneAgain == LazyScene, TEXT("GetOrCreateComponent should not duplicate a named scene component")));

		UBillboardComponent* LazyBillboard = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("CreateLazyBillboardForCpp")), LazyBillboard)) return;
		if (!CheckNotNull(*TestRunner, TEXT("GetOrCreateComponent should create one lazy billboard component"), LazyBillboard)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetOrCreateComponent lazy billboard returned to C++: %s:%s"), *LazyBillboard->GetName(), *LazyBillboard->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(FName(TEXT("LazyBillboard")), LazyBillboard->GetFName(), TEXT("GetOrCreateComponent lazy billboard should preserve the requested name")));
		ASSERT_THAT(AreEqual(Actor, LazyBillboard->GetOwner(), TEXT("GetOrCreateComponent lazy billboard should be owned by the actor")));
		ASSERT_THAT(AreEqual(RootScene, LazyBillboard->GetAttachParent(), TEXT("GetOrCreateComponent should attach created scene-derived components to the root")));

		UActorComponent* BillboardBySceneName = nullptr;
		if (!InvokeComponentReturn(*TestRunner, Actor, FName(TEXT("GetLazyBillboardBySceneClassForCpp")), BillboardBySceneName)) return;
		ASSERT_THAT(IsTrue(BillboardBySceneName == LazyBillboard, TEXT("GetOrCreateComponent should reuse derived components when parent class and name match")));
		ASSERT_THAT(AreEqual(3, CountComponentsByClass(Actor, UActorComponent::StaticClass()), TEXT("GetOrCreateComponent should not duplicate components when called repeatedly")));
	}

	TEST_METHOD(GetAllComponents)
	{
FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorGetAllComponents"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorGetAllComponents.as"),
			TEXT(R"AS(
UCLASS()
class UTestCompA : USceneComponent
{
}

UCLASS()
class UTestCompB : USceneComponent
{
}

UCLASS()
class UTestCompDerivedB : UTestCompB
{
}

UCLASS()
class ATestActorGetAllComponents : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UTestCompA CompA;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UTestCompB CompB;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UTestCompB CompB2;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UTestCompDerivedB DerivedB;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UTestCompDerivedB DerivedB2;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UBillboardComponent Billboard;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UBillboardComponent Billboard2;

	UPROPERTY()
	TArray<UActorComponent> LastBFamilyForCpp;

	UPROPERTY()
	TArray<UActorComponent> LastAllComponentsForCpp;

	UPROPERTY()
	TArray<UActorComponent> LastBillboardsForCpp;

	UFUNCTION()
	UActorComponent ReturnRootForCpp()
	{
		return CompA;
	}

	UFUNCTION()
	UActorComponent ReturnDerivedForCpp()
	{
		return DerivedB;
	}

	UFUNCTION()
	void FillAllActorComponentsForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UActorComponent::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void FillAllSceneComponentsForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(USceneComponent::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void FillBFamilyForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UTestCompB::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void FillDerivedBOnlyForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UTestCompDerivedB::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void FillBillboardsForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UBillboardComponent::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void FillNoStaticMeshMatchesForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UStaticMeshComponent::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void AppendBillboardsForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UBillboardComponent::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void StoreArraysForCpp()
	{
		LastBFamilyForCpp.Empty();
		GetAllComponents(UTestCompB::StaticClass(), LastBFamilyForCpp);

		LastAllComponentsForCpp.Empty();
		GetAllComponents(UActorComponent::StaticClass(), LastAllComponentsForCpp);

		LastBillboardsForCpp.Empty();
		GetAllComponents(UBillboardComponent::StaticClass(), LastBillboardsForCpp);
	}
}
)AS"),
			TEXT("ATestActorGetAllComponents"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!CheckNotNull(*TestRunner, TEXT("Actor should spawn"), Actor)) return;
		W.BeginPlay(*Actor);

		ASSERT_THAT(AreEqual(7, CountComponentsByClass(Actor, UActorComponent::StaticClass()), TEXT("GetAllComponents fixture should contain seven actor components")));
		ASSERT_THAT(AreEqual(7, CountComponentsByClass(Actor, USceneComponent::StaticClass()), TEXT("GetAllComponents fixture should contain seven scene components")));
		ASSERT_THAT(AreEqual(2, CountComponentsByClass(Actor, UBillboardComponent::StaticClass()), TEXT("GetAllComponents fixture should contain two billboard components")));

		UActorComponent* CompA = FindComponentByName<UActorComponent>(Actor, TEXT("CompA"));
		UActorComponent* CompB = FindComponentByName<UActorComponent>(Actor, TEXT("CompB"));
		UActorComponent* CompB2 = FindComponentByName<UActorComponent>(Actor, TEXT("CompB2"));
		UActorComponent* DerivedB = FindComponentByName<UActorComponent>(Actor, TEXT("DerivedB"));
		UActorComponent* DerivedB2 = FindComponentByName<UActorComponent>(Actor, TEXT("DerivedB2"));
		UActorComponent* Billboard = FindComponentByName<UActorComponent>(Actor, TEXT("Billboard"));
		UActorComponent* Billboard2 = FindComponentByName<UActorComponent>(Actor, TEXT("Billboard2"));
		if (!CheckNotNull(*TestRunner, TEXT("GetAllComponents C++ fixture should expose CompA"), CompA)
			|| !CheckNotNull(*TestRunner, TEXT("GetAllComponents C++ fixture should expose CompB"), CompB)
			|| !CheckNotNull(*TestRunner, TEXT("GetAllComponents C++ fixture should expose CompB2"), CompB2)
			|| !CheckNotNull(*TestRunner, TEXT("GetAllComponents C++ fixture should expose DerivedB"), DerivedB)
			|| !CheckNotNull(*TestRunner, TEXT("GetAllComponents C++ fixture should expose DerivedB2"), DerivedB2)
			|| !CheckNotNull(*TestRunner, TEXT("GetAllComponents C++ fixture should expose Billboard"), Billboard)
			|| !CheckNotNull(*TestRunner, TEXT("GetAllComponents C++ fixture should expose Billboard2"), Billboard2))
		{
			return;
		}

		FFunctionInvoker ReturnRootInvoker(*TestRunner, Actor, FName(TEXT("ReturnRootForCpp")));
		if (!ReturnRootInvoker.IsValid()) return;
		UActorComponent* ReturnedRoot = ReturnRootInvoker.CallAndReturn<UActorComponent*>(nullptr);
		ASSERT_THAT(AreEqual(CompA, ReturnedRoot, TEXT("Script should return CompA to C++ as a component object")));

		FFunctionInvoker ReturnDerivedInvoker(*TestRunner, Actor, FName(TEXT("ReturnDerivedForCpp")));
		if (!ReturnDerivedInvoker.IsValid()) return;
		UActorComponent* ReturnedDerived = ReturnDerivedInvoker.CallAndReturn<UActorComponent*>(nullptr);
		ASSERT_THAT(AreEqual(DerivedB, ReturnedDerived, TEXT("Script should return DerivedB to C++ as a component object")));

		TArray<UActorComponent*> AllActorComponents;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("FillAllActorComponentsForCpp")), {}, AllActorComponents)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents all actor components returned to C++: [%s]"), *DescribeComponents(AllActorComponents)));
		ASSERT_THAT(AreEqual(7, AllActorComponents.Num(), TEXT("All actor components returned to C++ should include every fixture component")));
		ASSERT_THAT(IsTrue(AllActorComponents.Contains(CompA), TEXT("All actor components returned to C++ should include CompA")));
		ASSERT_THAT(IsTrue(AllActorComponents.Contains(CompB), TEXT("All actor components returned to C++ should include CompB")));
		ASSERT_THAT(IsTrue(AllActorComponents.Contains(CompB2), TEXT("All actor components returned to C++ should include CompB2")));
		ASSERT_THAT(IsTrue(AllActorComponents.Contains(DerivedB), TEXT("All actor components returned to C++ should include DerivedB")));
		ASSERT_THAT(IsTrue(AllActorComponents.Contains(DerivedB2), TEXT("All actor components returned to C++ should include DerivedB2")));
		ASSERT_THAT(IsTrue(AllActorComponents.Contains(Billboard), TEXT("All actor components returned to C++ should include Billboard")));
		ASSERT_THAT(IsTrue(AllActorComponents.Contains(Billboard2), TEXT("All actor components returned to C++ should include Billboard2")));

		TArray<UActorComponent*> AllSceneComponents;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("FillAllSceneComponentsForCpp")), {}, AllSceneComponents)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents all scene components returned to C++: [%s]"), *DescribeComponents(AllSceneComponents)));
		ASSERT_THAT(AreEqual(7, AllSceneComponents.Num(), TEXT("All scene components returned to C++ should include every fixture component")));
		ASSERT_THAT(IsTrue(AllSceneComponents.Contains(CompA), TEXT("All scene components returned to C++ should include CompA")));
		ASSERT_THAT(IsTrue(AllSceneComponents.Contains(CompB), TEXT("All scene components returned to C++ should include CompB")));
		ASSERT_THAT(IsTrue(AllSceneComponents.Contains(CompB2), TEXT("All scene components returned to C++ should include CompB2")));
		ASSERT_THAT(IsTrue(AllSceneComponents.Contains(DerivedB), TEXT("All scene components returned to C++ should include DerivedB")));
		ASSERT_THAT(IsTrue(AllSceneComponents.Contains(DerivedB2), TEXT("All scene components returned to C++ should include DerivedB2")));
		ASSERT_THAT(IsTrue(AllSceneComponents.Contains(Billboard), TEXT("All scene components returned to C++ should include Billboard")));
		ASSERT_THAT(IsTrue(AllSceneComponents.Contains(Billboard2), TEXT("All scene components returned to C++ should include Billboard2")));

		TArray<UActorComponent*> BFamily;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("FillBFamilyForCpp")), {}, BFamily)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents B-family returned to C++: [%s]"), *DescribeComponents(BFamily)));
		ASSERT_THAT(AreEqual(4, BFamily.Num(), TEXT("B-family array returned to C++ should contain every base and derived component")));
		ASSERT_THAT(IsTrue(BFamily.Contains(CompB), TEXT("B-family array returned to C++ should include CompB")));
		ASSERT_THAT(IsTrue(BFamily.Contains(CompB2), TEXT("B-family array returned to C++ should include CompB2")));
		ASSERT_THAT(IsTrue(BFamily.Contains(DerivedB), TEXT("B-family array returned to C++ should include DerivedB")));
		ASSERT_THAT(IsTrue(BFamily.Contains(DerivedB2), TEXT("B-family array returned to C++ should include DerivedB2")));

		TArray<UActorComponent*> DerivedOnly;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("FillDerivedBOnlyForCpp")), {}, DerivedOnly)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents derived-only returned to C++: [%s]"), *DescribeComponents(DerivedOnly)));
		ASSERT_THAT(AreEqual(2, DerivedOnly.Num(), TEXT("Derived-only array returned to C++ should contain only derived instances")));
		ASSERT_THAT(IsTrue(DerivedOnly.Contains(DerivedB), TEXT("Derived-only array returned to C++ should include DerivedB")));
		ASSERT_THAT(IsTrue(DerivedOnly.Contains(DerivedB2), TEXT("Derived-only array returned to C++ should include DerivedB2")));
		ASSERT_THAT(IsFalse(DerivedOnly.Contains(CompB), TEXT("Derived-only array returned to C++ should not include base CompB")));

		TArray<UActorComponent*> Billboards;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("FillBillboardsForCpp")), {}, Billboards)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents billboards returned to C++: [%s]"), *DescribeComponents(Billboards)));
		ASSERT_THAT(AreEqual(2, Billboards.Num(), TEXT("Billboard array returned to C++ should contain both billboards")));
		ASSERT_THAT(IsTrue(Billboards.Contains(Billboard), TEXT("Billboard array returned to C++ should include Billboard")));
		ASSERT_THAT(IsTrue(Billboards.Contains(Billboard2), TEXT("Billboard array returned to C++ should include Billboard2")));

		TArray<UActorComponent*> NoStaticMeshMatches;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("FillNoStaticMeshMatchesForCpp")), {}, NoStaticMeshMatches)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents no static mesh matches returned to C++: [%s]"), *DescribeComponents(NoStaticMeshMatches)));
		ASSERT_THAT(AreEqual(0, NoStaticMeshMatches.Num(), TEXT("No-match array returned to C++ should stay empty")));

		TArray<UActorComponent*> SeededComponents;
		SeededComponents.Add(CompA);
		TArray<UActorComponent*> SeededBillboards;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("AppendBillboardsForCpp")), SeededComponents, SeededBillboards)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents seeded billboard append returned to C++: [%s]"), *DescribeComponents(SeededBillboards)));
		if (!CheckEqual(*TestRunner, TEXT("Seeded array returned to C++ should preserve seed and append both billboards"), SeededBillboards.Num(), 3)) return;
		ASSERT_THAT(AreEqual(CompA, SeededBillboards[0], TEXT("Seeded array returned to C++ should keep CompA as the seed element")));
		ASSERT_THAT(IsTrue(SeededBillboards.Contains(Billboard), TEXT("Seeded array returned to C++ should append Billboard")));
		ASSERT_THAT(IsTrue(SeededBillboards.Contains(Billboard2), TEXT("Seeded array returned to C++ should append Billboard2")));

		FFunctionInvoker StoreArraysInvoker(*TestRunner, Actor, FName(TEXT("StoreArraysForCpp")));
		if (!StoreArraysInvoker.IsValid() || !StoreArraysInvoker.Call()) return;

		TArray<UActorComponent*> StoredBFamily;
		if (!ReadComponentArrayProperty(*TestRunner, Actor, FName(TEXT("LastBFamilyForCpp")), StoredBFamily)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents B-family stored property read by C++: [%s]"), *DescribeComponents(StoredBFamily)));
		ASSERT_THAT(AreEqual(4, StoredBFamily.Num(), TEXT("Stored B-family array should contain four components")));
		ASSERT_THAT(IsTrue(StoredBFamily.Contains(CompB), TEXT("Stored B-family array should include CompB")));
		ASSERT_THAT(IsTrue(StoredBFamily.Contains(CompB2), TEXT("Stored B-family array should include CompB2")));
		ASSERT_THAT(IsTrue(StoredBFamily.Contains(DerivedB), TEXT("Stored B-family array should include DerivedB")));
		ASSERT_THAT(IsTrue(StoredBFamily.Contains(DerivedB2), TEXT("Stored B-family array should include DerivedB2")));

		TArray<UActorComponent*> StoredAllComponents;
		if (!ReadComponentArrayProperty(*TestRunner, Actor, FName(TEXT("LastAllComponentsForCpp")), StoredAllComponents)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents all components stored property read by C++: [%s]"), *DescribeComponents(StoredAllComponents)));
		ASSERT_THAT(AreEqual(7, StoredAllComponents.Num(), TEXT("Stored all-components array should contain seven components")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(CompA), TEXT("Stored all-components array should include CompA")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(CompB), TEXT("Stored all-components array should include CompB")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(CompB2), TEXT("Stored all-components array should include CompB2")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(DerivedB), TEXT("Stored all-components array should include DerivedB")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(DerivedB2), TEXT("Stored all-components array should include DerivedB2")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(Billboard), TEXT("Stored all-components array should include Billboard")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(Billboard2), TEXT("Stored all-components array should include Billboard2")));

		TArray<UActorComponent*> StoredBillboards;
		if (!ReadComponentArrayProperty(*TestRunner, Actor, FName(TEXT("LastBillboardsForCpp")), StoredBillboards)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("GetAllComponents billboards stored property read by C++: [%s]"), *DescribeComponents(StoredBillboards)));
		ASSERT_THAT(AreEqual(2, StoredBillboards.Num(), TEXT("Stored billboard array should contain two components")));
		ASSERT_THAT(IsTrue(StoredBillboards.Contains(Billboard), TEXT("Stored billboard array should include Billboard")));
		ASSERT_THAT(IsTrue(StoredBillboards.Contains(Billboard2), TEXT("Stored billboard array should include Billboard2")));
	}

	TEST_METHOD(ReturnComponentsToCpp)
	{
FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorReturnComponentsToCpp"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorReturnComponentsToCpp.as"),
			TEXT(R"AS(
UCLASS()
class UReturnComponentBase : USceneComponent
{
}

UCLASS()
class UReturnComponentDerived : UReturnComponentBase
{
}

UCLASS()
class ATestActorReturnComponentsToCpp : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UReturnComponentBase BaseA;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UReturnComponentBase BaseB;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UReturnComponentDerived DerivedA;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UReturnComponentDerived DerivedB;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UBillboardComponent BillboardA;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UBillboardComponent BillboardB;

	UPROPERTY()
	TArray<UActorComponent> StoredBaseFamily;

	UPROPERTY()
	TArray<UActorComponent> StoredAllComponents;

	UPROPERTY()
	TArray<UActorComponent> StoredBillboards;

	UFUNCTION()
	UActorComponent ReturnBaseAForCpp()
	{
		return BaseA;
	}

	UFUNCTION()
	UActorComponent ReturnDerivedBForCpp()
	{
		return DerivedB;
	}

	UFUNCTION()
	UActorComponent ReturnComponentByNameForCpp(FName ComponentName)
	{
		return GetComponent(UActorComponent::StaticClass(), ComponentName);
	}

	UFUNCTION()
	USceneComponent ReturnCreatedNamedSceneForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), n"CppExplicitNamedScene"));
	}

	UFUNCTION()
	void ReturnBaseFamilyArrayForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UReturnComponentBase::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void ReturnAllComponentsArrayForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UActorComponent::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void AppendBillboardArrayForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UBillboardComponent::StaticClass(), OutComponents);
	}

	UFUNCTION()
	void StoreComponentArraysForCpp()
	{
		StoredBaseFamily.Empty();
		GetAllComponents(UReturnComponentBase::StaticClass(), StoredBaseFamily);

		StoredAllComponents.Empty();
		GetAllComponents(UActorComponent::StaticClass(), StoredAllComponents);

		StoredBillboards.Empty();
		GetAllComponents(UBillboardComponent::StaticClass(), StoredBillboards);
	}
}
)AS"),
			TEXT("ATestActorReturnComponentsToCpp"));
		if (ScriptClass == nullptr) return;

		UClass* ReturnBaseClass = FindGeneratedClass(&Engine, TEXT("UReturnComponentBase"));
		UClass* ReturnDerivedClass = FindGeneratedClass(&Engine, TEXT("UReturnComponentDerived"));
		if (!CheckNotNull(*TestRunner, TEXT("ReturnComponentsToCpp should generate the base component class"), ReturnBaseClass)
			|| !CheckNotNull(*TestRunner, TEXT("ReturnComponentsToCpp should generate the derived component class"), ReturnDerivedClass))
		{
			return;
		}

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!CheckNotNull(*TestRunner, TEXT("Actor should spawn"), Actor)) return;
		W.BeginPlay(*Actor);

		UActorComponent* BaseA = FindComponentByName<UActorComponent>(Actor, TEXT("BaseA"));
		UActorComponent* BaseB = FindComponentByName<UActorComponent>(Actor, TEXT("BaseB"));
		UActorComponent* DerivedA = FindComponentByName<UActorComponent>(Actor, TEXT("DerivedA"));
		UActorComponent* DerivedB = FindComponentByName<UActorComponent>(Actor, TEXT("DerivedB"));
		UActorComponent* BillboardA = FindComponentByName<UActorComponent>(Actor, TEXT("BillboardA"));
		UActorComponent* BillboardB = FindComponentByName<UActorComponent>(Actor, TEXT("BillboardB"));
		if (!CheckNotNull(*TestRunner, TEXT("ReturnComponentsToCpp fixture should expose BaseA"), BaseA)
			|| !CheckNotNull(*TestRunner, TEXT("ReturnComponentsToCpp fixture should expose BaseB"), BaseB)
			|| !CheckNotNull(*TestRunner, TEXT("ReturnComponentsToCpp fixture should expose DerivedA"), DerivedA)
			|| !CheckNotNull(*TestRunner, TEXT("ReturnComponentsToCpp fixture should expose DerivedB"), DerivedB)
			|| !CheckNotNull(*TestRunner, TEXT("ReturnComponentsToCpp fixture should expose BillboardA"), BillboardA)
			|| !CheckNotNull(*TestRunner, TEXT("ReturnComponentsToCpp fixture should expose BillboardB"), BillboardB))
		{
			return;
		}

		ASSERT_THAT(IsTrue(BaseA->IsA(ReturnBaseClass), TEXT("BaseA should use the generated base component class")));
		ASSERT_THAT(IsTrue(DerivedA->IsA(ReturnDerivedClass), TEXT("DerivedA should use the generated derived component class")));

		FFunctionInvoker ReturnBaseInvoker(*TestRunner, Actor, FName(TEXT("ReturnBaseAForCpp")));
		if (!ReturnBaseInvoker.IsValid()) return;
		UActorComponent* ReturnedBaseA = ReturnBaseInvoker.CallAndReturn<UActorComponent*>(nullptr);
		if (!CheckNotNull(*TestRunner, TEXT("ReturnBaseAForCpp should return a component object"), ReturnedBaseA)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp single component returned to C++: %s:%s"), *ReturnedBaseA->GetName(), *ReturnedBaseA->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(BaseA, ReturnedBaseA, TEXT("ReturnBaseAForCpp should return BaseA to C++")));

		FFunctionInvoker ReturnDerivedInvoker(*TestRunner, Actor, FName(TEXT("ReturnDerivedBForCpp")));
		if (!ReturnDerivedInvoker.IsValid()) return;
		UActorComponent* ReturnedDerivedB = ReturnDerivedInvoker.CallAndReturn<UActorComponent*>(nullptr);
		if (!CheckNotNull(*TestRunner, TEXT("ReturnDerivedBForCpp should return a component object"), ReturnedDerivedB)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp derived component returned to C++: %s:%s"), *ReturnedDerivedB->GetName(), *ReturnedDerivedB->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(DerivedB, ReturnedDerivedB, TEXT("ReturnDerivedBForCpp should return DerivedB to C++")));

		FFunctionInvoker ReturnByNameInvoker(*TestRunner, Actor, FName(TEXT("ReturnComponentByNameForCpp")));
		if (!ReturnByNameInvoker.IsValid()) return;
		ReturnByNameInvoker.AddParam<FName>(FName(TEXT("BillboardB")));
		UActorComponent* ReturnedByName = ReturnByNameInvoker.CallAndReturn<UActorComponent*>(nullptr);
		if (!CheckNotNull(*TestRunner, TEXT("ReturnComponentByNameForCpp should return a component object"), ReturnedByName)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp component returned by name to C++: %s:%s"), *ReturnedByName->GetName(), *ReturnedByName->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(BillboardB, ReturnedByName, TEXT("ReturnComponentByNameForCpp should return the named BillboardB component")));

		TArray<UActorComponent*> BaseFamily;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("ReturnBaseFamilyArrayForCpp")), {}, BaseFamily)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp base-family array returned to C++: [%s]"), *DescribeComponents(BaseFamily)));
		ASSERT_THAT(AreEqual(4, BaseFamily.Num(), TEXT("Returned base-family array should contain base and derived instances")));
		ASSERT_THAT(IsTrue(BaseFamily.Contains(BaseA), TEXT("Returned base-family array should include BaseA")));
		ASSERT_THAT(IsTrue(BaseFamily.Contains(BaseB), TEXT("Returned base-family array should include BaseB")));
		ASSERT_THAT(IsTrue(BaseFamily.Contains(DerivedA), TEXT("Returned base-family array should include DerivedA")));
		ASSERT_THAT(IsTrue(BaseFamily.Contains(DerivedB), TEXT("Returned base-family array should include DerivedB")));

		TArray<UActorComponent*> AllComponents;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("ReturnAllComponentsArrayForCpp")), {}, AllComponents)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp all-component array returned to C++: [%s]"), *DescribeComponents(AllComponents)));
		ASSERT_THAT(AreEqual(7, AllComponents.Num(), TEXT("Returned all-component array should include every default component")));
		ASSERT_THAT(IsTrue(AllComponents.Contains(BaseA), TEXT("Returned all-component array should include BaseA")));
		ASSERT_THAT(IsTrue(AllComponents.Contains(BaseB), TEXT("Returned all-component array should include BaseB")));
		ASSERT_THAT(IsTrue(AllComponents.Contains(DerivedA), TEXT("Returned all-component array should include DerivedA")));
		ASSERT_THAT(IsTrue(AllComponents.Contains(DerivedB), TEXT("Returned all-component array should include DerivedB")));
		ASSERT_THAT(IsTrue(AllComponents.Contains(BillboardA), TEXT("Returned all-component array should include BillboardA")));
		ASSERT_THAT(IsTrue(AllComponents.Contains(BillboardB), TEXT("Returned all-component array should include BillboardB")));

		TArray<UActorComponent*> SeededComponents;
		SeededComponents.Add(BaseA);
		TArray<UActorComponent*> SeededBillboards;
		if (!InvokeComponentArrayOut(*TestRunner, Actor, FName(TEXT("AppendBillboardArrayForCpp")), SeededComponents, SeededBillboards)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp seeded billboard array returned to C++: [%s]"), *DescribeComponents(SeededBillboards)));
		if (!CheckEqual(*TestRunner, TEXT("Returned seeded billboard array should preserve the seed and append both billboards"), SeededBillboards.Num(), 3)) return;
		ASSERT_THAT(AreEqual(BaseA, SeededBillboards[0], TEXT("Returned seeded billboard array should keep BaseA as the seed element")));
		ASSERT_THAT(IsTrue(SeededBillboards.Contains(BillboardA), TEXT("Returned seeded billboard array should include BillboardA")));
		ASSERT_THAT(IsTrue(SeededBillboards.Contains(BillboardB), TEXT("Returned seeded billboard array should include BillboardB")));

		FFunctionInvoker StoreArraysInvoker(*TestRunner, Actor, FName(TEXT("StoreComponentArraysForCpp")));
		if (!StoreArraysInvoker.IsValid() || !StoreArraysInvoker.Call()) return;

		TArray<UActorComponent*> StoredBaseFamily;
		if (!ReadComponentArrayProperty(*TestRunner, Actor, FName(TEXT("StoredBaseFamily")), StoredBaseFamily)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp stored base-family property read by C++: [%s]"), *DescribeComponents(StoredBaseFamily)));
		ASSERT_THAT(AreEqual(4, StoredBaseFamily.Num(), TEXT("Stored base-family property should contain four components")));
		ASSERT_THAT(IsTrue(StoredBaseFamily.Contains(BaseA), TEXT("Stored base-family property should include BaseA")));
		ASSERT_THAT(IsTrue(StoredBaseFamily.Contains(BaseB), TEXT("Stored base-family property should include BaseB")));
		ASSERT_THAT(IsTrue(StoredBaseFamily.Contains(DerivedA), TEXT("Stored base-family property should include DerivedA")));
		ASSERT_THAT(IsTrue(StoredBaseFamily.Contains(DerivedB), TEXT("Stored base-family property should include DerivedB")));

		TArray<UActorComponent*> StoredAllComponents;
		if (!ReadComponentArrayProperty(*TestRunner, Actor, FName(TEXT("StoredAllComponents")), StoredAllComponents)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp stored all-component property read by C++: [%s]"), *DescribeComponents(StoredAllComponents)));
		ASSERT_THAT(AreEqual(7, StoredAllComponents.Num(), TEXT("Stored all-component property should contain seven components")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(BaseA), TEXT("Stored all-component property should include BaseA")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(BaseB), TEXT("Stored all-component property should include BaseB")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(DerivedA), TEXT("Stored all-component property should include DerivedA")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(DerivedB), TEXT("Stored all-component property should include DerivedB")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(BillboardA), TEXT("Stored all-component property should include BillboardA")));
		ASSERT_THAT(IsTrue(StoredAllComponents.Contains(BillboardB), TEXT("Stored all-component property should include BillboardB")));

		TArray<UActorComponent*> StoredBillboards;
		if (!ReadComponentArrayProperty(*TestRunner, Actor, FName(TEXT("StoredBillboards")), StoredBillboards)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp stored billboard property read by C++: [%s]"), *DescribeComponents(StoredBillboards)));
		ASSERT_THAT(AreEqual(2, StoredBillboards.Num(), TEXT("Stored billboard property should contain two components")));
		ASSERT_THAT(IsTrue(StoredBillboards.Contains(BillboardA), TEXT("Stored billboard property should include BillboardA")));
		ASSERT_THAT(IsTrue(StoredBillboards.Contains(BillboardB), TEXT("Stored billboard property should include BillboardB")));

		FFunctionInvoker CreateNamedInvoker(*TestRunner, Actor, FName(TEXT("ReturnCreatedNamedSceneForCpp")));
		if (!CreateNamedInvoker.IsValid()) return;
		USceneComponent* CreatedNamedScene = CreateNamedInvoker.CallAndReturn<USceneComponent*>(nullptr);
		if (!CheckNotNull(*TestRunner, TEXT("ReturnCreatedNamedSceneForCpp should return a dynamically created named component"), CreatedNamedScene)) return;
		TestRunner->AddInfo(FString::Printf(TEXT("ReturnComponentsToCpp dynamically created named component returned to C++: %s:%s"), *CreatedNamedScene->GetName(), *CreatedNamedScene->GetClass()->GetName()));
		ASSERT_THAT(AreEqual(FName(TEXT("CppExplicitNamedScene")), CreatedNamedScene->GetFName(), TEXT("Returned dynamically created component should preserve its requested name")));
		ASSERT_THAT(AreEqual(Actor, CreatedNamedScene->GetOwner(), TEXT("Returned dynamically created component should be owned by the actor")));
		ASSERT_THAT(IsTrue(CreatedNamedScene->IsRegistered(), TEXT("Returned dynamically created component should be registered")));
	}
};
}
#endif
