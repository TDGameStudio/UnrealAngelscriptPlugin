#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "AngelscriptType.h"
#include "AngelscriptDocs.h"

#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"
#include "ClassGenerator/ASClass.h"

#include "BlueprintCallableReflectiveFallback.h"
#include "Helper_FunctionSignature.h"
#include "Bind_BlueprintTypePrep.h"

extern void RegisterBlueprintEventByScriptName(UClass* Class, const FString& ScriptName, UFunction* Function);

namespace
{
	bool IsScriptMethodReadOnly(const FString& Declaration)
	{
		return Declaration.Contains(TEXT(") const"));
	}

	bool DoesFunctionMatchSignatureShape(asIScriptFunction* ExistingFunction, const FAngelscriptFunctionSignature& Signature)
	{
		if (ExistingFunction == nullptr)
		{
			return false;
		}

		const FTCHARToUTF8 ScriptNameUtf8(*Signature.ScriptName);
		const char* ExistingName = ExistingFunction->GetName();
		if (FCStringAnsi::Strcmp(ExistingName != nullptr ? ExistingName : "", ScriptNameUtf8.Get()) != 0)
		{
			return false;
		}

		if (!Signature.bStaticInScript && ExistingFunction->IsReadOnly() != IsScriptMethodReadOnly(Signature.Declaration))
		{
			return false;
		}

		if (ExistingFunction->GetParamCount() != static_cast<asUINT>(Signature.ArgumentTypes.Num()))
		{
			return false;
		}

		for (int32 ArgumentIndex = 0, ArgumentCount = Signature.ArgumentTypes.Num(); ArgumentIndex < ArgumentCount; ++ArgumentIndex)
		{
			FAngelscriptTypeUsage ExistingArgument = FAngelscriptTypeUsage::FromParam(ExistingFunction, ArgumentIndex);
			if (!ExistingArgument.IsValid() || !ExistingArgument.EqualsUnqualified(Signature.ArgumentTypes[ArgumentIndex]))
			{
				return false;
			}
		}

		return true;
	}

	bool DoesGlobalFunctionMatchNamespace(asIScriptFunction* ExistingFunction, const FString& Namespace)
	{
		if (ExistingFunction == nullptr)
		{
			return false;
		}

		const char* ExistingNamespace = ExistingFunction->GetNamespace();
		if (Namespace.IsEmpty())
		{
			return ExistingNamespace == nullptr || ExistingNamespace[0] == '\0';
		}

		const FTCHARToUTF8 NamespaceUtf8(*Namespace);
		return FCStringAnsi::Strcmp(ExistingNamespace != nullptr ? ExistingNamespace : "", NamespaceUtf8.Get()) == 0;
	}

	bool IsEquivalentScriptSignatureAlreadyBound(
		FAngelscriptBinds& Binds,
		TSharedRef<FAngelscriptType> InType,
		FAngelscriptFunctionSignature& Signature)
	{
		if (!Signature.bAllTypesValid || Signature.ScriptName.IsEmpty() || Signature.ScriptName == TEXT("-"))
		{
			return false;
		}

		asIScriptEngine* ScriptEngine = &Binds.GetTargetScriptEngine();
		auto ApplyExistingMetadata = [&Binds, &Signature](asIScriptFunction* ExistingFunction) -> bool
		{
			if (!DoesFunctionMatchSignatureShape(ExistingFunction, Signature))
			{
				return false;
			}

			FAngelscriptBoundFunction ExistingBinding(
				&Binds.GetTargetEngine(),
				ExistingFunction->GetId());
			Signature.ModifyScriptFunction(ExistingBinding);
			return true;
		};

		if (Signature.bStaticInScript)
		{
			auto HasMatchingGlobalFunction = [&](const FString& Namespace) -> bool
			{
				for (asUINT FunctionIndex = 0, FunctionCount = ScriptEngine->GetGlobalFunctionCount(); FunctionIndex < FunctionCount; ++FunctionIndex)
				{
					asIScriptFunction* ExistingFunction = ScriptEngine->GetGlobalFunctionByIndex(FunctionIndex);
					if (DoesGlobalFunctionMatchNamespace(ExistingFunction, Namespace)
						&& ApplyExistingMetadata(ExistingFunction))
					{
						return true;
					}
				}

				return false;
			};

			return HasMatchingGlobalFunction(Signature.ClassName)
				|| (Signature.bGlobalScope && HasMatchingGlobalFunction(FString()));
		}

		const FString& ScriptTypeName = Signature.bStaticInUnreal ? Signature.ClassName : InType->GetAngelscriptTypeName();
		const FTCHARToUTF8 ScriptTypeNameUtf8(*ScriptTypeName);
		asITypeInfo* TypeInfo = ScriptEngine->GetTypeInfoByName(ScriptTypeNameUtf8.Get());
		if (TypeInfo == nullptr)
		{
			return false;
		}

		for (asUINT MethodIndex = 0, MethodCount = TypeInfo->GetMethodCount(); MethodIndex < MethodCount; ++MethodIndex)
		{
			asIScriptFunction* ExistingMethod = TypeInfo->GetMethodByIndex(MethodIndex);
			if (ApplyExistingMetadata(ExistingMethod))
			{
				return true;
			}
		}

		return false;
	}

