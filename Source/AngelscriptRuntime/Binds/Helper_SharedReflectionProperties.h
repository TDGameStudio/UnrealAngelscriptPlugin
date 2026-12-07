#pragma once

#include <string>
#include <unordered_set>

#include "CoreMinimal.h"
#include "UObject/Class.h"
#include "UObject/EnumProperty.h"
#include "UObject/FieldPathProperty.h"
#include "UObject/TextProperty.h"
#include "UObject/UnrealType.h"

#include "AngelscriptBinds.h"
#include "Binds/Helper_PropertyBind.h"

#include "StartAngelscriptHeaders.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

namespace UE::Angelscript::SharedReflection
{
	inline bool IsValidSharedPropertyIdentifier(const FString& Name)
	{
		if (Name.IsEmpty())
		{
			return false;
		}
		const TCHAR First = Name[0];
		if (!((First >= TEXT('A') && First <= TEXT('Z'))
			|| (First >= TEXT('a') && First <= TEXT('z'))
			|| First == TEXT('_')))
		{
			return false;
		}
		for (int32 Index = 1; Index < Name.Len(); ++Index)
		{
			const TCHAR Ch = Name[Index];
			if (!((Ch >= TEXT('A') && Ch <= TEXT('Z'))
				|| (Ch >= TEXT('a') && Ch <= TEXT('z'))
				|| (Ch >= TEXT('0') && Ch <= TEXT('9'))
				|| Ch == TEXT('_')))
			{
				return false;
			}
		}

		static const TSet<FString> ReservedKeywords = {
			TEXT("in"), TEXT("out"), TEXT("inout"), TEXT("ref"), TEXT("const"), TEXT("cast"),
			TEXT("class"), TEXT("struct"), TEXT("enum"), TEXT("namespace"), TEXT("default"),
			TEXT("null"), TEXT("nullptr"), TEXT("true"), TEXT("false"), TEXT("return"),
			TEXT("if"), TEXT("else"), TEXT("for"), TEXT("while"), TEXT("do"), TEXT("switch"),
			TEXT("case"), TEXT("break"), TEXT("continue"), TEXT("void"), TEXT("bool"),
			TEXT("int"), TEXT("int8"), TEXT("int16"), TEXT("int32"), TEXT("int64"),
			TEXT("uint"), TEXT("uint8"), TEXT("uint16"), TEXT("uint32"), TEXT("uint64"),
			TEXT("float"), TEXT("float32"), TEXT("float64"), TEXT("double"), TEXT("auto"),
			TEXT("this"), TEXT("super"), TEXT("mixin"), TEXT("interface"), TEXT("import"),
			TEXT("from"), TEXT("override"), TEXT("final"), TEXT("private"), TEXT("protected"),
			TEXT("public"), TEXT("shared"), TEXT("external"), TEXT("funcdef"), TEXT("typedef"),
			TEXT("is"), TEXT("not"), TEXT("and"), TEXT("or"), TEXT("xor"),
			TEXT("try"), TEXT("catch"), TEXT("throw")
		};
		return !ReservedKeywords.Contains(Name);
	}

	inline void CollectExistingMemberNames(
		const asCObjectType* ObjType,
		std::unordered_set<std::string>& OutNames)
	{
		if (!ObjType)
		{
			return;
		}

		for (const asCObjectType* Cur = ObjType; Cur != nullptr; Cur = Cur->derivedFrom)
		{
			for (asUINT Index = 0; Index < Cur->localProperties.GetLength(); ++Index)
			{
				const asCObjectProperty* ExistingProp = Cur->localProperties[Index];
				if (ExistingProp && ExistingProp->name.GetLength() > 0)
				{
					OutNames.emplace(ExistingProp->name.AddressOf(), ExistingProp->name.GetLength());
				}
			}

			for (asUINT Index = 0; Index < Cur->metadataMethods.GetLength(); ++Index)
			{
				const asCScriptFunction* Method = Cur->metadataMethods[Index];
				if (Method && Method->name.GetLength() > 0)
				{
					OutNames.emplace(Method->name.AddressOf(), Method->name.GetLength());
				}
			}
		}
	}

	inline bool HasSharedPropertyOrAccessorCollision(
		const std::unordered_set<std::string>& ExistingNames,
		const FString& PropName)
	{
		const FTCHARToUTF8 PropNameUtf8(*PropName);
		const std::string NameStr(PropNameUtf8.Get(), PropNameUtf8.Length());
		if (ExistingNames.find(NameStr) != ExistingNames.end())
		{
			return true;
		}
		if (ExistingNames.find("Get" + NameStr) != ExistingNames.end()
			|| ExistingNames.find("get_" + NameStr) != ExistingNames.end()
			|| ExistingNames.find("Set" + NameStr) != ExistingNames.end()
			|| ExistingNames.find("set_" + NameStr) != ExistingNames.end())
		{
			return true;
		}
		return false;
	}

