#include "RuntimeJIT/AngelscriptRuntimeJITHelpers.h"

#include "AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "HAL/PlatformTime.h"

#include "StartAngelscriptHeaders.h"
#include "as_callfunc.h"
#include "as_context.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_scriptobject.h"
#include "as_unreal_runtime_hooks.h"
#include "as_vm_object.h"
#include "EndAngelscriptHeaders.h"

#include <cmath>

namespace AngelscriptRuntimeJITHelpers_Private
{
	static asCScriptEngine* ResolveScriptEngine(FScriptExecution* Execution)
	{
		if (Execution == nullptr)
		{
			return nullptr;
		}
		if (Execution->jitEngine != nullptr)
		{
			return static_cast<asCScriptEngine*>(Execution->jitEngine);
		}
		if (Execution->prevContext != nullptr)
		{
			return static_cast<asCScriptEngine*>(Execution->prevContext->GetEngine());
		}
		return nullptr;
	}

	static void RecordHelperException(FScriptExecution* Execution, const char* Message)
	{
		if (Execution == nullptr)
		{
			return;
		}
		const char* SafeMessage = Message != nullptr ? Message : "Runtime JIT exception";
		Execution->TryRecordException(
			SafeMessage,
			Execution->jitFunction,
			nullptr,
			nullptr,
			0,
			0,
			"RuntimeJIT",
			"Helper",
			false,
			false);
		Execution->bExceptionThrown = true;
	}

	static bool Helper_InvokeScriptBySlot(
		FScriptExecution* Execution,
		asCScriptFunction* Callee,
		asDWORD* ArgFrame,
		asQWORD* OutValue)
	{
		if (Execution == nullptr || Callee == nullptr)
		{
			RecordHelperException(Execution, "Null script callee in Runtime JIT");
			return false;
		}
		if (OutValue != nullptr)
		{
			*OutValue = 0;
		}
		if (!Execution->TryEnterNativeJITFrame())
		{
			RecordHelperException(Execution, "Stack overflow: potential infinite recursion detected?");
			return false;
		}
		struct FFrameGuard
		{
			FScriptExecution* Exec;
			~FFrameGuard() { Exec->LeaveNativeJITFrame(); }
		} FrameGuard{Execution};

		asCScriptEngine* const Engine = ResolveScriptEngine(Execution);
		if (Engine == nullptr)
		{
			RecordHelperException(Execution, "Missing AngelScript engine in Runtime JIT call");
			return false;
		}

		// Hot-reload-safe JIT-to-JIT fast path via lock-free execution lease
		if (Callee->HasJITBinding())
		{
			const asSJITFunctionBinding Binding = Callee->AcquireJITBindingForExecution();
			const asSUnrealRuntimeHooks& Hooks = asGetUnrealRuntimeHooks();
			if (Binding.VMEntry != nullptr
				&& Hooks.AllowsJITBindingExecution
				&& Hooks.InvokeJITVM
				&& Hooks.AllowsJITBindingExecution(Engine, Binding))
			{
				struct FBindingGuard
				{
					asCScriptFunction* Func;
					~FBindingGuard() { Func->ReleaseJITBindingAfterExecution(); }
				} BindingGuard{Callee};

				FScriptExecution NestedExec(Execution->tld);
				NestedExec.jitEngine = Engine;
				NestedExec.jitFunction = Callee;
				NestedExec.jitBinding = &Binding;
				NestedExec.jitBindingUserData = Binding.UserData;

				asQWORD LocalOut = 0;
				Hooks.InvokeJITVM(
					NestedExec,
					Engine,
					Callee,
					Binding,
					ArgFrame,
					&LocalOut);
				if (NestedExec.bExceptionThrown)
				{
					Execution->bExceptionThrown = true;
					return false;
				}
				if (OutValue != nullptr)
				{
					*OutValue = LocalOut;
				}
				return true;
			}
			Callee->ReleaseJITBindingAfterExecution();
		}

		// Fallback to VM execution via pooled/temporary context
		asCContext* const Ctx = static_cast<asCContext*>(Engine->RequestContext());
		if (Ctx == nullptr)
		{
			RecordHelperException(Execution, "Failed to acquire script context for VM fallback");
			return false;
		}
		struct FContextGuard
		{
			asCScriptEngine* OwnerEngine;
			asCContext* Context;
			~FContextGuard()
			{
				if (Context != nullptr && Context->m_status == asEXECUTION_ACTIVE)
				{
					Context->m_status = asEXECUTION_FINISHED;
				}
				OwnerEngine->ReturnContext(Context);
			}
		} ContextGuard{Engine, Ctx};

		if (Ctx->Prepare(Callee) < 0)
		{
			RecordHelperException(Execution, "Failed to prepare script callee");
			return false;
		}

		// Copy raw argument frame words directly onto prepared VM stack frame
		const int32 TotalArgDwords =
			(Callee->objectType != nullptr ? AS_PTR_SIZE : 0)
			+ (Callee->DoesReturnOnStack() ? AS_PTR_SIZE : 0)
			+ Callee->GetSpaceNeededForArguments();
		if (TotalArgDwords > 0 && ArgFrame != nullptr && Ctx->m_regs.stackFramePointer != nullptr)
		{
			FMemory::Memcpy(
				Ctx->m_regs.stackFramePointer,
				ArgFrame,
				static_cast<SIZE_T>(TotalArgDwords) * sizeof(asDWORD));
		}

		const int ExecResult = Ctx->Execute();
		if (ExecResult != asEXECUTION_FINISHED)
		{
			Execution->AdoptException(*Ctx);
			Execution->bExceptionThrown = true;
			return false;
		}
		if (OutValue != nullptr && !Callee->DoesReturnOnStack())
		{
			if (Callee->returnType.IsObject() && !Callee->returnType.IsReference())
			{
				*OutValue = reinterpret_cast<asQWORD>(Ctx->m_regs.objectRegister);
			}
			else
			{
				*OutValue = Ctx->m_regs.valueRegister;
			}
		}
		return true;
	}

