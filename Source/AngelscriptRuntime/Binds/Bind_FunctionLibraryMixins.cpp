#include "AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptReflectionMetadata.h"
#include "Core/AngelscriptType.h"
#include "Binds/Bind_Delegates.h"
#include "Binds/BlueprintCallableReflectiveFallback.h"
#include "Components/SceneComponent.h"
#include "Curves/CurveFloat.h"
#include "Curves/CurveLinearColor.h"
#include "Engine/LevelStreaming.h"
#include "FunctionLibraries/GameplayLibrary.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Slate/WidgetTransform.h"
#include "UObject/EnumProperty.h"
#include "UObject/Package.h"
#include "UObject/PropertyOptional.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"

#include "StartAngelscriptHeaders.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"
#include "EndAngelscriptHeaders.h"

#include "FunctionLibraries/AngelscriptFrameTimeMixinLibrary.h"
#include "FunctionLibraries/AngelscriptLevelStreamingLibrary.h"
#include "FunctionLibraries/RuntimeCurveLinearColorMixinLibrary.h"
#include "FunctionLibraries/RuntimeFloatCurveMixinLibrary.h"

namespace
{
	FString CanonicalizeFunctionDeclaration(
		const ANSICHAR* Declaration,
		const bool bFloatIsFloat64)
	{
		FString Source = UTF8_TO_TCHAR(Declaration != nullptr ? Declaration : "");
		// Strip return type so overload collision detection matches AngelScript's
		// (Name, ParamTypes, const) identity regardless of return-type spelling.
		int32 OpenParen = INDEX_NONE;
		if (Source.FindChar(TEXT('('), OpenParen))
		{
			int32 NameEnd = OpenParen;
			while (NameEnd > 0 && FChar::IsWhitespace(Source[NameEnd - 1])) --NameEnd;
			int32 NameStart = NameEnd;
			while (NameStart > 0 && (FChar::IsAlnum(Source[NameStart - 1]) || Source[NameStart - 1] == TEXT('_'))) --NameStart;
			if (NameStart < NameEnd)
			{
				Source = Source.Mid(NameStart);
			}
		}
		FString Canonical;
		Canonical.Reserve(Source.Len());
		int32 ParenDepth = 0;

		for (int32 Index = 0; Index < Source.Len();)
		{
			const TCHAR Character = Source[Index];
			if (FChar::IsWhitespace(Character))
			{
				++Index;
				continue;
			}
			if (Character == TEXT('(')) { ++ParenDepth; Canonical.AppendChar(Character); ++Index; continue; }
			if (Character == TEXT(')')) { --ParenDepth; Canonical.AppendChar(Character); ++Index; continue; }
			if (Character == TEXT('=') && ParenDepth == 1)
			{
				// Skip default-argument expressions inside parameter list so
				// overload collision detection matches regardless of default values.
				int32 DefaultNestedDepth = 0;
				bool bInString = false;
				++Index;
				while (Index < Source.Len())
				{
					const TCHAR C = Source[Index];
					if (bInString)
					{
						if (C == TEXT('\\') && Index + 1 < Source.Len()) { Index += 2; continue; }
						if (C == TEXT('"')) bInString = false;
						++Index;
						continue;
					}
					if (C == TEXT('"')) { bInString = true; ++Index; continue; }
					if (C == TEXT('(') || C == TEXT('<') || C == TEXT('[')) { ++DefaultNestedDepth; ++Index; continue; }
					if (C == TEXT(')') || C == TEXT('>') || C == TEXT(']'))
					{
						if (DefaultNestedDepth == 0 && C == TEXT(')')) break;
						if (DefaultNestedDepth > 0) --DefaultNestedDepth;
						++Index;
						continue;
					}
					if (C == TEXT(',') && DefaultNestedDepth == 0) break;
					++Index;
				}
				continue;
			}
			if (Character == TEXT('&') && ParenDepth > 0)
			{
				// Skip '&' modifiers inside parameter list for collision matching.
				++Index;
				while (Index < Source.Len() && FChar::IsWhitespace(Source[Index])) ++Index;
				const int32 ModStart = Index;
				while (Index < Source.Len() && FChar::IsAlpha(Source[Index])) ++Index;
				const FStringView Mod(&Source[ModStart], Index - ModStart);
				if (!Mod.Equals(TEXTVIEW("in")) && !Mod.Equals(TEXTVIEW("out")) && !Mod.Equals(TEXTVIEW("inout")))
				{
					Index = ModStart;
				}
				continue;
			}

			if (FChar::IsAlpha(Character) || Character == TEXT('_'))
			{
				const int32 IdentifierStart = Index++;
				while (Index < Source.Len()
					&& (FChar::IsAlnum(Source[Index]) || Source[Index] == TEXT('_')))
				{
					++Index;
				}

				const FStringView Identifier(&Source[IdentifierStart], Index - IdentifierStart);
				if (ParenDepth > 0 && Identifier.Equals(TEXTVIEW("const")))
				{
					continue;
				}
				if (Identifier.Equals(TEXTVIEW("float")))
				{
					Canonical += bFloatIsFloat64 ? TEXT("float64") : TEXT("float32");
				}
				else if (Identifier.Equals(TEXTVIEW("double")))
				{
					Canonical += TEXT("float64");
				}
				else if (Identifier.Equals(TEXTVIEW("int32")))
				{
					Canonical += TEXT("int");
				}
				else if (Identifier.Equals(TEXTVIEW("uint32")))
				{
					Canonical += TEXT("uint");
				}
				else
				{
					Canonical.AppendChars(Identifier.GetData(), Identifier.Len());
				}
				continue;
			}

			Canonical.AppendChar(Character);
			++Index;
		}
		return Canonical;
	}

