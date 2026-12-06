#include "Core/Artifacts/AngelscriptEnvironmentIdentity.h"

#include "Core/Artifacts/AngelscriptArtifactIdentity.h"
#include "Core/AngelscriptType.h"
#include "UObject/Class.h"

#include "as_callfunc.h"
#include "as_datatype.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"

namespace AngelscriptCacheEnvironment_Private
{
	enum class EEnvironmentTypeShape : uint8
	{
		Invalid = 0,
		Object = 1,
		Enum = 2,
		Typedef = 3,
		CallableType = 4,
	};

	static EEnvironmentTypeShape Classify(const asCTypeInfo& Type)
	{
		if (CastToObjectType(const_cast<asCTypeInfo*>(&Type)) != nullptr)
		{
			return EEnvironmentTypeShape::Object;
		}
		if (CastToEnumType(const_cast<asCTypeInfo*>(&Type)) != nullptr)
		{
			return EEnvironmentTypeShape::Enum;
		}
		if (CastToTypedefType(const_cast<asCTypeInfo*>(&Type)) != nullptr)
		{
			return EEnvironmentTypeShape::Typedef;
		}
		if (CastToCallableType(const_cast<asCTypeInfo*>(&Type)) != nullptr)
		{
			return EEnvironmentTypeShape::CallableType;
		}
		return EEnvironmentTypeShape::Invalid;
	}

	static bool TryBuildCanonicalType(
		const asCTypeInfo& Type,
		FString& OutCanonicalType)
	{
		OutCanonicalType.Reset();
		if (Type.module != nullptr
			|| Type.GetName() == nullptr || Type.GetName()[0] == '\0')
		{
			return false;
		}

		const asCDataType DataType = asCDataType::CreateType(
			const_cast<asCTypeInfo*>(&Type), false);
		const asCString Formatted = DataType.Format(nullptr, true, false);
		OutCanonicalType = UTF8_TO_TCHAR(Formatted.AddressOf());
		return !OutCanonicalType.IsEmpty();
	}

	static bool TryBuildTypeStableKey(
		const asCTypeInfo& Type,
		FAngelscriptHash256& OutStableKey,
		FString* OutCanonicalType = nullptr,
		EEnvironmentTypeShape* OutShape = nullptr)
	{
		OutStableKey = {};
		FString CanonicalType;
		if (!TryBuildCanonicalType(Type, CanonicalType))
		{
			return false;
		}
		const EEnvironmentTypeShape Shape = Classify(Type);
		if (Shape == EEnvironmentTypeShape::Invalid)
		{
			return false;
		}

		FAngelscriptArtifactCanonicalWriter Writer(
			TEXT("cache-v2-environment-type-key-v1"));
		Writer.WriteUInt8(static_cast<uint8>(Shape));
		Writer.WriteString(CanonicalType);
		OutStableKey = Writer.FinalizeHash();
		if (OutCanonicalType != nullptr)
		{
			*OutCanonicalType = MoveTemp(CanonicalType);
		}
		if (OutShape != nullptr)
		{
			*OutShape = Shape;
		}
		return !OutStableKey.IsZero();
	}

	static FString FormatTypeId(
		const asCScriptEngine& Engine,
		const int TypeId)
	{
		const asCDataType DataType = Engine.GetDataTypeFromTypeId(TypeId);
		const asCString Formatted = DataType.Format(nullptr, true, false);
		return UTF8_TO_TCHAR(Formatted.AddressOf());
	}