	asECallConvTypes ResolveDirectMethodCallConv(const FAngelscriptFunctionBinding& FunctionBinding)
	{
		if (FunctionBinding.bUsesGenericCall || FunctionBinding.CallConv == EAngelscriptFunctionCallConv::Generic)
		{
			return asCALL_GENERIC;
		}
		switch (FunctionBinding.CallConv)
		{
			case EAngelscriptFunctionCallConv::CdeclObjFirst:
				return asCALL_CDECL_OBJFIRST;
			case EAngelscriptFunctionCallConv::Cdecl:
				return asCALL_CDECL;
			case EAngelscriptFunctionCallConv::ThisCall:
			case EAngelscriptFunctionCallConv::Default:
			default:
				return asCALL_THISCALL;
		}
	}

	bool CanUseDirectNativePointer(
		const FAngelscriptFunctionBinding* FunctionBinding,
		const UFunction* Function,
		const FAngelscriptFunctionSignature& Signature)
	{
		if (FunctionBinding == nullptr || !FunctionBinding->FunctionPointer.IsBound())
		{
			return false;
		}
		// For direct C wrappers injected by module binding tables, verify native arg-slot parity
		// and receiver ABI compatibility before bypassing reflection fallback
		if (FunctionBinding->CallConv == EAngelscriptFunctionCallConv::Cdecl
			|| FunctionBinding->CallConv == EAngelscriptFunctionCallConv::CdeclObjFirst)
		{
			const int32 ExpectedNativeArgCount = Signature.ArgumentTypes.Num() + (Signature.bStaticInScript ? 0 : 1);
			if (FunctionBinding->FunctionCaller.ParameterCount >= 0
				&& FunctionBinding->FunctionCaller.ParameterCount != ExpectedNativeArgCount)
			{
				return false;
			}
			// Static UFUNCTIONs exposed as methods (ScriptMixin/ScriptMethod) are bound via asCALL_CDECL_OBJFIRST,
			// which passes the receiver address in arg0. Only allow direct C wrappers when the C++ first parameter
			// is a UObject* pointer or by-reference parameter (never a by-value struct like FColor/FName/FIntPoint).
			if (Signature.bStaticInUnreal && !Signature.bStaticInScript && Function != nullptr)
			{
				const FProperty* FirstParam = nullptr;
				for (TFieldIterator<FProperty> It(Function); It; ++It)
				{
					const FProperty* Prop = *It;
					if (Prop->HasAnyPropertyFlags(CPF_Parm) && !Prop->HasAnyPropertyFlags(CPF_ReturnParm))
					{
						FirstParam = Prop;
						break;
					}
				}
				const bool bIsPointerOrRefReceiver = FirstParam != nullptr
					&& (CastField<FObjectPropertyBase>(FirstParam) != nullptr
						|| FirstParam->HasAnyPropertyFlags(CPF_ReferenceParm | CPF_OutParm));
				if (!bIsPointerOrRefReceiver)
				{
					return false;
				}
			}
		}
		return true;
	}
}