	inline bool HasSharedPropertyOrAccessorCollision(const asCObjectType* ObjType, const FString& PropName)
	{
		if (!ObjType)
		{
			return true;
		}

		std::unordered_set<std::string> ExistingNames;
		CollectExistingMemberNames(ObjType, ExistingNames);
		return HasSharedPropertyOrAccessorCollision(ExistingNames, PropName);
	}

	inline bool ResolveSafeSharedPropertyType(
		const FProperty* Prop,
		const asCDefinitions& Defs,
		FString& OutTypeDecl,
		uint8& OutStorageByteSize,
		int32 Depth = 0,
		bool bInsideContainer = false)
	{
		OutTypeDecl.Reset();
		OutStorageByteSize = 0;

		if (!Prop || Depth > 3)
		{
			return false;
		}

		// Explicitly exclude unsupported property families.
		if (CastField<FDelegateProperty>(Prop)
			|| CastField<FMulticastDelegateProperty>(Prop)
			|| CastField<FInterfaceProperty>(Prop)
			|| CastField<FFieldPathProperty>(Prop)
			|| CastField<FLazyObjectProperty>(Prop))
		{
			return false;
		}

		// Native bool only (skip bitfields).
		if (const FBoolProperty* BoolProp = CastField<FBoolProperty>(Prop))
		{
			if (!BoolProp->IsNativeBool())
			{
				return false;
			}
			OutTypeDecl = TEXT("bool");
			return true;
		}

		// Enum properties (both FEnumProperty and enum-backed FByteProperty).
		if (const FEnumProperty* EnumProp = CastField<FEnumProperty>(Prop))
		{
			const UEnum* Enum = EnumProp->GetEnum();
			if (!Enum)
			{
				return false;
			}
			const int32 ElemSize = Prop->GetElementSize();
			if (ElemSize <= 0 || ElemSize > 8)
			{
				return false;
			}
			if (bInsideContainer && ElemSize != static_cast<int32>(sizeof(int32)))
			{
				return false;
			}
			const FString EnumName = Enum->GetName();
			const FTCHARToUTF8 EnumNameUtf8(*EnumName);
			const asCTypeInfo* TypeInfo = Defs.FindType(EnumNameUtf8.Get());
			if (!TypeInfo || (TypeInfo->flags & asOBJ_ENUM) == 0)
			{
				return false;
			}
			OutTypeDecl = EnumName;
			OutStorageByteSize = static_cast<uint8>(ElemSize);
			return true;
		}

		if (const FByteProperty* ByteProp = CastField<FByteProperty>(Prop))
		{
			if (ByteProp->Enum != nullptr)
			{
				const int32 ElemSize = Prop->GetElementSize();
				if (ElemSize <= 0 || ElemSize > 8)
				{
					return false;
				}
				if (bInsideContainer && ElemSize != static_cast<int32>(sizeof(int32)))
				{
					return false;
				}
				const FString EnumName = ByteProp->Enum->GetName();
				const FTCHARToUTF8 EnumNameUtf8(*EnumName);
				const asCTypeInfo* TypeInfo = Defs.FindType(EnumNameUtf8.Get());
				if (!TypeInfo || (TypeInfo->flags & asOBJ_ENUM) == 0)
				{
					return false;
				}
				OutTypeDecl = EnumName;
				OutStorageByteSize = static_cast<uint8>(ElemSize);
				return true;
			}
			OutTypeDecl = TEXT("uint8");
			return true;
		}

		// Scalars.
		if (CastField<FInt8Property>(Prop)) { OutTypeDecl = TEXT("int8"); return true; }
		if (CastField<FInt16Property>(Prop)) { OutTypeDecl = TEXT("int16"); return true; }
		if (CastField<FUInt16Property>(Prop)) { OutTypeDecl = TEXT("uint16"); return true; }
		if (CastField<FIntProperty>(Prop)) { OutTypeDecl = TEXT("int32"); return true; }
		if (CastField<FUInt32Property>(Prop)) { OutTypeDecl = TEXT("uint32"); return true; }
		if (CastField<FInt64Property>(Prop)) { OutTypeDecl = TEXT("int64"); return true; }
		if (CastField<FUInt64Property>(Prop)) { OutTypeDecl = TEXT("uint64"); return true; }
		if (CastField<FFloatProperty>(Prop)) { OutTypeDecl = TEXT("float32"); return true; }
		if (CastField<FDoubleProperty>(Prop)) { OutTypeDecl = TEXT("float64"); return true; }

		// Strings.
		if (CastField<FStrProperty>(Prop)) { OutTypeDecl = TEXT("FString"); return true; }
		if (CastField<FNameProperty>(Prop)) { OutTypeDecl = TEXT("FName"); return true; }
		if (CastField<FTextProperty>(Prop)) { OutTypeDecl = TEXT("FText"); return true; }

		// Value USTRUCTs registered in SharedDefinitions with native layout.
		if (const FStructProperty* StructProp = CastField<FStructProperty>(Prop))
		{
			const UScriptStruct* Struct = StructProp->Struct;
			if (!Struct)
			{
				return false;
			}
			const FString StructName = Struct->GetStructCPPName();
			const FTCHARToUTF8 StructNameUtf8(*StructName);
			const asCTypeInfo* TypeInfo = Defs.FindType(StructNameUtf8.Get());
			if (!TypeInfo || (TypeInfo->flags & asOBJ_VALUE) == 0 || TypeInfo->size <= 0)
			{
				return false;
			}
			OutTypeDecl = StructName;
			return true;
		}

		// Class / TSubclassOf (check before FObjectProperty since FClassProperty derives from it).
		if (const FClassProperty* ClassProp = CastField<FClassProperty>(Prop))
		{
			if (Prop->HasAnyPropertyFlags(CPF_UObjectWrapper))
			{
				UClass* MetaClass = ClassProp->MetaClass ? ClassProp->MetaClass.Get() : UObject::StaticClass();
				const FString MetaName = FAngelscriptType::GetBoundClassName(MetaClass);
				const FTCHARToUTF8 MetaNameUtf8(*MetaName);
				if (!Defs.FindType(MetaNameUtf8.Get()))
				{
					return false;
				}
				OutTypeDecl = FString::Printf(TEXT("TSubclassOf<%s>"), *MetaName);
				return true;
			}
			if (!Defs.FindType("UClass"))
			{
				return false;
			}
			OutTypeDecl = Prop->HasAnyPropertyFlags(CPF_TObjectPtr) ? TEXT("TObjectPtr<UClass>") : TEXT("UClass");
			return true;
		}

		// Soft class ptr (check before FSoftObjectProperty).
		if (const FSoftClassProperty* SoftClassProp = CastField<FSoftClassProperty>(Prop))
		{
			UClass* MetaClass = SoftClassProp->MetaClass ? SoftClassProp->MetaClass.Get() : UObject::StaticClass();
			const FString MetaName = FAngelscriptType::GetBoundClassName(MetaClass);
			const FTCHARToUTF8 MetaNameUtf8(*MetaName);
			if (!Defs.FindType(MetaNameUtf8.Get()))
			{
				return false;
			}
			OutTypeDecl = FString::Printf(TEXT("TSoftClassPtr<%s>"), *MetaName);
			return true;
		}

		// Soft object ptr.
		if (const FSoftObjectProperty* SoftObjProp = CastField<FSoftObjectProperty>(Prop))
		{
			UClass* PropClass = SoftObjProp->PropertyClass.Get();
			if (!PropClass)
			{
				return false;
			}
			const FString ClassName = FAngelscriptType::GetBoundClassName(PropClass);
			const FTCHARToUTF8 ClassNameUtf8(*ClassName);
			if (!Defs.FindType(ClassNameUtf8.Get()))
			{
				return false;
			}
			OutTypeDecl = FString::Printf(TEXT("TSoftObjectPtr<%s>"), *ClassName);
			return true;
		}

		// Weak object ptr.
		if (const FWeakObjectProperty* WeakObjProp = CastField<FWeakObjectProperty>(Prop))
		{
			UClass* PropClass = WeakObjProp->PropertyClass.Get();
			if (!PropClass)
			{
				return false;
			}
			const FString ClassName = FAngelscriptType::GetBoundClassName(PropClass);
			const FTCHARToUTF8 ClassNameUtf8(*ClassName);
			if (!Defs.FindType(ClassNameUtf8.Get()))
			{
				return false;
			}
			OutTypeDecl = FString::Printf(TEXT("TWeakObjectPtr<%s>"), *ClassName);
			return true;
		}

		// Strong object ptr (raw UObject* or TObjectPtr<T>).
		if (const FObjectProperty* ObjProp = CastField<FObjectProperty>(Prop))
		{
			UClass* PropClass = ObjProp->PropertyClass.Get();
			if (!PropClass)
			{
				return false;
			}
			const FString ClassName = FAngelscriptType::GetBoundClassName(PropClass);
			const FTCHARToUTF8 ClassNameUtf8(*ClassName);
			if (!Defs.FindType(ClassNameUtf8.Get()))
			{
				return false;
			}
			OutTypeDecl = Prop->HasAnyPropertyFlags(CPF_TObjectPtr)
				? FString::Printf(TEXT("TObjectPtr<%s>"), *ClassName)
				: ClassName;
			return true;
		}

		// Containers (recursive resolution).
		if (const FArrayProperty* ArrayProp = CastField<FArrayProperty>(Prop))
		{
			FString InnerDecl;
			uint8 InnerStorageSize = 0;
			if (!ResolveSafeSharedPropertyType(ArrayProp->Inner, Defs, InnerDecl, InnerStorageSize, Depth + 1, true))
			{
				return false;
			}
			OutTypeDecl = FString::Printf(TEXT("TArray<%s>"), *InnerDecl);
			return true;
		}

		if (const FSetProperty* SetProp = CastField<FSetProperty>(Prop))
		{
			FString ElemDecl;
			uint8 ElemStorageSize = 0;
			if (!ResolveSafeSharedPropertyType(SetProp->ElementProp, Defs, ElemDecl, ElemStorageSize, Depth + 1, true))
			{
				return false;
			}
			OutTypeDecl = FString::Printf(TEXT("TSet<%s>"), *ElemDecl);
			return true;
		}

		if (const FMapProperty* MapProp = CastField<FMapProperty>(Prop))
		{
			FString KeyDecl;
			FString ValDecl;
			uint8 KeyStorageSize = 0;
			uint8 ValStorageSize = 0;
			if (!ResolveSafeSharedPropertyType(MapProp->KeyProp, Defs, KeyDecl, KeyStorageSize, Depth + 1, true)
				|| !ResolveSafeSharedPropertyType(MapProp->ValueProp, Defs, ValDecl, ValStorageSize, Depth + 1, true))
			{
				return false;
			}
			OutTypeDecl = FString::Printf(TEXT("TMap<%s, %s>"), *KeyDecl, *ValDecl);
			return true;
		}

		return false;
	}

