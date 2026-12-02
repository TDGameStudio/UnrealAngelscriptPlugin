#include "CQTest.h"
#include "Engine/EngineTypes.h"
#include "Components/BillboardComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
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
namespace OriginalActorLifecycleCoveragePrivate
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
namespace AngelscriptFunctionalTestUtils
{
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using OriginalActorLifecycleCoveragePrivate::TickWorld;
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
inline bool GetEnumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int64& OutValue)
{
	FCurrentPropertyLeaf Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FProperty* Prop = Leaf.GetProperty();
	if (const FEnumProperty* EnumProp = CastField<const FEnumProperty>(Prop))
	{
		OutValue = EnumProp->GetUnderlyingProperty()->GetSignedIntPropertyValue(Leaf.GetPropertyAddress());
		return true;
	}
	if (const FByteProperty* ByteProp = CastField<const FByteProperty>(Prop))
	{
		OutValue = static_cast<int64>(ByteProp->GetPropertyValue(Leaf.GetPropertyAddress()));
		return true;
	}

	Test.AddError(FString::Printf(
		TEXT("Property '%.*s' is not an enum-backed property (type=%s)"),
		Path.Len(), Path.GetData(),
		Prop != nullptr ? *Prop->GetClass()->GetName() : TEXT("<null>")));
	return false;
}
	constexpr float DefaultActorTestDeltaTime = 0.016f;
	constexpr int32 DefaultActorTestTickCount = 3;

	inline void EnableActorTick(AActor& Actor)
	{
		Actor.PrimaryActorTick.bCanEverTick = true;
		Actor.SetActorTickEnabled(true);
		Actor.RegisterAllActorTickFunctions(true, false);
	}

	inline void TickWorldThroughTickManager(
		FAngelscriptEngine& Engine,
		UWorld& World,
		float DeltaTime,
		int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope WorldScope(Engine);
			World.Tick(ELevelTick::LEVELTICK_All, DeltaTime);
		}
	}