// Bind a native function to angelscript, provided all
// argument and return types are known as FAngelscriptTypes.
void BindBlueprintCallable(
	FAngelscriptBinds& Binds,
	TSharedRef<FAngelscriptType> InType,
	UFunction* Function,
	FAngelscriptMethodBind& DBBind
#if !AS_USE_BIND_DB
	, const TCHAR* OverrideName
#endif
)
{
#if !AS_USE_BIND_DB
	// Don't bind functions that aren't native
	if (!Function->HasAnyFunctionFlags(FUNC_Native))
		return;
	if (FAngelscriptBinds::ShouldSkipBlueprintCallableFunction(Function))
		return;
#endif

	UClass* OwningClass = CastChecked<UClass>(Function->GetOuter());
	FAngelscriptFunctionBinding* FunctionBinding = nullptr;
	FString FunctionName;

	if (OwningClass != nullptr)
	{
		FunctionName = Function->GetFName().ToString();
		auto* Map = Binds.GetTargetBindState().ClassFunctionBindings.Find(OwningClass);

		if (Map)
		{
			FunctionBinding = Map->Find(FunctionName);
		}
	}

	// When no direct binding entry is registered (e.g. Reflection mode or unconfigured module),
	// flow straight into reflection fallback with zero dummy placeholders
	if (FunctionBinding == nullptr && !ShouldBindBlueprintCallableReflectionFallback(Function))
	{
		return;
	}

#if AS_USE_BIND_DB
	FAngelscriptFunctionSignature Signature;
	Signature.InitFromDB(Binds.GetTargetTypeDatabase(), InType, Function, DBBind, /* bInitTypes= */ false);

#elif !AS_USE_BIND_DB
	FAngelscriptFunctionSignature Signature(Binds.GetTargetTypeDatabase(), InType, Function, OverrideName);

	// Don't bind things that have types that are unknown to us
	if (!Signature.bAllTypesValid)
		return;
#endif

	const bool bHasDirectNativePointer = CanUseDirectNativePointer(FunctionBinding, Function, Signature);
	if (!bHasDirectNativePointer)
	{
		FAngelscriptFunctionBinding LocalReflectiveBinding;
		FAngelscriptFunctionBinding& TargetBinding = (FunctionBinding != nullptr) ? *FunctionBinding : LocalReflectiveBinding;
		FAngelscriptBoundFunction PrimaryBinding;
		if (!BindBlueprintCallableReflectionFallback(
			Binds,
			InType,
			Function,
			Signature,
			TargetBinding,
			PrimaryBinding))
		{
			return;
		}

#if AS_USE_BIND_DB
		PrimaryBinding.NativeUFunction(Function, FPackageName::ObjectPathToObjectName(DBBind.UnrealPath), false);
#else
		PrimaryBinding.NativeUFunction(Function, Function->GetName(), false);
#endif

#if !AS_USE_BIND_DB
		Signature.WriteToDB(DBBind);
#endif
		return;
	}

	auto* DirectNativePointer = &FunctionBinding->FunctionPointer;
	FunctionBinding->bReflectiveFallbackBound = false;
	if (IsEquivalentScriptSignatureAlreadyBound(Binds, InType, Signature))
	{
		return;
	}

	// FGenericFuncPtr is a copy of asSFuncPtr, so do a direct memcpy
	asSFuncPtr ASFuncPtr;
	static_assert(sizeof(asSFuncPtr) == sizeof(FGenericFuncPtr), "FGenericFuncPtr must be the same struct as asSFuncPtr");
	FMemory::Memcpy(&ASFuncPtr, DirectNativePointer, sizeof(asSFuncPtr));

	// Actually bind into angelscript engine
	const bool bIsGeneric = FunctionBinding->bUsesGenericCall || FunctionBinding->CallConv == EAngelscriptFunctionCallConv::Generic;
	const asECallConvTypes GlobalBindingCallConv = bIsGeneric ? asCALL_GENERIC : asCALL_CDECL;
	const asECallConvTypes BindingCallConv = ResolveDirectMethodCallConv(*FunctionBinding);
	const ASAutoCaller::FunctionCaller BindingCaller = bIsGeneric ? ASAutoCaller::FunctionCaller::Make() : FunctionBinding->FunctionCaller;
	void* BindingUserData = bIsGeneric ? FunctionBinding->UserData : nullptr;
	FAngelscriptBoundFunction PrimaryBinding;

	if (Signature.bStaticInScript)
	{
		// Some functions have a meta tag to put them in global scope
		if (Signature.bGlobalScope)
		{
			FAngelscriptBoundFunction GlobalBinding = Binds.BindGlobalFunctionDirectForTarget(
				Signature.Declaration,
				ASFuncPtr,
				GlobalBindingCallConv,
				BindingCaller,
				BindingUserData);
			Signature.ModifyScriptFunction(GlobalBinding);
		}

		// Static functions should be bound as a global function in a namespace
		FAngelscriptBinds::FNamespace Namespace(Binds, Signature.ClassName);
		PrimaryBinding = Binds.BindGlobalFunctionDirectForTarget(
			Signature.Declaration,
			ASFuncPtr,
			GlobalBindingCallConv,
			BindingCaller,
			BindingUserData);
		Signature.ModifyScriptFunction(PrimaryBinding);
	}
	else if (Signature.bStaticInUnreal)
	{
		// This is a static function converted through mixin to a script member function
		PrimaryBinding = Binds.BindMethodDirectForTarget(
			Signature.ClassName,
			Signature.Declaration,
			ASFuncPtr,
			bIsGeneric ? asCALL_GENERIC : asCALL_CDECL_OBJFIRST,
			BindingCaller,
			BindingUserData);
		Signature.ModifyScriptFunction(PrimaryBinding);
	}
	else
	{
		PrimaryBinding = Binds.BindMethodDirectForTarget(
			InType->GetAngelscriptTypeName(),
			Signature.Declaration,
			ASFuncPtr,
			BindingCallConv,
			BindingCaller,
			BindingUserData);
		Signature.ModifyScriptFunction(PrimaryBinding);
	}

#if AS_USE_BIND_DB
	PrimaryBinding.NativeUFunction(Function, FPackageName::ObjectPathToObjectName(DBBind.UnrealPath), Signature.bTrivial);
#else
	PrimaryBinding.NativeUFunction(Function, Function->GetName(), Signature.bTrivial);
#endif

#if !AS_USE_BIND_DB
	Signature.WriteToDB(DBBind);
#endif
}

