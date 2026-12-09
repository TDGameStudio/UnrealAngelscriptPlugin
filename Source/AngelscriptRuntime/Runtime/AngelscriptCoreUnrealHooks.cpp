#include "as_unreal_runtime_hooks.h"
#include "as_context.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_objecttype.h"
#include "as_texts.h"
#include "as_compile_output.h"
#include "as_module.h"
#include "as_typeinfo.h"
#include "frontend/Lexer/as_preprocess_result.h"
#include "frontend/Compile/as_descriptor_consumer.h"

#include "AngelscriptSettings.h"
#include "AngelscriptEngine.h"
#include "StaticJIT/AngelscriptJITExecutionContext.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "ClassGenerator/ASStruct.h"
#include "Blueprint/BlueprintExceptionInfo.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"

#include <mutex>

BEGIN_AS_NAMESPACE

namespace
{
	constexpr asPWORD asNativeCallableHandlesKey = static_cast<asPWORD>(0x4e43414c4c505452ull);
	struct asSNativeCallableHandle
	{
		TWeakObjectPtr<UObject> Object;
		FName FunctionName;
	};
	struct asSNativeCallableHandles
	{
		std::mutex Mutex;
		asQWORD Next = 1;
		TMap<asQWORD, asSNativeCallableHandle> Bindings;
	};
	void asDestroyNativeCallableHandles(asIScriptEngine* Engine)
	{
		delete static_cast<asSNativeCallableHandles*>(Engine->GetUserData(asNativeCallableHandlesKey));
	}
	asSNativeCallableHandles& asNativeCallableHandles(asIScriptEngine& Engine)
	{
		static std::mutex Initialization;
		std::lock_guard<std::mutex> Guard(Initialization);
		auto* State = static_cast<asSNativeCallableHandles*>(Engine.GetUserData(asNativeCallableHandlesKey));
		if (!State)
		{
			State = new asSNativeCallableHandles;
			Engine.SetUserData(State, asNativeCallableHandlesKey);
			Engine.SetEngineUserDataCleanupCallback(asDestroyNativeCallableHandles, asNativeCallableHandlesKey);
		}
		return *State;
	}

	struct asSNativeCallableParameter
	{
		asSStableKey Type;
		int Token = 0;
		asUINT StackDwords = 0;
		asUINT Qualifiers = 0;
		asETypeModifiers Direction = asTM_NONE;
		bool operator==(const asSNativeCallableParameter& Other) const
		{
			return Type == Other.Type && Token == Other.Token && StackDwords == Other.StackDwords
				&& Qualifiers == Other.Qualifiers && Direction == Other.Direction;
		}
	};

	asSNativeCallableParameter asNativeCallableParameter(const asCDataType& Type, asETypeModifiers Direction = asTM_NONE)
	{
		asSNativeCallableParameter Result;
		if (const auto* Info = Type.GetTypeInfo()) Result.Type = Info->GetStableKey();
		Result.Token = Type.GetTokenType();
		Result.StackDwords = Type.GetSizeOnStackDWords();
		Result.Qualifiers = (Type.IsReference() ? 1u : 0u) | (Type.IsObjectHandle() ? 2u : 0u)
			| (Type.IsReadOnly() ? 4u : 0u) | (Type.IsHandleToConst() ? 8u : 0u);
		Result.Direction = Direction;
		return Result;
	}

	struct asSNativeCallableValue
	{
		asECallableStorage StorageKind = asECallableStorage::Compact;
		asSStableKey DefinitionKey;
		FString TypeName;
		asSNativeCallableParameter ReturnShape;
		TArray<asSNativeCallableParameter> ParameterShapes;
		asUINT ArgumentIndex = 0;
		TWeakObjectPtr<UDelegateFunction> Signature;
		asPWORD ArgumentSlot = 0;
		void* ArgumentDestination = nullptr;
		asCScriptFunction* ArgumentFunction = nullptr;
		asUINT ArgumentNesting = 0;
		FScriptDelegate Single;
		FMulticastScriptDelegate Multicast;
	};

	struct asFNativeMulticastAccess : FMulticastScriptDelegate
	{
		static auto Snapshot(const FMulticastScriptDelegate& Value)
		{
			return Value.*&asFNativeMulticastAccess::InvocationList;
		}
		static void RemoveOne(FMulticastScriptDelegate& Value, UObject* Object, FName Name)
		{
			auto& List = Value.*&asFNativeMulticastAccess::InvocationList;
			for (int32 Index = 0; Index < List.Num(); ++Index)
			{
				if (List[Index].GetUObject() == Object && List[Index].GetFunctionName() == Name)
				{
					List.RemoveAt(Index);
					break;
				}
			}
		}
	};

	asSNativeCallableValue* asNativeCallableFrom(asPWORD Value)
	{
		return reinterpret_cast<asSNativeCallableValue*>(Value & ~asPWORD(7));
	}

	bool asIsLiveUObject(UObject* Object)
	{
		return Object != nullptr && IsValid(Object) && !Object->IsUnreachable();
	}

	UASFunction* asFindBoundScriptFunction(UObject* Object, FName FunctionName, UFunction*& OutFunction)
	{
		OutFunction = Object ? Object->FindFunction(FunctionName) : nullptr;
		if (UASFunction* ScriptUFunction = Cast<UASFunction>(OutFunction))
		{
			return ScriptUFunction;
		}
		for (UClass* Class = Object ? Object->GetClass() : nullptr; Class; Class = Class->GetSuperClass())
		{
			if (UASFunction* ScriptUFunction = Cast<UASFunction>(Class->FindFunctionByName(FunctionName, EIncludeSuperFlag::ExcludeSuper)))
			{
				OutFunction = ScriptUFunction;
				return ScriptUFunction;
			}
		}
		return nullptr;
	}

