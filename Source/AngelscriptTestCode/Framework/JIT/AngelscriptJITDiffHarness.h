#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptEngine.h"
#include "Misc/ScopeExit.h"
#include "RuntimeJIT/AngelscriptJITCoordinator.h"
#include "RuntimeJIT/AngelscriptRuntimeJITBindingContext.h"

#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#include <cmath>

namespace AngelscriptJITDiffHarness
{
	enum class EJITArgKind : uint8
	{
		Void,
		Bool,
		Int32,
		UInt32,
		Int64,
		UInt64,
		Float32,
		Float64,
	};

	struct FJITArg
	{
		EJITArgKind Kind = EJITArgKind::Int32;
		uint64 RawBits = 0;

		static FJITArg Bool(const bool V) { FJITArg A; A.Kind = EJITArgKind::Bool; A.RawBits = V ? 1u : 0u; return A; }
		static FJITArg I32(const int32 V) { FJITArg A; A.Kind = EJITArgKind::Int32; uint32 U = 0; FMemory::Memcpy(&U, &V, 4); A.RawBits = U; return A; }
		static FJITArg U32(const uint32 V) { FJITArg A; A.Kind = EJITArgKind::UInt32; A.RawBits = V; return A; }
		static FJITArg I64(const int64 V) { FJITArg A; A.Kind = EJITArgKind::Int64; FMemory::Memcpy(&A.RawBits, &V, 8); return A; }
		static FJITArg U64(const uint64 V) { FJITArg A; A.Kind = EJITArgKind::UInt64; A.RawBits = V; return A; }
		static FJITArg F32(const float V) { FJITArg A; A.Kind = EJITArgKind::Float32; uint32 U = 0; FMemory::Memcpy(&U, &V, 4); A.RawBits = U; return A; }
		static FJITArg F64(const double V) { FJITArg A; A.Kind = EJITArgKind::Float64; FMemory::Memcpy(&A.RawBits, &V, 8); return A; }

		int32 GetDWordCount() const
		{
			return (Kind == EJITArgKind::Int64 || Kind == EJITArgKind::UInt64 || Kind == EJITArgKind::Float64) ? 2 : 1;
		}
		int32 GetByteSize() const
		{
			switch (Kind)
			{
			case EJITArgKind::Void: return 0;
			case EJITArgKind::Bool: return 1;
			case EJITArgKind::Int32:
			case EJITArgKind::UInt32:
			case EJITArgKind::Float32: return 4;
			default: return 8;
			}
		}
		int32 GetAlignment() const { return Kind == EJITArgKind::Void ? 1 : GetByteSize(); }
	};

	struct FDiffCallCase
	{
		const char* SuiteName;
		const char* ModuleName;
		const char* FunctionName;
		EJITArgKind ReturnKind;
		TArray<FJITArg> Args;
		bool bExpectException = false;
	};

	struct FCallOutcome
	{
		bool bSucceeded = false;
		bool bThrewException = false;
		bool bDispatchedViaRuntimeJIT = false;
		asQWORD Result = 0;
		FString Error;
	};

	inline asIScriptFunction* FindFunction(
		FAngelscriptEngine& Engine,
		const char* ModuleName,
		const char* FunctionName)
	{
		asIScriptEngine* const RawEngine = Engine.GetScriptEngine();
		if (RawEngine == nullptr)
		{
			return nullptr;
		}
		asIScriptModule* const Mod = RawEngine->GetModule(ModuleName);
		if (Mod == nullptr)
		{
			return nullptr;
		}
		if (asIScriptFunction* const Direct = Mod->GetFunctionByName(FunctionName))
		{
			return Direct;
		}
		for (asUINT i = 0; i < Mod->GetFunctionCount(); ++i)
		{
			if (asIScriptFunction* const Fn = Mod->GetFunctionByIndex(i))
			{
				if (FCStringAnsi::Strcmp(Fn->GetName(), FunctionName) == 0)
				{
					return Fn;
				}
			}
		}
		return nullptr;
	}