	static bool TryBuildTypeAbi(
		const asCTypeInfo& Type,
		const FAngelscriptHash256& StableKey,
		const FStringView CanonicalType,
		const EEnvironmentTypeShape Shape,
		FAngelscriptHash256& OutAbi)
	{
		OutAbi = {};
		if (StableKey.IsZero()
			|| CanonicalType.IsEmpty())
		{
			return false;
		}

		FAngelscriptArtifactCanonicalWriter Writer(
			TEXT("cache-v2-environment-type-abi-v1"));
		Writer.WriteHash(StableKey);
		Writer.WriteString(CanonicalType);
		Writer.WriteUInt8(static_cast<uint8>(Shape));
		Writer.WriteUInt64(static_cast<uint64>(Type.flags));
		Writer.WriteUInt32(static_cast<uint32>(FMath::Max(Type.size, 0)));
		Writer.WriteUInt32(static_cast<uint32>(FMath::Max(
			asCDataType::CreateType(const_cast<asCTypeInfo*>(&Type), false).
				GetAlignment(), 0)));
		Writer.WriteUInt32(static_cast<uint32>(FMath::Max(
			Type.basePropertyOffset, 0)));

		if (const asCObjectType* ObjectType = CastToObjectType(
			const_cast<asCTypeInfo*>(&Type)))
		{
			Writer.WriteUInt32(ObjectType->GetSubTypeCount());
			for (asUINT Index = 0; Index < ObjectType->GetSubTypeCount(); ++Index)
			{
				const FString SubTypeStr = (Type.engine != nullptr)
					? FormatTypeId(*Type.engine, ObjectType->GetSubTypeId(Index))
					: FString(UTF8_TO_TCHAR(ObjectType->templateSubTypes[Index].Format(nullptr, true, false).AddressOf()));
				Writer.WriteString(SubTypeStr);
			}

			Writer.WriteUInt32(ObjectType->GetPropertyCount());
			for (asUINT Index = 0; Index < ObjectType->GetPropertyCount(); ++Index)
			{
				const asCObjectProperty* Prop = ObjectType->properties[Index];
				if (Prop == nullptr)
				{
					return false;
				}
				Writer.WriteString(UTF8_TO_TCHAR(Prop->name.AddressOf()));
				Writer.WriteString(UTF8_TO_TCHAR(Prop->type.Format(nullptr, true, false).AddressOf()));
				Writer.WriteUInt32(static_cast<uint32>(Prop->byteOffset));
				Writer.WriteUInt32(static_cast<uint32>(Prop->compositeOffset));
				Writer.WriteBool(Prop->isPrivate);
				Writer.WriteBool(Prop->isProtected);
				Writer.WriteBool(Prop->type.IsReference());
				Writer.WriteBool(Prop->isCompositeIndirect);
				Writer.WriteBool(Prop->type.IsReadOnly());
				Writer.WriteUInt32(Prop->accessMask);
			}

			TArray<FString> Behaviours;
			for (asUINT Index = 0; Index < ObjectType->GetBehaviourCount(); ++Index)
			{
				asEBehaviours Behaviour = asBEHAVE_CONSTRUCT;
				const asIScriptFunction* Function =
					ObjectType->GetBehaviourByIndex(Index, &Behaviour);
				if (Function == nullptr)
				{
					return false;
				}
				Behaviours.Add(FString::Printf(TEXT("%u:%s"),
					static_cast<uint32>(Behaviour),
					UTF8_TO_TCHAR(Function->GetDeclaration(
						true, false, false))));
			}
			Behaviours.Sort([](const FString& Left, const FString& Right)
			{
				return FAngelscriptArtifactCanonicalWriter::
					CompareCanonicalUtf8Strings(Left, Right) < 0;
			});
			Writer.WriteUInt32(static_cast<uint32>(Behaviours.Num()));
			for (const FString& Behaviour : Behaviours)
			{
				Writer.WriteString(Behaviour);
			}
		}
		else if (const asCEnumType* EnumType = CastToEnumType(
			const_cast<asCTypeInfo*>(&Type)))
		{
			Writer.WriteUInt32(EnumType->GetEnumValueCount());
			for (asUINT Index = 0; Index < EnumType->GetEnumValueCount(); ++Index)
			{
				int Value = 0;
				const char* Name = EnumType->GetEnumValueByIndex(Index, &Value);
				Writer.WriteString(Name != nullptr
					? UTF8_TO_TCHAR(Name) : FString());
				Writer.WriteUInt32(static_cast<uint32>(Value));
			}
		}
		else if (const asCTypedefType* TypedefType = CastToTypedefType(
			const_cast<asCTypeInfo*>(&Type)))
		{
			const FString AliasStr = (Type.engine != nullptr)
				? FormatTypeId(*Type.engine, TypedefType->GetTypedefTypeId())
				: FString(UTF8_TO_TCHAR(TypedefType->aliasForType.Format(nullptr, true, false).AddressOf()));
			Writer.WriteString(AliasStr);
		}
		else if (const asCCallableType* CallableType = CastToCallableType(
			const_cast<asCTypeInfo*>(&Type)))
		{
			const asIScriptFunction* Signature =
				CallableType->GetCallableSignature();
			if (Signature == nullptr)
			{
				return false;
			}
			Writer.WriteString(UTF8_TO_TCHAR(Signature->GetDeclaration(
				true, false, false)));
		}
		else
		{
			return false;
		}

		OutAbi = Writer.FinalizeHash();
		return !OutAbi.IsZero();
	}