	bool HasExactMethod(asITypeInfo* TypeInfo, const ANSICHAR* Declaration)
	{
		if (TypeInfo == nullptr || Declaration == nullptr)
		{
			return false;
		}

		asIScriptEngine* ScriptEngine = TypeInfo->GetEngine();
		const bool bFloatIsFloat64 = ScriptEngine != nullptr
			? (ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0)
			: true;
		const FString Expected = CanonicalizeFunctionDeclaration(
			Declaration,
			bFloatIsFloat64);
		if (const asCDefinitions* Defs = static_cast<const asCTypeInfo*>(TypeInfo)->GetDefinitions())
		{
			for (const asCScriptFunction* Method : Defs->GetFunctions())
			{
				if (Method != nullptr
					&& Method->objectType == TypeInfo
					&& CanonicalizeFunctionDeclaration(
						Method->GetDeclaration(false, false, false, false),
						bFloatIsFloat64) == Expected)
				{
					return true;
				}
			}
		}
		for (asUINT Index = 0; Index < TypeInfo->GetMethodCount(); ++Index)
		{
			asIScriptFunction* Method = TypeInfo->GetMethodByIndex(Index);
			if (Method != nullptr
				&& CanonicalizeFunctionDeclaration(
					Method->GetDeclaration(false, false, false, false),
					bFloatIsFloat64) == Expected)
			{
				return true;
			}
		}
		return false;
	}

	FString DescribeHostPropertyType(FProperty* Property)
	{
		if (!Property) return FString();
		if (auto* Arr = CastField<FArrayProperty>(Property))
		{
			const FString Inner = DescribeHostPropertyType(Arr->Inner);
			return Inner.IsEmpty() ? FString() : FString::Printf(TEXT("TArray<%s>"), *Inner);
		}
		if (auto* Set = CastField<FSetProperty>(Property))
		{
			const FString Inner = DescribeHostPropertyType(Set->ElementProp);
			return Inner.IsEmpty() ? FString() : FString::Printf(TEXT("TSet<%s>"), *Inner);
		}
		if (auto* Map = CastField<FMapProperty>(Property))
		{
			const FString K = DescribeHostPropertyType(Map->KeyProp);
			const FString V = DescribeHostPropertyType(Map->ValueProp);
			return (K.IsEmpty() || V.IsEmpty()) ? FString() : FString::Printf(TEXT("TMap<%s, %s>"), *K, *V);
		}
		if (auto* Opt = CastField<FOptionalProperty>(Property))
		{
			const FString Inner = DescribeHostPropertyType(Opt->GetValueProperty());
			return Inner.IsEmpty() ? FString() : FString::Printf(TEXT("TOptional<%s>"), *Inner);
		}
		if (auto* EnumProp = CastField<FEnumProperty>(Property))
		{
			return EnumProp->GetEnum() ? EnumProp->GetEnum()->GetName() : FString();
		}
		if (auto* ByteProp = CastField<FByteProperty>(Property))
		{
			return ByteProp->Enum ? ByteProp->Enum->GetName() : TEXT("uint8");
		}
		if (auto* ClassProp = CastField<FClassProperty>(Property))
		{
			if (ClassProp->HasAnyPropertyFlags(CPF_UObjectWrapper) && ClassProp->MetaClass)
			{
				return FString::Printf(TEXT("TSubclassOf<%s>"), *FAngelscriptType::GetBoundClassName(ClassProp->MetaClass));
			}
			return TEXT("UClass");
		}
		if (auto* SoftClassProp = CastField<FSoftClassProperty>(Property))
		{
			return SoftClassProp->MetaClass
				? FString::Printf(TEXT("TSoftClassPtr<%s>"), *FAngelscriptType::GetBoundClassName(SoftClassProp->MetaClass))
				: FString();
		}
		if (auto* SoftObjProp = CastField<FSoftObjectProperty>(Property))
		{
			return SoftObjProp->PropertyClass
				? FString::Printf(TEXT("TSoftObjectPtr<%s>"), *FAngelscriptType::GetBoundClassName(SoftObjProp->PropertyClass))
				: FString();
		}
		if (auto* ObjProp = CastField<FObjectPropertyBase>(Property))
		{
			return ObjProp->PropertyClass ? FAngelscriptType::GetBoundClassName(ObjProp->PropertyClass) : FString();
		}
		if (auto* StructProp = CastField<FStructProperty>(Property))
		{
			return StructProp->Struct ? StructProp->Struct->GetStructCPPName() : FString();
		}
		if (auto* DelegateProp = CastField<FDelegateProperty>(Property))
		{
			if (DelegateProp->SignatureFunction)
			{
				FString Name = DelegateProp->SignatureFunction->GetName();
				Name.RemoveFromEnd(TEXT("__DelegateSignature"));
				return TEXT("F") + Name;
			}
			return FString();
		}
		if (CastField<FInt8Property>(Property)) return TEXT("int8");
		if (CastField<FInt16Property>(Property)) return TEXT("int16");
		if (CastField<FIntProperty>(Property)) return TEXT("int");
		if (CastField<FInt64Property>(Property)) return TEXT("int64");
		if (CastField<FUInt16Property>(Property)) return TEXT("uint16");
		if (CastField<FUInt32Property>(Property)) return TEXT("uint");
		if (CastField<FUInt64Property>(Property)) return TEXT("uint64");
		if (CastField<FFloatProperty>(Property)) return TEXT("float32");
		if (CastField<FDoubleProperty>(Property)) return TEXT("double");
		if (CastField<FBoolProperty>(Property)) return TEXT("bool");
		if (CastField<FStrProperty>(Property)) return TEXT("FString");
		if (CastField<FNameProperty>(Property)) return TEXT("FName");
		if (CastField<FTextProperty>(Property)) return TEXT("FText");
		return FString();
	}

	bool IsValueByRefInScript(FProperty* Property)
	{
		return CastField<FStructProperty>(Property) != nullptr
			|| CastField<FStrProperty>(Property) != nullptr
			|| CastField<FTextProperty>(Property) != nullptr
			|| CastField<FArrayProperty>(Property) != nullptr
			|| CastField<FSetProperty>(Property) != nullptr
			|| CastField<FMapProperty>(Property) != nullptr
			|| CastField<FOptionalProperty>(Property) != nullptr
			|| CastField<FDelegateProperty>(Property) != nullptr;
	}

