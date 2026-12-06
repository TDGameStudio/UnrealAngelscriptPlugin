#pragma once

#include "ClassGenerator/ASClass.h"

#include "AngelscriptEngine.h"
#include "AngelscriptPerformanceStats.h"
#include "StaticJIT/AngelscriptJITExecutionContext.h"

#include "UObject/ScriptMacros.h"
#include "Core/AngelscriptInterface.h"

#include "StartAngelscriptHeaders.h"
#include "as_config.h"
#include "as_scriptengine.h"
#include "as_scriptobject.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"

#ifdef _MSC_VER
#pragma warning(disable : 4191)
#endif

#ifndef AS_ENSURE
#define AS_ENSURE ensureMsgf
#endif

FORCEINLINE bool CheckGameThreadExecution(UASFunction* Function)
{
#if !UE_BUILD_TEST && !UE_BUILD_SHIPPING
	// During initial compile we are allowed to do gamethread stuff in other threads
	if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		if (!CurrentEngine->IsInitialCompileFinished())
		{
			return true;
		}
	}

#if WITH_EDITOR
	auto* ConstructingObject = UASClass::GetConstructingASObject();
	if (!IsInGameThread() || ConstructingObject != nullptr)
#else
	if (!IsInGameThread())
#endif
	{
		AS_ENSURE(false,
			TEXT("BlueprintEvent/BlueprintOverride %s is being called from a `default` statement or on a different thread.\n")
			TEXT("This is not allowed unless declared as thread safe. (default statements can run in the async loading thread)"),
			*Function->GetPathName());
		return false;
	}
#endif

	return true;
}

FORCEINLINE static void VerifyScriptVirtualResolved(UASFunction* Function, UObject* Object)
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	asCScriptFunction* VirtualScriptFunction = (asCScriptFunction*)Function->ScriptFunction;
	if (VirtualScriptFunction->vfTableIdx == -1)
		return;

	//asCObjectType* ObjectType = (asCObjectType*)Object->GetClass()->ScriptTypePtr;
	UASClass* asClass = UASClass::GetFirstASClass(Object);
	if (asClass == nullptr) return;

	asCObjectType* ObjectType = (asCObjectType*)asClass->ScriptTypePtr;
	checkSlow(ObjectType != nullptr);
	checkSlow(VirtualScriptFunction->vfTableIdx >= 0);
	checkSlow(VirtualScriptFunction->vfTableIdx < (int)ObjectType->virtualFunctionTable.GetLength());

	asCScriptFunction* RealScriptFunction = ObjectType->virtualFunctionTable[VirtualScriptFunction->vfTableIdx];
	check(RealScriptFunction == VirtualScriptFunction);
#endif
}

FORCEINLINE static asCScriptFunction* ResolveScriptVirtual(UASFunction* Function, UObject* Object)
{
	asCScriptFunction* VirtualScriptFunction = (asCScriptFunction*)Function->ScriptFunction;
	if (VirtualScriptFunction->vfTableIdx == -1)
	{
		// Current compiled definitions do not populate the legacy virtual table.
		// UE records the exact reflected override relation through SuperFunction.
		UASClass* ScriptClass = Object != nullptr ? UASClass::GetFirstASClass(Object) : nullptr;
		UASFunction* Override = ScriptClass != nullptr
			? Cast<UASFunction>(ScriptClass->FindFunctionByName(Function->GetFName()))
			: nullptr;
		if (Override != nullptr && Override != Function && Override->ScriptFunction != nullptr
			&& Override->ScriptFunction->GetEngine() == VirtualScriptFunction->GetEngine())
		{
			for (UFunction* Super = Override->GetSuperFunction(); Super != nullptr; Super = Super->GetSuperFunction())
			{
				if (Super == Function)
				{
					return static_cast<asCScriptFunction*>(Override->ScriptFunction);
				}
			}
		}
		return VirtualScriptFunction;
	}

	UASClass* asClass = UASClass::GetFirstASClass(Object);
	if (asClass == nullptr) return VirtualScriptFunction;

	asCObjectType* ObjectType = (asCObjectType*)asClass->ScriptTypePtr;
	if (ObjectType == nullptr)
		return VirtualScriptFunction;
	checkSlow(VirtualScriptFunction->vfTableIdx >= 0);
	checkSlow(VirtualScriptFunction->vfTableIdx < (int)ObjectType->virtualFunctionTable.GetLength());

	asCScriptFunction* RealScriptFunction = ObjectType->virtualFunctionTable[VirtualScriptFunction->vfTableIdx];
	return RealScriptFunction ? RealScriptFunction : VirtualScriptFunction;
}