	static bool TryBuildFunctionStableKey(
		const asCScriptFunction& Function,
		FAngelscriptHash256& OutStableKey,
		FString* OutCanonicalDeclaration = nullptr,
		TOptional<FAngelscriptArtifactReference>* OutOwner = nullptr)
	{
		OutStableKey = {};
		if (OutCanonicalDeclaration != nullptr)
		{
			OutCanonicalDeclaration->Reset();
		}
		if (OutOwner != nullptr)
		{
			OutOwner->Reset();
		}
		if (Function.module != nullptr
			|| Function.GetFuncType() != asFUNC_SYSTEM
			|| Function.GetName() == nullptr || Function.GetName()[0] == '\0')
		{
			return false;
		}

		const FString CanonicalDeclaration = UTF8_TO_TCHAR(
			Function.GetDeclaration(false, false, false));
		if (CanonicalDeclaration.IsEmpty())
		{
			return false;
		}
		TOptional<FAngelscriptArtifactReference> Owner;
		if (Function.objectType != nullptr)
		{
			FAngelscriptArtifactReference OwnerReference;
			if (!FAngelscriptCacheEnvironmentIdentity::TryBuildTypeReference(
				*Function.objectType, OwnerReference))
			{
				return false;
			}
			Owner = OwnerReference;
		}

		FAngelscriptArtifactCanonicalWriter Writer(
			TEXT("cache-v2-environment-function-key-v1"));
		Writer.WriteBool(Owner.IsSet());
		if (Owner.IsSet())
		{
			Writer.WriteHash(Owner->StableKey);
		}
		else
		{
			Writer.WriteString(UTF8_TO_TCHAR(Function.GetNamespace()));
		}
		Writer.WriteString(CanonicalDeclaration);
		OutStableKey = Writer.FinalizeHash();
		if (OutCanonicalDeclaration != nullptr)
		{
			*OutCanonicalDeclaration = CanonicalDeclaration;
		}
		if (OutOwner != nullptr)
		{
			*OutOwner = Owner;
		}
		return !OutStableKey.IsZero();
	}