	void CallHostReflectedFunctionLibrary(asIScriptGeneric* Generic)
	{
		UFunction* Function = static_cast<UFunction*>(Generic ? Generic->GetAuxiliary() : nullptr);
		UClass* OwnerClass = Function ? Function->GetOuterUClass() : nullptr;
		const bool bStatic = Function && Function->HasAnyFunctionFlags(FUNC_Static);
		const bool bMixin = bStatic && (Generic != nullptr && Generic->GetObject() != nullptr);
		UObject* Target = (bStatic && OwnerClass) ? OwnerClass->GetDefaultObject() : static_cast<UObject*>(Generic ? Generic->GetObject() : nullptr);
		if (!InvokeReflectionFallbackFromGenericCall(Generic, Target, Function, bMixin))
		{
			FAngelscriptEngine::Throw("Reflected FunctionLibrary UFunction invocation failed.");
		}
	}
	template<typename Delegate>
	void ConstructGameplayDelegate(Delegate* Address) { new (Address) Delegate(); }

	template<typename Delegate>
	void CopyGameplayDelegate(Delegate* Address, const Delegate& Other) { new (Address) Delegate(Other); }

	template<typename Delegate>
	void DestroyGameplayDelegate(Delegate* Address) { Address->~Delegate(); }

	template<typename Delegate>
	void BindGameplayDelegateCallback(Delegate* Self, UObject* Target, const FName& FunctionName)
	{
		const TCHAR* Name = std::is_same_v<Delegate, FAsyncSaveGameToSlotDynamicDelegate>
			? TEXT("AsyncSaveGameToSlotDynamicDelegate__DelegateSignature")
			: TEXT("AsyncLoadGameFromSlotDynamicDelegate__DelegateSignature");
		auto* Signature = FindObject<UDelegateFunction>(UGameplayLibrary::StaticClass()->GetOutermost(), Name);
		FAngelscriptDelegateOperations::BindUFunction_Signature(Self, Target, FunctionName, Signature);
	}

	template<typename Delegate>
	void BindGameplayDelegate(FAngelscriptBinds& Binds, const TCHAR* TypeName)
	{
		auto Type = Binds.ExistingClassForTarget(FString(TypeName));
		Type.Constructor("void f()", &ConstructGameplayDelegate<Delegate>);
		Type.Constructor(FString::Printf(TEXT("void f(const %s& Other)"), TypeName), &CopyGameplayDelegate<Delegate>);
		Type.Destructor("void f()", &DestroyGameplayDelegate<Delegate>);
		Type.Method("void BindUFunction(UObject Object, const FName& FunctionName)", &BindGameplayDelegateCallback<Delegate>);
	}
}

AS_FORCE_LINK const FAngelscriptBind Bind_GameplaySaveLoadDelegateTypes(
	TEXT("GameplayLibrary.HostDelegateTypes"),
	EAngelscriptBindPhase::TypeDeclarations,
	[](FAngelscriptBinds& Binds)
{
	if (!Binds.IsSharedDefinitions()) return;
	Binds.ValueClassForTarget<FAsyncSaveGameToSlotDynamicDelegate>("FAsyncSaveGameToSlotDynamicDelegate", {});
	Binds.ValueClassForTarget<FAsyncLoadGameFromSlotDynamicDelegate>("FAsyncLoadGameFromSlotDynamicDelegate", {});
});

AS_FORCE_LINK const FAngelscriptBind Bind_GameplaySaveLoadDelegateOperations(
	TEXT("GameplayLibrary.HostDelegateOperations"),
	EAngelscriptBindPhase::TypeInfrastructure,
	[](FAngelscriptBinds& Binds)
{
	if (!Binds.IsSharedDefinitions()) return;
	BindGameplayDelegate<FAsyncSaveGameToSlotDynamicDelegate>(Binds, TEXT("FAsyncSaveGameToSlotDynamicDelegate"));
	BindGameplayDelegate<FAsyncLoadGameFromSlotDynamicDelegate>(Binds, TEXT("FAsyncLoadGameFromSlotDynamicDelegate"));
});