template<typename TContext>
FORCEINLINE static bool PrepareAngelscriptContext(TContext& Context, asIScriptFunction* ScriptFunction, const TCHAR* Callsite)
{
	return PrepareAngelscriptContextWithLog(Context, ScriptFunction, Callsite);
}

#define AS_PREPARE_CONTEXT_OR_RETURN(Context, Function) \
	if (!PrepareAngelscriptContext(Context, Function, *GetPathName())) \
	{ \
		return; \
	}

#define AS_PREPARE_CONTEXT_OR_RETURN_VALUE(Context, Function, Value) \
	if (!PrepareAngelscriptContext(Context, Function, *GetPathName())) \
	{ \
		return Value; \
	}

#define AS_PREPARE_CONTEXT_OR_SET_RESULT(Context, Function, Address, Value) \
	if (!PrepareAngelscriptContext(Context, Function, *GetPathName())) \
	{ \
		*(Address) = Value; \
		return; \
	}

// UE argument adapters borrow parameter/scratch storage. Native values passed by
// value need an SDK allocation before the script frame takes cleanup ownership.
template<typename TContext>
FORCEINLINE static bool CopyBorrowedNativeValueArguments(TContext& Context, asCScriptFunction* Function)
{
	TArray<TPair<asUINT, void*>, TInlineAllocator<8>> Borrowed;
	for (asUINT Index = 0; Index < Function->parameterTypes.GetLength(); ++Index)
	{
		const asCDataType& Parameter = Function->parameterTypes[Index];
		const asCTypeInfo* Type = Parameter.GetTypeInfo();
		if (!Type || !(Type->flags & asOBJ_VALUE) || (Type->flags & asOBJ_SCRIPT_OBJECT)
			|| Parameter.IsReference() || Parameter.IsObjectHandle()) continue;
		void** Slot = static_cast<void**>(Context->GetAddressOfArg(Index));
		Borrowed.Emplace(Index, *Slot);
		// Clear all borrowed addresses before any fallible copies. Unprepare may
		// then destroy only copies that were actually installed into the context.
		*Slot = nullptr;
	}
	for (const auto& Argument : Borrowed)
	{
		void* Copy = Function->GetEngine()->CreateScriptObjectCopy(Argument.Value, Function->parameterTypes[Argument.Key].GetTypeInfo());
		if (!Copy)
		{
			UE_LOG(Angelscript, Error, TEXT("Could not copy native value argument %u for %s."), Argument.Key, UTF8_TO_TCHAR(Function->GetName()));
			return false;
		}
		Context->SetArgObject(Argument.Key, Copy);
	}
	return true;
}

struct FAngelscriptInterfaceArgument
{
    FScriptInterface Temporary;
    FScriptInterface* Native = nullptr;
    UObject* Object = nullptr;
    UClass* InterfaceClass = nullptr;
    bool bWriteBack = false;
};

inline void WriteBackAngelscriptInterfaces(TArray<FAngelscriptInterfaceArgument>& Arguments)
{
    for (auto& Argument : Arguments)
        if (Argument.bWriteBack) SetAngelscriptInterfaceValue(*Argument.Native, Argument.Object, Argument.InterfaceClass);
}