	static bool TryBuildFunctionAbi(
		const asCScriptFunction& Function,
		const FAngelscriptHash256& StableKey,
		const FStringView CanonicalDeclaration,
		const TOptional<FAngelscriptArtifactReference>& Owner,
		FAngelscriptHash256& OutAbi)
	{
		OutAbi = {};
		const std::shared_ptr<asSSystemFunctionInterface> ProcessIntf =
			(Function.sysFuncIntf == nullptr) ? Function.GetProcessInterface() : nullptr;
		const asSSystemFunctionInterface* SysIntf =
			Function.sysFuncIntf != nullptr ? Function.sysFuncIntf : ProcessIntf.get();
		if (StableKey.IsZero() || CanonicalDeclaration.IsEmpty()
			|| SysIntf == nullptr)
		{
			return false;
		}

		FAngelscriptArtifactCanonicalWriter Writer(
			TEXT("cache-v2-environment-function-abi-v1"));
		Writer.WriteHash(StableKey);
		Writer.WriteString(CanonicalDeclaration);
		Writer.WriteUInt32(Function.traits.traits);
		Writer.WriteUInt32(Function.accessMask);
		Writer.WriteUInt32(Function.exposedType);
		Writer.WriteBool(Function.dontCleanUpOnException);
		Writer.WriteBool(Owner.IsSet());
		if (Owner.IsSet())
		{
			Writer.WriteHash(Owner->ExpectedAbi);
		}

		auto WriteDataType = [&Writer](const asCDataType& Type)
		{
			const asCString Formatted = Type.Format(nullptr, true, false);
			Writer.WriteString(UTF8_TO_TCHAR(Formatted.AddressOf()));
		};
		WriteDataType(Function.returnType);
		Writer.WriteUInt32(Function.parameterTypes.GetLength());
		for (asUINT Index = 0; Index < Function.parameterTypes.GetLength(); ++Index)
		{
			WriteDataType(Function.parameterTypes[Index]);
			Writer.WriteUInt32(Index < Function.inOutFlags.GetLength()
				? static_cast<uint32>(Function.inOutFlags[Index]) : 0u);
		}

		const asSSystemFunctionInterface& Interface = *SysIntf;
		Writer.WriteUInt32(static_cast<uint32>(Interface.callConv));
		Writer.WriteUInt32(static_cast<uint32>(Interface.baseOffset));
		Writer.WriteUInt32(static_cast<uint32>(Interface.scriptReturnSize));
		Writer.WriteUInt32(static_cast<uint32>(Interface.paramSize));
		Writer.WriteUInt8(static_cast<uint8>(Interface.passFirstParamMetaData));
		Writer.WriteBool(Interface.func != nullptr);
		Writer.WriteBool(Interface.method != nullptr);
		if (Interface.caller.type < 0 || Interface.caller.type > 2)
		{
			return false;
		}
		Writer.WriteUInt8(static_cast<uint8>(Interface.caller.type));
		Writer.WriteUInt32(Interface.cleanArgs.GetLength());
		for (asUINT Index = 0; Index < Interface.cleanArgs.GetLength(); ++Index)
		{
			const asSSystemFunctionInterface::SClean& Clean =
				Interface.cleanArgs[Index];
			FAngelscriptArtifactReference CleanType;
			if (Clean.ot == nullptr
				|| !FAngelscriptCacheEnvironmentIdentity::TryBuildTypeReference(
					*Clean.ot, CleanType))
			{
				return false;
			}
			Writer.WriteHash(CleanType.StableKey);
			Writer.WriteHash(CleanType.ExpectedAbi);
			Writer.WriteUInt32(static_cast<uint32>(Clean.op));
			Writer.WriteUInt32(static_cast<uint32>(Clean.off));
		}

		OutAbi = Writer.FinalizeHash();
		return !OutAbi.IsZero();
	}

	static bool TryBuildPropertyStableKey(
		const asCTypeInfo& OwnerType,
		const asCObjectProperty& Property,
		FAngelscriptHash256& OutStableKey,
		FString* OutCanonicalType = nullptr,
		TOptional<FAngelscriptArtifactReference>* OutOwner = nullptr)
	{
		OutStableKey = {};
		if (OutCanonicalType != nullptr)
		{
			OutCanonicalType->Reset();
		}
		if (OutOwner != nullptr)
		{
			OutOwner->Reset();
		}

		const asCObjectType* ObjectType = CastToObjectType(
			const_cast<asCTypeInfo*>(&OwnerType));
		if (ObjectType == nullptr || OwnerType.module != nullptr
			|| Property.name.GetLength() == 0)
		{
			return false;
		}

		uint32 MatchingPropertyCount = 0;
		for (asUINT Index = 0; Index < ObjectType->properties.GetLength(); ++Index)
		{
			MatchingPropertyCount += ObjectType->properties[Index] == &Property
				? 1u : 0u;
		}
		if (MatchingPropertyCount != 1)
		{
			return false;
		}

		FAngelscriptArtifactReference Owner;
		if (!FAngelscriptCacheEnvironmentIdentity::TryBuildTypeReference(
			OwnerType, Owner))
		{
			return false;
		}
		const asCString FormattedType = Property.type.Format(
			OwnerType.nameSpace, false, false);
		const FString CanonicalType = UTF8_TO_TCHAR(
			FormattedType.AddressOf());
		if (CanonicalType.IsEmpty())
		{
			return false;
		}

		FAngelscriptArtifactCanonicalWriter Writer(
			TEXT("cache-v2-environment-property-key-v1"));
		Writer.WriteHash(Owner.StableKey);
		Writer.WriteString(UTF8_TO_TCHAR(Property.name.AddressOf()));
		Writer.WriteString(CanonicalType);
		OutStableKey = Writer.FinalizeHash();
		if (OutCanonicalType != nullptr)
		{
			*OutCanonicalType = CanonicalType;
		}
		if (OutOwner != nullptr)
		{
			*OutOwner = Owner;
		}
		return !OutStableKey.IsZero();
	}