	inline bool ValuesEqual(const EJITArgKind Kind, const asQWORD A, const asQWORD B)
	{
		switch (Kind)
		{
		case EJITArgKind::Void:
			return true;
		case EJITArgKind::Bool:
			return ((A & 0xFF) != 0) == ((B & 0xFF) != 0);
		case EJITArgKind::Int32:
			return static_cast<int32>(A & 0xFFFFFFFFu) == static_cast<int32>(B & 0xFFFFFFFFu);
		case EJITArgKind::UInt32:
			return static_cast<uint32>(A & 0xFFFFFFFFu) == static_cast<uint32>(B & 0xFFFFFFFFu);
		case EJITArgKind::Int64:
		case EJITArgKind::UInt64:
			return A == B;
		case EJITArgKind::Float32:
		{
			float FA = 0.0f;
			float FB = 0.0f;
			const uint32 UA = static_cast<uint32>(A & 0xFFFFFFFFu);
			const uint32 UB = static_cast<uint32>(B & 0xFFFFFFFFu);
			FMemory::Memcpy(&FA, &UA, 4);
			FMemory::Memcpy(&FB, &UB, 4);
			if (std::isnan(FA) && std::isnan(FB))
			{
				return true;
			}
			return std::fabs(FA - FB) <= 1e-4f * FMath::Max(1.0f, FMath::Max(std::fabs(FA), std::fabs(FB)));
		}
		case EJITArgKind::Float64:
		{
			double DA = 0.0;
			double DB = 0.0;
			FMemory::Memcpy(&DA, &A, 8);
			FMemory::Memcpy(&DB, &B, 8);
			if (std::isnan(DA) && std::isnan(DB))
			{
				return true;
			}
			return std::fabs(DA - DB) <= 1e-9 * FMath::Max(1.0, FMath::Max(std::fabs(DA), std::fabs(DB)));
		}
		}
		return A == B;
	}

	inline FCallOutcome ExecuteFunction(
		FAngelscriptEngine& Engine,
		asIScriptFunction* Function,
		const EJITArgKind ReturnKind,
		const TArray<FJITArg>& Args)
	{
		FCallOutcome Out;
		if (Function == nullptr)
		{
			Out.Error = TEXT("Null function.");
			return Out;
		}
		FAngelscriptEngineScope EngineScope(Engine);
		asIScriptEngine* const RawEngine = Engine.GetScriptEngine();
		asIScriptContext* const Ctx = RawEngine->CreateContext();
		if (Ctx == nullptr)
		{
			Out.Error = TEXT("CreateContext failed.");
			return Out;
		}
		ON_SCOPE_EXIT { Ctx->Release(); };

		const asSJITFunctionBinding Binding = Function->GetJITBinding();
		const FAngelscriptRuntimeJITBindingContext* const RuntimeCtx =
			FAngelscriptRuntimeJITBindingContext::FromBindingUserData(Binding.UserData);
		const uint64 ExecCountBefore = RuntimeCtx != nullptr ? RuntimeCtx->GetExecutionCount() : 0;

		if (Ctx->Prepare(Function) < 0)
		{
			Out.Error = TEXT("Context Prepare failed.");
			return Out;
		}
		for (int32 i = 0; i < Args.Num(); ++i)
		{
			const FJITArg& Arg = Args[i];
			switch (Arg.Kind)
			{
			case EJITArgKind::Void:    break;
			case EJITArgKind::Bool:    Ctx->SetArgByte(i, static_cast<asBYTE>(Arg.RawBits & 0xFF)); break;
			case EJITArgKind::Int32:
			case EJITArgKind::UInt32:  Ctx->SetArgDWord(i, static_cast<asDWORD>(Arg.RawBits & 0xFFFFFFFFu)); break;
			case EJITArgKind::Int64:
			case EJITArgKind::UInt64:  Ctx->SetArgQWord(i, Arg.RawBits); break;
			case EJITArgKind::Float32:
			{
				float F = 0.0f;
				const uint32 U = static_cast<uint32>(Arg.RawBits & 0xFFFFFFFFu);
				FMemory::Memcpy(&F, &U, 4);
				Ctx->SetArgFloat(i, F);
				break;
			}
			case EJITArgKind::Float64:
			{
				double D = 0.0;
				FMemory::Memcpy(&D, &Arg.RawBits, 8);
				Ctx->SetArgDouble(i, D);
				break;
			}
			}
		}

		const int ExecRes = Ctx->Execute();
		if (RuntimeCtx != nullptr)
		{
			Out.bDispatchedViaRuntimeJIT = RuntimeCtx->GetExecutionCount() > ExecCountBefore;
		}
		if (ExecRes == asEXECUTION_EXCEPTION)
		{
			Out.bSucceeded = true;
			Out.bThrewException = true;
			return Out;
		}
		if (ExecRes != asEXECUTION_FINISHED)
		{
			Out.Error = FString::Printf(TEXT("Execute returned %d"), ExecRes);
			return Out;
		}

		Out.bSucceeded = true;
		switch (ReturnKind)
		{
		case EJITArgKind::Void:    Out.Result = 0; break;
		case EJITArgKind::Bool:    Out.Result = Ctx->GetReturnByte(); break;
		case EJITArgKind::Int32:
		case EJITArgKind::UInt32:  Out.Result = Ctx->GetReturnDWord(); break;
		case EJITArgKind::Int64:
		case EJITArgKind::UInt64:  Out.Result = Ctx->GetReturnQWord(); break;
		case EJITArgKind::Float32:
		{
			const float F = Ctx->GetReturnFloat();
			uint32 U = 0;
			FMemory::Memcpy(&U, &F, 4);
			Out.Result = U;
			break;
		}
		case EJITArgKind::Float64:
		{
			const double D = Ctx->GetReturnDouble();
			FMemory::Memcpy(&Out.Result, &D, 8);
			break;
		}
		}
		return Out;
	}