template<bool TThreadSafe, bool TNonVirtual>
static FORCEINLINE_DEBUGGABLE void AngelscriptCallFromBPVM(UASFunction* ASFunction, UObject* Object, FFrame& Stack, RESULT_DECL)
{
#if AS_CAN_HOTRELOAD
	if (ASFunction->ScriptFunction == nullptr)
		return;
#endif

	if constexpr (!TThreadSafe)
	{
		if (!CheckGameThreadExecution(ASFunction))
			return;
	}

	asCScriptFunction* ScriptFunction = (asCScriptFunction*)ASFunction->ScriptFunction;
	if constexpr (!TNonVirtual)
	{
		ScriptFunction = ResolveScriptVirtual(ASFunction, Object);
	}
	FAngelscriptJITBindingExecutionLease JITBindingLease(
		!TThreadSafe ? ScriptFunction : nullptr);
	const asSJITFunctionBinding& JITBinding = JITBindingLease.GetBinding();

	if (!TThreadSafe
		&& !ASFunction->bHasInterface
		&& JITBinding.VMEntry != nullptr
		&& FAngelscriptEngine::AllowsJITBindingExecution(
			ScriptFunction->GetEngine(), JITBinding))
	{
		AS_PERF_SCOPE_RUNTIME_CALL_BPVM_JIT();

		UObject* NewWorldContext = nullptr;
		FScriptExecution Execution(FAngelscriptEngine::GameThreadTLD);

		uint8* ArgStack = (uint8*)FMemory_Alloca(ASFunction->ArgStackSize);

		int32 ArgumentCount = ASFunction->Arguments.Num();
		asDWORD* VMArgs = (asDWORD*)FMemory_Alloca(8 * ArgumentCount + 16);
		asDWORD* VMArgStart = VMArgs;

		if (!ASFunction->HasAnyFunctionFlags(FUNC_Static))
		{
			NewWorldContext = Object;
			*(void**)VMArgs = Object;
			VMArgs += 2;
		}

		if (ASFunction->ReturnArgument.VMBehavior == UASFunction::EArgumentVMBehavior::ReturnObjectPOD)
		{
			checkSlow(ScriptFunction->DoesReturnOnStack());

			*(void**)VMArgs = RESULT_PARAM;
			VMArgs += 2;
		}
		else if (ASFunction->ReturnArgument.VMBehavior == UASFunction::EArgumentVMBehavior::ReturnObjectValue)
		{
			checkSlow(ScriptFunction->DoesReturnOnStack());

			// The BP VM already initialized the return value, so we need to destruct it,
			// because it will be re-initialized by the AS VM
			ASFunction->ReturnArgument.Type.DestructValue(RESULT_PARAM);

			*(void**)VMArgs = RESULT_PARAM;
			VMArgs += 2;
		}

		for (int32 i = 0; i < ArgumentCount; ++i)
		{
			auto& Arg = ASFunction->Arguments[i];
			switch (Arg.VMBehavior)
			{
				case UASFunction::EArgumentVMBehavior::FloatExtendedToDouble:
				{
					float Value = 0;
					Stack.StepCompiledIn<FProperty>(&Value);

					*(double*)VMArgs = (double)Value;
					VMArgs += 2;
				}
				break;
				case UASFunction::EArgumentVMBehavior::WorldContextObject:
				{
					void* Ptr = nullptr;
					Stack.StepCompiledIn<FProperty>(&Ptr);

					NewWorldContext = (UObject*)Ptr;
					*(void**)VMArgs = Ptr;
					VMArgs += 2;

					AS_ENSURE(NewWorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
				}
				break;
				case UASFunction::EArgumentVMBehavior::ObjectPointer:
				{
					void* Ptr = nullptr;
					Stack.StepCompiledIn<FProperty>(&Ptr);

					*(void**)VMArgs = Ptr;
					VMArgs += 2;
				}
				break;
				case UASFunction::EArgumentVMBehavior::ReferencePOD:
				{
					void* StackPtr = ArgStack + Arg.StackOffset;

					uint8& RefValue = Stack.StepCompiledInRef<FProperty, uint8>(StackPtr);

					*(void**)VMArgs = &RefValue;
					VMArgs += 2;
				}
				break;
				case UASFunction::EArgumentVMBehavior::Reference:
				{
					void* StackPtr = ArgStack + Arg.StackOffset;
					Arg.Type.ConstructValue(StackPtr);

					uint8& RefValue = Stack.StepCompiledInRef<FProperty, uint8>(StackPtr);
					*(void**)VMArgs = &RefValue;
					VMArgs += 2;
				}
				break;
				case UASFunction::EArgumentVMBehavior::Value1Byte:
				case UASFunction::EArgumentVMBehavior::Value2Byte:
				case UASFunction::EArgumentVMBehavior::Value4Byte:
				{
					asDWORD Value = 0;
					Stack.StepCompiledIn<FProperty>(&Value);

					*(asDWORD*)VMArgs = Value;
					VMArgs += 1;
				}
				break;
				case UASFunction::EArgumentVMBehavior::Value8Byte:
				{
					asQWORD Value = 0;
					Stack.StepCompiledIn<FProperty>(&Value);

					*(asQWORD*)VMArgs = Value;
					VMArgs += 2;
				}
				break;
				default:
					UE_ASSUME(false);
				break;
			}

		}

		if (ASFunction->bIsWorldContextGenerated)
		{
			P_GET_OBJECT(UObject, ArgWorldContext);
			NewWorldContext = ArgWorldContext;

			AS_ENSURE(NewWorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
		}

		P_FINISH;

		asQWORD OutValue = 0;
		FAngelscriptGameThreadScopeWorldContext WorldContext(NewWorldContext, ScriptFunction->GetEngine());
		FAngelscriptJITExecutionContext::InvokeVM(
			Execution,
			ScriptFunction->GetEngine(),
			ScriptFunction,
			JITBinding,
			VMArgStart,
			&OutValue);

		switch (ASFunction->ReturnArgument.VMBehavior)
		{
		case UASFunction::EArgumentVMBehavior::ReferencePOD:
		{
			// Special case for value types, we need to actually copy these back into the parm struct
			void* RetValue = (void*&)OutValue;

			// We may not have a return address, if the angelscript function threw an
			// exception for example.
			if (RetValue != nullptr)
				FMemory::Memcpy(RESULT_PARAM, RetValue, ASFunction->ReturnArgument.ValueBytes);
		}
		break;
		case UASFunction::EArgumentVMBehavior::Reference:
		{
			// Special case for value types, we need to actually copy these back into the parm struct
			void* RetValue = (void*&)OutValue;

			// We may not have a return address, if the angelscript function threw an
			// exception for example.
			if (RetValue != nullptr)
				ASFunction->ReturnArgument.Type.CopyValue(RetValue, RESULT_PARAM);
		}
		break;
		case UASFunction::EArgumentVMBehavior::FloatExtendedToDouble:
			*(float*)RESULT_PARAM = (float)(double&)OutValue;
		break;
		case UASFunction::EArgumentVMBehavior::ReturnObjectPOD:
		break;
		case UASFunction::EArgumentVMBehavior::ReturnObjectValue:
			if (Execution.bExceptionThrown)
			{
				// Restore a valid object so BPVM exit does not double-destruct uninitialized storage
				ASFunction->ReturnArgument.Type.ConstructValue(RESULT_PARAM);
			}
		break;
		case UASFunction::EArgumentVMBehavior::Value1Byte:
			*(asBYTE*)RESULT_PARAM = (asBYTE)(asDWORD&)OutValue;
		break;
		case UASFunction::EArgumentVMBehavior::Value2Byte:
			*(asWORD*)RESULT_PARAM = (asWORD)(asDWORD&)OutValue;
		break;
		case UASFunction::EArgumentVMBehavior::Value4Byte:
			*(asDWORD*)RESULT_PARAM = (asDWORD&)OutValue;
		break;
		case UASFunction::EArgumentVMBehavior::Value8Byte:
			*(asQWORD*)RESULT_PARAM = OutValue;
		break;
		case UASFunction::EArgumentVMBehavior::None:
		break;
		default:
			UE_ASSUME(false);
		break;
		}

		for (int32 i = 0, Num = ASFunction->DestroyArguments.Num(); i < Num; ++i)
		{
			auto& Arg = ASFunction->DestroyArguments[i];
			Arg.Type.DestructValue(ArgStack + Arg.StackOffset);
		}
	}
	else
	{
		uint8* ArgStack = (uint8*)FMemory_Alloca(ASFunction->ArgStackSize);

		const bool bInGameThread = !TThreadSafe || IsInGameThread();
		TOptional<FAngelscriptGameThreadScopeWorldContext> WorldContextScope;

		// Scope because FAngelscriptPooledContextBase needs to be destructed before we reset the world context
		{
			FAngelscriptPooledContextBase Context(ScriptFunction->GetEngine());
			if (!PrepareAngelscriptContext(Context, ScriptFunction, *ASFunction->GetPathName()))
				return;

            TArray<FAngelscriptInterfaceArgument> InterfaceArguments;
            InterfaceArguments.Reserve(ASFunction->Arguments.Num());
			for (int32 i = 0, Num = ASFunction->Arguments.Num(); i < Num; ++i)
			{
				auto& Arg = ASFunction->Arguments[i];
                if (const auto* Property = CastField<FInterfaceProperty>(Arg.Property))
                {
                    auto& Value = InterfaceArguments.AddDefaulted_GetRef();
                    Value.Native = &Stack.StepCompiledInRef<FInterfaceProperty, FScriptInterface>(&Value.Temporary);
                    Value.Object = Value.Native->GetObject();
                    Value.InterfaceClass = Property->InterfaceClass;
                    Value.bWriteBack = Arg.Type.bIsReference && !Arg.Type.bIsConst
                        && (ScriptFunction->inOutFlags[i] & asTM_OUTREF) != 0 && !Property->HasAnyPropertyFlags(CPF_ConstParm);
                    if (Arg.Type.bIsReference) Context->SetArgAddress(i, &Value.Object);
                    else Context->SetArgObject(i, Value.Object);
                    continue;
                }

				FAngelscriptType::FArgData Data;
				Data.StackPtr = ArgStack + Arg.StackOffset;

				Arg.Type.SetArgument(i, Context, Stack, Data);
			}

			if (!ASFunction->HasAnyFunctionFlags(FUNC_Static))
			{
				if (bInGameThread)
				{
					WorldContextScope.Emplace(Object, ScriptFunction->GetEngine());
				}
				Context->SetObject(Object);
			}
			else if (ASFunction->bIsWorldContextGenerated)
			{
				checkSlow(ASFunction->WorldContextIndex == ASFunction->Arguments.Num());

				P_GET_OBJECT(UObject, WorldContext);

				if (bInGameThread)
				{
					WorldContextScope.Emplace(WorldContext, ScriptFunction->GetEngine());

					AS_ENSURE(WorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
				}
			}
			else if (ASFunction->WorldContextIndex >= 0)
			{
				UObject* WorldContext = *(UObject**)Context->GetAddressOfArg(ASFunction->WorldContextIndex);

				if (bInGameThread)
				{
					WorldContextScope.Emplace(WorldContext, ScriptFunction->GetEngine());

					AS_ENSURE(WorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
				}
			}
			else
			{
				// All static functions need a world context pin right now
				check(false);
			}

			P_FINISH;

			if (CopyBorrowedNativeValueArguments(Context, ScriptFunction)) Context->Execute();
            WriteBackAngelscriptInterfaces(InterfaceArguments);

			if (ASFunction->ReturnArgument.Property != nullptr)
			{
                if (const auto* Property = CastField<FInterfaceProperty>(ASFunction->ReturnArgument.Property))
                    SetAngelscriptInterfaceValue(*static_cast<FScriptInterface*>(RESULT_PARAM),
                        static_cast<UObject*>(Context->GetReturnObject()), Property->InterfaceClass);
                else if (ASFunction->ReturnArgument.VMBehavior == UASFunction::EArgumentVMBehavior::Reference)
				{
					void* RetValue = Context->GetReturnAddress();

					// We may not have a return address, if the angelscript function threw an
					// exception for example.
					if (RetValue != nullptr)
						ASFunction->ReturnArgument.Type.CopyValue(RetValue, RESULT_PARAM);
				}
				else if (ASFunction->ReturnArgument.VMBehavior == UASFunction::EArgumentVMBehavior::ReferencePOD)
				{
					void* RetValue = Context->GetReturnAddress();

					// We may not have a return address, if the angelscript function threw an
					// exception for example.
					if (RetValue != nullptr)
						FMemory::Memcpy(RESULT_PARAM, RetValue, ASFunction->ReturnArgument.ValueBytes);
				}
				else
				{
					ASFunction->ReturnArgument.Type.GetReturnValue(Context, RESULT_PARAM);
				}
			}

			for (int32 i = 0, Num = ASFunction->DestroyArguments.Num(); i < Num; ++i)
			{
				auto& Arg = ASFunction->DestroyArguments[i];
				Arg.Type.DestructValue(ArgStack + Arg.StackOffset);
			}
		}

	}
}

template<bool TThreadSafe, bool TNonVirtual>
static FORCEINLINE_DEBUGGABLE void AngelscriptCallFromParms(UASFunction* ASFunction, UObject* Object, void* Parms)
{

#if AS_CAN_HOTRELOAD
	if (ASFunction->ScriptFunction == nullptr)
		return;
#endif

	if constexpr (!TThreadSafe)
	{
		if (!CheckGameThreadExecution(ASFunction))
			return;
	}

	asCScriptFunction* ScriptFunction = (asCScriptFunction*)ASFunction->ScriptFunction;
	if constexpr (!TNonVirtual)
	{
		ScriptFunction = ResolveScriptVirtual(ASFunction, Object);
	}
	FAngelscriptJITBindingExecutionLease JITBindingLease(
		!TThreadSafe ? ScriptFunction : nullptr);
	const asSJITFunctionBinding& JITBinding = JITBindingLease.GetBinding();

	if (!TThreadSafe
		&& !ASFunction->bHasInterface
		&& JITBinding.ParmsEntry != nullptr
		&& FAngelscriptEngine::AllowsJITBindingExecution(
			ScriptFunction->GetEngine(), JITBinding))
	{
		UObject* NewWorldContext = nullptr;
		if (!ASFunction->HasAnyFunctionFlags(FUNC_Static))
		{
			NewWorldContext = Object;
		}
		else
		{
			checkSlow(ASFunction->WorldContextIndex >= 0);
			NewWorldContext = *(UObject**)((SIZE_T)Parms + ASFunction->WorldContextOffsetInParms);
		}

		FAngelscriptGameThreadScopeWorldContext WorldContext(NewWorldContext, ScriptFunction->GetEngine());
		FScriptExecution Execution(FAngelscriptEngine::GameThreadTLD);

		FAngelscriptJITExecutionContext::InvokeParms(
			Execution,
			ScriptFunction->GetEngine(),
			ScriptFunction,
			JITBinding,
			Object,
			Parms);
	}
	else
	{
		AS_PERF_SCOPE_RUNTIME_CALL_PARMS_CONTEXT();

		const bool bInGameThread = !TThreadSafe || IsInGameThread();
		TOptional<FAngelscriptGameThreadScopeWorldContext> WorldContextScope;

		// Scope because FAngelscriptPooledContextBase needs to be destructed before we reset the world context
		{
			FAngelscriptPooledContextBase Context(ScriptFunction->GetEngine());
			if (!PrepareAngelscriptContext(Context, ScriptFunction, *ASFunction->GetPathName()))
				return;

            TArray<FAngelscriptInterfaceArgument> InterfaceArguments;
            InterfaceArguments.Reserve(ASFunction->Arguments.Num());
			for(int32 i = 0, Num = ASFunction->Arguments.Num(); i < Num; ++i)
			{
				auto& Arg = ASFunction->Arguments[i];
				void* ValuePtr = (void*)((SIZE_T)Parms + Arg.PosInParmStruct);
                if (const auto* Property = CastField<FInterfaceProperty>(Arg.Property))
                {
                    auto& Value = InterfaceArguments.AddDefaulted_GetRef();
                    Value.Native = static_cast<FScriptInterface*>(ValuePtr);
                    Value.Object = Value.Native->GetObject();
                    Value.InterfaceClass = Property->InterfaceClass;
                    Value.bWriteBack = Arg.Type.bIsReference && !Arg.Type.bIsConst
                        && (ScriptFunction->inOutFlags[i] & asTM_OUTREF) != 0 && !Property->HasAnyPropertyFlags(CPF_ConstParm);
                    if (Arg.Type.bIsReference) Context->SetArgAddress(i, &Value.Object);
                    else Context->SetArgObject(i, Value.Object);
                    continue;
                }

				switch (Arg.ParmBehavior)
				{
				case UASFunction::EArgumentParmBehavior::Reference:
				case UASFunction::EArgumentParmBehavior::ReferencePOD:
					// Value addresses are borrowed here; the invocation copies by-value native arguments.
					Context->SetArgAddress(i, ValuePtr);
				break;
				case UASFunction::EArgumentParmBehavior::Value1Byte:
					Context->SetArgByte(i, *(asBYTE*)ValuePtr);
				break;
				case UASFunction::EArgumentParmBehavior::Value2Byte:
					Context->SetArgWord(i, *(asWORD*)ValuePtr);
				break;
				case UASFunction::EArgumentParmBehavior::Value4Byte:
					Context->SetArgDWord(i, *(asDWORD*)ValuePtr);
				break;
				case UASFunction::EArgumentParmBehavior::Value8Byte:
					Context->SetArgQWord(i, *(asQWORD*)ValuePtr);
				break;
				case UASFunction::EArgumentParmBehavior::FloatExtendedToDouble:
					// -4 Indicates an unreal float upgraded to a double in script
					Context->SetArgDouble(i, (double)*(float*)ValuePtr);
				break;
				default:
					UE_ASSUME(false);
				break;
				}
			}

			if (!ASFunction->HasAnyFunctionFlags(FUNC_Static))
			{
				if (bInGameThread)
				{
					WorldContextScope.Emplace(Object, ScriptFunction->GetEngine());
				}
				Context->SetObject(Object);
			}
			else if(ASFunction->bIsWorldContextGenerated)
			{
				UObject* WorldContext = *(UObject**)((SIZE_T)Parms + ASFunction->WorldContextOffsetInParms);
				checkSlow(ASFunction->WorldContextIndex == ASFunction->Arguments.Num());

				if (bInGameThread)
				{
					WorldContextScope.Emplace(WorldContext, ScriptFunction->GetEngine());

					AS_ENSURE(WorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
				}
			}
			else if (ASFunction->WorldContextIndex >= 0)
			{
				UObject* WorldContext = *(UObject**)Context->GetAddressOfArg(ASFunction->WorldContextIndex);

				if (bInGameThread)
				{
					WorldContextScope.Emplace(WorldContext, ScriptFunction->GetEngine());

					AS_ENSURE(WorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
				}
			}
			else
			{
				// All static functions need a world context pin right now
				check(false);
			}

			if (CopyBorrowedNativeValueArguments(Context, ScriptFunction)) Context->Execute();
            WriteBackAngelscriptInterfaces(InterfaceArguments);

			if (ASFunction->ReturnArgument.Property != nullptr)
			{
				void* RetPtr = (void*)((SIZE_T)Parms + ASFunction->ReturnArgument.PosInParmStruct);
                if (const auto* Property = CastField<FInterfaceProperty>(ASFunction->ReturnArgument.Property))
                    SetAngelscriptInterfaceValue(*static_cast<FScriptInterface*>(RetPtr),
                        static_cast<UObject*>(Context->GetReturnObject()), Property->InterfaceClass);
                else switch (ASFunction->ReturnArgument.ParmBehavior)
				{
				case UASFunction::EArgumentParmBehavior::ReturnObjectPointer:
					// Special case for object pointers, these are returned in a different register
					*(void**)RetPtr = Context->GetReturnObject();
				break;
				case UASFunction::EArgumentParmBehavior::Reference:
				{
					// Special case for value types, we need to actually copy these back into the parm struct
					void* RetValue = Context->GetReturnAddress();

					// We may not have a return address, if the angelscript function threw an
					// exception for example.
					if (RetValue != nullptr)
						ASFunction->ReturnArgument.Type.CopyValue(RetValue, RetPtr);
				}
				break;
				case UASFunction::EArgumentParmBehavior::ReferencePOD:
				{
					// Special case for value types, we need to actually copy these back into the parm struct
					void* RetValue = Context->GetReturnAddress();

					// We may not have a return address, if the angelscript function threw an
					// exception for example.
					if (RetValue != nullptr)
						FMemory::Memcpy(RetPtr, RetValue, ASFunction->ReturnArgument.ValueBytes);
				}
				break;
				case UASFunction::EArgumentParmBehavior::Value1Byte:
					*(uint8*)RetPtr = Context->GetReturnByte();
				break;
				case UASFunction::EArgumentParmBehavior::Value2Byte:
					*(uint16*)RetPtr = Context->GetReturnWord();
				break;
				case UASFunction::EArgumentParmBehavior::Value4Byte:
					*(uint32*)RetPtr = Context->GetReturnDWord();
				break;
				case UASFunction::EArgumentParmBehavior::Value8Byte:
					*(uint64*)RetPtr = Context->GetReturnQWord();
				break;
				case UASFunction::EArgumentParmBehavior::FloatExtendedToDouble:
					// -4 Indicates an unreal float upgraded to a double in script
					*(float*)RetPtr = (float)Context->GetReturnDouble();
				break;
				default:
					UE_ASSUME(false);
				break;
				}
			}
		}

	}
}

class FAngelscriptCurrentRawJITCall final
{
public:
	explicit FAngelscriptCurrentRawJITCall(asCScriptFunction* InFunction)
		: Function(InFunction)
		, BindingLease(InFunction)
	{
	}

	explicit operator bool() const
	{
		return Function != nullptr
			&& BindingLease.GetBinding().RawEntry != nullptr
			&& FAngelscriptEngine::AllowsJITBindingExecution(
				Function->GetEngine(), BindingLease.GetBinding());
	}

	template<typename TInvoker>
	bool Invoke(UObject* Object, TInvoker&& Invoker)
	{
		checkSlow(FAngelscriptEngine::GameThreadTLD == asCThreadManager::GetLocalData());
		if (!static_cast<bool>(*this))
		{
			return false;
		}

		FAngelscriptGameThreadScopeWorldContext WorldContext(Object, Function->GetEngine());
		FScriptExecution Execution(FAngelscriptEngine::GameThreadTLD);
		return FAngelscriptJITExecutionContext::InvokeRaw(
			Execution,
			Function->GetEngine(),
			Function,
			BindingLease.GetBinding(),
			Forward<TInvoker>(Invoker));
	}

private:
	asCScriptFunction* Function = nullptr;
	FAngelscriptJITBindingExecutionLease BindingLease;
};

FORCEINLINE void MakeRawJITCall_NoParam(
	UObject* Object,
	FAngelscriptCurrentRawJITCall& CurrentCall)
{
	const bool bInvoked = CurrentCall.Invoke(
		Object,
		[Object](asJITFunction_Raw RawEntry, FScriptExecution& Execution)
		{
			using TFuncPtr = void(*)(FScriptExecution&, void*);
			(reinterpret_cast<TFuncPtr>(RawEntry))(Execution, Object);
		});
	checkSlow(bInvoked);
}

template<typename TArgument>
FORCEINLINE void MakeRawJITCall_Arg(
	UObject* Object,
	FAngelscriptCurrentRawJITCall& CurrentCall,
	TArgument ArgValue)
{
	const bool bInvoked = CurrentCall.Invoke(
		Object,
		[Object, ArgValue](asJITFunction_Raw RawEntry, FScriptExecution& Execution)
		{
			using TFuncPtr = void(*)(FScriptExecution&, void*, TArgument);
			(reinterpret_cast<TFuncPtr>(RawEntry))(Execution, Object, ArgValue);
		});
	checkSlow(bInvoked);
}

template<typename TReturnValue>
FORCEINLINE TReturnValue MakeRawJITCall_ReturnValue(
	UObject* Object,
	FAngelscriptCurrentRawJITCall& CurrentCall)
{
	TReturnValue ReturnValue = TReturnValue();
	const bool bInvoked = CurrentCall.Invoke(
		Object,
		[Object, &ReturnValue](asJITFunction_Raw RawEntry, FScriptExecution& Execution)
		{
			using TFuncPtr = TReturnValue(*)(FScriptExecution&, void*);
			ReturnValue = (reinterpret_cast<TFuncPtr>(RawEntry))(Execution, Object);
		});
	checkSlow(bInvoked);
	return ReturnValue;
}

template<typename TArgument, typename TReturnValue>
FORCEINLINE TReturnValue MakeRawJITCall_Arg_ReturnValue(
	UObject* Object,
	FAngelscriptCurrentRawJITCall& CurrentCall,
	TArgument ArgValue)
{
	TReturnValue ReturnValue = TReturnValue();
	const bool bInvoked = CurrentCall.Invoke(
		Object,
		[Object, ArgValue, &ReturnValue](asJITFunction_Raw RawEntry, FScriptExecution& Execution)
		{
			using TFuncPtr = TReturnValue(*)(FScriptExecution&, void*, TArgument);
			ReturnValue = (reinterpret_cast<TFuncPtr>(RawEntry))(Execution, Object, ArgValue);
		});
	checkSlow(bInvoked);
	return ReturnValue;
}

FORCEINLINE bool TryMakeRawJITCall_NoParam(
	UObject* Object,
	asCScriptFunction* Function)
{
	FAngelscriptCurrentRawJITCall CurrentCall(Function);
	return CurrentCall.Invoke(
		Object,
		[Object](asJITFunction_Raw RawEntry, FScriptExecution& Execution)
		{
			using TFuncPtr = void(*)(FScriptExecution&, void*);
			(reinterpret_cast<TFuncPtr>(RawEntry))(Execution, Object);
		});
}

template<typename TArgument>
FORCEINLINE bool TryMakeRawJITCall_Arg(
	UObject* Object,
	asCScriptFunction* Function,
	TArgument ArgValue)
{
	FAngelscriptCurrentRawJITCall CurrentCall(Function);
	return CurrentCall.Invoke(
		Object,
		[Object, ArgValue](asJITFunction_Raw RawEntry, FScriptExecution& Execution)
		{
			using TFuncPtr = void(*)(FScriptExecution&, void*, TArgument);
			(reinterpret_cast<TFuncPtr>(RawEntry))(Execution, Object, ArgValue);
		});
}

template<typename TReturnValue>
FORCEINLINE bool TryMakeRawJITCall_ReturnValue(
	UObject* Object,
	asCScriptFunction* Function,
	TReturnValue& OutReturnValue)
{
	FAngelscriptCurrentRawJITCall CurrentCall(Function);
	return CurrentCall.Invoke(
		Object,
		[Object, &OutReturnValue](asJITFunction_Raw RawEntry, FScriptExecution& Execution)
		{
			using TFuncPtr = TReturnValue(*)(FScriptExecution&, void*);
			OutReturnValue = (reinterpret_cast<TFuncPtr>(RawEntry))(Execution, Object);
		});
}

template<typename TArgument, typename TReturnValue>
FORCEINLINE bool TryMakeRawJITCall_Arg_ReturnValue(
	UObject* Object,
	asCScriptFunction* Function,
	TArgument ArgValue,
	TReturnValue& OutReturnValue)
{
	FAngelscriptCurrentRawJITCall CurrentCall(Function);
	return CurrentCall.Invoke(
		Object,
		[Object, ArgValue, &OutReturnValue](asJITFunction_Raw RawEntry, FScriptExecution& Execution)
		{
			using TFuncPtr = TReturnValue(*)(FScriptExecution&, void*, TArgument);
			OutReturnValue = (reinterpret_cast<TFuncPtr>(RawEntry))(Execution, Object, ArgValue);
		});
}