	static bool TryBuildPropertyAbi(
		const asCObjectProperty& Property,
		const FAngelscriptHash256& StableKey,
		const FStringView CanonicalType,
		const TOptional<FAngelscriptArtifactReference>& Owner,
		FAngelscriptHash256& OutAbi)
	{
		OutAbi = {};
		if (StableKey.IsZero() || CanonicalType.IsEmpty() || !Owner.IsSet()
			|| Property.byteOffset < 0 || Property.compositeOffset < 0)
		{
			return false;
		}

		FAngelscriptArtifactCanonicalWriter Writer(
			TEXT("cache-v2-environment-property-abi-v1"));
		Writer.WriteHash(StableKey);
		Writer.WriteHash(Owner->ExpectedAbi);
		Writer.WriteString(CanonicalType);
		Writer.WriteUInt32(static_cast<uint32>(Property.byteOffset));
		Writer.WriteUInt32(static_cast<uint32>(Property.compositeOffset));
		Writer.WriteUInt32(Property.accessMask);
		Writer.WriteUInt32(Property.exposedType);
		Writer.WriteBool(Property.isCompositeIndirect);
		Writer.WriteBool(Property.isPrivate);
		Writer.WriteBool(Property.isProtected);
		Writer.WriteBool(Property.isInherited);
		Writer.WriteBool(Property.isAppBindProperty);
		OutAbi = Writer.FinalizeHash();
		return !OutAbi.IsZero();
	}
}

void FAngelscriptCacheEnvironmentIdentity::CollectCurrentRegisteredFunctions(
	const asCScriptEngine& Engine,
	TArray<asCScriptFunction*>& OutFunctions)
{
	TArray<asCObjectType*> CurrentObjectTypes;
	Engine.allRegisteredTypes.IterateAll(
		[&](asCTypeInfo* Type)
		{
			if (Type == nullptr || Type->engine != &Engine
				|| Type->module != nullptr)
			{
				return;
			}
			if (asCObjectType* const ObjectType = CastToObjectType(Type))
			{
				CurrentObjectTypes.Add(ObjectType);
			}
		});
	// These two engine-owned pseudo types are deliberately absent from
	// allRegisteredTypes, but their behaviours are part of the live compiler
	// environment for the entire engine lifetime.
	CurrentObjectTypes.AddUnique(
		const_cast<asCObjectType*>(&Engine.scriptTypeBehaviours));
	CurrentObjectTypes.AddUnique(
		const_cast<asCObjectType*>(&Engine.functionBehaviours));

	TSet<asCScriptFunction*> CurrentFunctions;
	auto AddCurrentFunction = [&Engine, &CurrentFunctions](
		asIScriptFunction* Candidate)
	{
		asCScriptFunction* const Function =
			static_cast<asCScriptFunction*>(Candidate);
		if (Function == nullptr || Function->engine != &Engine
			|| Function->module != nullptr
			|| Function->GetFuncType() != asFUNC_SYSTEM)
		{
			return;
		}
		CurrentFunctions.Add(Function);
	};

	for (asUINT Index = 0;
		Index < Engine.registeredGlobalFuncs.GetLength(); ++Index)
	{
		AddCurrentFunction(Engine.registeredGlobalFuncs[Index]);
	}

	for (asCObjectType* const ObjectType : CurrentObjectTypes)
	{
		for (asUINT Index = 0;
			Index < ObjectType->GetFactoryCount(); ++Index)
		{
			AddCurrentFunction(ObjectType->GetFactoryByIndex(Index));
		}
		for (asUINT Index = 0;
			Index < ObjectType->GetMethodCount(); ++Index)
		{
			AddCurrentFunction(ObjectType->GetMethodByIndex(Index));
		}
		for (asUINT Index = 0;
			Index < ObjectType->GetBehaviourCount(); ++Index)
		{
			AddCurrentFunction(ObjectType->GetBehaviourByIndex(Index, nullptr));
		}
	}

	OutFunctions = CurrentFunctions.Array();
	OutFunctions.Sort(
		[](const asCScriptFunction& Left, const asCScriptFunction& Right)
		{
			return Left.GetId() < Right.GetId();
		});
}