TEST_CLASS_WITH_FLAGS(OriginalActorLifecycleCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(BeginPlay)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorBeginPlay"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorBeginPlay.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorBeginPlay : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EventCallCount += 1;
	}
}
)AS"),
			TEXT("ATestActorBeginPlay"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("BeginPlay actor should spawn"))) return;
		W.BeginPlay(*Actor);

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), 1,
			TEXT("BeginPlay should run exactly once when the script actor is spawned"));
	}

	TEST_METHOD(DefaultsAndHelperFunction)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorDefaultsAndHelperFunction"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorDefaultsAndHelperFunction.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorDefaultsAndHelperFunction : AActor
{
	UPROPERTY()
	int Health = 125;

	UPROPERTY()
	FString DisplayName = "FunctionalActor";

	UPROPERTY()
	bool bBeginPlayTriggered = false;

	default SetReplicates(true);
	default Tags.Add(n"FunctionalActor");
	default PrimaryActorTick.TickInterval = 0.25;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		bBeginPlayTriggered = true;
	}

	UFUNCTION()
	int GetHealthValue()
	{
		return Health;
	}
}
)AS"),
			TEXT("ATestActorDefaultsAndHelperFunction"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Actor should spawn"))) return;

		ASSERT_THAT(IsTrue(Actor->GetIsReplicated(), TEXT("Script default should enable replication")));
		ASSERT_THAT(IsTrue(Actor->ActorHasTag(TEXT("FunctionalActor")), TEXT("Script default should add the expected actor tag")));
		ASSERT_THAT(IsNear(0.25f, Actor->PrimaryActorTick.TickInterval, UE_KINDA_SMALL_NUMBER, TEXT("Script default should apply the configured tick interval")));

		W.BeginPlay(*Actor);

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Health"), 125,
			TEXT("Actor default should preserve reflected int value"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("DisplayName"), FString(TEXT("FunctionalActor")),
			TEXT("Actor default should preserve reflected string value"));
		VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bBeginPlayTriggered"), true,
			TEXT("BeginPlay should set the reflected marker"));

		FFunctionInvoker Invoker(*TestRunner, Actor, FName(TEXT("GetHealthValue")));
		if (!Invoker.IsValid()) return;
		ASSERT_THAT(AreEqual(125, Invoker.CallAndReturn<int32>(INDEX_NONE), TEXT("Helper UFUNCTION should return the reflected Health value")));
	}

	TEST_METHOD(BeginPlayIdempotent)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorBeginPlayIdempotent"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorBeginPlayIdempotent.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorBeginPlayIdempotent : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EventCallCount += 1;
	}
}
)AS"),
			TEXT("ATestActorBeginPlayIdempotent"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Actor should spawn"))) return;

		W.BeginPlay(*Actor);
		W.BeginPlay(*Actor);

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), 1,
			TEXT("BeginPlay helper should not dispatch BeginPlay again after the actor has begun play"));
	}

	TEST_METHOD(Tick)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorTick"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorTick.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorTick : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	float LastDeltaTime = 0.0f;

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		EventCallCount += 1;
		LastDeltaTime = DeltaTime;
	}
}
)AS"),
			TEXT("ATestActorTick"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Tick actor should spawn"))) return;

		EnableActorTick(*Actor);
		W.BeginPlay(*Actor);
		W.Tick(DefaultActorTestDeltaTime, 5);

		int32 EventCallCount = 0;
		if (!GetByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), EventCallCount)) return;
		ASSERT_THAT(IsTrue(EventCallCount >= 5, TEXT("Tick should execute at least once per manual world tick")));

		double LastDeltaTime = 0.0;
		if (!GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("LastDeltaTime"), LastDeltaTime)) return;
		ASSERT_THAT(IsTrue(LastDeltaTime > 0.0, TEXT("Tick should receive a positive DeltaTime")));
	}

	TEST_METHOD(TickRegisteredDispatch)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorTickRegisteredDispatch"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorTickRegisteredDispatch.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorTickRegisteredDispatch : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	float LastDeltaTime = 0.0f;

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		EventCallCount += 1;
		LastDeltaTime = DeltaTime;
	}
}
)AS"),
			TEXT("ATestActorTickRegisteredDispatch"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Actor should spawn"))) return;

		EnableActorTick(*Actor);
		W.BeginPlay(*Actor);
		ASSERT_THAT(IsTrue(
			Actor->PrimaryActorTick.IsTickFunctionRegistered(),
			TEXT("Actor should have a registered PrimaryActorTick")));

		W.TickViaManager(DefaultActorTestDeltaTime, 3);

		int32 EventCallCount = 0;
		if (!GetByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), EventCallCount)) return;
		ASSERT_THAT(IsTrue(EventCallCount >= 1, TEXT("World tick manager should dispatch the registered script actor Tick at least once")));

		double LastDeltaTime = 0.0;
		if (!GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("LastDeltaTime"), LastDeltaTime)) return;
		ASSERT_THAT(IsTrue(LastDeltaTime > 0.0, TEXT("World tick manager should pass a positive DeltaTime")));
	}

	TEST_METHOD(ReceiveEndPlay)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorReceiveEndPlay"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorReceiveEndPlay.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorReceiveEndPlay : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		EventCallCount += 1;
	}
}
)AS"),
			TEXT("ATestActorReceiveEndPlay"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Actor should spawn"))) return;

		W.BeginPlay(*Actor);
		Actor->Destroy();
		W.Tick(0.0f, 1);

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), 1,
			TEXT("EndPlay should run exactly once when the script actor is destroyed"));
	}

	TEST_METHOD(ReceiveEndPlayReason)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorReceiveEndPlayReason"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorReceiveEndPlayReason.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorReceiveEndPlayReason : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	EEndPlayReason LastReason = EEndPlayReason::Quit;

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		LastReason = Reason;
		EventCallCount += 1;
	}
}
)AS"),
			TEXT("ATestActorReceiveEndPlayReason"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Actor should spawn"))) return;

		W.BeginPlay(*Actor);
		Actor->Destroy();
		W.Tick(0.0f, 1);

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), 1,
			TEXT("EndPlay should run exactly once before capturing the destroy reason"));

		int64 LastReason = -1;
		if (!GetEnumByPath(*TestRunner, Actor, TEXT("LastReason"), LastReason)) return;
		ASSERT_THAT(AreEqual(static_cast<int64>(EEndPlayReason::Destroyed), LastReason, TEXT("EndPlay should receive EEndPlayReason::Destroyed")));
	}

	TEST_METHOD(DestroyLifecycleOrder)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorDestroyLifecycleOrder"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorDestroyLifecycleOrder.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorDestroyLifecycleOrder : AActor
{
	UPROPERTY()
	int EndPlayCallCount = 0;

	UPROPERTY()
	int DestroyedCallCount = 0;

	UPROPERTY()
	int NextOrder = 0;

	UPROPERTY()
	int EndPlayOrder = 0;

	UPROPERTY()
	int DestroyedOrder = 0;

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		EndPlayCallCount += 1;
		NextOrder += 1;
		EndPlayOrder = NextOrder;
	}

	UFUNCTION(BlueprintOverride)
	void Destroyed()
	{
		DestroyedCallCount += 1;
		NextOrder += 1;
		DestroyedOrder = NextOrder;
	}
}
)AS"),
			TEXT("ATestActorDestroyLifecycleOrder"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Actor should spawn"))) return;

		W.BeginPlay(*Actor);
		Actor->Destroy();
		W.Tick(0.0f, 1);

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EndPlayCallCount"), 1,
			TEXT("Destroy() should dispatch EndPlay exactly once"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DestroyedCallCount"), 1,
			TEXT("Destroy() should dispatch Destroyed exactly once"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EndPlayOrder"), 1,
			TEXT("EndPlay should run before Destroyed during actor destruction"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DestroyedOrder"), 2,
			TEXT("Destroyed should run after EndPlay during actor destruction"));
	}

	TEST_METHOD(ReceiveDestroyed)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorReceiveDestroyed"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorReceiveDestroyed.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorReceiveDestroyed : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UFUNCTION(BlueprintOverride)
	void Destroyed()
	{
		EventCallCount += 1;
	}
}
)AS"),
			TEXT("ATestActorReceiveDestroyed"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Actor should spawn"))) return;

		W.BeginPlay(*Actor);
		Actor->Destroy();
		W.Tick(0.0f, 1);

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), 1,
			TEXT("Destroyed should run exactly once when the script actor is destroyed"));
	}

	TEST_METHOD(ConstructionScript)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorConstructionScript"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorConstructionScript.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorConstructionScript : AActor
{
	UPROPERTY()
	int ConstructionCallCount = 0;

	UPROPERTY()
	int ValueA = 3;

	UPROPERTY()
	int ValueB = 4;

	UPROPERTY()
	int Product = 0;

	UFUNCTION(BlueprintOverride)
	void UserConstructionScript()
	{
		ConstructionCallCount += 1;
		Product = ValueA * ValueB;
	}
}
)AS"),
			TEXT("ATestActorConstructionScript"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Actor should spawn"))) return;

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ConstructionCallCount"), 1,
			TEXT("ConstructionScript should run once during actor spawn"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Product"), 12,
			TEXT("ConstructionScript should write derived property values during actor spawn"));

		if (!SetByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ValueA"), 5)
			|| !SetByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ValueB"), 6))
			return;

		{
			FAngelscriptEngineScope ActorScope(Engine, Actor);
			Actor->RerunConstructionScripts();
		}

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ConstructionCallCount"), 2,
			TEXT("RerunConstructionScripts should dispatch the script ConstructionScript again"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Product"), 30,
			TEXT("RerunConstructionScripts should recompute derived property values from reflected state"));
	}

	TEST_METHOD(Reset)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		static const FName ModuleName(TEXT("TestActorReset"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorReset.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorReset : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	int ResetValue = 3;

	UFUNCTION(BlueprintOverride)
	void OnReset()
	{
		ResetValue = 7;
		EventCallCount += 1;
	}
}
)AS"),
			TEXT("ATestActorReset"));
		if (ScriptClass == nullptr) return;

		FAngelscriptTestWorld W(*TestRunner, Engine);
		if (!W.IsValid()) return;
		AActor* Actor = W.SpawnActorOfClass(ScriptClass);
		if (!this->Assert.IsNotNull(Actor, TEXT("Actor should spawn"))) return;

		W.BeginPlay(*Actor);
		if (!SetByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ResetValue"), 99)) return;
		Actor->Reset();

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), 1,
			TEXT("OnReset should run exactly once when Reset() is called"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ResetValue"), 7,
			TEXT("OnReset should write the expected sentinel value into ResetValue"));
	}
};
TEST_CLASS_WITH_FLAGS(CurrentActorTickDefaults,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(NativeDefaultsAndRuntimeSetterKeepInstancesAndCDOIndependent)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* Owner=Fixture.Start();ASSERT_THAT(IsNotNull(Owner));if(!Owner)return;
        FAngelscriptEngineScope Scope(*Owner);
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
class ACurrentActorTickDefaults : AActor
{
    default PrimaryActorTick.TickInterval=0.375;
    UFUNCTION() void Resize(float32 Value){SetActorTickInterval(Value);}
}
)AS"));
        auto* Class=CompileScriptModule(*TestRunner,Fixture,TEXT("CurrentActorTickDefaults"),TEXT("CurrentActorTickDefaults.as"),Source,TEXT("ACurrentActorTickDefaults"));
        ASSERT_THAT(IsNotNull(Class));if(!Class)return;
        auto* CDO=Cast<AActor>(Class->GetDefaultObject());ASSERT_THAT(IsNotNull(CDO));if(!CDO)return;
        TestRunner->TestEqual(TEXT("Native CDO receives the authored tick interval"),CDO->GetActorTickInterval(),0.375f);
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();
        auto* A=SpawnScriptActor(*TestRunner,Spawner,Class);auto* B=SpawnScriptActor(*TestRunner,Spawner,Class);
        ASSERT_THAT(IsNotNull(A));ASSERT_THAT(IsNotNull(B));if(!A||!B)return;
        TestRunner->TestEqual(TEXT("First actual Actor inherits the interval"),A->GetActorTickInterval(),0.375f);
        TestRunner->TestEqual(TEXT("Second actual Actor inherits the interval"),B->GetActorTickInterval(),0.375f);
        UFunction* Resize=A->FindFunction(TEXT("Resize"));ASSERT_THAT(IsNotNull(Resize));if(!Resize)return;
        auto* Input=FindFProperty<FFloatProperty>(Resize,TEXT("Value"));ASSERT_THAT(IsNotNull(Input));if(!Input)return;
        FStructOnScope Params(Resize);Input->SetPropertyValue_InContainer(Params.GetStructMemory(),0.625f);A->ProcessEvent(Resize,Params.GetStructMemory());
        TestRunner->TestEqual(TEXT("Native setter changes the selected Actor interval"),A->GetActorTickInterval(),0.625f);
        TestRunner->TestEqual(TEXT("Other Actor keeps its interval"),B->GetActorTickInterval(),0.375f);
        TestRunner->TestEqual(TEXT("Runtime setter preserves the CDO interval"),CDO->GetActorTickInterval(),0.375f);
    }
    TEST_METHOD(OrdinaryTickFieldAccessIsRejectedWithoutPublication)
    {
        const auto Previous=Angelscript.GetVerbosity();UE_SET_LOG_VERBOSITY(Angelscript,Fatal);ON_SCOPE_EXIT{Angelscript.SetVerbosity(Previous);};
        const TCHAR* Sources[]={
            TEXT("class ACurrentTickRead : AActor { UFUNCTION() float32 Bad(){return PrimaryActorTick.TickInterval;} }"),
            TEXT("class ACurrentTickWrite : AActor { UFUNCTION() void Bad(){PrimaryActorTick.TickInterval=0.875;} }")};
        for(int32 I=0;I<UE_ARRAY_COUNT(Sources);++I)
        {
            AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(*TestRunner);
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            const FString Name=FString::Printf(TEXT("CurrentTickAccess%d"),I);
            const bool Compiled=Candidate.Compile(FName(*Name),Name+TEXT(".as"),FString(Sources[I]),Observation);
            TestRunner->TestFalse(TEXT("EditDefaultsOnly tick fields reject ordinary script access"),Compiled);
            TestRunner->TestEqual(TEXT("Rejected tick access publishes no module"),Observation.CompiledModuleCount,0);
            bool LocatedRejection=false;for(const auto& D:Observation.Diagnostics)LocatedRejection|=D.bIsError&&D.Message.Contains(TEXT("inaccessible-member"));
            TestRunner->TestTrue(TEXT("Native edit-only access has a real permission diagnostic"),LocatedRejection);
        }
    }
    TEST_METHOD(WholeNativeTickAssignmentIsRejectedWithoutPublication)
    {
        const auto Previous=Angelscript.GetVerbosity();UE_SET_LOG_VERBOSITY(Angelscript,Fatal);ON_SCOPE_EXIT{Angelscript.SetVerbosity(Previous);};
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(*TestRunner);
        AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
        const FString Source(TEXT("class ACurrentTickCopy : AActor { default PrimaryActorTick=PrimaryActorTick; }"));
        const bool Compiled=Candidate.Compile(TEXT("CurrentTickCopy"),TEXT("CurrentTickCopy.as"),Source,Observation);
        TestRunner->TestFalse(TEXT("Native noncopyable tick function rejects whole-value assignment"),Compiled);
        TestRunner->TestEqual(TEXT("Rejected tick copy publishes no module"),Observation.CompiledModuleCount,0);
        bool HasError=false;for(const auto& D:Observation.Diagnostics)HasError|=D.bIsError;
        TestRunner->TestTrue(TEXT("Tick copy rejection includes an actual compile diagnostic"),HasError);
    }
};

}
#endif