	static bool Helper_InvokeSystem(
		FScriptExecution* Execution,
		asCScriptFunction* SysFunc,
		asDWORD* ArgFrame,
		void* ObjectPtr,
		asQWORD* OutValue)
	{
		if (Execution == nullptr || SysFunc == nullptr)
		{
			RecordHelperException(Execution, "Null system function in Runtime JIT");
			return false;
		}
		if (OutValue != nullptr)
		{
			*OutValue = 0;
		}
		asCScriptEngine* const Engine = ResolveScriptEngine(Execution);
		if (Engine == nullptr)
		{
			RecordHelperException(Execution, "Missing AngelScript engine in Runtime JIT system call");
			return false;
		}

		asCContext* const Ctx = static_cast<asCContext*>(Engine->RequestContext());
		if (Ctx == nullptr)
		{
			RecordHelperException(Execution, "Failed to acquire script context for system call");
			return false;
		}
		struct FContextGuard
		{
			asCScriptEngine* OwnerEngine;
			asCContext* Context;
			~FContextGuard()
			{
				if (Context != nullptr && Context->m_status == asEXECUTION_ACTIVE)
				{
					Context->m_status = asEXECUTION_FINISHED;
				}
				OwnerEngine->ReturnContext(Context);
			}
		} ContextGuard{Engine, Ctx};

		// Set up minimal stack registers so CallSystemFunction reads ArgFrame directly
		Ctx->m_status = asEXECUTION_ACTIVE;
		Ctx->m_regs.stackPointer = ArgFrame;
		Ctx->m_regs.stackFramePointer = ArgFrame;
		Ctx->m_regs.objectRegister = ObjectPtr;
		Ctx->m_regs.valueRegister = 0;

		CallSystemFunction(SysFunc, Ctx);

		if (Ctx->m_status == asEXECUTION_EXCEPTION)
		{
			Execution->AdoptException(*Ctx);
			Execution->bExceptionThrown = true;
			return false;
		}
		if (OutValue != nullptr)
		{
			if (SysFunc->returnType.IsObject() && !SysFunc->returnType.IsReference())
			{
				*OutValue = reinterpret_cast<asQWORD>(Ctx->m_regs.objectRegister);
			}
			else
			{
				*OutValue = Ctx->m_regs.valueRegister;
			}
		}
		return true;
	}

