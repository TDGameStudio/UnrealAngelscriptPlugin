#include "RuntimeJIT/AngelscriptRuntimeJITHelpers.h"

#include "AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "Core/AngelscriptSettings.h"
#include "HAL/PlatformTime.h"

#include "StartAngelscriptHeaders.h"
#include "as_callfunc.h"
#include "as_context.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_scriptobject.h"
#include "as_texts.h"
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

		// Hot-reload-safe JIT-to-JIT fast path reusing outer Coordinator execution epoch
		if (asJITFunction const FastEntry = Callee->GetFastVMEntry())
		{
			asIScriptFunction* const PrevFunction = Execution->jitFunction;
			Execution->jitFunction = Callee;
			asQWORD LocalOut = 0;
			FastEntry(*Execution, ArgFrame, &LocalOut);
			Execution->jitFunction = PrevFunction;
			if (Execution->bExceptionThrown)
			{
				return false;
			}
			if (OutValue != nullptr)
			{
				*OutValue = LocalOut;
			}
			return true;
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
			((Callee->objectType != nullptr && !Callee->IsMetadataStatic()) ? AS_PTR_SIZE : 0)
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

	static void CleanNativeValueArgumentsFast(
		asCScriptEngine* Engine,
		asCScriptFunction* Function,
		asDWORD* Arguments)
	{
		if (Engine == nullptr || Function == nullptr || Arguments == nullptr)
		{
			return;
		}
		int32 Offset = Function->objectType != nullptr && !Function->IsMetadataStatic()
			? AS_PTR_SIZE
			: 0;
		if (Function->DoesReturnOnStack())
		{
			Offset += AS_PTR_SIZE;
		}
		const asUINT ParamCount = Function->parameterTypes.GetLength();
		for (asUINT Index = 0; Index < ParamCount; ++Index)
		{
			const asCDataType& Parameter = Function->parameterTypes[Index];
			if (!Parameter.IsReference() && !Parameter.IsObjectHandle())
			{
				asCObjectType* const Type = CastToObjectType(Parameter.GetTypeInfo());
				if (Type != nullptr
					&& (Type->flags & asOBJ_VALUE) != 0
					&& (Type->flags & asOBJ_SCRIPT_OBJECT) == 0)
				{
					void** const Address = reinterpret_cast<void**>(Arguments + Offset);
					void* const Object = *Address;
					*Address = nullptr;
					if (Object != nullptr)
					{
						asVmInvokeDestruct(Object, Type, Engine);
						Engine->CallFree(Object);
					}
				}
			}
			Offset += Parameter.GetSizeOnStackDWords();
		}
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

		// Zero-context direct caller & generic fast paths (avoids RequestContext/ReturnContext and mutex)
		asSSystemFunctionInterface* SysIntf = SysFunc->GetCachedSystemInterface();
		std::shared_ptr<asSSystemFunctionInterface> SysBinding;
		if (SysIntf == nullptr)
		{
			SysBinding = Engine->AcquireSystemInterface(SysFunc);
			SysIntf = SysBinding.get();
		}
		if (SysIntf != nullptr && Execution->tld != nullptr
			&& (SysIntf->callConv == ICC_GENERIC_FUNC || SysIntf->callConv == ICC_GENERIC_METHOD))
		{
			void* CurrentObject = nullptr;
			asDWORD* CleanArgs = ArgFrame;
			if (SysIntf->callConv == ICC_GENERIC_METHOD)
			{
				CurrentObject = ObjectPtr != nullptr
					? ObjectPtr
					: (ArgFrame != nullptr ? *reinterpret_cast<void**>(ArgFrame) : nullptr);
				if (CurrentObject == nullptr)
				{
					RecordHelperException(Execution, TXT_NULL_POINTER_ACCESS);
					return false;
				}
				if (SysIntf->baseOffset != 0)
				{
					CurrentObject = reinterpret_cast<void*>(
						asPWORD(CurrentObject) + SysIntf->baseOffset);
				}
				CleanArgs += AS_PTR_SIZE;
			}
			if (SysFunc->DoesReturnOnStack())
			{
				CleanArgs += AS_PTR_SIZE;
			}
			asCGeneric Generic(
				Engine, SysFunc, CurrentObject, ArgFrame,
				&SysIntf->CallFrame, SysIntf->auxiliary);
			asCThreadLocalData* const Tld = Execution->tld;
			asIScriptFunction* const PreviousFunction = Tld->activeFunction;
			void* const PreviousAux = Tld->activeNativeCallAuxiliary;
			Tld->activeNativeCallAuxiliary = SysIntf->auxiliary;
			Tld->activeFunction = SysFunc;
			auto* const Func = reinterpret_cast<void (*)(asIScriptGeneric*)>(SysIntf->func);
			Func(&Generic);
			Tld->activeFunction = PreviousFunction;
			Tld->activeNativeCallAuxiliary = PreviousAux;

			for (asUINT CleanIndex = 0; CleanIndex < SysIntf->cleanArgs.GetLength(); ++CleanIndex)
			{
				const asSSystemFunctionInterface::SClean& Clean = SysIntf->cleanArgs[CleanIndex];
				void** Address = reinterpret_cast<void**>(&CleanArgs[Clean.off]);
				if (*Address == nullptr)
				{
					continue;
				}
				if (Clean.op == 0)
				{
					if (Clean.ot != nullptr && Clean.ot->beh.release != 0)
					{
						Engine->CallObjectMethod(*Address, Clean.ot->beh.release);
					}
					*Address = nullptr;
				}
				else
				{
					if (Clean.op == 2 && Clean.ot != nullptr && Clean.ot->beh.destruct != 0)
					{
						Engine->CallObjectMethod(*Address, Clean.ot->beh.destruct);
					}
					Engine->CallFree(*Address);
					*Address = nullptr;
				}
			}
			if (Execution->bExceptionThrown
				|| (Execution->prevContext != nullptr
					&& Execution->prevContext->m_status == asEXECUTION_EXCEPTION))
			{
				Execution->bExceptionThrown = true;
				return false;
			}
			if (OutValue != nullptr)
			{
				if ((SysFunc->returnType.IsObject() || SysFunc->returnType.IsCallableType())
					&& !SysFunc->returnType.IsReference())
				{
					*OutValue = reinterpret_cast<asQWORD>(Generic.objectRegister);
				}
				else
				{
					*OutValue = Generic.returnVal;
				}
			}
			return true;
		}
		if (SysIntf != nullptr && SysIntf->caller.IsBound() && Execution->tld != nullptr)
		{
			TArray<void*, TInlineAllocator<32>> FunctionArgs;
			asQWORD LocalValue = 0;
			asQWORD* const ValueOut = OutValue != nullptr ? OutValue : &LocalValue;
			void* ObjectRegister = nullptr;
			void* ReturnAddress = ValueOut;

			const bool bPassObjectLast =
				SysIntf->callConv == ICC_CDECL_OBJLAST
				|| SysIntf->callConv == ICC_CDECL_OBJLAST_RETURNINMEM;
			void* ObjectArgument = nullptr;
			if (SysIntf->callConv >= ICC_THISCALL)
			{
				ObjectArgument = ObjectPtr != nullptr
					? ObjectPtr
					: (ArgFrame != nullptr ? *reinterpret_cast<void**>(ArgFrame) : nullptr);
				if (ObjectArgument == nullptr)
				{
					RecordHelperException(Execution, TXT_NULL_POINTER_ACCESS);
					return false;
				}
				if (SysIntf->baseOffset != 0)
				{
					ObjectArgument = reinterpret_cast<void*>(
						asPWORD(ObjectArgument) + SysIntf->baseOffset);
				}
				if (!bPassObjectLast)
				{
					FunctionArgs.Add(ObjectArgument);
				}
			}
			if (SysIntf->passFirstParamMetaData != asEFirstParamMetaData::None)
			{
				FunctionArgs.Add(
					SysIntf->passFirstParamMetaData == asEFirstParamMetaData::ScriptFunction
						? static_cast<void*>(SysFunc)
						: static_cast<void*>(SysFunc->objectType));
			}
			if (SysFunc->DoesReturnOnStack())
			{
				ReturnAddress = SysIntf->callConv >= ICC_THISCALL
					? *reinterpret_cast<void**>(ArgFrame + AS_PTR_SIZE)
					: *reinterpret_cast<void**>(ArgFrame);
			}
			else if (!SysFunc->returnType.IsReference()
				&& (SysFunc->returnType.IsObjectHandle()
					|| (SysFunc->returnType.IsObject()
						&& SysFunc->returnType.GetTypeInfo() != nullptr
						&& (SysFunc->returnType.GetTypeInfo()->flags & asOBJ_REF) != 0)))
			{
				ReturnAddress = &ObjectRegister;
			}
			else
			{
				*ValueOut = 0;
			}

			const bool bUseCallFrameOffsets =
				SysIntf->CallFrame.ParameterOffsets.GetLength()
					== SysFunc->parameterTypes.GetLength();
			const int32 ParamCount = bUseCallFrameOffsets
				? static_cast<int32>(SysIntf->CallFrame.ParameterOffsets.GetLength())
				: static_cast<int32>(SysFunc->parameterOffsets.GetLength());
			bool bHasByValNativeParam = false;
			for (int32 Index = 0; Index < ParamCount; ++Index)
			{
				const asCDataType& ParamType = SysFunc->parameterTypes[Index];
				const int ParamOffset = bUseCallFrameOffsets
					? SysIntf->CallFrame.ParameterOffsets[Index]
					: SysFunc->parameterOffsets[Index];
				if (ParamType.GetTokenType() == ttQuestion)
				{
					FunctionArgs.Add(*reinterpret_cast<void**>(ArgFrame + ParamOffset));
					FunctionArgs.Add(ArgFrame + ParamOffset + 2);
				}
				else if (ParamType.IsObject() || ParamType.IsReference())
				{
					FunctionArgs.Add(*reinterpret_cast<void**>(ArgFrame + ParamOffset));
					if (!ParamType.IsReference() && !ParamType.IsObjectHandle())
					{
						bHasByValNativeParam = true;
					}
				}
				else
				{
					FunctionArgs.Add(ArgFrame + ParamOffset);
				}
			}
			if (bPassObjectLast)
			{
				FunctionArgs.Add(ObjectArgument);
			}

			asCThreadLocalData* const Tld = Execution->tld;
			asIScriptFunction* const PreviousFunction = Tld->activeFunction;
			void* const PreviousAux = Tld->activeNativeCallAuxiliary;
			Tld->activeNativeCallAuxiliary = SysIntf->auxiliary;
			Tld->activeFunction = SysFunc;
			if (SysIntf->caller.type == 1)
			{
				SysIntf->caller.FunctionCaller(SysIntf->func, FunctionArgs.GetData(), ReturnAddress);
			}
			else
			{
				SysIntf->caller.MethodCaller(SysIntf->method, FunctionArgs.GetData(), ReturnAddress);
			}
			Tld->activeFunction = PreviousFunction;
			Tld->activeNativeCallAuxiliary = PreviousAux;

			if (bHasByValNativeParam)
			{
				CleanNativeValueArgumentsFast(Engine, SysFunc, ArgFrame);
			}
			if (Execution->bExceptionThrown
				|| (Execution->prevContext != nullptr
					&& Execution->prevContext->m_status == asEXECUTION_EXCEPTION))
			{
				Execution->bExceptionThrown = true;
				return false;
			}
			if (ReturnAddress == &ObjectRegister && OutValue != nullptr)
			{
				*OutValue = reinterpret_cast<asQWORD>(ObjectRegister);
			}
			return true;
		}

		// Fallback for ICC_GENERIC_* or unbound callers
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
			ObjType = static_cast<asCObjectType*>(UASClass::GetRawScriptObjectType(ObjectPtr));
		}
		if (ObjType == nullptr)
		{
			UObject* const Obj = static_cast<UObject*>(ObjectPtr);
			if (UASClass* const ScriptClass = UASClass::GetFirstASClass(Obj))
			{
				ObjType = static_cast<asCObjectType*>(ScriptClass->ScriptTypePtr);
			}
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
			ObjType = static_cast<asCObjectType*>(UASClass::GetRawScriptObjectType(ObjectPtr));
		}
		if (ObjType == nullptr)
		{
			UObject* const Obj = static_cast<UObject*>(ObjectPtr);
			if (UASClass* const ScriptClass = UASClass::GetFirstASClass(Obj))
			{
				ObjType = static_cast<asCObjectType*>(ScriptClass->ScriptTypePtr);
			}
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
			asCObjectType* ActualType = asVmTypeFromPayload(Ptr);
			if (ActualType == nullptr)
			{
				ActualType = static_cast<asCObjectType*>(UASClass::GetRawScriptObjectType(Ptr));
			}
			if (ActualType != nullptr && ActualType->DerivesFrom(TargetType))
			{
				Engine->AddRefScriptObject(Ptr, TargetType);
				return Ptr;
			}
			return nullptr;
		}
		if (UClass* const TargetClass = static_cast<UClass*>(TargetType->GetUserData()))
		{
			UObject* const Obj = static_cast<UObject*>(Ptr);
			if (TargetClass->HasAnyClassFlags(CLASS_Interface))
			{
				return (Obj->GetClass() != nullptr && Obj->GetClass()->ImplementsInterface(TargetClass)) ? Ptr : nullptr;
			}
			return Obj->IsA(TargetClass) ? Ptr : nullptr;
		}
		return nullptr;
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