	int32 asPropertyScriptDwords(const FProperty* Property)
	{
		if (!Property || Property->HasAnyPropertyFlags(CPF_ReturnParm))
		{
			return 0;
		}
		if (CastField<FNameProperty>(Property)
			|| CastField<FInt64Property>(Property)
			|| CastField<FUInt64Property>(Property)
			|| CastField<FDoubleProperty>(Property))
		{
			return 2;
		}
		if (CastField<FObjectPropertyBase>(Property))
		{
			return AS_PTR_SIZE;
		}
		if (Property->HasAnyPropertyFlags(CPF_OutParm | CPF_ReferenceParm)
			|| CastField<FStrProperty>(Property) || CastField<FTextProperty>(Property)
			|| CastField<FStructProperty>(Property) || CastField<FArrayProperty>(Property)
			|| CastField<FMapProperty>(Property) || CastField<FSetProperty>(Property))
		{
			return AS_PTR_SIZE;
		}
		const int32 Size = Property->GetSize();
		return FMath::Max(1, FMath::DivideAndRoundUp(Size, static_cast<int32>(sizeof(asDWORD))));
	}

	bool asReadBoundNameArg(const asDWORD* ArgBase, int ArgDwords, int32 ScriptOffset, FName& OutName)
	{
		if (!ArgBase || ScriptOffset < 0 || ScriptOffset + AS_PTR_SIZE > ArgDwords)
		{
			return false;
		}
		asPWORD Pointer = 0;
		FMemory::Memcpy(&Pointer, ArgBase + ScriptOffset, sizeof(asPWORD));
		if (Pointer == 0)
		{
			OutName = NAME_None;
			return true;
		}
		FMemory::Memcpy(&OutName, reinterpret_cast<const void*>(Pointer), sizeof(FName));
		return true;
	}

	void asWriteBoundReturn(asCContext& Context, const FProperty* ReturnProperty, const void* Source)
	{
		if (!ReturnProperty || !Source)
		{
			return;
		}
		if (const FBoolProperty* BoolProp = CastField<FBoolProperty>(ReturnProperty))
		{
			Context.m_regs.valueRegister = BoolProp->GetPropertyValue(Source) ? 1 : 0;
			return;
		}
		if (const FIntProperty* IntProp = CastField<FIntProperty>(ReturnProperty))
		{
			Context.m_regs.valueRegister = static_cast<asQWORD>(static_cast<asDWORD>(IntProp->GetPropertyValue(Source)));
			return;
		}
		if (const FFloatProperty* FloatProp = CastField<FFloatProperty>(ReturnProperty))
		{
			const float Value = FloatProp->GetPropertyValue(Source);
			asDWORD Bits = 0;
			FMemory::Memcpy(&Bits, &Value, sizeof(asDWORD));
			Context.m_regs.valueRegister = static_cast<asQWORD>(Bits);
			return;
		}
		if (const FDoubleProperty* DoubleProp = CastField<FDoubleProperty>(ReturnProperty))
		{
			const double Value = DoubleProp->GetPropertyValue(Source);
			FMemory::Memcpy(&Context.m_regs.valueRegister, &Value, sizeof(double));
			return;
		}
		if (const FInt64Property* Int64Prop = CastField<FInt64Property>(ReturnProperty))
		{
			const int64 Value = Int64Prop->GetPropertyValue(Source);
			FMemory::Memcpy(&Context.m_regs.valueRegister, &Value, sizeof(int64));
			return;
		}
		if (const FNameProperty* NameProp = CastField<FNameProperty>(ReturnProperty))
		{
			const FName Value = NameProp->GetPropertyValue(Source);
			FMemory::Memcpy(&Context.m_regs.valueRegister, &Value, sizeof(FName));
			return;
		}
		if (const FObjectPropertyBase* ObjProp = CastField<FObjectPropertyBase>(ReturnProperty))
		{
			Context.m_regs.objectRegister = ObjProp->GetObjectPropertyValue(Source);
			return;
		}
	}

	bool asCopyBoundArgument(
		FProperty* Property,
		void* Buffer,
		const asDWORD* ArgBase,
		int ArgDwords,
		int32& ScriptOffset)
	{
		Property->InitializeValue_InContainer(Buffer);
		const int32 Width = asPropertyScriptDwords(Property);
		if (Width <= 0 || ScriptOffset + Width > ArgDwords)
		{
			return true;
		}
		if (FIntProperty* IntProp = CastField<FIntProperty>(Property))
		{
			IntProp->SetPropertyValue_InContainer(Buffer, static_cast<int32>(ArgBase[ScriptOffset]));
		}
		else if (FNameProperty* NameProp = CastField<FNameProperty>(Property))
		{
			FName Value;
			if (asReadBoundNameArg(ArgBase, ArgDwords, ScriptOffset, Value))
			{
				NameProp->SetPropertyValue_InContainer(Buffer, Value);
			}
		}
		else if (FStrProperty* StringProp = CastField<FStrProperty>(Property))
		{
			asPWORD Address = 0;
			FMemory::Memcpy(&Address, ArgBase + ScriptOffset, sizeof(Address));
			if (!Address) return false;
			StringProp->SetPropertyValue_InContainer(Buffer, *reinterpret_cast<const FString*>(Address));
		}
		ScriptOffset += Width;
		return true;
	}