	static bool Helper_InvokeScriptVirtual(
		FScriptExecution* Execution,
		void* ObjectPtr,
		const int32 VfTableIndex,
		asDWORD* ArgFrame,
		asQWORD* OutValue)
	{
		if (Execution == nullptr || ObjectPtr == nullptr || VfTableIndex < 0)
		{
			RecordHelperException(Execution, "Null object or invalid vftable index in virtual call");
			return false;
		}
		asCObjectType* ObjType = asVmTypeFromPayload(ObjectPtr);
		if (ObjType == nullptr)
		{
			asCScriptObject* const ScriptObj = static_cast<asCScriptObject*>(ObjectPtr);
			ObjType = static_cast<asCObjectType*>(ScriptObj->GetObjectType());
		}
		if (ObjType == nullptr
			|| VfTableIndex >= static_cast<int32>(ObjType->virtualFunctionTable.GetLength()))
		{
			RecordHelperException(Execution, "Invalid virtual function table dispatch");
			return false;
		}
		asCScriptFunction* const Resolved = ObjType->virtualFunctionTable[VfTableIndex];
		return Helper_InvokeScriptBySlot(Execution, Resolved, ArgFrame, OutValue);
	}

	static bool Helper_InvokeInterface(
		FScriptExecution* Execution,
		void* ObjectPtr,
		asCScriptFunction* IntfFunc,
		asDWORD* ArgFrame,
		asQWORD* OutValue)
	{
		if (Execution == nullptr || ObjectPtr == nullptr || IntfFunc == nullptr)
		{
			RecordHelperException(Execution, "Null object or interface function in interface call");
			return false;
		}
		asCObjectType* ObjType = asVmTypeFromPayload(ObjectPtr);
		if (ObjType == nullptr)
		{
			asCScriptObject* const ScriptObj = static_cast<asCScriptObject*>(ObjectPtr);
			ObjType = static_cast<asCObjectType*>(ScriptObj->GetObjectType());
		}
		if (ObjType == nullptr)
		{
			RecordHelperException(Execution, "Missing object type in interface call");
			return false;
		}
		asCScriptFunction* const Resolved = static_cast<asCScriptFunction*>(
			ObjType->GetMethodByDecl(IntfFunc->GetDeclaration(false)));
		if (Resolved == nullptr)
		{
			RecordHelperException(Execution, "Failed to resolve interface method");
			return false;
		}
		return Helper_InvokeScriptBySlot(Execution, Resolved, ArgFrame, OutValue);
	}

	static void* Helper_AllocObject(
		FScriptExecution* Execution,
		asCObjectType* ObjectType)
	{
		if (ObjectType == nullptr)
		{
			RecordHelperException(Execution, "Null object type in AllocObject");
			return nullptr;
		}
		asCScriptEngine* const Engine = ResolveScriptEngine(Execution);
		if (Engine == nullptr)
		{
			return nullptr;
		}
		return Engine->CallAlloc(ObjectType);
	}

	static void Helper_FreeObject(
		FScriptExecution* Execution,
		void* Ptr,
		asCObjectType* ObjectType)
	{
		if (Ptr == nullptr || ObjectType == nullptr)
		{
			return;
		}
		asCScriptEngine* const Engine = ResolveScriptEngine(Execution);
		if (Engine == nullptr)
		{
			return;
		}
		Engine->ReleaseScriptObject(Ptr, ObjectType);
	}

	static void Helper_CopyObject(
		FScriptExecution* Execution,
		void* Dst,
		void* Src,
		asCObjectType* ObjectType)
	{
		if (Dst == nullptr || Src == nullptr || ObjectType == nullptr)
		{
			RecordHelperException(Execution, "Null pointer in CopyObject");
			return;
		}
		asCScriptEngine* const Engine = ResolveScriptEngine(Execution);
		if (Engine == nullptr)
		{
			return;
		}
		Engine->AssignScriptObject(Dst, Src, ObjectType);
	}

	static void* Helper_RefCopy(
		FScriptExecution* Execution,
		void* Dst,
		void* Src,
		asCObjectType* ObjectType)
	{
		if (ObjectType == nullptr)
		{
			return Src;
		}
		asCScriptEngine* const Engine = ResolveScriptEngine(Execution);
		if (Engine == nullptr)
		{
			return Src;
		}
		if (Src != nullptr)
		{
			Engine->AddRefScriptObject(Src, ObjectType);
		}
		if (Dst != nullptr)
		{
			Engine->ReleaseScriptObject(Dst, ObjectType);
		}
		return Src;
	}