	inline FAngelscriptType::FBindParams ResolveSharedPropertyBindParams(FProperty* Prop)
	{
#if WITH_EDITOR
		return GetPropertyBindParams(Prop);
#else
		FAngelscriptType::FBindParams Params;
		Params.bCanRead = false;
		Params.bCanWrite = false;
		Params.bCanEdit = false;
		if (!Prop || Prop->ArrayDim != 1)
		{
			return Params;
		}
		const bool bIsComponent = Prop->HasAnyPropertyFlags(CPF_InstancedReference);
		if (Prop->HasAnyPropertyFlags(CPF_BlueprintVisible))
		{
			Params.bCanRead = true;
			Params.bCanWrite = bIsComponent || !Prop->HasAnyPropertyFlags(CPF_BlueprintReadOnly);
		}
		if (Prop->HasAnyPropertyFlags(CPF_Edit))
		{
			if (bIsComponent || !Prop->HasAnyPropertyFlags(CPF_EditConst))
			{
				Params.bCanEdit = true;
			}
		}
		return Params;
#endif
	}

	inline void GetSharedReflectedBitfieldBool(asIScriptGeneric* Generic)
	{
		const FBoolProperty* BoolProp = static_cast<const FBoolProperty*>(Generic ? Generic->GetAuxiliary() : nullptr);
		const void* Obj = Generic ? Generic->GetObject() : nullptr;
		if (Generic)
		{
			Generic->SetReturnByte((Obj != nullptr && BoolProp != nullptr && BoolProp->GetPropertyValue_InContainer(Obj)) ? 1 : 0);
		}
	}