	bool HookCallBoundUFunction(asCContext& Context, asSCallableBinding& Binding, asDWORD* ArgBase, int ArgDwords)
	{
		UObject* BoundObject = static_cast<UObject*>(Binding.Object);
		if (!asIsLiveUObject(BoundObject))
		{
			return true;
		}
		UFunction* Function = nullptr;
		UASFunction* ScriptUFunction = asFindBoundScriptFunction(BoundObject, Binding.FunctionName, Function);
		if (!Function)
		{
			Context.SetInternalException("Could not find function in object with this name. Is it declared UFUNCTION()?");
			return false;
		}
		int32 ExpectedDwords = 0;
		FProperty* ReturnProperty = nullptr;
		for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				ReturnProperty = *It;
				continue;
			}
			ExpectedDwords += asPropertyScriptDwords(*It);
		}
		if (ExpectedDwords != ArgDwords)
		{
			const FString Message = FString::Printf(
				TEXT("Indirect call signature mismatch: UObject function=%s native-dwords=%d script-dwords=%d"),
				*Function->GetName(), ExpectedDwords, ArgDwords);
			FTCHARToUTF8 Utf8(*Message);
			Context.SetInternalException(Utf8.Get());
			return false;
		}
		if (ScriptUFunction)
		{
			asIScriptFunction* Script = ScriptUFunction->ScriptFunction;
			if (!Script)
			{
				Context.SetInternalException("Could not find function in object with this name. Is it declared UFUNCTION()?");
				return false;
			}
			asIScriptEngine* Engine = Script->GetEngine();
			if (!Engine)
			{
				Engine = Context.GetEngine();
			}
			asIScriptContext* Nested = Engine ? Engine->CreateContext() : nullptr;
			if (!Nested)
			{
				Context.SetInternalException("Could not create nested script context");
				return false;
			}
			const int Prepared = Nested->Prepare(Script);
			const int SetObj = Nested->SetObject(BoundObject);
			int32 ArgIndex = 0;
			int32 ScriptOffset = 0;
			for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
			{
				FProperty* Property = *It;
				if (Property->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					continue;
				}
				const int32 Width = asPropertyScriptDwords(Property);
				if (Width <= 0 || ScriptOffset + Width > ArgDwords)
				{
					continue;
				}
				const auto& Parameter = static_cast<asCScriptFunction*>(Script)->parameterTypes[ArgIndex];
				if (Parameter.IsReference())
				{
					asPWORD Address = 0;
					FMemory::Memcpy(&Address, ArgBase + ScriptOffset, sizeof(Address));
					Nested->SetArgAddress(static_cast<asUINT>(ArgIndex), reinterpret_cast<void*>(Address));
				}
				else if (CastField<FStrProperty>(Property) || CastField<FTextProperty>(Property) || CastField<FStructProperty>(Property)
					|| CastField<FArrayProperty>(Property) || CastField<FMapProperty>(Property) || CastField<FSetProperty>(Property))
				{
					asPWORD Address = 0;
					FMemory::Memcpy(&Address, ArgBase + ScriptOffset, sizeof(Address));
					void* Copy = Address && Parameter.GetTypeInfo() ? Engine->CreateScriptObjectCopy(reinterpret_cast<void*>(Address), Parameter.GetTypeInfo()) : nullptr;
					if (!Copy)
					{
						Nested->Release();
						Context.SetInternalException("Could not copy bound native value argument");
						return false;
					}
					Nested->SetArgObject(static_cast<asUINT>(ArgIndex), Copy);
				}
				else if (CastField<FNameProperty>(Property))
				{
					FName Value;
					if (asReadBoundNameArg(ArgBase, ArgDwords, ScriptOffset, Value))
					{
						const asITypeInfo* Type = static_cast<asCScriptFunction*>(Script)->parameterTypes[ArgIndex].GetTypeInfo();
						void* Copy = Type ? Engine->CreateScriptObjectCopy(&Value, Type) : nullptr;
						if (!Copy)
						{
							Nested->Release();
							Context.SetInternalException("Could not copy native FName argument");
							return false;
						}
						Nested->SetArgObject(static_cast<asUINT>(ArgIndex), Copy);
					}
				}
				else if (Width == 2)
				{
					asQWORD Value = 0;
					FMemory::Memcpy(&Value, ArgBase + ScriptOffset, sizeof(asQWORD));
					Nested->SetArgQWord(static_cast<asUINT>(ArgIndex), Value);
				}
				else
				{
					Nested->SetArgDWord(static_cast<asUINT>(ArgIndex), ArgBase[ScriptOffset]);
				}
				ScriptOffset += Width;
				++ArgIndex;
			}
			const int Executed = (Prepared >= 0 && SetObj >= 0) ? Nested->Execute() : asERROR;
			if (Executed == asEXECUTION_FINISHED && ReturnProperty)
			{
				if (CastField<FBoolProperty>(ReturnProperty) || CastField<FByteProperty>(ReturnProperty))
				{
					Context.m_regs.valueRegister = static_cast<asQWORD>(Nested->GetReturnByte());
				}
				else if (CastField<FIntProperty>(ReturnProperty) || CastField<FUInt32Property>(ReturnProperty) || CastField<FFloatProperty>(ReturnProperty))
				{
					Context.m_regs.valueRegister = static_cast<asQWORD>(Nested->GetReturnDWord());
				}
				else if (CastField<FInt64Property>(ReturnProperty) || CastField<FUInt64Property>(ReturnProperty) || CastField<FDoubleProperty>(ReturnProperty) || CastField<FNameProperty>(ReturnProperty))
				{
					const asQWORD Value = Nested->GetReturnQWord();
					FMemory::Memcpy(&Context.m_regs.valueRegister, &Value, sizeof(asQWORD));
				}
				else if (CastField<FObjectPropertyBase>(ReturnProperty))
				{
					Context.m_regs.objectRegister = Nested->GetReturnObject();
				}
			}
			const FString Exception = Nested->GetExceptionString() ? UTF8_TO_TCHAR(Nested->GetExceptionString()) : TEXT("");
			Nested->Release();
			if (Executed != asEXECUTION_FINISHED)
			{
				FTCHARToUTF8 Message(Exception.IsEmpty() ? TEXT("Nested UFUNCTION call failed") : *Exception);
				Context.SetInternalException(Message.Get());
				return false;
			}
			return Context.m_status != asEXECUTION_EXCEPTION;
		}
		const int32 BufferSize = Function->ParmsSize;
		uint8* Buffer = static_cast<uint8*>(FMemory_Alloca(FMath::Max(BufferSize, 1)));
		FMemory::Memzero(Buffer, FMath::Max(BufferSize, 1));
		int32 ScriptOffset = 0;
		for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
		{
			FProperty* Property = *It;
			if (Property->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				Property->InitializeValue_InContainer(Buffer);
				continue;
			}
			asCopyBoundArgument(Property, Buffer, ArgBase, ArgDwords, ScriptOffset);
		}
		FScriptDelegate Delegate;
		Delegate.BindUFunction(BoundObject, Binding.FunctionName);
		if (Delegate.IsBound())
		{
			Delegate.ProcessDelegate<UObject>(Buffer);
		}
		else
		{
			BoundObject->ProcessEvent(Function, Buffer);
		}
		if (ReturnProperty)
		{
			asWriteBoundReturn(Context, ReturnProperty, ReturnProperty->ContainerPtrToValuePtr<void>(Buffer));
		}
		for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
		{
			It->DestroyValue_InContainer(Buffer);
		}
		return Context.m_status != asEXECUTION_EXCEPTION;
	}

	void asCollectCallPtrTargets(asPWORD Slot, TArray<TPair<UObject*, FName>>& OutTargets)
	{
		auto AddBinding = [&](asPWORD Value)
		{
			if (asIsNativeCallable(Value))
			{
				auto* Native = asNativeCallableFrom(Value);
				if (Native->StorageKind == asECallableStorage::NativeSingle)
				{
					if (UObject* Object = Native->Single.GetUObject()) OutTargets.Add({Object, Native->Single.GetFunctionName()});
				}
				else
				{
					for (auto& Binding : asFNativeMulticastAccess::Snapshot(Native->Multicast))
					{
						if (UObject* Object = Binding.GetUObject()) OutTargets.Add({Object, Binding.GetFunctionName()});
					}
				}
				return;
			}
			if (!asIsCallableBinding(Value))
			{
				return;
			}
			asSCallableBinding* Binding = asCallableBindingFrom(Value);
			UObject* BoundObj = Binding ? static_cast<UObject*>(Binding->Object) : nullptr;
			if (Binding && asIsLiveUObject(BoundObj) && Binding->FunctionName != NAME_None)
			{
				OutTargets.Add(TPair<UObject*, FName>(BoundObj, Binding->FunctionName));
			}
		};
		if (asIsCallableList(Slot))
		{
			asSCallableListenerList* List = asCallableListFrom(Slot);
			if (!List) return;
			for (asUINT Index = 0; Index < List->Listeners.GetLength(); ++Index)
			{
				AddBinding(List->Listeners[Index].Callable);
			}
			return;
		}
		if (asIsNativeCallable(Slot))
		{
			AddBinding(Slot);
			return;
		}
		AddBinding(Slot);
	}

	int HookBoundUFunctionArgDwords(const asSCallableBinding& Binding)
	{
		UFunction* Function = nullptr;
		asFindBoundScriptFunction(static_cast<UObject*>(Binding.Object), Binding.FunctionName, Function);
		if (!Function) return 0;
		int32 Dwords = 0;
		for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
		{
			Dwords += asPropertyScriptDwords(*It);
		}
		return Dwords;
	}

	asPWORD HookCreateNativeCallableValue(asCContext& Context, const asCCallableType* Type, const void* Source)
	{
		if (!Type || Type->GetStorageKind() == asECallableStorage::Compact) return 0;
		auto* Value = asNEW(asSNativeCallableValue);
		if (!Value)
		{
			Context.SetInternalException("Could not allocate native delegate value");
			return 0;
		}
		Value->StorageKind = Type->GetStorageKind();
		Value->DefinitionKey = Type->GetStableKey();
		Value->TypeName = UTF8_TO_TCHAR(Type->GetName());
		const auto* Shape = static_cast<asCScriptFunction*>(Type->GetCallableSignature());
		if (!Shape)
		{
			asDELETE(Value, asSNativeCallableValue);
			Context.SetInternalException("Native delegate has no callable signature");
			return 0;
		}
		Value->ReturnShape = asNativeCallableParameter(Shape->returnType);
		for (asUINT Index = 0; Index < Shape->parameterTypes.GetLength(); ++Index)
		{
			Value->ParameterShapes.Add(asNativeCallableParameter(
				Shape->parameterTypes[Index],
				Index < Shape->inOutFlags.GetLength() ? Shape->inOutFlags[Index] : asTM_NONE));
		}
		void* Signature = Type->GetUserData();
		if (reinterpret_cast<asPWORD>(Signature) > 0xFFFF)
		{
			Value->Signature = Cast<UDelegateFunction>(static_cast<UObject*>(Signature));
		}
		if (Source)
		{
			if (Type->GetStorageKind() == asECallableStorage::NativeSingle) Value->Single = *static_cast<const FScriptDelegate*>(Source);
			else Value->Multicast = *static_cast<const FMulticastScriptDelegate*>(Source);
		}
		Context.m_nativeCallableValues.PushLast(Value);
		return reinterpret_cast<asPWORD>(Value) | asNativeCallableTag;
	}

	bool HookStoreNativeCallableValue(asCContext& Context, const asCCallableType* Type, void* Destination, asPWORD Value)
	{
		if (!Type || !Destination || Type->GetStorageKind() == asECallableStorage::Compact)
		{
			Context.SetInternalException("Invalid native delegate destination");
			return false;
		}
		if (asIsNativeCallable(Value))
		{
			const auto* Source = asNativeCallableFrom(Value);
			if (Source->StorageKind != Type->GetStorageKind())
			{
				Context.SetInternalException("Incompatible native delegate storage");
				return false;
			}
			if (Type->GetStorageKind() == asECallableStorage::NativeSingle) *static_cast<FScriptDelegate*>(Destination) = Source->Single;
			else *static_cast<FMulticastScriptDelegate*>(Destination) = Source->Multicast;
			return true;
		}
		TArray<TPair<UObject*, FName>> Targets;
		asCollectCallPtrTargets(Value, Targets);
		if (Value && Targets.IsEmpty() && !(asIsCallableList(Value) && asCallableListFrom(Value)->Listeners.GetLength() == 0))
		{
			Context.SetInternalException("Dynamic delegate requires a reflected UObject function");
			return false;
		}
		UDelegateFunction* Signature = nullptr;
		if (reinterpret_cast<asPWORD>(Type->GetUserData()) > 0xFFFF)
		{
			Signature = Cast<UDelegateFunction>(static_cast<UObject*>(Type->GetUserData()));
		}
		FScriptDelegate Single;
		FMulticastScriptDelegate Multi;
		for (const auto& Target : Targets)
		{
			UFunction* Function = Target.Key ? Target.Key->FindFunction(Target.Value) : nullptr;
			if (!Signature || !Function || !Function->IsSignatureCompatibleWith(Signature))
			{
				Context.SetInternalException("Dynamic delegate function signature mismatch");
				return false;
			}
			FScriptDelegate Binding;
			Binding.BindUFunction(Target.Key, Target.Value);
			if (Type->GetStorageKind() == asECallableStorage::NativeSingle) Single = Binding;
			else Multi.Add(Binding);
		}
		if (Type->GetStorageKind() == asECallableStorage::NativeSingle) *static_cast<FScriptDelegate*>(Destination) = MoveTemp(Single);
		else *static_cast<FMulticastScriptDelegate*>(Destination) = MoveTemp(Multi);
		return true;
	}

	void HookCommitNativeCallableArguments(asCContext& Context)
	{
		asUINT Nesting = 0;
		Context.IsNested(&Nesting);
		for (asUINT Index = 0; Index < Context.m_nativeCallableValues.GetLength(); ++Index)
		{
			auto* Value = static_cast<asSNativeCallableValue*>(Context.m_nativeCallableValues[Index]);
			if (Value->ArgumentDestination && Value->ArgumentFunction == Context.m_initialFunction && Value->ArgumentNesting == Nesting)
			{
				HookStoreNativeCallableValue(
					Context,
					CastToCallableType(Context.m_initialFunction->parameterTypes[Value->ArgumentIndex].GetTypeInfo()),
					Value->ArgumentDestination,
					Value->ArgumentSlot);
				Value->ArgumentDestination = nullptr;
			}
		}
	}

	void HookReleaseNativeCallableValues(asCContext& Context)
	{
		for (asUINT Index = 0; Index < Context.m_nativeCallableValues.GetLength(); ++Index)
		{
			asDELETE(static_cast<asSNativeCallableValue*>(Context.m_nativeCallableValues[Index]), asSNativeCallableValue);
		}
		Context.m_nativeCallableValues.SetLength(0);
	}

	void* HookAttachNativeCallableArgument(asCContext& Context, asPWORD Encoded, asUINT ArgIndex, void* Destination)
	{
		auto* Native = asNativeCallableFrom(Encoded);
		Native->ArgumentSlot = Encoded;
		Native->ArgumentIndex = ArgIndex;
		Native->ArgumentFunction = Context.m_initialFunction;
		Context.IsNested(&Native->ArgumentNesting);
		if (ArgIndex >= Context.m_initialFunction->inOutFlags.GetLength()
			|| Context.m_initialFunction->inOutFlags[ArgIndex] != asTM_INREF)
		{
			Native->ArgumentDestination = Destination;
		}
		return &Native->ArgumentSlot;
	}

	bool HookIsNativeCallableBound(asPWORD Value)
	{
		const auto& Native = *asNativeCallableFrom(Value);
		return Native.StorageKind == asECallableStorage::NativeSingle
			? Native.Single.IsBound()
			: Native.Multicast.IsBound();
	}

	bool HookCallNativeCallable(asCContext& Context, asPWORD CallableValue, const asCScriptFunction* Expected, asDWORD* StackPointer, int& OutConsumedDwords)
	{
		auto* Native = asNativeCallableFrom(CallableValue);
		bool Match = Expected && Native->ReturnShape == asNativeCallableParameter(Expected->returnType)
			&& Native->ParameterShapes.Num() == int32(Expected->parameterTypes.GetLength());
		for (int32 Index = 0; Match && Index < Native->ParameterShapes.Num(); ++Index)
		{
			Match = Native->ParameterShapes[Index] == asNativeCallableParameter(
				Expected->parameterTypes[Index],
				asUINT(Index) < Expected->inOutFlags.GetLength() ? Expected->inOutFlags[Index] : asTM_NONE);
		}
		if (!Match)
		{
			const FString Message = FString::Printf(
				TEXT("Indirect call signature mismatch: native type=%s expected-params=%d actual-params=%d"),
				*Native->TypeName,
				Expected ? int32(Expected->parameterTypes.GetLength()) : -1,
				Native->ParameterShapes.Num());
			FTCHARToUTF8 Utf8(*Message);
			Context.SetInternalException(Utf8.Get());
			return false;
		}
		int Args = 0;
		for (asUINT Index = 0; Index < Expected->parameterTypes.GetLength(); ++Index)
		{
			Args += Expected->parameterTypes[Index].GetSizeOnStackDWords();
		}
		if (Native->StorageKind == asECallableStorage::NativeSingle)
		{
			if (!Native->Single.IsBound())
			{
				Context.SetInternalException(TXT_UNBOUND_FUNCTION);
				return false;
			}
			asSCallableBinding Binding;
			Binding.Object = Native->Single.GetUObject();
			Binding.FunctionName = Native->Single.GetFunctionName();
			if (!HookCallBoundUFunction(Context, Binding, StackPointer, Args)) return false;
		}
		else
		{
			auto Snapshot = asFNativeMulticastAccess::Snapshot(Native->Multicast);
			for (auto& Listener : Snapshot)
			{
				asSCallableBinding Binding;
				Binding.Object = Listener.GetUObject();
				Binding.FunctionName = Listener.GetFunctionName();
				if (Binding.Object && !HookCallBoundUFunction(Context, Binding, StackPointer, Args)) return false;
			}
		}
		OutConsumedDwords = Args;
		return true;
	}

	bool HookAddNativeCallableListener(asCContext& Context, asPWORD SlotValue, asPWORD Callable, asQWORD& OutHandle)
	{
		auto* Native = asNativeCallableFrom(SlotValue);
		TArray<TPair<UObject*, FName>> Targets;
		asCollectCallPtrTargets(Callable, Targets);
		asQWORD Handle = 0;
		for (const auto& Target : Targets)
		{
			UFunction* Function = Target.Key ? Target.Key->FindFunction(Target.Value) : nullptr;
			if (!Native->Signature.IsValid() || !Function || !Function->IsSignatureCompatibleWith(Native->Signature.Get()))
			{
				Context.SetInternalException("Dynamic delegate function signature mismatch");
				return false;
			}
			FScriptDelegate Binding;
			Binding.BindUFunction(Target.Key, Target.Value);
			if (Native->StorageKind == asECallableStorage::NativeSingle) Native->Single = Binding;
			else Native->Multicast.Add(Binding);
			auto& Handles = asNativeCallableHandles(*Context.GetEngine());
			std::lock_guard<std::mutex> Guard(Handles.Mutex);
			Handle = Handles.Next++;
			Handles.Bindings.Add(Handle, {Target.Key, Target.Value});
		}
		OutHandle = Handle;
		return true;
	}

	void HookRemoveNativeCallableListener(asCContext& Context, asPWORD SlotValue, asQWORD Handle)
	{
		auto& Handles = asNativeCallableHandles(*Context.GetEngine());
		asSNativeCallableHandle Binding;
		bool Found = false;
		{
			std::lock_guard<std::mutex> Guard(Handles.Mutex);
			if (const auto* Entry = Handles.Bindings.Find(Handle))
			{
				Binding = *Entry;
				Found = true;
			}
		}
		if (Found && Binding.Object.IsValid())
		{
			asFNativeMulticastAccess::RemoveOne(asNativeCallableFrom(SlotValue)->Multicast, Binding.Object.Get(), Binding.FunctionName);
		}
	}

	void HookClearNativeCallable(asPWORD SlotValue)
	{
		auto* Native = asNativeCallableFrom(SlotValue);
		Native->Single.Clear();
		Native->Multicast.Clear();
	}

	asPWORD HookCloneNativeCallable(asCContext& Context, asPWORD SourceValue)
	{
		const auto* Source = asNativeCallableFrom(SourceValue);
		auto* Copy = asNEW(asSNativeCallableValue)(*Source);
		if (!Copy)
		{
			Context.SetInternalException("Could not copy native delegate value");
			return 0;
		}
		Copy->ArgumentDestination = nullptr;
		Copy->ArgumentFunction = nullptr;
		Copy->ArgumentSlot = 0;
		Context.m_nativeCallableValues.PushLast(Copy);
		return reinterpret_cast<asPWORD>(Copy) | asNativeCallableTag;
	}

	struct FAngelscriptCoreUnrealHooksRegistrar
	{
		FAngelscriptCoreUnrealHooksRegistrar()
		{
			asSUnrealRuntimeHooks Hooks;
			Hooks.UnregisterRawScriptObjectsForEngine = [](const asIScriptEngine* Engine) { UASClass::UnregisterRawScriptObjectsForEngine(Engine); };
			Hooks.UnregisterRawScriptObject = [](const void* Obj) { UASClass::UnregisterRawScriptObject(Obj); };
			Hooks.GetRawScriptObjectType = [](const void* Obj) { return UASClass::GetRawScriptObjectType(Obj); };
			Hooks.AddRawScriptObjectReference = [](const void* Obj, asITypeInfo* Type) { return UASClass::AddRawScriptObjectReference(Obj, Type); };
			Hooks.BeginReleaseRawScriptObjectReference = [](void* Obj, asITypeInfo* Type, bool& bRunDtor, bool& bFreeNoDtor) { return UASClass::BeginReleaseRawScriptObjectReference(Obj, Type, bRunDtor, bFreeNoDtor); };
			Hooks.FinishReleaseRawScriptObjectReference = [](void* Obj, asITypeInfo* Type) { return UASClass::FinishReleaseRawScriptObjectReference(Obj, Type); };
			Hooks.CanCastScriptObjectToUnrealInterface = [](const asITypeInfo* FromType, const asITypeInfo* ToType, const void* Obj) { return FAngelscriptEngine::CanCastScriptObjectToUnrealInterface(const_cast<asITypeInfo*>(FromType), const_cast<asITypeInfo*>(ToType), const_cast<void*>(Obj)); };
			Hooks.AllowsJITBindingExecution = [](asIScriptEngine* Engine, const asSJITFunctionBinding& Binding) { return FAngelscriptEngine::AllowsJITBindingExecution(Engine, Binding); };
			Hooks.InvokeJITVM = [](FScriptExecution& Execution, asCScriptEngine* Engine, asCScriptFunction* Function, const asSJITFunctionBinding& Binding, asDWORD* Args, asQWORD* OutValue) { FAngelscriptJITExecutionContext::InvokeVM(Execution, Engine, Function, Binding, Args, OutValue); };
			Hooks.CreateNativeCallableValue = &HookCreateNativeCallableValue;
			Hooks.StoreNativeCallableValue = &HookStoreNativeCallableValue;
			Hooks.CommitNativeCallableArguments = &HookCommitNativeCallableArguments;
			Hooks.ReleaseNativeCallableValues = &HookReleaseNativeCallableValues;
			Hooks.AttachNativeCallableArgument = &HookAttachNativeCallableArgument;
			Hooks.IsNativeCallableBound = &HookIsNativeCallableBound;
			Hooks.CallNativeCallable = &HookCallNativeCallable;
			Hooks.CallBoundUFunction = &HookCallBoundUFunction;
			Hooks.BoundUFunctionArgDwords = &HookBoundUFunctionArgDwords;
			Hooks.AddNativeCallableListener = &HookAddNativeCallableListener;
			Hooks.RemoveNativeCallableListener = &HookRemoveNativeCallableListener;
			Hooks.ClearNativeCallable = &HookClearNativeCallable;
			Hooks.CloneNativeCallable = &HookCloneNativeCallable;
			Hooks.InternStaticName = [](const FString& Text) -> int32
			{
				return FAngelscriptEngine::GetOrAddStaticName(Text.IsEmpty() ? NAME_None : FName(*Text));
			};
			Hooks.ProjectBuilderCompileOutput = [](const asCCompilationSession& Session, const asCSourceManager& Sources, asCCompileOutput& OutCompileOutput)
			{
				FAngelscriptPreprocessResult Projected;
				FAngelscriptDescriptorConsumer DescriptorConsumer;
				if (DescriptorConsumer.Project(Session, Sources, Projected, true))
				{
					OutCompileOutput.GetDefinitionOutput().ReplaceModules(MoveTemp(Projected.Modules));
				}
			};
			Hooks.ValidateCompileOutputModuleNames = [](asCScriptEngine& Engine, const asCCompileOutput& Output) -> int
			{
				TSet<FString> ModuleNames;
				for (const TSharedRef<FAngelscriptModuleDesc>& ModuleDesc : Output.GetDefinitionOutput().GetModules())
				{
					if (ModuleDesc->ModuleName.IsEmpty()) continue;
					if (ModuleNames.Contains(ModuleDesc->ModuleName)) return static_cast<int>(asERegistrationResult::NameConflict);
					ModuleNames.Add(ModuleDesc->ModuleName);
					const FTCHARToUTF8 NameUtf8(*ModuleDesc->ModuleName);
					if (Engine.GetModule(NameUtf8.Get())) return static_cast<int>(asERegistrationResult::NameConflict);
				}
				return static_cast<int>(asERegistrationResult::Succeeded);
			};
			Hooks.AttachCompileOutputModules = [](asCScriptEngine& Engine, const asCCompileOutput& Output) -> int
			{
				auto AttachRegisteredType = [](asCModule& Shell, asCTypeInfo* Type)
				{
					if (!Type || Type->module) return;
					if (!Type->GetDefinitions()) Type->AddRefInternal();
					Type->module = &Shell;
					if (asCObjectType* Object = CastToObjectType(Type)) { Shell.AddClassType(Object); return; }
					if (asCEnumType* Enum = CastToEnumType(Type)) { Shell.AddEnumType(Enum); return; }
					if (asCCallableType* Callable = CastToCallableType(Type)) { Shell.AddCallableType(Callable); return; }
					if (asCTypedefType* Typedef = CastToTypedefType(Type)) { Shell.AddTypeDef(Typedef); }
				};
				const TConstArrayView<TSharedRef<FAngelscriptModuleDesc>> Modules = Output.GetDefinitionOutput().GetModules();
				if (Modules.IsEmpty()) return static_cast<int>(asERegistrationResult::Succeeded);
				for (const TSharedRef<FAngelscriptModuleDesc>& ModuleDesc : Modules)
				{
					if (ModuleDesc->ModuleName.IsEmpty()) continue;
					const FTCHARToUTF8 NameUtf8(*ModuleDesc->ModuleName);
					asCModule* Shell = asNEW(asCModule)(NameUtf8.Get(), &Engine);
					if (!Shell) return static_cast<int>(asERegistrationResult::InvalidState);
					Engine.scriptModules.PushLast(Shell);
					Engine.scriptModulesByName.Add(Shell);
					ModuleDesc->ScriptModule = Shell;
					for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : ModuleDesc->Classes)
					{
						if (!ClassDesc->Semantic.StableDeclarationKey.IsZero())
							AttachRegisteredType(*Shell, Engine.FindType(ClassDesc->Semantic.StableDeclarationKey));
					}
					for (const TSharedRef<FAngelscriptEnumDesc>& EnumDesc : ModuleDesc->Enums)
					{
						if (!EnumDesc->Semantic.StableDeclarationKey.IsZero())
							AttachRegisteredType(*Shell, Engine.FindType(EnumDesc->Semantic.StableDeclarationKey));
					}
					for (const TSharedRef<FAngelscriptDelegateDesc>& DelegateDesc : ModuleDesc->Delegates)
					{
						if (!DelegateDesc->Semantic.StableDeclarationKey.IsZero())
							AttachRegisteredType(*Shell, Engine.FindType(DelegateDesc->Semantic.StableDeclarationKey));
					}
					for (const TSharedRef<FAngelscriptFunctionDesc>& FunctionDesc : ModuleDesc->GlobalFunctions)
					{
						asCScriptFunction* Function = Engine.FindFunction(FunctionDesc->Semantic.StableDeclarationKey);
						if (Shell->AttachDeclaredGlobalFunction(Function) < 0) return static_cast<int>(asERegistrationResult::InvalidState);
						FunctionDesc->ScriptFunction = Function;
					}
				}
				return static_cast<int>(asERegistrationResult::Succeeded);
			};
			Hooks.GetUnrealScriptObjectType = [](const void* Obj) -> asITypeInfo*
			{
				if (asITypeInfo* RawScriptType = UASClass::GetRawScriptObjectType(Obj))
					return RawScriptType;
				if (asITypeInfo* ScriptStructType = UASStruct::GetScriptTypeFromValue(Obj))
					return ScriptStructType;
				if (UASClass* asClass = UASClass::GetFirstASClass(const_cast<UObject*>(static_cast<const UObject*>(Obj))))
					return static_cast<asITypeInfo*>(asClass->ScriptTypePtr);
				return nullptr;
			};
			Hooks.GetBlueprintStackFrameIndex = []() -> asUINT
			{
#if DO_BLUEPRINT_GUARD
				if (auto* BPStack = FBlueprintContextTracker::TryGet())
					return static_cast<asUINT>(BPStack->GetCurrentScriptStack().Num());
#endif
				return 0;
			};
			Hooks.ValidateWorldContextCall = []() -> const char*
			{
#if WITH_EDITOR
				extern thread_local bool GIsInAngelscriptThreadSafeFunction;
				if (GIsInAngelscriptThreadSafeFunction)
				{
					return "Calling a function that requires WorldContext from a BlueprintThreadSafe function is not allowed and can crash!";
				}
				extern thread_local bool GIsAngelscriptWorldContextAvailable;
				if (!GIsAngelscriptWorldContextAvailable
					&& FAngelscriptEngine::Get().ConfigSettings
					&& FAngelscriptEngine::Get().ConfigSettings->bErrorWhenUsingInvalidWorldContext)
				{
					return "Calling a function that requires WorldContext, but the current object is not in a world.";
				}
#endif
				return nullptr;
			};
			asRegisterUnrealRuntimeHooks(Hooks);
		}
	};

	static FAngelscriptCoreUnrealHooksRegistrar GAngelscriptCoreUnrealHooksRegistrar;
}

void asProcessCallPtrSlot(asPWORD Slot, UDelegateFunction* Signature, void* ParameterBuffer)
{
	(void)Signature;
	if (!ParameterBuffer) return;
	TArray<TPair<UObject*, FName>> Targets;
	asCollectCallPtrTargets(Slot, Targets);
	FMulticastScriptDelegate Temp;
	for (const TPair<UObject*, FName>& Target : Targets)
	{
		FScriptDelegate One;
		One.BindUFunction(Target.Key, Target.Value);
		if (One.IsBound())
		{
			Temp.Add(One);
		}
	}
	if (Temp.IsBound())
	{
		Temp.ProcessDelegate<UObject>(ParameterBuffer);
	}
}

END_AS_NAMESPACE