	static void* Helper_CastObject(
		FScriptExecution* Execution,
		void* Ptr,
		asCObjectType* TargetType)
	{
		if (Ptr == nullptr || TargetType == nullptr)
		{
			return nullptr;
		}
		// UObject / script object dynamic cast via engine hooks or object type check
		asCScriptEngine* const Engine = ResolveScriptEngine(Execution);
		if (Engine == nullptr)
		{
			return nullptr;
		}
		if ((TargetType->flags & asOBJ_SCRIPT_OBJECT) != 0)
		{
			asCScriptObject* const ScriptObj = static_cast<asCScriptObject*>(Ptr);
			asCObjectType* const ActualType = static_cast<asCObjectType*>(ScriptObj->GetObjectType());
			if (ActualType != nullptr && ActualType->DerivesFrom(TargetType))
			{
				Engine->AddRefScriptObject(Ptr, TargetType);
				return Ptr;
			}
			return nullptr;
		}
		return Ptr;
	}

	static void Helper_RaiseException(
		FScriptExecution* Execution,
		const char* Message)
	{
		RecordHelperException(Execution, Message);
	}

	static bool Helper_CheckLoopInterrupt(FScriptExecution* Execution)
	{
#if WITH_EDITOR
		if (Execution == nullptr)
		{
			return false;
		}
		if (Execution->bExceptionThrown)
		{
			return true;
		}
		if (Execution->prevContext != nullptr
			&& Execution->prevContext->m_doSuspend)
		{
			RecordHelperException(Execution, "Script execution interrupted (loop timeout)");
			return true;
		}
		return false;
#else
		(void)Execution;
		return false;
#endif
	}

	static double Helper_MathPowF64(const double Base, const double Exp)
	{
		return std::pow(Base, Exp);
	}

	static float Helper_MathPowF32(const float Base, const float Exp)
	{
		return std::pow(Base, Exp);
	}

	static double Helper_MathFmodF64(const double X, const double Y)
	{
		return std::fmod(X, Y);
	}

	static float Helper_MathFmodF32(const float X, const float Y)
	{
		return std::fmod(X, Y);
	}

	static int64 Helper_MathPowI64(const int64 Base, const int64 Exp)
	{
		if (Exp < 0)
		{
			return 0;
		}
		int64 Result = 1;
		int64 Factor = Base;
		uint64 Power = static_cast<uint64>(Exp);
		while (Power > 0)
		{
			if ((Power & 1ull) != 0)
			{
				Result *= Factor;
			}
			Power >>= 1;
			if (Power > 0)
			{
				Factor *= Factor;
			}
		}
		return Result;
	}

	static uint64 Helper_MathPowU64(const uint64 Base, const uint64 Exp)
	{
		uint64 Result = 1;
		uint64 Factor = Base;
		uint64 Power = Exp;
		while (Power > 0)
		{
			if ((Power & 1ull) != 0)
			{
				Result *= Factor;
			}
			Power >>= 1;
			if (Power > 0)
			{
				Factor *= Factor;
			}
		}
		return Result;
	}
}

const FAngelscriptRuntimeJITHelperTable* FAngelscriptRuntimeJITHelpers::GetHelperTable()
{
	using namespace AngelscriptRuntimeJITHelpers_Private;
	static const FAngelscriptRuntimeJITHelperTable Table = []()
	{
		FAngelscriptRuntimeJITHelperTable Init;
		Init.StructSize = sizeof(FAngelscriptRuntimeJITHelperTable);
		Init.AbiRevision = FAngelscriptRuntimeJITBackendAbi::Revision;
		Init.InvokeScriptBySlot = &Helper_InvokeScriptBySlot;
		Init.InvokeSystem = &Helper_InvokeSystem;
		Init.InvokeScriptVirtual = &Helper_InvokeScriptVirtual;
		Init.InvokeInterface = &Helper_InvokeInterface;
		Init.AllocObject = &Helper_AllocObject;
		Init.FreeObject = &Helper_FreeObject;
		Init.CopyObject = &Helper_CopyObject;
		Init.RefCopy = &Helper_RefCopy;
		Init.CastObject = &Helper_CastObject;
		Init.RaiseException = &Helper_RaiseException;
		Init.CheckLoopInterrupt = &Helper_CheckLoopInterrupt;
		Init.MathPowF64 = &Helper_MathPowF64;
		Init.MathPowF32 = &Helper_MathPowF32;
		Init.MathFmodF64 = &Helper_MathFmodF64;
		Init.MathFmodF32 = &Helper_MathFmodF32;
		Init.MathPowI64 = &Helper_MathPowI64;
		Init.MathPowU64 = &Helper_MathPowU64;
		return Init;
	}();
	return &Table;
}