#if !AS_USE_BIND_DB && WITH_EDITOR
// Prepare-only entry point used by BlueprintType ReflectionBindings.
// Performs all read-only checks and builds Signature + CachedBinding into Prep.
// On success, sets Prep.Kind = Callable. On any rejection, leaves
// Prep.Kind = Skip so Phase 2B can short-circuit. Read-only with respect to
// the AS Engine and the binding registries (UE reflection reads only).
//
// The NameArray prewarm in Bind_BlueprintType.cpp Phase 2A guards against
// FindFunctionByName lazy mutation reaching this path concurrently.
void BindBlueprintCallable_Prepare(
	FAngelscriptBinds& Binds,
	TSharedRef<FAngelscriptType> InType,
	UFunction* Function,
	FUFunctionBindPrep& Prep)
{
	Prep.Function = Function;
	Prep.Kind = FUFunctionBindPrep::EKind::Skip;
	Prep.CachedBinding = nullptr;

	if (Function == nullptr)
	{
		return;
	}

	if (!Function->HasAnyFunctionFlags(FUNC_Native))
	{
		return;
	}
	if (FAngelscriptBinds::ShouldSkipBlueprintCallableFunction(Function))
	{
		return;
	}

	UClass* OwningClass = CastChecked<UClass>(Function->GetOuter());
	FAngelscriptFunctionBinding* FunctionBinding = nullptr;
	if (OwningClass != nullptr)
	{
		FString Name = Function->GetFName().ToString();
		auto* Map = Binds.GetTargetBindState().ClassFunctionBindings.Find(OwningClass);
		if (Map)
		{
			FunctionBinding = Map->Find(Name);
		}
	}
	if (FunctionBinding == nullptr && !ShouldBindBlueprintCallableReflectionFallback(Function))
	{
		return;
	}

	Prep.Signature = FAngelscriptFunctionSignature(
		Binds.GetTargetTypeDatabase(),
		InType,
		Function,
		/*OverrideName=*/nullptr);
	if (!Prep.Signature.bAllTypesValid)
	{
		return;
	}

	Prep.CachedBinding = FunctionBinding;
	Prep.Kind = FUFunctionBindPrep::EKind::Callable;
}