AS_FORCE_LINK const FAngelscriptBind Bind_RuntimeFunctionLibraries_Host(
	TEXT("FunctionLibraries.HostReflection"),
	EAngelscriptBindPhase::Finalization,
	[](FAngelscriptBinds& Binds)
{
	if (!Binds.IsSharedDefinitions()) return;

#if WITH_METADATA
	static const FName NAME_ModuleRelativePath(TEXT("ModuleRelativePath"));
	static const FName NAME_NotInAngelscript(TEXT("NotInAngelscript"));
	static const FName NAME_ScriptCallable(TEXT("ScriptCallable"));
	static const FName NAME_ScriptMixin(TEXT("ScriptMixin"));
	static const FName NAME_AngelscriptStaticNamespace(TEXT("AngelscriptStaticNamespace"));
	static const FName NAME_WorldContext(TEXT("WorldContext"));
	static const FName NAME_DeterminesOutputType(TEXT("DeterminesOutputType"));
	static const FName NAME_CustomThunk(TEXT("CustomThunk"));
#endif

	auto IsValidFunctionIdentifier = [](const FString& Name) -> bool
	{
		if (Name.IsEmpty()) return false;
		const TCHAR First = Name[0];
		if (!((First >= TEXT('A') && First <= TEXT('Z'))
			|| (First >= TEXT('a') && First <= TEXT('z'))
			|| First == TEXT('_')))
		{
			return false;
		}
		for (int32 Idx = 1; Idx < Name.Len(); ++Idx)
		{
			const TCHAR Ch = Name[Idx];
			if (!((Ch >= TEXT('A') && Ch <= TEXT('Z'))
				|| (Ch >= TEXT('a') && Ch <= TEXT('z'))
				|| (Ch >= TEXT('0') && Ch <= TEXT('9'))
				|| Ch == TEXT('_')))
			{
				return false;
			}
		}
		return true;
	};

	static const TMap<FString, FString> PluginStaticNamespaces = {
		{ TEXT("AngelscriptMathLibrary"), TEXT("FMath") },
		{ TEXT("AngelscriptFRotatorLibrary"), TEXT("FRotator") },
		{ TEXT("AngelscriptFRotator3fLibrary"), TEXT("FRotator3f") },
		{ TEXT("AngelscriptFQuatLibrary"), TEXT("FQuat") },
		{ TEXT("AngelscriptFQuat4fLibrary"), TEXT("FQuat4f") },
		{ TEXT("AngelscriptFTransformLibrary"), TEXT("FTransform") },
		{ TEXT("AngelscriptFTransform3fLibrary"), TEXT("FTransform3f") },
	};

	static const TMap<FString, FString> PluginMixinTargets = {
		{ TEXT("AngelscriptFVectorMixinLibrary"), TEXT("FVector") },
		{ TEXT("AngelscriptFVector3fMixinLibrary"), TEXT("FVector3f") },
		{ TEXT("AngelscriptFRotatorMixinLibrary"), TEXT("FRotator") },
		{ TEXT("AngelscriptFRotator3fMixinLibrary"), TEXT("FRotator3f") },
		{ TEXT("AngelscriptFQuatMixinLibrary"), TEXT("FQuat") },
		{ TEXT("AngelscriptFQuat4fMixinLibrary"), TEXT("FQuat4f") },
		{ TEXT("AngelscriptFTransformMixinLibrary"), TEXT("FTransform") },
		{ TEXT("AngelscriptFTransform3fMixinLibrary"), TEXT("FTransform3f") },
		{ TEXT("RuntimeFloatCurveMixinLibrary"), TEXT("FRuntimeFloatCurve UCurveFloat") },
		{ TEXT("RuntimeCurveLinearColorMixinLibrary"), TEXT("FRuntimeCurveLinearColor") },
		{ TEXT("AngelscriptFrameTimeMixinLibrary"), TEXT("FQualifiedFrameTime") },
		{ TEXT("AngelscriptHitResultLibrary"), TEXT("FHitResult") },
		{ TEXT("AngelscriptLevelStreamingLibrary"), TEXT("ULevelStreaming") },
		{ TEXT("AngelscriptActorLibrary"), TEXT("AActor") },
		{ TEXT("AngelscriptComponentLibrary"), TEXT("USceneComponent") },
		{ TEXT("AngelscriptWorldLibrary"), TEXT("UWorld") },
		{ TEXT("WidgetBlueprintStatics"), TEXT("UWidget") },
		{ TEXT("PlayerControllerInputScriptMixinLibrary"), TEXT("APlayerController") },
		{ TEXT("PlayerInputScriptMixinLibrary"), TEXT("UPlayerInput") },
	};

	TArray<UClass*> TargetClasses;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* Class = *It;
		if (!Class || !Class->HasAnyClassFlags(CLASS_Native)) continue;
		if (Class->HasAnyClassFlags(CLASS_Deprecated | CLASS_NewerVersionExists)) continue;
#if !WITH_EDITOR
		if (Class->GetOutermost()->HasAnyPackageFlags(PKG_EditorOnly | PKG_UncookedOnly)) continue;
#endif
		if (Class == USceneComponent::StaticClass())
		{
			TargetClasses.Add(Class);
			continue;
		}
		if (Class->GetOutermost()->GetName() == TEXT("/Script/AngelscriptRuntime"))
		{
			// Explicitly bound by dedicated Host providers with full default-arg/const parity.
			if (Class->GetName() == TEXT("AssetManagerMixinLibrary")
				|| Class->GetName() == TEXT("InputComponentScriptMixinLibrary"))
			{
				continue;
			}
#if WITH_METADATA
			FString RelPath = Class->GetMetaData(NAME_ModuleRelativePath);
			RelPath.ReplaceInline(TEXT("\\"), TEXT("/"));
			if (RelPath.StartsWith(TEXT("FunctionLibraries/")))
			{
				TargetClasses.Add(Class);
				continue;
			}
#endif
			if (Class->IsChildOf(UBlueprintFunctionLibrary::StaticClass())
				|| PluginStaticNamespaces.Contains(Class->GetName())
				|| PluginMixinTargets.Contains(Class->GetName())
				|| Class->GetName().EndsWith(TEXT("Library"))
				|| Class->GetName().EndsWith(TEXT("Statics")))
			{
				TargetClasses.Add(Class);
			}
			continue;
		}
		if (Class->IsChildOf(UBlueprintFunctionLibrary::StaticClass())
			&& Class != UBlueprintFunctionLibrary::StaticClass())
		{
			TargetClasses.Add(Class);
			continue;
		}
		if (!Class->HasAnyClassFlags(CLASS_Interface))
		{
			const FString BoundName = FAngelscriptType::GetBoundClassName(Class);
			if (const asCDefinitions* ActiveDefs = Binds.GetActiveSharedDefinitions())
			{
				if (ActiveDefs->FindType(TCHAR_TO_UTF8(*BoundName)) != nullptr)
				{
					TargetClasses.Add(Class);
				}
			}
		}
	}

	TSet<FString> BoundGlobalKeys;
	TSet<FString> BoundMethodKeys;
	if (asITypeInfo* UObjType = Binds.ExistingClassForTarget("UObject").GetTypeInfo())
	{
		if (const asCDefinitions* HostDefs = static_cast<asCTypeInfo*>(UObjType)->GetDefinitions())
		{
			for (const asCScriptFunction* ExistingFn : HostDefs->GetFunctions())
			{
				if (!ExistingFn) continue;
				const FString Canon = CanonicalizeFunctionDeclaration(ExistingFn->GetDeclaration(false, false, false, false), true);
				if (ExistingFn->objectType == nullptr)
				{
					const FString Ns = ExistingFn->GetNamespace() ? UTF8_TO_TCHAR(ExistingFn->GetNamespace()) : FString();
					BoundGlobalKeys.Add(Ns + TEXT("::") + Canon);
				}
				else
				{
					const FString OwnerName = ExistingFn->objectType->GetName() ? UTF8_TO_TCHAR(ExistingFn->objectType->GetName()) : FString();
					BoundMethodKeys.Add(OwnerName + TEXT("::") + Canon);
				}
			}
		}
	}

	static const TSet<FName> SystemTimerFunctionsOwnedByBindSystemTimers = {
		TEXT("K2_SetTimer"), TEXT("K2_IsTimerPausedHandle"), TEXT("K2_PauseTimerHandle"),
		TEXT("K2_UnPauseTimerHandle"), TEXT("K2_ClearAndInvalidateTimerHandle"),
		TEXT("K2_IsValidTimerHandle"), TEXT("K2_IsTimerActiveHandle"), TEXT("K2_TimerExistsHandle"),
		TEXT("K2_GetTimerElapsedTimeHandle"), TEXT("K2_GetTimerRemainingTimeHandle"),
	};

	for (UClass* Class : TargetClasses)
	{
		const bool bIsKismetSystemLibrary = (Class->GetName() == TEXT("KismetSystemLibrary"));
		const bool bIsPluginRuntimeClass = (Class->GetOutermost()->GetName() == TEXT("/Script/AngelscriptRuntime"));
		FString ClassMixinMeta;
#if WITH_METADATA
		ClassMixinMeta = Class->GetMetaData(NAME_ScriptMixin);
#endif
		if (ClassMixinMeta.IsEmpty())
		{
			if (const FString* FallbackMixin = PluginMixinTargets.Find(Class->GetName()))
			{
				ClassMixinMeta = *FallbackMixin;
			}
		}
		TArray<FString> MixinTargets;
		if (!ClassMixinMeta.IsEmpty())
		{
			ClassMixinMeta.ParseIntoArrayWS(MixinTargets);
		}
		FString ClassStaticNamespaceMeta;
#if WITH_METADATA
		ClassStaticNamespaceMeta = Class->GetMetaData(NAME_AngelscriptStaticNamespace).TrimStartAndEnd();
#endif
		if (ClassStaticNamespaceMeta.IsEmpty())
		{
			if (const FString* FallbackNs = PluginStaticNamespaces.Find(Class->GetName()))
			{
				ClassStaticNamespaceMeta = *FallbackNs;
			}
		}
		const FString StaticNamespace = !ClassStaticNamespaceMeta.IsEmpty()
			? ClassStaticNamespaceMeta
			: FAngelscriptType::GetBoundClassName(Class);

		for (TFieldIterator<UFunction> FnIt(Class, EFieldIteratorFlags::ExcludeSuper); FnIt; ++FnIt)
		{
			UFunction* Function = *FnIt;
			if (!Function || Function->GetOuter() != Class) continue;
			if (Function->HasAnyFunctionFlags(FUNC_Delegate)) continue;
			if (bIsKismetSystemLibrary && SystemTimerFunctionsOwnedByBindSystemTimers.Contains(Function->GetFName())) continue;
#if !WITH_EDITOR
			if (Function->HasAnyFunctionFlags(FUNC_EditorOnly)) continue;
#endif
#if WITH_METADATA
			if (Function->HasMetaData(NAME_NotInAngelscript) || Function->HasMetaData(NAME_CustomThunk)) continue;
#endif
			const bool bCallable = Function->HasAnyFunctionFlags(FUNC_BlueprintCallable | FUNC_BlueprintPure)
#if WITH_METADATA
				|| Function->HasMetaData(NAME_ScriptCallable)
#else
				|| (bIsPluginRuntimeClass && Function->HasAnyFunctionFlags(FUNC_Native))
#endif
				;
			if (!bCallable) continue;

			FString BoundFunctionName = Function->GetName();
			BoundFunctionName.RemoveFromStart(TEXT("K2_"));
			BoundFunctionName.RemoveFromStart(TEXT("BP_"));
			BoundFunctionName.RemoveFromStart(TEXT("AS_"));
			if (!IsValidFunctionIdentifier(BoundFunctionName))
			{
				continue;
			}

			const bool bStaticInUnreal = Function->HasAnyFunctionFlags(FUNC_Static);
			FProperty* ReturnProp = nullptr;
			TArray<FProperty*> Params;
			for (TFieldIterator<FProperty> PropIt(Function); PropIt && PropIt->HasAnyPropertyFlags(CPF_Parm); ++PropIt)
			{
				if (PropIt->HasAnyPropertyFlags(CPF_ReturnParm)) ReturnProp = *PropIt;
				else Params.Add(*PropIt);
			}

			bool bBindAsMethod = !bStaticInUnreal;
			FString TargetTypeName = bBindAsMethod ? FAngelscriptType::GetBoundClassName(Class) : StaticNamespace;
			int32 ParamStartIndex = 0;
			bool bMethodConst = (!bStaticInUnreal && Function->HasAnyFunctionFlags(FUNC_Const));

			if (bStaticInUnreal && !MixinTargets.IsEmpty() && Params.Num() > 0)
			{
				const FString FirstType = DescribeHostPropertyType(Params[0]);
				if (!FirstType.IsEmpty() && MixinTargets.Contains(FirstType))
				{
					bBindAsMethod = true;
					TargetTypeName = FirstType;
					ParamStartIndex = 1;
					bMethodConst = Params[0]->HasAnyPropertyFlags(CPF_ConstParm);
				}
			}

			FString ReturnDecl = ReturnProp ? DescribeHostPropertyType(ReturnProp) : TEXT("void");
			if (ReturnDecl.IsEmpty()) continue;

			FString WorldContextName;
			FString DeterminesOutputName;
#if WITH_METADATA
			WorldContextName = Function->GetMetaData(NAME_WorldContext);
			DeterminesOutputName = Function->GetMetaData(NAME_DeterminesOutputType);
#endif
			int32 WorldContextArgIndex = -1;
			int32 DeterminesOutputArgIndex = -1;

			TArray<FString> ParamDecls;
			TArray<FString> ParamDefaults;
			TArray<FString> ParamDeclsNoNames;
			bool bAllValid = true;
			for (int32 i = ParamStartIndex; i < Params.Num(); ++i)
			{
				FProperty* P = Params[i];
				const bool bIsHiddenWorldContext = !bBindAsMethod
					&& WorldContextArgIndex < 0
					&& CastField<FObjectPropertyBase>(P) != nullptr
					&& ((!WorldContextName.IsEmpty() && P->GetName() == WorldContextName)
						|| (WorldContextName.IsEmpty() && P->GetName().Equals(TEXT("WorldContextObject"))));
				if (bIsHiddenWorldContext)
				{
					WorldContextArgIndex = i - ParamStartIndex;
					continue;
				}

				FString TypeDecl = DescribeHostPropertyType(P);
				if (TypeDecl.IsEmpty()) { bAllValid = false; break; }

				const int32 PublicIndex = ParamDecls.Num();
				if (!DeterminesOutputName.IsEmpty() && P->GetName() == DeterminesOutputName)
				{
					DeterminesOutputArgIndex = PublicIndex;
				}

				const bool bIsOut = P->HasAnyPropertyFlags(CPF_OutParm) && !P->HasAnyPropertyFlags(CPF_ConstParm);
				const bool bIsRef = P->HasAnyPropertyFlags(CPF_ReferenceParm);
				const bool bIsConst = P->HasAnyPropertyFlags(CPF_ConstParm);

				FString TypeWithMod;
				if (bIsOut && bIsRef)
				{
					TypeWithMod = FString::Printf(TEXT("%s&"), *TypeDecl);
				}
				else if (bIsOut)
				{
					TypeWithMod = FString::Printf(TEXT("%s&"), *TypeDecl);
				}
				else if (bIsConst && IsValueByRefInScript(P))
				{
					TypeWithMod = FString::Printf(TEXT("const %s&"), *TypeDecl);
				}
				else
				{
					TypeWithMod = TypeDecl;
				}
				ParamDeclsNoNames.Add(TypeWithMod);
				ParamDecls.Add(FString::Printf(TEXT("%s %s"), *TypeWithMod, *P->GetName()));

				FString DefaultSuffix;
#if WITH_METADATA
				if (!bIsOut)
				{
					const FName DefaultKey(*FString::Printf(TEXT("CPP_Default_%s"), *P->GetName()));
					if (const FString* RawDefault = Function->FindMetaData(DefaultKey))
					{
						FString Val = RawDefault->TrimStartAndEnd();
						if (CastField<FBoolProperty>(P))
						{
							if (Val.Equals(TEXT("true"), ESearchCase::IgnoreCase) || Val == TEXT("1")) DefaultSuffix = TEXT(" = true");
							else if (Val.Equals(TEXT("false"), ESearchCase::IgnoreCase) || Val == TEXT("0")) DefaultSuffix = TEXT(" = false");
						}
						else if (const FEnumProperty* EnumProp = CastField<FEnumProperty>(P))
						{
							if (UEnum* Enum = EnumProp->GetEnum(); Enum && !Val.IsEmpty())
							{
								DefaultSuffix = Val.Contains(TEXT("::"))
									? FString::Printf(TEXT(" = %s"), *Val)
									: FString::Printf(TEXT(" = %s::%s"), *Enum->GetName(), *Val);
							}
						}
						else if (const FByteProperty* ByteEnumProp = CastField<FByteProperty>(P); ByteEnumProp && ByteEnumProp->GetIntPropertyEnum())
						{
							if (!Val.IsEmpty())
							{
								DefaultSuffix = Val.Contains(TEXT("::"))
									? FString::Printf(TEXT(" = %s"), *Val)
									: FString::Printf(TEXT(" = %s::%s"), *ByteEnumProp->GetIntPropertyEnum()->GetName(), *Val);
							}
						}
						else if (CastField<FIntProperty>(P) || CastField<FUInt32Property>(P) || CastField<FInt64Property>(P) || CastField<FByteProperty>(P) || CastField<FFloatProperty>(P) || CastField<FDoubleProperty>(P))
						{
							if (!Val.IsEmpty() && (FChar::IsDigit(Val[0]) || Val[0] == TEXT('-') || Val[0] == TEXT('.')))
							{
								DefaultSuffix = FString::Printf(TEXT(" = %s"), *Val);
							}
						}
						else if (CastField<FStrProperty>(P))
						{
							FString Escaped = Val.Replace(TEXT("\\"), TEXT("\\\\")).Replace(TEXT("\""), TEXT("\\\""));
							DefaultSuffix = FString::Printf(TEXT(" = \"%s\""), *Escaped);
						}
						else if (CastField<FNameProperty>(P) && (Val.IsEmpty() || Val == TEXT("None")))
						{
							DefaultSuffix = TEXT(" = NAME_None");
						}
						else if (CastField<FObjectProperty>(P) && (Val.IsEmpty() || Val == TEXT("None") || Val == TEXT("nullptr") || Val == TEXT("NULL") || Val == TEXT("0")))
						{
							DefaultSuffix = TEXT(" = nullptr");
						}
					}
				}
#endif
				ParamDefaults.Add(MoveTemp(DefaultSuffix));
			}
			if (!bAllValid) continue;

			// Only emit contiguous trailing default arguments (AngelScript/C++ require no non-default param after a default param).
			TArray<FString> ParamDeclsWithDefaults = ParamDecls;
			bool bAnyDefault = false;
			for (int32 i = ParamDecls.Num() - 1; i >= 0; --i)
			{
				if (ParamDefaults[i].IsEmpty())
				{
					break;
				}
				ParamDeclsWithDefaults[i] += ParamDefaults[i];
				bAnyDefault = true;
			}

			FString Decl = FString::Printf(TEXT("%s %s(%s)%s"),
				*ReturnDecl,
				*BoundFunctionName,
				*FString::Join(ParamDecls, TEXT(", ")),
				bMethodConst ? TEXT(" const") : TEXT(""));
			FString DeclNoNames = FString::Printf(TEXT("%s %s(%s)%s"),
				*ReturnDecl,
				*BoundFunctionName,
				*FString::Join(ParamDeclsNoNames, TEXT(", ")),
				bMethodConst ? TEXT(" const") : TEXT(""));

			if (bAnyDefault)
			{
				FString DeclWithDefaults = FString::Printf(TEXT("%s %s(%s)%s"),
					*ReturnDecl,
					*BoundFunctionName,
					*FString::Join(ParamDeclsWithDefaults, TEXT(", ")),
					bMethodConst ? TEXT(" const") : TEXT(""));
				if (Binds.CanResolveHostFunctionSignature(TCHAR_TO_UTF8(*DeclWithDefaults)))
				{
					Decl = MoveTemp(DeclWithDefaults);
				}
				else if (!Binds.CanResolveHostFunctionSignature(TCHAR_TO_UTF8(*Decl)))
				{
					continue;
				}
			}
			else if (!Binds.CanResolveHostFunctionSignature(TCHAR_TO_UTF8(*Decl)))
			{
				continue;
			}

			const FString CanonDecl = CanonicalizeFunctionDeclaration(TCHAR_TO_UTF8(*DeclNoNames), true);
			const FString DedupKey = TargetTypeName + TEXT("::") + CanonDecl;

			FAngelscriptBoundFunction Bound;
			if (bBindAsMethod)
			{
				if (BoundMethodKeys.Contains(DedupKey)) continue;
				auto TargetClassBind = Binds.ExistingClassForTarget(TCHAR_TO_UTF8(*TargetTypeName));
				asITypeInfo* TargetTypeInfo = TargetClassBind.GetTypeInfo();
				if (!TargetTypeInfo
					|| Binds.HasHostMethodSignature(TCHAR_TO_UTF8(*TargetTypeName), TCHAR_TO_UTF8(*Decl))
					|| HasExactMethod(TargetTypeInfo, TCHAR_TO_UTF8(*DeclNoNames)))
				{
					continue;
				}
				Bound = Binds.BindMethodDirectForTarget(
					TCHAR_TO_UTF8(*TargetTypeName),
					TCHAR_TO_UTF8(*Decl),
					asFUNCTION(CallHostReflectedFunctionLibrary),
					asCALL_GENERIC,
					ASAutoCaller::FunctionCaller::Make(),
					Function);
				BoundMethodKeys.Add(DedupKey);
			}
			else
			{
				if (BoundGlobalKeys.Contains(DedupKey)) continue;
				FAngelscriptBinds::FNamespace Ns(Binds, TCHAR_TO_UTF8(*TargetTypeName));
				if (Binds.HasHostGlobalFunctionSignature(TCHAR_TO_UTF8(*Decl))) continue;
				Bound = Binds.BindGlobalGenericFunctionForTarget(
					TCHAR_TO_UTF8(*Decl),
					&CallHostReflectedFunctionLibrary,
					Function);
				BoundGlobalKeys.Add(DedupKey);
			}

			if (WorldContextArgIndex >= 0)
			{
				Bound.WorldContext(true);
			}
			if (DeterminesOutputArgIndex >= 0)
			{
				Bound.DeterminesOutputType(DeterminesOutputArgIndex);
			}
			if (ReturnProp != nullptr && Function->HasAnyFunctionFlags(FUNC_BlueprintPure))
			{
				Bound.NoDiscard(true);
			}
		}
	}
});

