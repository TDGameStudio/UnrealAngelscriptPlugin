#include "CQTest.h"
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
namespace OriginalHandlesCoveragePrivate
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
    FAutomationTestBase& Test;bool ArgumentsValid=true;
    FFunctionInvoker(FAutomationTestBase& InTest,UObject* Object,const TCHAR* Name)
        :FBoundValueUFunctionInvoker(InTest,Object,Name,Object->FindFunction(FName(Name))),Test(InTest){}
    FFunctionInvoker(FAutomationTestBase& InTest,UObject* Object,FName Name)
        :FFunctionInvoker(InTest,Object,*Name.ToString()){}
    bool IsValid()const{return ArgumentsValid&&FBoundValueUFunctionInvoker::IsValid();}
    template<typename T> FFunctionInvoker& AddParam(const T& Value)
    {
        if(!ArgumentsValid)return *this;
        if constexpr(std::is_pointer_v<T> && std::is_base_of_v<UObject,std::remove_pointer_t<T>>)
        {
            FProperty* Property=nullptr;void* Storage=nullptr;
            if(!AddParamSlot(Property,Storage)){ArgumentsValid=false;return *this;}
            auto* ObjectProperty=CastField<FObjectPropertyBase>(Property);
            ArgumentsValid=Test.TestNotNull(TEXT("Actual UObject reflection argument"),ObjectProperty);
            if(!ArgumentsValid)return *this;
            ArgumentsValid=Test.TestTrue(TEXT("Original object argument matches reflected class"),!Value||Value->IsA(ObjectProperty->PropertyClass));
            if(ArgumentsValid)ObjectProperty->SetObjectPropertyValue(Storage,Value);
        }
        else if constexpr(std::is_same_v<T,TSubclassOf<UObject>>)
        {
            FProperty* Property=nullptr;void* Storage=nullptr;
            if(!AddParamSlot(Property,Storage)){ArgumentsValid=false;return *this;}
            auto* ClassProperty=CastField<FClassProperty>(Property);
            ArgumentsValid=Test.TestNotNull(TEXT("Original subclass argument has actual FClassProperty storage"),ClassProperty);
            if(ArgumentsValid)ArgumentsValid=Test.TestTrue(TEXT("Original subclass argument satisfies native MetaClass"),!Value.Get()||Value.Get()->IsChildOf(ClassProperty->MetaClass));
            if(ArgumentsValid)ClassProperty->SetObjectPropertyValue(Storage,Value.Get());
        }
        else FBoundValueUFunctionInvoker::AddParam<T>(Value);
        return *this;
    }
    bool Call(){return ArgumentsValid&&FBoundValueUFunctionInvoker::Call();}
    template<typename T>T CallAndReturn(T Fallback)
    {return ArgumentsValid?FBoundValueUFunctionInvoker::CallAndReturn<T>(Fallback):Fallback;}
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
TEST_CLASS_WITH_FLAGS(OriginalHandlesCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ObjectReferenceBasics)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageHandles_ObjectRefBasics"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesObjectRefBasics.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageHandlesObjectRefActor : AActor
			{
				UPROPERTY()
				bool DeclarationWorked = false;

				UPROPERTY()
				bool NullCheckPassed = false;

				UPROPERTY()
				bool AssignmentWorked = false;

				UPROPERTY()
				bool IsValidCheckPassed = false;

				UPROPERTY()
				AActor ActorRef;

				UPROPERTY()
				UObject ObjectRef;

				UPROPERTY()
				APawn PawnRef;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test declaration - references are null by default
					AActor TempActor;
					if (TempActor == nullptr)
					{
						DeclarationWorked = true;
					}

					// Test null check
					if (ActorRef == nullptr)
					{
						NullCheckPassed = true;
					}

					// Test assignment
					ActorRef = this;
					if (ActorRef != nullptr && ActorRef == this)
					{
						AssignmentWorked = true;
					}

					// Test IsValid
					if (!IsValid(ObjectRef) && IsValid(ActorRef))
					{
						IsValidCheckPassed = true;
					}

					// Assign different types
					PawnRef = Cast<APawn>(SpawnActor(APawn::StaticClass()));
					ObjectRef = PawnRef;
				}
			}
			)AS")),
			TEXT("ACoverageHandlesObjectRefActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Object reference basics actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Object reference basics actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DeclarationWorked"), true, TEXT("Object reference declaration should default to null"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NullCheckPassed"), true, TEXT("Null check should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AssignmentWorked"), true, TEXT("Object reference assignment should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsValidCheckPassed"), true, TEXT("IsValid should distinguish null from valid references"))));
	}

	TEST_METHOD(ObjectReferenceOperations)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageHandles_ObjectRefOps"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesObjectRefOps.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageHandlesObjectRefOpsActor : APawn
			{
				UPROPERTY()
				bool CastToBaseWorked = false;

				UPROPERTY()
				bool CastToDerivedWorked = false;

				UPROPERTY()
				bool CastToUnrelatedFailed = false;

				UPROPERTY()
				bool ComparisonWorked = false;

				UPROPERTY()
				bool GetClassWorked = false;

				UPROPERTY()
				bool GetNameWorked = false;

				UPROPERTY()
				FString ActorName;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test Cast to base class
					AActor ActorBase = Cast<AActor>(this);
					if (ActorBase != nullptr)
					{
						CastToBaseWorked = true;
					}

					// Test Cast back to derived
					APawn PawnDerived = Cast<APawn>(ActorBase);
					if (PawnDerived != nullptr && PawnDerived == this)
					{
						CastToDerivedWorked = true;
					}

					// Test Cast to unrelated type
					APlayerController Controller = Cast<APlayerController>(this);
					if (Controller == nullptr)
					{
						CastToUnrelatedFailed = true;
					}

					// Test comparison operators
					AActor Ref1 = this;
					AActor Ref2 = this;
					AActor OtherRef = SpawnActor(AActor::StaticClass());
					if (Ref1 == Ref2 && Ref1 != OtherRef)
					{
						ComparisonWorked = true;
					}

					// Test GetClass
					UClass MyClass = GetClass();
					if (MyClass != nullptr)
					{
						GetClassWorked = true;
					}

					// Test GetName
					FString Name = GetName().ToString();
					if (!Name.IsEmpty())
					{
						GetNameWorked = true;
						ActorName = Name;
					}
				}
			}
			)AS")),
			TEXT("ACoverageHandlesObjectRefOpsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Object reference operations actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Object reference operations actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CastToBaseWorked"), true, TEXT("Cast to base class should succeed"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CastToDerivedWorked"), true, TEXT("Cast back to derived should succeed"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CastToUnrelatedFailed"), true, TEXT("Cast to unrelated type should fail"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ComparisonWorked"), true, TEXT("Reference comparison should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GetClassWorked"), true, TEXT("GetClass should return valid UClass"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GetNameWorked"), true, TEXT("GetName should return non-empty string"))));
	}

	TEST_METHOD(TSubclassOfUsage)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageHandles_TSubclassOf"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesTSubclassOf.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageHandlesTSubclassOfActor : AActor
			{
				UPROPERTY(EditDefaultsOnly)
				TSubclassOf<AActor> ActorClass;

				UPROPERTY(EditAnywhere)
				TSubclassOf<APawn> PawnClass;

				UPROPERTY()
				bool DeclarationWorked = false;

				UPROPERTY()
				bool AssignmentWorked = false;

				UPROPERTY()
				bool NullCheckWorked = false;

				UPROPERTY()
				bool GetWorked = false;

				UPROPERTY()
				bool ComparisonWorked = false;

				UPROPERTY()
				bool SpawnWithClassWorked = false;

				UPROPERTY()
				bool IsChildOfWorked = false;

				UPROPERTY()
				AActor SpawnedActor;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test declaration
					TSubclassOf<AActor> TempClass;
					DeclarationWorked = true;

					// Test null by default
					if (TempClass == nullptr)
					{
						NullCheckWorked = true;
					}

					// Test assignment
					ActorClass = AActor::StaticClass();
					PawnClass = APawn::StaticClass();
					if (ActorClass != nullptr && PawnClass != nullptr)
					{
						AssignmentWorked = true;
					}

					// Test Get method
					UClass ClassRef = ActorClass.Get();
					if (ClassRef != nullptr)
					{
						GetWorked = true;
					}

					// Test comparison
					TSubclassOf<AActor> SameClass = AActor::StaticClass();
					if (ActorClass == SameClass)
					{
						ComparisonWorked = true;
					}

					// Test spawning with TSubclassOf
					if (ActorClass != nullptr)
					{
						SpawnedActor = SpawnActor(ActorClass);
						if (SpawnedActor != nullptr)
						{
							SpawnWithClassWorked = true;
						}
					}

					// Test IsChildOf type checking
					UClass PawnClassRef = PawnClass.Get();
					if (PawnClassRef != nullptr && PawnClassRef.IsChildOf(AActor::StaticClass()))
					{
						IsChildOfWorked = true;
					}
				}
			}
			)AS")),
			TEXT("ACoverageHandlesTSubclassOfActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("TSubclassOf actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		// Verify property types
		const FProperty* ActorClassProp = ScriptClass->FindPropertyByName(FName(TEXT("ActorClass")));
		ASSERT_THAT(IsNotNull(ActorClassProp, TEXT("ActorClass property should exist")));
		if (ActorClassProp == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ActorClassProp->IsA<FClassProperty>(), TEXT("ActorClass should be FClassProperty")));
		ASSERT_THAT(IsTrue(ActorClassProp->HasAnyPropertyFlags(CPF_Edit), TEXT("EditDefaultsOnly should set CPF_Edit")));

		const FProperty* PawnClassProp = ScriptClass->FindPropertyByName(FName(TEXT("PawnClass")));
		ASSERT_THAT(IsNotNull(PawnClassProp, TEXT("PawnClass property should exist")));
		if (PawnClassProp == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(PawnClassProp->IsA<FClassProperty>(), TEXT("PawnClass should be FClassProperty")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("TSubclassOf actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DeclarationWorked"), true, TEXT("TSubclassOf declaration should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AssignmentWorked"), true, TEXT("TSubclassOf assignment should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NullCheckWorked"), true, TEXT("TSubclassOf null check should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GetWorked"), true, TEXT("TSubclassOf Get should return UClass"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ComparisonWorked"), true, TEXT("TSubclassOf comparison should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SpawnWithClassWorked"), true, TEXT("SpawnActor with TSubclassOf should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsChildOfWorked"), true, TEXT("IsChildOf type check should work"))));
	}

	TEST_METHOD(SoftReferenceUsage)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageHandles_SoftRef"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesSoftRef.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageHandlesSoftRefActor : AActor
			{
				UPROPERTY()
				TSoftObjectPtr<AActor> SoftActorRef;

				UPROPERTY()
				TSoftClassPtr<AActor> SoftClassRef;

				UPROPERTY()
				bool SoftObjectDeclarationWorked = false;

				UPROPERTY()
				bool SoftObjectAssignmentWorked = false;

				UPROPERTY()
				bool SoftObjectIsNullWorked = false;

				UPROPERTY()
				bool SoftObjectIsValidWorked = false;

				UPROPERTY()
				bool SoftObjectGetWorked = false;

				UPROPERTY()
				bool SoftObjectToStringWorked = false;

				UPROPERTY()
				bool SoftClassDeclarationWorked = false;

				UPROPERTY()
				bool SoftClassAssignmentWorked = false;

				UPROPERTY()
				bool SoftClassGetWorked = false;

				UPROPERTY()
				FString SoftObjectPathString;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// --- TSoftObjectPtr tests ---

					// Test declaration
					TSoftObjectPtr<AActor> TempSoft;
					SoftObjectDeclarationWorked = true;

					// Test IsNull on empty soft reference
					if (TempSoft.IsNull())
					{
						SoftObjectIsNullWorked = true;
					}

					// Test assignment
					AActor SpawnedActor = SpawnActor(AActor::StaticClass());
					SoftActorRef = SpawnedActor;
					if (SoftActorRef.IsValid())
					{
						SoftObjectAssignmentWorked = true;
					}

					// Test IsValid
					if (!TempSoft.IsValid() && SoftActorRef.IsValid())
					{
						SoftObjectIsValidWorked = true;
					}

					// Test Get method
					AActor Retrieved = SoftActorRef.Get();
					if (Retrieved == SpawnedActor)
					{
						SoftObjectGetWorked = true;
					}

					// Test ToString path
					FString PathString = SoftActorRef.ToString();
					if (!PathString.IsEmpty())
					{
						SoftObjectToStringWorked = true;
						SoftObjectPathString = PathString;
					}

					// --- TSoftClassPtr tests ---

					// Test declaration
					TSoftClassPtr<AActor> TempSoftClass;
					SoftClassDeclarationWorked = true;

					// Test assignment
					SoftClassRef = AActor::StaticClass();
					if (!SoftClassRef.IsNull())
					{
						SoftClassAssignmentWorked = true;
					}

					// Test Get method
					TSubclassOf<AActor> ClassRef = SoftClassRef.Get();
					if (ClassRef.IsValid() && ClassRef.IsChildOf(AActor::StaticClass()))
					{
						SoftClassGetWorked = true;
					}
				}
			}
			)AS")),
			TEXT("ACoverageHandlesSoftRefActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Soft reference actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Soft reference actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// TSoftObjectPtr verifications
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftObjectDeclarationWorked"), true, TEXT("TSoftObjectPtr declaration should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftObjectAssignmentWorked"), true, TEXT("TSoftObjectPtr assignment should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftObjectIsNullWorked"), true, TEXT("TSoftObjectPtr IsNull should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftObjectIsValidWorked"), true, TEXT("TSoftObjectPtr IsValid should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftObjectGetWorked"), true, TEXT("TSoftObjectPtr Get should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftObjectToStringWorked"), true, TEXT("TSoftObjectPtr ToString should work"))));

		// TSoftClassPtr verifications
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftClassDeclarationWorked"), true, TEXT("TSoftClassPtr declaration should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftClassAssignmentWorked"), true, TEXT("TSoftClassPtr assignment should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftClassGetWorked"), true, TEXT("TSoftClassPtr Get should work"))));
	}

	TEST_METHOD(ReferenceValidityChecks)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageHandles_Validity"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesValidity.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageHandlesValidityActor : AActor
			{
				UPROPERTY()
				bool IsValidForNullObjectFailed = false;

				UPROPERTY()
				bool IsValidForValidObjectPassed = false;

				UPROPERTY()
				bool IsValidAfterDestroyFailed = false;

				UPROPERTY()
				bool SoftRefIsValidWorked = false;

				UPROPERTY()
				bool WeakRefIsValidWorked = false;

				UPROPERTY()
				bool WeakRefInvalidAfterDestroy = false;

				UPROPERTY()
				AActor TempActor;

				UPROPERTY()
				TWeakObjectPtr<AActor> WeakRef;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test IsValid with null
					AActor NullRef = nullptr;
					if (!IsValid(NullRef))
					{
						IsValidForNullObjectFailed = true;
					}

					// Test IsValid with valid object
					if (IsValid(this))
					{
						IsValidForValidObjectPassed = true;
					}

					// Test IsValid with TSoftObjectPtr
					TSoftObjectPtr<AActor> SoftRef = this;
					if (SoftRef.IsValid())
					{
						SoftRefIsValidWorked = true;
					}

					// Test IsValid with TWeakObjectPtr
					TempActor = SpawnActor(AActor::StaticClass());
					WeakRef = TempActor;
					if (WeakRef.IsValid())
					{
						WeakRefIsValidWorked = true;
					}

					// Destroy actor and check weak ref becomes invalid
					TempActor.DestroyActor();

					// After destruction, weak ref should be invalid
					if (!WeakRef.IsValid())
					{
						WeakRefInvalidAfterDestroy = true;
					}

					// IsValid on destroyed object should fail
					if (!IsValid(TempActor))
					{
						IsValidAfterDestroyFailed = true;
					}
				}
			}
			)AS")),
			TEXT("ACoverageHandlesValidityActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Validity checks actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Validity checks actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Tick to allow destruction and deferred check
		TickWorld(Engine, Spawner.GetWorld(), 0.0f, 2);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsValidForNullObjectFailed"), true, TEXT("IsValid should return false for null"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsValidForValidObjectPassed"), true, TEXT("IsValid should return true for valid object"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsValidAfterDestroyFailed"), true, TEXT("IsValid should return false after destruction"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SoftRefIsValidWorked"), true, TEXT("TSoftObjectPtr IsValid should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("WeakRefIsValidWorked"), true, TEXT("TWeakObjectPtr IsValid should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("WeakRefInvalidAfterDestroy"), true, TEXT("TWeakObjectPtr should become invalid after object destruction"))));
	}

	TEST_METHOD(NativeInterfaceReferenceHandles)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		AngelscriptNativeInterfaceTestHelpers::EnsureNativeInterfaceBound(Fixture,UAngelscriptNativeParentInterface::StaticClass());

		static const FName ModuleName(TEXT("ASCoverageHandles_NativeInterfaceRefs"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesNativeInterfaceRefs.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageHandlesNativeInterfaceRefsActor : AActor, UAngelscriptNativeParentInterface
			{
				UAngelscriptNativeParentInterface InterfaceRef;

				UAngelscriptNativeParentInterface ClearedInterfaceRef;

				UPROPERTY()
				int NativeValue = 37;

				UPROPERTY()
				int ParameterValue = 0;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UPROPERTY()
				bool DefaultNullWorked = false;

				UPROPERTY()
				bool CastAssignmentWorked = false;

				UPROPERTY()
				bool InterfaceDispatchWorked = false;

				UPROPERTY()
				bool InterfaceParameterWorked = false;

				UPROPERTY()
				bool NullResetWorked = false;

				UFUNCTION()
				int GetNativeValue() const
				{
					return NativeValue;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
					NativeMarker = Marker;
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, int& Value)
				{
					Value += Delta;
				}

				void AcceptInterface(UAngelscriptNativeParentInterface InInterface)
				{
					if (InInterface != nullptr)
					{
						int Adjusted = 5;
						InInterface.AdjustNativeValue(4, Adjusted);
						ParameterValue = InInterface.GetNativeValue() + Adjusted;
						InterfaceParameterWorked = ParameterValue == 46;
					}
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UAngelscriptNativeParentInterface EmptyRef;
					DefaultNullWorked = EmptyRef == nullptr;

					UObject SelfObject = this;
					InterfaceRef = Cast<UAngelscriptNativeParentInterface>(SelfObject);
					CastAssignmentWorked = InterfaceRef != nullptr;

					if (InterfaceRef != nullptr)
					{
						InterfaceDispatchWorked = InterfaceRef.GetNativeValue() == 37;
						InterfaceRef.SetNativeMarker(n"FromNativeInterfaceHandle");
						AcceptInterface(InterfaceRef);
					}

					ClearedInterfaceRef = InterfaceRef;
					ClearedInterfaceRef = nullptr;
					NullResetWorked = ClearedInterfaceRef == nullptr;
				}
			}
			)AS")),
			TEXT("ACoverageHandlesNativeInterfaceRefsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Native interface handle actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ScriptClass->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass()), TEXT("Script actor should implement the native parent interface")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Native interface handle actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DefaultNullWorked"), true, TEXT("Native interface references should default to null"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CastAssignmentWorked"), true, TEXT("Native interface references should assign from Cast<I>"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("InterfaceDispatchWorked"), true, TEXT("Native interface references should dispatch methods"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("InterfaceParameterWorked"), true, TEXT("Native interface references should pass through AS parameters"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NullResetWorked"), true, TEXT("Native interface references should reset to null"))));

		int32 ParameterValue = 0;
		ASSERT_THAT(IsTrue(ReadIntPropertyChecked(*TestRunner, Actor, TEXT("ParameterValue"), ParameterValue), TEXT("ParameterValue should be readable")));
		ASSERT_THAT(AreEqual(46, ParameterValue, TEXT("Interface parameter should preserve dispatch and ref argument mutation")));

		FName NativeMarker = NAME_None;
		ASSERT_THAT(IsTrue(GetByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("NativeMarker"), NativeMarker), TEXT("NativeMarker should be readable")));
		ASSERT_THAT(AreEqual(FName(TEXT("FromNativeInterfaceHandle")), NativeMarker, TEXT("Interface setter should mutate actor state")));
	}

	TEST_METHOD(UObjectNewObjectTObjectPtrAndSubclassReferences)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageHandles_AdvancedRefs"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesAdvancedRefs.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageHandlesAdvancedRefsActor : AActor
			{
				UPROPERTY()
				UObject GenericObject;

				UPROPERTY()
				TObjectPtr<UObject> SmartObject;

				UPROPERTY()
				TSubclassOf<UObject> ObjectClass;

				UPROPERTY()
				bool UObjectNullAssignmentEqualityWorked = false;

				UPROPERTY()
				bool NewObjectOuterWorked = false;

				UPROPERTY()
				bool TObjectPtrRoutedToObjectProperty = false;

				UPROPERTY()
				bool SubclassParameterWorked = false;

				UPROPERTY()
				bool ReflectedSubclassParameterWorked = false;

				UPROPERTY()
				bool SubclassCreatedInstance = false;

				void AcceptObjectClass(TSubclassOf<UObject> InClass)
				{
					SubclassParameterWorked = InClass != nullptr && InClass.IsChildOf(UTexture2D::StaticClass());
					ObjectClass = InClass;
				}

				UFUNCTION()
				void AcceptClassFromCpp(TSubclassOf<UObject> InClass)
				{
					ReflectedSubclassParameterWorked = InClass != nullptr && InClass.IsChildOf(UTexture2D::StaticClass());
					AcceptObjectClass(InClass);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UObject EmptyObject = nullptr;
					UObjectNullAssignmentEqualityWorked = EmptyObject == nullptr;

					GenericObject = NewObject(this, UTexture2D::StaticClass(), n"CoverageHandlesAdvancedRefsTexture");
					NewObjectOuterWorked = GenericObject != nullptr &&
						GenericObject.GetOuter() == this &&
						GenericObject.IsA(UTexture2D::StaticClass());

					SmartObject = GenericObject;
					UObject RawObject = SmartObject;
					TObjectPtrRoutedToObjectProperty = RawObject == GenericObject &&
						SmartObject.Get() == GenericObject;

					AcceptObjectClass(UTexture2D::StaticClass());
					UObject CreatedFromSubclass = NewObject(this, ObjectClass, n"CoverageHandlesAdvancedRefsSubclassTexture");
					SubclassCreatedInstance = CreatedFromSubclass != nullptr &&
						CreatedFromSubclass.GetOuter() == this &&
						CreatedFromSubclass.IsA(UTexture2D::StaticClass());
				}
			}
			)AS")),
			TEXT("ACoverageHandlesAdvancedRefsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Advanced handles actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const FProperty* SmartObjectProp = ScriptClass->FindPropertyByName(FName(TEXT("SmartObject")));
		ASSERT_THAT(IsNotNull(SmartObjectProp, TEXT("SmartObject property should exist")));
		if (SmartObjectProp == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(SmartObjectProp->IsA<FObjectProperty>(), TEXT("TObjectPtr<UObject> should emit an object property")));
		ASSERT_THAT(IsTrue(SmartObjectProp->HasAnyPropertyFlags(CPF_TObjectPtr), TEXT("TObjectPtr<UObject> should preserve routing flag")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Advanced handles actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("UObjectNullAssignmentEqualityWorked"), true, TEXT("UObject handle null assignment and equality should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NewObjectOuterWorked"), true, TEXT("NewObject should honor an actor Outer"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("TObjectPtrRoutedToObjectProperty"), true, TEXT("TObjectPtr<UObject> should route like a UObject handle"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SubclassParameterWorked"), true, TEXT("TSubclassOf<UObject> should pass through AS function parameters"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SubclassCreatedInstance"), true, TEXT("NewObject should create from a stored TSubclassOf class"))));

		UObject* GenericObject = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("GenericObject"), GenericObject), TEXT("GenericObject should be readable")));
		ASSERT_THAT(IsNotNull(GenericObject, TEXT("GenericObject should hold the created UObject")));
		if (GenericObject == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), GenericObject->GetOuter(), TEXT("C++ should observe the actor as NewObject Outer")));

		FFunctionInvoker Invoker(*TestRunner, Actor, FName(TEXT("AcceptClassFromCpp")));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptClassFromCpp should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}
		Invoker.AddParam<TSubclassOf<UObject>>(TSubclassOf<UObject>(UTexture2D::StaticClass()));
		ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("Reflected TSubclassOf<UObject> parameter invocation should succeed")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ReflectedSubclassParameterWorked"), true, TEXT("Reflected TSubclassOf<UObject> parameter should be consumed"))));
	}

	TEST_METHOD(WeakObjectPtrArrayContainerAndReassignment)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageHandles_WeakArrayReassign"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesWeakArrayReassign.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageHandlesWeakArrayReassignActor : AActor
			{
				UPROPERTY()
				TArray<TWeakObjectPtr<AActor>> WeakActors;

				UPROPERTY()
				TWeakObjectPtr<AActor> ReassignedWeakActor;

				UPROPERTY()
				bool ArrayStoredWeakReferences = false;

				UPROPERTY()
				bool ArrayNullElementComparedToNull = false;

				UPROPERTY()
				bool DestroyedElementInvalidated = false;

				UPROPERTY()
				bool ReassignedToNewObject = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					AActor FirstActor = SpawnActor(AActor::StaticClass());
					AActor SecondActor = SpawnActor(AActor::StaticClass());
					AActor ReplacementActor = SpawnActor(AActor::StaticClass());

					TWeakObjectPtr<AActor> WeakFirst = FirstActor;
					TWeakObjectPtr<AActor> WeakSecond = SecondActor;
					TWeakObjectPtr<AActor> EmptyWeak;

					WeakActors.Add(WeakFirst);
					WeakActors.Add(WeakSecond);
					WeakActors.Add(EmptyWeak);

					ArrayStoredWeakReferences = WeakActors.Num() == 3 &&
						WeakActors[0].Get() == FirstActor &&
						WeakActors[1].Get() == SecondActor;
					ArrayNullElementComparedToNull = WeakActors[2] == nullptr;

					SecondActor.DestroyActor();
					DestroyedElementInvalidated = WeakActors[1] == nullptr &&
						WeakActors[1].Get() == nullptr &&
						!WeakActors[1].IsValid();

					ReassignedWeakActor = FirstActor;
					ReassignedWeakActor = ReplacementActor;
					ReassignedToNewObject = ReassignedWeakActor.IsValid() &&
						ReassignedWeakActor.Get() == ReplacementActor &&
						ReassignedWeakActor.Get() != FirstActor;
				}
			}
			)AS")),
			TEXT("ACoverageHandlesWeakArrayReassignActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Weak array/reassignment actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const FArrayProperty* WeakActorsProp = CastField<FArrayProperty>(ScriptClass->FindPropertyByName(FName(TEXT("WeakActors"))));
		ASSERT_THAT(IsNotNull(WeakActorsProp, TEXT("WeakActors property should be an array")));
		if (WeakActorsProp == nullptr)
		{
			return;
		}

		const FWeakObjectProperty* WeakActorsInnerProp = CastField<FWeakObjectProperty>(WeakActorsProp->Inner);
		ASSERT_THAT(IsNotNull(WeakActorsInnerProp, TEXT("WeakActors array should store weak object pointers")));
		if (WeakActorsInnerProp == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(AActor::StaticClass(), WeakActorsInnerProp->PropertyClass, TEXT("WeakActors inner property should target AActor")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Weak array/reassignment actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		int32 WeakActorCount = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("WeakActors"), WeakActorCount), TEXT("WeakActors array length should be readable")));
		ASSERT_THAT(AreEqual(3, WeakActorCount, TEXT("WeakActors should retain the expected number of entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ArrayStoredWeakReferences"), true, TEXT("TArray<TWeakObjectPtr<AActor>> should store live weak references"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ArrayNullElementComparedToNull"), true, TEXT("TArray<TWeakObjectPtr<AActor>> should store and compare null weak elements"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DestroyedElementInvalidated"), true, TEXT("Destroyed actor weak array element should invalidate deterministically"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ReassignedToNewObject"), true, TEXT("TWeakObjectPtr should reassign from one valid object to another"))));
	}

	TEST_METHOD(SoftReferencePathConstructionAndPendingBoundary)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageHandles_SoftPathBoundary"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesSoftPathBoundary.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS(Config=Game)
			class ACoverageHandlesSoftPathBoundaryActor : AActor
			{
				UPROPERTY()
				TSoftObjectPtr<UTexture2D> TextureFromPath;

				UPROPERTY()
				TSoftObjectPtr<AActor> CrossLevelActorPath;

				UPROPERTY(Config)
				TSoftClassPtr<AActor> ConfiguredActorClass;

				UPROPERTY()
				bool ConstructedObjectPath = false;

				UPROPERTY()
				bool MissingObjectIsPending = false;

				UPROPERTY()
				bool CrossLevelPathStored = false;

				UPROPERTY()
				bool ResourcePathCanResolve = false;

				UPROPERTY()
				bool ConfiguredClassPathWorked = false;

				UPROPERTY()
				bool MissingClassIsPending = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FSoftObjectPath TexturePath("/Engine/EngineResources/DefaultTexture.DefaultTexture");
					TextureFromPath = TSoftObjectPtr<UTexture2D>(TexturePath);
					ConstructedObjectPath = TextureFromPath.ToSoftObjectPath() == TexturePath &&
						TextureFromPath.ToString() == TexturePath.ToString();

					TSoftObjectPtr<UTexture2D> MissingTexture(FSoftObjectPath("/Game/Coverage/MissingTexture.MissingTexture"));
					MissingObjectIsPending = !MissingTexture.IsNull() &&
						!MissingTexture.IsValid() &&
						MissingTexture.IsPending();

					CrossLevelActorPath = TSoftObjectPtr<AActor>(FSoftObjectPath("/Game/Coverage/OtherMap.OtherMap:PersistentLevel.OtherActor"));
					CrossLevelPathStored = CrossLevelActorPath.IsPending() &&
						CrossLevelActorPath.ToString().Contains("PersistentLevel");

					UObject ResolvedTexture = TextureFromPath.ToSoftObjectPath().TryLoad();
					ResourcePathCanResolve = Cast<UTexture2D>(ResolvedTexture) != nullptr;

					ConfiguredActorClass = TSoftClassPtr<AActor>(FSoftObjectPath("/Script/Engine.Actor"));
					TSubclassOf<AActor> LoadedClass = ConfiguredActorClass.Get();
					ConfiguredClassPathWorked = LoadedClass.IsValid() &&
						LoadedClass.IsChildOf(AActor::StaticClass()) &&
						ConfiguredActorClass.ToString().Contains("Actor");

					TSoftClassPtr<AActor> MissingActorClass(FSoftObjectPath("/Game/Coverage/MissingActorClass.MissingActorClass_C"));
					MissingClassIsPending = !MissingActorClass.IsNull() &&
						!MissingActorClass.IsValid() &&
						MissingActorClass.IsPending();
				}
			}
			)AS")),
			TEXT("ACoverageHandlesSoftPathBoundaryActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Soft path boundary actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const FSoftObjectProperty* TextureFromPathProp = CastField<FSoftObjectProperty>(ScriptClass->FindPropertyByName(FName(TEXT("TextureFromPath"))));
		ASSERT_THAT(IsNotNull(TextureFromPathProp, TEXT("TextureFromPath should be emitted as FSoftObjectProperty")));
		if (TextureFromPathProp == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UTexture2D::StaticClass(), TextureFromPathProp->PropertyClass, TEXT("TextureFromPath should target UTexture2D")));

		const FSoftClassProperty* ConfiguredActorClassProp = CastField<FSoftClassProperty>(ScriptClass->FindPropertyByName(FName(TEXT("ConfiguredActorClass"))));
		ASSERT_THAT(IsNotNull(ConfiguredActorClassProp, TEXT("ConfiguredActorClass should be emitted as FSoftClassProperty")));
		if (ConfiguredActorClassProp == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ConfiguredActorClassProp->HasAnyPropertyFlags(CPF_Config), TEXT("UPROPERTY(Config) should set CPF_Config on TSoftClassPtr")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Soft path boundary actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ConstructedObjectPath"), true, TEXT("TSoftObjectPtr should construct from FSoftObjectPath"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("MissingObjectIsPending"), true, TEXT("TSoftObjectPtr.IsPending should report unresolved path-only object references"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CrossLevelPathStored"), true, TEXT("TSoftObjectPtr should preserve cross-level actor object paths"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ResourcePathCanResolve"), true, TEXT("FSoftObjectPath should support on-demand resource loading"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ConfiguredClassPathWorked"), true, TEXT("TSoftClassPtr should construct from a configured class path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("MissingClassIsPending"), true, TEXT("TSoftClassPtr.IsPending should report unresolved class paths"))));
	}

	TEST_METHOD(GCReachabilityAndWeakInvalidationBoundary)
	{
		UAngelscriptNativeParentInterface::StaticClass();
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageHandles_GCReachability"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageHandlesGCReachability.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageHandlesGCReachabilityActor : AActor
			{
				UPROPERTY()
				UObject StrongObject;

				UPROPERTY()
				TArray<UObject> StrongObjects;

				UPROPERTY()
				TWeakObjectPtr<UObject> WeakStrongObject;

				UPROPERTY()
				TWeakObjectPtr<UObject> WeakContainerObject;

				UPROPERTY()
				TWeakObjectPtr<AActor> WeakDestroyedActor;

				UPROPERTY()
				bool StrongPropertySurvivedGC = false;

				UPROPERTY()
				bool StrongContainerSurvivedGC = false;

				UPROPERTY()
				bool WeakDestroyedActorInvalidated = false;

				UPROPERTY()
				bool WeakPointersObserveStrongReachability = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					StrongObject = NewObject(this, UTexture2D::StaticClass(), n"CoverageHandlesGCStrongTexture");
					UObject ContainerObject = NewObject(this, UTexture2D::StaticClass(), n"CoverageHandlesGCContainerTexture");
					StrongObjects.Add(ContainerObject);

					WeakStrongObject = StrongObject;
					WeakContainerObject = ContainerObject;

					AActor DestroyedActor = SpawnActor(AActor::StaticClass());
					WeakDestroyedActor = DestroyedActor;
					DestroyedActor.DestroyActor();

					CoverageGC::ForceGarbageCollectionNow();

					StrongPropertySurvivedGC = StrongObject != nullptr &&
						WeakStrongObject.IsValid() &&
						WeakStrongObject.Get() == StrongObject;
					StrongContainerSurvivedGC = StrongObjects.Num() == 1 &&
						StrongObjects[0] != nullptr &&
						WeakContainerObject.IsValid() &&
						WeakContainerObject.Get() == StrongObjects[0];
					WeakDestroyedActorInvalidated = WeakDestroyedActor == nullptr &&
						WeakDestroyedActor.Get() == nullptr &&
						!WeakDestroyedActor.IsValid();
					WeakPointersObserveStrongReachability = StrongPropertySurvivedGC &&
						StrongContainerSurvivedGC &&
						WeakStrongObject.Get() != WeakContainerObject.Get();
				}
			}
			)AS")),
			TEXT("ACoverageHandlesGCReachabilityActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC reachability actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const FArrayProperty* StrongObjectsProp = CastField<FArrayProperty>(ScriptClass->FindPropertyByName(FName(TEXT("StrongObjects"))));
		ASSERT_THAT(IsNotNull(StrongObjectsProp, TEXT("StrongObjects property should be an array")));
		if (StrongObjectsProp == nullptr)
		{
			return;
		}

		const FObjectProperty* StrongObjectsInnerProp = CastField<FObjectProperty>(StrongObjectsProp->Inner);
		ASSERT_THAT(IsNotNull(StrongObjectsInnerProp, TEXT("StrongObjects array should store UObject handles")));
		if (StrongObjectsInnerProp == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), StrongObjectsInnerProp->PropertyClass, TEXT("StrongObjects inner property should target UObject")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC reachability actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StrongPropertySurvivedGC"), true, TEXT("UPROPERTY UObject handle should keep NewObject reachable across forced GC"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StrongContainerSurvivedGC"), true, TEXT("TArray<UObject> UPROPERTY should keep contained NewObject reachable across forced GC"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("WeakDestroyedActorInvalidated"), true, TEXT("TWeakObjectPtr should invalidate after observed actor destruction"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("WeakPointersObserveStrongReachability"), true, TEXT("Weak pointers should observe but not replace strong UPROPERTY reachability"))));
	}
};
}
#endif