bool FAngelscriptCacheEnvironmentIdentity::TryBuildTypeReference(
	const asCTypeInfo& Type,
	FAngelscriptArtifactReference& OutReference)
{
	using namespace AngelscriptCacheEnvironment_Private;
	OutReference = {};
	FString CanonicalType;
	EEnvironmentTypeShape Shape = EEnvironmentTypeShape::Invalid;
	if (!TryBuildTypeStableKey(
		Type, OutReference.StableKey, &CanonicalType, &Shape)
		|| !TryBuildTypeAbi(Type, OutReference.StableKey,
			CanonicalType, Shape, OutReference.ExpectedAbi))
	{
		OutReference = {};
		return false;
	}
	OutReference.Kind = EAngelscriptArtifactReferenceKind::EnvironmentSymbol;
	return true;
}

bool FAngelscriptCacheEnvironmentIdentity::TryBuildFunctionReference(
	const asCScriptFunction& Function,
	FAngelscriptArtifactReference& OutReference)
{
	using namespace AngelscriptCacheEnvironment_Private;
	OutReference = {};
	FString CanonicalDeclaration;
	TOptional<FAngelscriptArtifactReference> Owner;
	if (!TryBuildFunctionStableKey(
		Function, OutReference.StableKey, &CanonicalDeclaration, &Owner)
		|| !TryBuildFunctionAbi(
			Function,
			OutReference.StableKey,
			CanonicalDeclaration,
			Owner,
			OutReference.ExpectedAbi))
	{
		OutReference = {};
		return false;
	}
	OutReference.Kind = EAngelscriptArtifactReferenceKind::EnvironmentSymbol;
	return true;
}

bool FAngelscriptCacheEnvironmentIdentity::TryBuildPropertyReference(
	const asCTypeInfo& OwnerType,
	const asCObjectProperty& Property,
	FAngelscriptArtifactReference& OutReference)
{
	using namespace AngelscriptCacheEnvironment_Private;
	OutReference = {};
	FString CanonicalType;
	TOptional<FAngelscriptArtifactReference> Owner;
	if (!TryBuildPropertyStableKey(
		OwnerType, Property, OutReference.StableKey,
		&CanonicalType, &Owner)
		|| !TryBuildPropertyAbi(
			Property, OutReference.StableKey,
			CanonicalType, Owner, OutReference.ExpectedAbi))
	{
		OutReference = {};
		return false;
	}
	OutReference.Kind = EAngelscriptArtifactReferenceKind::EnvironmentSymbol;
	return true;
}

bool FAngelscriptCacheEnvironmentIdentity::TryBuildCodeRootReference(
	const UClass& CodeRoot,
	FAngelscriptArtifactReference& OutReference)
{
	OutReference = {};
	const FString Path = CodeRoot.GetPathName();
	if (Path.IsEmpty())
	{
		return false;
	}
	FAngelscriptArtifactCanonicalWriter KeyWriter(
		TEXT("cache-v2-environment-code-root-key-v1"));
	KeyWriter.WriteString(Path);
	OutReference.StableKey = KeyWriter.FinalizeHash();

	FAngelscriptArtifactCanonicalWriter AbiWriter(
		TEXT("cache-v2-environment-code-root-declaration-abi-v1"));
	AbiWriter.WriteUInt32(2);
	AbiWriter.WriteString(Path);
	AbiWriter.WriteString(CodeRoot.GetSuperClass() != nullptr
		? CodeRoot.GetSuperClass()->GetPathName() : FString());
	OutReference.ExpectedAbi = AbiWriter.FinalizeHash();
	OutReference.Kind = EAngelscriptArtifactReferenceKind::EnvironmentSymbol;
	return !OutReference.StableKey.IsZero()
		&& !OutReference.ExpectedAbi.IsZero();
}