AS_FORCE_LINK const FAngelscriptBind Bind_FunctionLibraryMixins(
	TEXT("FunctionLibraryMixins.PostReflection"),
	EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
{
	auto HasMethodAlready = [&](const char* ClassName, asITypeInfo* TypeInfo, const char* Decl) -> bool
	{
		return Binds.IsSharedDefinitions()
			? Binds.HasHostMethodSignature(ClassName, Decl)
			: HasExactMethod(TypeInfo, Decl);
	};

	auto LevelStreaming_ = Binds.ExistingClassForTarget("ULevelStreaming");
#if WITH_EDITOR
	asITypeInfo* LevelStreamingType = LevelStreaming_.GetTypeInfo();
	if (!HasMethodAlready("ULevelStreaming", LevelStreamingType, "bool GetShouldBeVisibleInEditor() const"))
	{
		LevelStreaming_.Method("bool GetShouldBeVisibleInEditor() const", [](const ULevelStreaming* LevelStreaming) -> bool
		{
			return UAngelscriptLevelStreamingLibrary::GetShouldBeVisibleInEditor(LevelStreaming);
		});
	}
#endif

	auto RuntimeCurveLinearColor_ = Binds.ExistingClassForTarget("FRuntimeCurveLinearColor");
	asITypeInfo* RuntimeCurveLinearColorType = RuntimeCurveLinearColor_.GetTypeInfo();
	if (!HasMethodAlready("FRuntimeCurveLinearColor", RuntimeCurveLinearColorType, "void AddDefaultKey(float32 InTime, FLinearColor InColor)"))
	{
		RuntimeCurveLinearColor_.Method(
			"void AddDefaultKey(float32 InTime, FLinearColor InColor)",
			[](FRuntimeCurveLinearColor* Target, float InTime, const FLinearColor& InColor)
			{
				Target->ColorCurves[0].AddKey(InTime, InColor.R);
				Target->ColorCurves[1].AddKey(InTime, InColor.G);
				Target->ColorCurves[2].AddKey(InTime, InColor.B);
				Target->ColorCurves[3].AddKey(InTime, InColor.A);
			});
	}

	auto RuntimeFloatCurve_ = Binds.ExistingClassForTarget("FRuntimeFloatCurve");
	asITypeInfo* RuntimeFloatCurveType = RuntimeFloatCurve_.GetTypeInfo();
	if (!HasMethodAlready("FRuntimeFloatCurve", RuntimeFloatCurveType, "void AddDefaultKey(float32 InTime, float32 InValue)"))
	{
		RuntimeFloatCurve_.Method(
			"void AddDefaultKey(float32 InTime, float32 InValue)",
			[](FRuntimeFloatCurve* Target, float InTime, float InValue)
			{
				URuntimeFloatCurveMixinLibrary::AddDefaultKey(*Target, InTime, InValue);
			});
	}
	if (!HasMethodAlready("FRuntimeFloatCurve", RuntimeFloatCurveType, "int GetNumKeys() const"))
	{
		RuntimeFloatCurve_.Method(
			"int GetNumKeys() const",
			[](const FRuntimeFloatCurve* Target) -> int32
			{
				return URuntimeFloatCurveMixinLibrary::GetNumKeys(*Target);
			});
	}
	if (!HasMethodAlready("FRuntimeFloatCurve", RuntimeFloatCurveType, "void GetTimeRange(float32& MinTime, float32& MaxTime) const"))
	{
		RuntimeFloatCurve_.Method(
			"void GetTimeRange(float32& MinTime, float32& MaxTime) const",
			[](const FRuntimeFloatCurve* Target, float& MinTime, float& MaxTime)
			{
				URuntimeFloatCurveMixinLibrary::GetTimeRange(*Target, MinTime, MaxTime);
			});
	}
	if (!HasMethodAlready("FRuntimeFloatCurve", RuntimeFloatCurveType, "void GetTimeRange(float64& MinTime, float64& MaxTime) const"))
	{
		RuntimeFloatCurve_.Method(
			"void GetTimeRange(float64& MinTime, float64& MaxTime) const",
			[](const FRuntimeFloatCurve* Target, double& MinTime, double& MaxTime)
			{
				float MinTimeFlt = 0.0f;
				float MaxTimeFlt = 0.0f;
				Target->GetRichCurveConst()->GetTimeRange(MinTimeFlt, MaxTimeFlt);
				MinTime = MinTimeFlt;
				MaxTime = MaxTimeFlt;
			});
	}
	if (!HasMethodAlready("FRuntimeFloatCurve", RuntimeFloatCurveType, "void GetValueRange(float64& MinValue, float64& MaxValue) const"))
	{
		RuntimeFloatCurve_.Method(
			"void GetValueRange(float64& MinValue, float64& MaxValue) const",
			[](const FRuntimeFloatCurve* Target, double& MinValue, double& MaxValue)
			{
				float MinValueFlt = 0.0f;
				float MaxValueFlt = 0.0f;
				Target->GetRichCurveConst()->GetValueRange(MinValueFlt, MaxValueFlt);
				MinValue = MinValueFlt;
				MaxValue = MaxValueFlt;
			});
	}

	auto QualifiedFrameTime_ = Binds.ExistingClassForTarget("FQualifiedFrameTime");
	if (QualifiedFrameTime_.GetTypeInfo() != nullptr
		&& !HasMethodAlready("FQualifiedFrameTime", QualifiedFrameTime_.GetTypeInfo(), "double AsSeconds() const"))
	{
		QualifiedFrameTime_.Method(
			"double AsSeconds() const",
			[](const FQualifiedFrameTime* Target) -> double
			{
				return Target ? UAngelscriptFrameTimeMixinLibrary::AsSeconds(*Target) : 0.0;
			});
	}
	auto CurveFloat_ = Binds.ExistingClassForTarget("UCurveFloat");
	asITypeInfo* CurveFloatType = CurveFloat_.GetTypeInfo();
	if (!HasMethodAlready("UCurveFloat", CurveFloatType, "FCurveKeyHandle AddAutoCurveKey(float32 InTime, float32 InValue)"))
	{
		CurveFloat_.Method(
			"FCurveKeyHandle AddAutoCurveKey(float32 InTime, float32 InValue)",
			[](UCurveFloat* Curve, float InTime, float InValue) -> FCurveKeyHandle
			{
				return URuntimeFloatCurveMixinLibrary::AddAutoCurveKey(Curve, InTime, InValue);
			});
	}
	if (!HasMethodAlready("UCurveFloat", CurveFloatType, "void SetKeyInterpMode(FCurveKeyHandle KeyHandle, ERichCurveInterpMode NewInterpMode, bool bAutoSetTangents)"))
	{
		CurveFloat_.Method(
			"void SetKeyInterpMode(FCurveKeyHandle KeyHandle, ERichCurveInterpMode NewInterpMode, bool bAutoSetTangents)",
			[](UCurveFloat* Curve, FCurveKeyHandle KeyHandle, ERichCurveInterpMode NewInterpMode, bool bAutoSetTangents)
			{
				URuntimeFloatCurveMixinLibrary::SetKeyInterpMode(Curve, KeyHandle, NewInterpMode, bAutoSetTangents);
			});
	}
	if (!HasMethodAlready("UCurveFloat", CurveFloatType, "float32 GetFloatValue(float32 InTime) const"))
	{
		CurveFloat_.Method(
			"float32 GetFloatValue(float32 InTime) const",
			[](const UCurveFloat* Curve, float InTime) -> float
			{
				return Curve ? Curve->GetFloatValue(InTime) : 0.0f;
			});
	}

	if (Binds.IsSharedDefinitions())
	{
		auto WidgetTransform_ = Binds.ExistingClassForTarget("FWidgetTransform");
		if (WidgetTransform_.GetTypeInfo() != nullptr)
		{
			WidgetTransform_.Property("FVector2D Translation", offsetof(FWidgetTransform, Translation));
			WidgetTransform_.Property("FVector2D Scale", offsetof(FWidgetTransform, Scale));
			WidgetTransform_.Property("FVector2D Shear", offsetof(FWidgetTransform, Shear));
			WidgetTransform_.Property("float32 Angle", offsetof(FWidgetTransform, Angle));
		}
	}

	{
		FAngelscriptBinds::FNamespace RuntimeCurveLinearColorHelperNs(Binds, "URuntimeCurveLinearColorMixinLibrary");
		if (!Binds.HasHostGlobalFunctionSignature("void AddDefaultKey(FRuntimeCurveLinearColor& Target, float32 InTime, FLinearColor InColor)"))
		{
			Binds.BindGlobalFunctionForTarget(
				"void AddDefaultKey(FRuntimeCurveLinearColor& Target, float32 InTime, FLinearColor InColor)",
				[](FRuntimeCurveLinearColor& Target, float InTime, const FLinearColor& InColor)
				{
					URuntimeCurveLinearColorMixinLibrary::AddDefaultKey(Target, InTime, InColor);
				});
		}
	}

	{
		FAngelscriptBinds::FNamespace RuntimeFloatCurveHelperNs(Binds, "URuntimeFloatCurveMixinLibrary");
		if (!Binds.HasHostGlobalFunctionSignature("void GetTimeRange(const FRuntimeFloatCurve& Target, float32& MinTime, float32& MaxTime)"))
		{
			Binds.BindGlobalFunctionForTarget(
				"void GetTimeRange(const FRuntimeFloatCurve& Target, float32& MinTime, float32& MaxTime)",
				[](const FRuntimeFloatCurve& Target, float& MinTime, float& MaxTime)
				{
					URuntimeFloatCurveMixinLibrary::GetTimeRange(Target, MinTime, MaxTime);
				});
		}
	}
});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FunctionLibraryMixins() { return 1; } }