// Commit-only entry point used by the BlueprintType ReflectionBindings
// prepare/commit split. The caller is responsible for filling Prep with:
//   - Function           (UFunction*, non-null, FUNC_Native, not skipped)
//   - Signature          (already InitFromFunction'd, bAllTypesValid == true)
//   - CachedBinding      (target BindState ClassFunctionBindings lookup result, nullable for reflection fallback)
//   - Kind == Callable
// This function only performs the AS Engine register half (must run on GameThread).
void BindBlueprintCallable_FromPrep(
	FAngelscriptBinds& Binds,
	TSharedRef<FAngelscriptType> InType,
	FUFunctionBindPrep& Prep,
	FAngelscriptMethodBind& DBBind)
{
	UFunction* Function = Prep.Function;
	FAngelscriptFunctionBinding* FunctionBinding = Prep.CachedBinding;
	FAngelscriptFunctionSignature& Signature = Prep.Signature;

	if (Function == nullptr)
	{
		return;
	}

	const bool bHasDirectNativePointer = CanUseDirectNativePointer(FunctionBinding, Function, Signature);
	if (!bHasDirectNativePointer)
	{
		FAngelscriptFunctionBinding LocalReflectiveBinding;
		FAngelscriptFunctionBinding& TargetBinding = (FunctionBinding != nullptr) ? *FunctionBinding : LocalReflectiveBinding;
		FAngelscriptBoundFunction PrimaryBinding;
		if (!BindBlueprintCallableReflectionFallback(
			Binds,
			InType,
			Function,
			Signature,
			TargetBinding,
			PrimaryBinding))
		{
			return;
		}

		PrimaryBinding.NativeUFunction(Function, Function->GetName(), false);

		Signature.WriteToDB(DBBind);
		return;
	}

	auto* DirectNativePointer = &FunctionBinding->FunctionPointer;
	FunctionBinding->bReflectiveFallbackBound = false;
	if (IsEquivalentScriptSignatureAlreadyBound(Binds, InType, Signature))
	{
		return;
	}

	asSFuncPtr ASFuncPtr;
	static_assert(sizeof(asSFuncPtr) == sizeof(FGenericFuncPtr), "FGenericFuncPtr must be the same struct as asSFuncPtr");
	FMemory::Memcpy(&ASFuncPtr, DirectNativePointer, sizeof(asSFuncPtr));

	const bool bIsGeneric = FunctionBinding->bUsesGenericCall || FunctionBinding->CallConv == EAngelscriptFunctionCallConv::Generic;
	const asECallConvTypes GlobalBindingCallConv = bIsGeneric ? asCALL_GENERIC : asCALL_CDECL;
	const asECallConvTypes BindingCallConv = ResolveDirectMethodCallConv(*FunctionBinding);
	const ASAutoCaller::FunctionCaller BindingCaller = bIsGeneric ? ASAutoCaller::FunctionCaller::Make() : FunctionBinding->FunctionCaller;
	void* BindingUserData = bIsGeneric ? FunctionBinding->UserData : nullptr;
	FAngelscriptBoundFunction PrimaryBinding;

	if (Signature.bStaticInScript)
	{
		if (Signature.bGlobalScope)
		{
			FAngelscriptBoundFunction GlobalBinding = Binds.BindGlobalFunctionDirectForTarget(
				Signature.Declaration,
				ASFuncPtr,
				GlobalBindingCallConv,
				BindingCaller,
				BindingUserData);
			Signature.ModifyScriptFunction(GlobalBinding);
		}

		FAngelscriptBinds::FNamespace Namespace(Binds, Signature.ClassName);
		PrimaryBinding = Binds.BindGlobalFunctionDirectForTarget(
			Signature.Declaration,
			ASFuncPtr,
			GlobalBindingCallConv,
			BindingCaller,
			BindingUserData);
		Signature.ModifyScriptFunction(PrimaryBinding);
	}
	else if (Signature.bStaticInUnreal)
	{
		PrimaryBinding = Binds.BindMethodDirectForTarget(
			Signature.ClassName,
			Signature.Declaration,
			ASFuncPtr,
			bIsGeneric ? asCALL_GENERIC : asCALL_CDECL_OBJFIRST,
			BindingCaller,
			BindingUserData);
		Signature.ModifyScriptFunction(PrimaryBinding);
	}
	else
	{
		PrimaryBinding = Binds.BindMethodDirectForTarget(
			InType->GetAngelscriptTypeName(),
			Signature.Declaration,
			ASFuncPtr,
			BindingCallConv,
			BindingCaller,
			BindingUserData);
		Signature.ModifyScriptFunction(PrimaryBinding);
	}

	PrimaryBinding.NativeUFunction(Function, Function->GetName(), Signature.bTrivial);

	Signature.WriteToDB(DBBind);
}

#endif // !AS_USE_BIND_DB && WITH_EDITOR