	inline void SetSharedReflectedBitfieldBool(asIScriptGeneric* Generic)
	{
		const FBoolProperty* BoolProp = static_cast<const FBoolProperty*>(Generic ? Generic->GetAuxiliary() : nullptr);
		void* Obj = Generic ? Generic->GetObject() : nullptr;
		if (Obj != nullptr && BoolProp != nullptr)
		{
			BoolProp->SetPropertyValue_InContainer(Obj, Generic->GetArgByte(0) != 0);
		}
	}

	inline int32 BindReflectedPropertiesForSharedDefinitions(
		FAngelscriptBinds& ClassBinds,
		const UStruct* OwnerStruct,
		const asCDefinitions& Defs)
	{
		if (!OwnerStruct || !ClassBinds.IsSharedDefinitions())
		{
			return 0;
		}

		asCObjectType* ObjType = CastToObjectType(static_cast<asCTypeInfo*>(ClassBinds.GetTypeInfo()));
		if (!ObjType || ObjType->IsInterface())
		{
			return 0;
		}

		const FString OwnerTypeName = ObjType->GetName() ? UTF8_TO_TCHAR(ObjType->GetName()) : FString();
		int32 BoundCount = 0;
		bool bCollectedNames = false;
		std::unordered_set<std::string> ExistingNames;
		for (TFieldIterator<FProperty> It(OwnerStruct, EFieldIterationFlags::None); It; ++It)
		{
			FProperty* Prop = *It;
			if (!Prop || Prop->ArrayDim != 1 || Prop->HasAnyPropertyFlags(CPF_Deprecated))
			{
				continue;
			}
#if !WITH_EDITOR
			if (Prop->HasAnyPropertyFlags(CPF_EditorOnly))
			{
				continue;
			}
#endif
			const FAngelscriptType::FBindParams Params = ResolveSharedPropertyBindParams(Prop);
			if (!Params.bCanRead && !Params.bCanWrite && !Params.bCanEdit)
			{
				continue;
			}

			const FString PropName = Prop->GetName();
			if (!IsValidSharedPropertyIdentifier(PropName))
			{
				continue;
			}

			if (!bCollectedNames)
			{
				CollectExistingMemberNames(ObjType, ExistingNames);
				bCollectedNames = true;
			}

			if (HasSharedPropertyOrAccessorCollision(ExistingNames, PropName))
			{
				continue;
			}

			// Bitfield FBoolProperty (e.g. uint32 bShowHUD : 1): bind as Get<Name>() / Set<Name>(bool) property accessors.
			if (FBoolProperty* BoolProp = CastField<FBoolProperty>(Prop); BoolProp != nullptr && !BoolProp->IsNativeBool())
			{
				bool bBoundAny = false;
				if (!OwnerTypeName.IsEmpty() && (Params.bCanRead || Params.bCanEdit))
				{
					const FString GetterDecl = FString::Printf(TEXT("bool Get%s() const"), *PropName);
					if (!ClassBinds.HasHostMethodSignature(TCHAR_TO_UTF8(*OwnerTypeName), TCHAR_TO_UTF8(*GetterDecl)))
					{
						ClassBinds.BindMethodDirectForTarget(
							TCHAR_TO_UTF8(*OwnerTypeName),
							TCHAR_TO_UTF8(*GetterDecl),
							asFUNCTION(GetSharedReflectedBitfieldBool),
							asCALL_GENERIC,
							ASAutoCaller::FunctionCaller::Make(),
							BoolProp)
							.GeneratedAccessor();
						bBoundAny = true;
					}
				}
				if (!OwnerTypeName.IsEmpty() && (Params.bCanWrite || Params.bCanEdit))
				{
					const FString SetterDecl = FString::Printf(TEXT("void Set%s(bool Value)"), *PropName);
					if (!ClassBinds.HasHostMethodSignature(TCHAR_TO_UTF8(*OwnerTypeName), TCHAR_TO_UTF8(*SetterDecl)))
					{
						ClassBinds.BindMethodDirectForTarget(
							TCHAR_TO_UTF8(*OwnerTypeName),
							TCHAR_TO_UTF8(*SetterDecl),
							asFUNCTION(SetSharedReflectedBitfieldBool),
							asCALL_GENERIC,
							ASAutoCaller::FunctionCaller::Make(),
							BoolProp)
							.GeneratedAccessor();
						bBoundAny = true;
					}
				}
				if (bBoundAny)
				{
					const FTCHARToUTF8 BoundNameUtf8(*PropName);
					ExistingNames.emplace(BoundNameUtf8.Get(), BoundNameUtf8.Length());
					++BoundCount;
				}
				continue;
			}

			FString TypeDecl;
			uint8 StorageByteSize = 0;
			if (!ResolveSafeSharedPropertyType(Prop, Defs, TypeDecl, StorageByteSize))
			{
				continue;
			}

			const FString Decl = FString::Printf(TEXT("%s %s"), *TypeDecl, *PropName);
			const size_t Offset = static_cast<size_t>(Prop->GetOffset_ForUFunction());
			if (ClassBinds.TryBindSharedProperty(Decl, Offset, &Params, StorageByteSize))
			{
				const FTCHARToUTF8 BoundNameUtf8(*PropName);
				ExistingNames.emplace(BoundNameUtf8.Get(), BoundNameUtf8.Length());
				++BoundCount;
			}
		}

		return BoundCount;
	}
}