	inline TArray<FDiffCallCase> GetCuratedDiffCallCases()
	{
		return {
			// CoreCurated
			{ "CoreCurated", "JITSuite_ControlFlow_If", "IfBasic", EJITArgKind::Int32, { FJITArg::Bool(true) } },
			{ "CoreCurated", "JITSuite_ControlFlow_If", "IfBasic", EJITArgKind::Int32, { FJITArg::Bool(false) } },
			{ "CoreCurated", "JITSuite_ControlFlow_If", "IfComparison", EJITArgKind::Int32, { FJITArg::I32(-3) } },
			{ "CoreCurated", "JITSuite_ControlFlow_If", "IfComparison", EJITArgKind::Int32, { FJITArg::I32(0) } },
			{ "CoreCurated", "JITSuite_ControlFlow_If", "IfComparison", EJITArgKind::Int32, { FJITArg::I32(5) } },
			{ "CoreCurated", "JITSuite_ControlFlow_While", "WhileLoop", EJITArgKind::Int32, { FJITArg::I32(0) } },
			{ "CoreCurated", "JITSuite_ControlFlow_While", "WhileLoop", EJITArgKind::Int32, { FJITArg::I32(5) } },
			{ "CoreCurated", "JITSuite_ControlFlow_While", "WhileLoop", EJITArgKind::Int32, { FJITArg::I32(10) } },
			{ "CoreCurated", "JITSuite_ControlFlow_Switch", "SwitchBasic", EJITArgKind::Int32, { FJITArg::I32(0) } },
			{ "CoreCurated", "JITSuite_ControlFlow_Switch", "SwitchBasic", EJITArgKind::Int32, { FJITArg::I32(1) } },
			{ "CoreCurated", "JITSuite_ControlFlow_Switch", "SwitchBasic", EJITArgKind::Int32, { FJITArg::I32(99) } },
			{ "CoreCurated", "JITSuite_TArray_Int", "AddAndOrder", EJITArgKind::Bool, {} },
			{ "CoreCurated", "JITSuite_TArray_FVector", "AddAndOrderFVector", EJITArgKind::Bool, {} },
			{ "CoreCurated", "JITSuite_TArray_FString", "AddAndOrderFString", EJITArgKind::Bool, {} },

			// D1: Primitives & Operators
			{ "D1", "JITSuite_D1_Primitives", "D1_IntArithmetic", EJITArgKind::Int32, { FJITArg::I32(17), FJITArg::I32(5) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_IntArithmetic", EJITArgKind::Int32, { FJITArg::I32(-42), FJITArg::I32(7) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_BitwiseAndShifts", EJITArgKind::Int32, { FJITArg::I32(0x1234), FJITArg::I32(0x0F0F) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_SmallIntegers", EJITArgKind::Int32, { FJITArg::I32(200) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_SmallIntegers", EJITArgKind::Int32, { FJITArg::I32(-55) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_Int64Ops", EJITArgKind::Int64, { FJITArg::I64(10000000000LL), FJITArg::I64(1234567LL) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_UInt64Ops", EJITArgKind::UInt64, { FJITArg::U64(0xF00000001234ULL), FJITArg::U64(997ULL) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_Float32Ops", EJITArgKind::Float32, { FJITArg::F32(7.5f), FJITArg::F32(2.5f) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_Float64Ops", EJITArgKind::Float64, { FJITArg::F64(12.75), FJITArg::F64(4.25) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_Float64Ops", EJITArgKind::Float64, { FJITArg::F64(1.5), FJITArg::F64(9.25) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_LogicAndShortCircuit", EJITArgKind::Bool, { FJITArg::I32(10), FJITArg::I32(0) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_LogicAndShortCircuit", EJITArgKind::Bool, { FJITArg::I32(10), FJITArg::I32(3) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_CompoundAssignAndIncDec", EJITArgKind::Int32, { FJITArg::I32(11) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_TernaryAndCasts", EJITArgKind::Int32, { FJITArg::F32(3.75f), FJITArg::I32(0) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_TernaryAndCasts", EJITArgKind::Int32, { FJITArg::F32(3.75f), FJITArg::I32(2) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_UnsignedDivMod", EJITArgKind::Int32, { FJITArg::I32(-100), FJITArg::I32(7) } },
			{ "D1", "JITSuite_D1_Primitives", "D1_Int64BitwiseAndMod", EJITArgKind::Int64, { FJITArg::I64(-10000000007LL), FJITArg::I64(997LL) } },

			// D2: Control Flow & Scopes
			{ "D2", "JITSuite_D2_ControlFlow", "D2_ForNestedBreakContinue", EJITArgKind::Int32, { FJITArg::I32(5), FJITArg::I32(6) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_DoWhileLoop", EJITArgKind::Int32, { FJITArg::I32(7) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_DoWhileLoop", EJITArgKind::Int32, { FJITArg::I32(-3) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_SwitchNegativeAndDefault", EJITArgKind::Int32, { FJITArg::I32(-2) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_SwitchNegativeAndDefault", EJITArgKind::Int32, { FJITArg::I32(1) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_SwitchNegativeAndDefault", EJITArgKind::Int32, { FJITArg::I32(42) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_SwitchEnum", EJITArgKind::Int32, { FJITArg::I32(2) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_DeepScopesAndShadowing", EJITArgKind::Int32, { FJITArg::I32(9) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_EarlyReturnWithContainerCleanup", EJITArgKind::Int32, { FJITArg::I32(0) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_EarlyReturnWithContainerCleanup", EJITArgKind::Int32, { FJITArg::I32(1) } },
			{ "D2", "JITSuite_D2_ControlFlow", "D2_EarlyReturnWithContainerCleanup", EJITArgKind::Int32, { FJITArg::I32(2) } },

			// D3: Functions & ABI
			{ "D3", "JITSuite_D3_FunctionsABI", "D3_CallChain", EJITArgKind::Int32, { FJITArg::I32(3), FJITArg::I32(4), FJITArg::I32(5) } },
			{ "D3", "JITSuite_D3_FunctionsABI", "D3_Factorial", EJITArgKind::Int32, { FJITArg::I32(6) } },
			{ "D3", "JITSuite_D3_FunctionsABI", "D3_Fibonacci", EJITArgKind::Int32, { FJITArg::I32(10) } },
			{ "D3", "JITSuite_D3_FunctionsABI", "D3_IsEven", EJITArgKind::Bool, { FJITArg::I32(8) } },
			{ "D3", "JITSuite_D3_FunctionsABI", "D3_IsOdd", EJITArgKind::Bool, { FJITArg::I32(7) } },
			{ "D3", "JITSuite_D3_FunctionsABI", "D3_CallWithDefaults", EJITArgKind::Int32, { FJITArg::I32(3) } },
			{ "D3", "JITSuite_D3_FunctionsABI", "D3_TestRefParams", EJITArgKind::Int32, { FJITArg::I32(7) } },
			{ "D3", "JITSuite_D3_FunctionsABI", "D3_SixArgs", EJITArgKind::Int32,
				{ FJITArg::I32(1), FJITArg::I32(2), FJITArg::I32(3), FJITArg::I32(4), FJITArg::I32(5), FJITArg::I32(6) } },

			// D4-D8
			{ "D4", "JITSuite_D4_OOP", "D4_PolymorphismAndCast", EJITArgKind::Int32, { FJITArg::I32(7), FJITArg::I32(3), FJITArg::I32(4) } },
			{ "D5", "JITSuite_D5_GlobalsStrings", "D5_GlobalReadWrite", EJITArgKind::Int32, { FJITArg::I32(15) } },
			{ "D5", "JITSuite_D5_GlobalsStrings", "D5_StringOps", EJITArgKind::Bool, {} },
			{ "D5", "JITSuite_D5_GlobalsStrings", "D5_NameAndTextOps", EJITArgKind::Bool, {} },
			{ "D6", "JITSuite_D6_DelegatesEvents", "D6_DelegateAndEventDispatch", EJITArgKind::Int32, { FJITArg::I32(5) } },
			{ "D7", "JITSuite_D7_UEContainers", "D7_TArrayOperations", EJITArgKind::Int32, { FJITArg::I32(5) } },
			{ "D7", "JITSuite_D7_UEContainers", "D7_TMapOperations", EJITArgKind::Int32, { FJITArg::I32(3) } },
			{ "D7", "JITSuite_D7_UEContainers", "D7_TSetOperations", EJITArgKind::Int32, { FJITArg::I32(10) } },
			{ "D8", "JITSuite_D8_UnrealMathReflection", "D8_VectorMathAndTransforms", EJITArgKind::Float32,
				{ FJITArg::F32(2.5f), FJITArg::F32(-1.5f), FJITArg::F32(3.0f) } },
			{ "D8", "JITSuite_D8_UnrealMathReflection", "D8_ColorsIntsGuidsAndRandom", EJITArgKind::Int32, { FJITArg::I32(42) } },
			{ "D8", "JITSuite_D8_UnrealMathReflection", "D8_ReflectionAndStaticClass", EJITArgKind::Int32, { FJITArg::I32(123) } },

			// D9: Exceptions
			{ "D9", "JITSuite_D9_Exceptions", "D9_DivByZeroInt32", EJITArgKind::Int32, { FJITArg::I32(10), FJITArg::I32(2) }, false },
			{ "D9", "JITSuite_D9_Exceptions", "D9_DivByZeroInt32", EJITArgKind::Int32, { FJITArg::I32(10), FJITArg::I32(0) }, true },
			{ "D9", "JITSuite_D9_Exceptions", "D9_ModByZeroInt32", EJITArgKind::Int32, { FJITArg::I32(10), FJITArg::I32(3) }, false },
			{ "D9", "JITSuite_D9_Exceptions", "D9_ModByZeroInt32", EJITArgKind::Int32, { FJITArg::I32(10), FJITArg::I32(0) }, true },
			{ "D9", "JITSuite_D9_Exceptions", "D9_DivByZeroInt64", EJITArgKind::Int64, { FJITArg::I64(100), FJITArg::I64(4) }, false },
			{ "D9", "JITSuite_D9_Exceptions", "D9_DivByZeroInt64", EJITArgKind::Int64, { FJITArg::I64(100), FJITArg::I64(0) }, true },
			{ "D9", "JITSuite_D9_Exceptions", "D9_NullHandleDeref", EJITArgKind::Int32, { FJITArg::Bool(false) }, false },
			{ "D9", "JITSuite_D9_Exceptions", "D9_NullHandleDeref", EJITArgKind::Int32, { FJITArg::Bool(true) }, true },
			{ "D9", "JITSuite_D9_Exceptions", "D9_ArrayOutOfBounds", EJITArgKind::Int32, { FJITArg::I32(1) }, false },
			{ "D9", "JITSuite_D9_Exceptions", "D9_ArrayOutOfBounds", EJITArgKind::Int32, { FJITArg::I32(99) }, true },
			{ "D9", "JITSuite_D9_Exceptions", "D9_ExplicitThrowWithUnwind", EJITArgKind::Int32, { FJITArg::Bool(false) }, false },
			{ "D9", "JITSuite_D9_Exceptions", "D9_ExplicitThrowWithUnwind", EJITArgKind::Int32, { FJITArg::Bool(true) }, true },

			// D10-D12
			{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_FloatSpecials", EJITArgKind::Int32, { FJITArg::F32(0.0f) } },
			{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_PowerAndMath", EJITArgKind::Int32, { FJITArg::F32(2.5f), FJITArg::F32(3.0f) } },
			{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_NestedExceptionUnwind", EJITArgKind::Int32, { FJITArg::Bool(false) }, false },
			{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_NestedExceptionUnwind", EJITArgKind::Int32, { FJITArg::Bool(true) }, true },
			{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_GetUnwindCounter", EJITArgKind::Int32, {} },
			{ "D11", "JITSuite_D11_ExpandedUEAndABI", "D11_ExtendedMathStructs", EJITArgKind::Int32, { FJITArg::F32(2.0f) } },
			{ "D12", "JITSuite_D12_OpcodeCoverage", "D12_NumericCastsAndOps", EJITArgKind::Int32,
				{ FJITArg::U32(5u), FJITArg::I64(12LL), FJITArg::U64(19ULL), FJITArg::F32(5.5f), FJITArg::F64(7.25) } },
			{ "D12", "JITSuite_D12_OpcodeCoverage", "D12_IncDecAndSmallWidths", EJITArgKind::Int32, {} },
			{ "D12", "JITSuite_D12_OpcodeCoverage", "D12_DenseSwitchAndInterface", EJITArgKind::Int32, { FJITArg::I32(4) } },
		};
	}
}
