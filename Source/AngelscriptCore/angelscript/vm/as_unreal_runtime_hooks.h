#pragma once

#include "as_config.h"
#include "as_array.h"
#include "Containers/Array.h"
#include "UObject/NameTypes.h"

BEGIN_AS_NAMESPACE

class asCContext;
class asCScriptEngine;
class asCObjectType;
class asCScriptFunction;
class asCCallableType;
class asCCompilationSession;
class asCSourceManager;
class asCCompileOutput;
class asITypeInfo;
struct FScriptExecution;
struct asSJITFunctionBinding;

constexpr asPWORD asCallableListTag = 1;
constexpr asPWORD asCallableBindingTag = 2;
constexpr asPWORD asNativeCallableTag = 4;

struct asSCallableListener
{
	asPWORD Callable = 0;
	asQWORD Handle = 0;
};

struct asSCallableListenerList
{
	asCArray<asSCallableListener> Listeners;
	asQWORD NextHandle = 1;
};

struct asSCallableBinding
{
	asCScriptFunction* Function = nullptr;
	void* Object = nullptr;
	FName FunctionName;
	TArray<asDWORD> Payload;
};

inline bool asIsNativeCallable(asPWORD Value)
{
	return Value > asPWORD(0xFFFF) && (Value & 7) == asNativeCallableTag;
}

inline bool asIsCallableList(asPWORD Value)
{
	return Value > asPWORD(0xFFFF) && (Value & asCallableListTag) != 0;
}

inline bool asIsCallableBinding(asPWORD Value)
{
	return (Value & asCallableBindingTag) != 0 && !asIsCallableList(Value);
}

inline asSCallableListenerList* asCallableListFrom(asPWORD Value)
{
	return reinterpret_cast<asSCallableListenerList*>(Value & ~asCallableListTag);
}

inline asSCallableBinding* asCallableBindingFrom(asPWORD Value)
{
	return reinterpret_cast<asSCallableBinding*>(Value & ~asCallableBindingTag);
}

struct asSUnrealRuntimeHooks
{
	// UASClass raw script object hooks (as_scriptengine.cpp)
	void (*UnregisterRawScriptObjectsForEngine)(const asIScriptEngine* Engine) = nullptr;
	void (*UnregisterRawScriptObject)(const void* Obj) = nullptr;
	asITypeInfo* (*GetRawScriptObjectType)(const void* Obj) = nullptr;
	bool (*AddRawScriptObjectReference)(const void* Obj, asITypeInfo* Type) = nullptr;
	bool (*BeginReleaseRawScriptObjectReference)(void* Obj, asITypeInfo* Type, bool& bOutRunDestructor, bool& bOutFreeWithoutDestructor) = nullptr;
	bool (*FinishReleaseRawScriptObjectReference)(void* Obj, asITypeInfo* Type) = nullptr;

	// Unreal interface cast hook (as_scriptengine.cpp & as_context.cpp)
	bool (*CanCastScriptObjectToUnrealInterface)(const asITypeInfo* FromType, const asITypeInfo* ToType, const void* Obj) = nullptr;

	// StaticJIT execution hooks (as_context.cpp)
	bool (*AllowsJITBindingExecution)(asIScriptEngine* Engine, const asSJITFunctionBinding& Binding) = nullptr;
	void (*InvokeJITVM)(FScriptExecution& Execution, asCScriptEngine* Engine, asCScriptFunction* Function, const asSJITFunctionBinding& Binding, asDWORD* Args, asQWORD* OutValue) = nullptr;

	// Native UE delegate & bound UFunction hooks (as_context.cpp)
	asPWORD (*CreateNativeCallableValue)(asCContext& Context, const asCCallableType* Type, const void* Source) = nullptr;
	bool (*StoreNativeCallableValue)(asCContext& Context, const asCCallableType* Type, void* Destination, asPWORD Value) = nullptr;
	void (*CommitNativeCallableArguments)(asCContext& Context) = nullptr;
	void (*ReleaseNativeCallableValues)(asCContext& Context) = nullptr;
	void* (*AttachNativeCallableArgument)(asCContext& Context, asPWORD Encoded, asUINT ArgIndex, void* Destination) = nullptr;
	bool (*IsNativeCallableBound)(asPWORD Value) = nullptr;
	bool (*CallNativeCallable)(asCContext& Context, asPWORD CallableValue, const asCScriptFunction* Expected, asDWORD* StackPointer, int& OutConsumedDwords) = nullptr;
	bool (*CallBoundUFunction)(asCContext& Context, asSCallableBinding& Binding, asDWORD* ArgBase, int ArgDwords) = nullptr;
	int (*BoundUFunctionArgDwords)(const asSCallableBinding& Binding) = nullptr;
	bool (*AddNativeCallableListener)(asCContext& Context, asPWORD SlotValue, asPWORD Callable, asQWORD& OutHandle) = nullptr;
	void (*RemoveNativeCallableListener)(asCContext& Context, asPWORD SlotValue, asQWORD Handle) = nullptr;
	void (*ClearNativeCallable)(asPWORD SlotValue) = nullptr;
	asPWORD (*CloneNativeCallable)(asCContext& Context, asPWORD SourceValue) = nullptr;

	// Builder descriptor projection & module-shell attachment hooks
	void (*ProjectBuilderCompileOutput)(const asCCompilationSession& Session, const asCSourceManager& Sources, asCCompileOutput& OutCompileOutput) = nullptr;
	int (*ValidateCompileOutputModuleNames)(asCScriptEngine& Engine, const asCCompileOutput& Output) = nullptr;
	int (*AttachCompileOutputModules)(asCScriptEngine& Engine, const asCCompileOutput& Output) = nullptr;

	// Script object type resolution, Blueprint stack frame & WorldContext policy hooks
	asITypeInfo* (*GetUnrealScriptObjectType)(const void* Obj) = nullptr;
	asUINT (*GetBlueprintStackFrameIndex)() = nullptr;
	const char* (*ValidateWorldContextCall)() = nullptr;

	// Compile-time static FName interning hook (as_sema_postfix.cpp)
	int32 (*InternStaticName)(const FString& Text) = nullptr;
};

ANGELSCRIPTCORE_API void asRegisterUnrealRuntimeHooks(const asSUnrealRuntimeHooks& Hooks);
ANGELSCRIPTCORE_API const asSUnrealRuntimeHooks& asGetUnrealRuntimeHooks();

END_AS_NAMESPACE
