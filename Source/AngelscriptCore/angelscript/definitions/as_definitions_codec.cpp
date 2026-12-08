/* Maintained Unreal AngelScript fork — versioned pointer-free definitions codec. */
#include "as_definitions_codec.h"

#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"
#include "as_value_operations.h"
#include "frontend/AST/as_type_context.h"
#include "Containers/Set.h"
#include "HAL/UnrealMemory.h"
#include "Hash/Blake3.h"

BEGIN_AS_NAMESPACE

namespace
{
	static constexpr uint8 MagicBytes[4] = { 'A', 'S', 'D', 'F' };
	static constexpr uint32 CodecInvalidIndex = 0xFFFFFFFFu;
	static constexpr uint32 MaxStringTableCount = 1u << 20;
	static constexpr uint32 MaxKeyTableCount = 1u << 20;
	static constexpr uint32 MaxEntityCount = 1u << 18;
	static constexpr uint32 MaxStringByteLength = 1u << 20;

	void WriteU8(TArray<uint8>& Out, uint8 V) { Out.Add(V); }
	void WriteU16(TArray<uint8>& Out, uint16 V)
	{
		Out.Add(static_cast<uint8>(V));
		Out.Add(static_cast<uint8>(V >> 8));
	}
	void WriteU32(TArray<uint8>& Out, uint32 V)
	{
		Out.Add(static_cast<uint8>(V));
		Out.Add(static_cast<uint8>(V >> 8));
		Out.Add(static_cast<uint8>(V >> 16));
		Out.Add(static_cast<uint8>(V >> 24));
	}
	void WriteI32(TArray<uint8>& Out, int32 V)
	{
		uint32 Bits = 0;
		FMemory::Memcpy(&Bits, &V, sizeof(Bits));
		WriteU32(Out, Bits);
	}
	void WriteU64(TArray<uint8>& Out, uint64 V)
	{
		for (int Shift = 0; Shift < 64; Shift += 8)
		{
			Out.Add(static_cast<uint8>(V >> Shift));
		}
	}

	struct FByteReader
	{
		TConstArrayView<uint8> Bytes;
		int32 Cursor = 0;

		bool HasBytes(int32 Count) const
		{
			return Count >= 0 && Cursor <= Bytes.Num() && (Bytes.Num() - Cursor) >= Count;
		}
		bool ReadU8(uint8& Out)
		{
			if (!HasBytes(1)) return false;
			Out = Bytes[Cursor++];
			return true;
		}
		bool ReadU16(uint16& Out)
		{
			if (!HasBytes(2)) return false;
			Out = static_cast<uint16>(Bytes[Cursor]) | (static_cast<uint16>(Bytes[Cursor + 1]) << 8);
			Cursor += 2;
			return true;
		}
		bool ReadU32(uint32& Out)
		{
			if (!HasBytes(4)) return false;
			Out = static_cast<uint32>(Bytes[Cursor])
				| (static_cast<uint32>(Bytes[Cursor + 1]) << 8)
				| (static_cast<uint32>(Bytes[Cursor + 2]) << 16)
				| (static_cast<uint32>(Bytes[Cursor + 3]) << 24);
			Cursor += 4;
			return true;
		}
		bool ReadI32(int32& Out)
		{
			uint32 Bits = 0;
			if (!ReadU32(Bits)) return false;
			FMemory::Memcpy(&Out, &Bits, sizeof(Out));
			return true;
		}
		bool ReadU64(uint64& Out)
		{
			if (!HasBytes(8)) return false;
			uint64 Value = 0;
			for (int Shift = 0; Shift < 64; Shift += 8)
			{
				Value |= static_cast<uint64>(Bytes[Cursor++]) << Shift;
			}
			Out = Value;
			return true;
		}
		bool ReadRaw(void* Dest, int32 Count)
		{
			if (!HasBytes(Count)) return false;
			if (Count > 0)
			{
				FMemory::Memcpy(Dest, Bytes.GetData() + Cursor, Count);
				Cursor += Count;
			}
			return true;
		}
	};

	struct FInternTables
	{
		TArray<asCString> Strings;
		TMap<FString, uint32> StringToIndex;
		TArray<asSStableKey> Keys;
		TMap<asSStableKey, uint32> KeyToIndex;

		uint32 InternString(const char* Str)
		{
			const FString Key(UTF8_TO_TCHAR(Str ? Str : ""));
			if (const uint32* Found = StringToIndex.Find(Key))
			{
				return *Found;
			}
			const uint32 Index = static_cast<uint32>(Strings.Num());
			Strings.Add(asCString(Str ? Str : ""));
			StringToIndex.Add(Key, Index);
			return Index;
		}

		uint32 InternString(const asCString& Str)
		{
			return InternString(Str.AddressOf());
		}

		uint32 InternKey(const asSStableKey& Key)
		{
			if (Key.IsZero())
			{
				return CodecInvalidIndex;
			}
			if (const uint32* Found = KeyToIndex.Find(Key))
			{
				return *Found;
			}
			const uint32 Index = static_cast<uint32>(Keys.Num());
			Keys.Add(Key);
			KeyToIndex.Add(Key, Index);
			return Index;
		}
	};

	struct FEncodedDataType
	{
		uint8 TokenType = 0;
		uint8 Flags = 0;
		uint8 ExtraFlags = 0;
		uint32 TypeInfoKeyIdx = CodecInvalidIndex;
	};

	struct FEncodedTemplateSpec
	{
		uint32 TypeUseKeyIdx = CodecInvalidIndex;
		uint32 TemplateDefKeyIdx = CodecInvalidIndex;
		TArray<FEncodedDataType> Args;
	};

	FEncodedDataType EncodeDataType(
		const asCDataType& Type,
		FInternTables& Tables,
		const asCDefinitions& OwnerDefs,
		TArray<FEncodedTemplateSpec>& OutHostTemplates,
		TSet<asSStableKey>& RecordedHostTemplates)
	{
		FEncodedDataType Out;
		Out.TokenType = static_cast<uint8>(Type.GetTokenType());
		uint8 Flags = 0;
		if (Type.IsReadOnly()) Flags |= (1u << 0);
		if (Type.IsObjectHandle()) Flags |= (1u << 1);
		if (Type.IsHandleToConst()) Flags |= (1u << 2);
		if (Type.IsReference()) Flags |= (1u << 3);
		if (Type.IsAuto()) Flags |= (1u << 4);
		if (Type.IsHandleToAsHandleType()) Flags |= (1u << 5);
		if (Type.IsFloatExtendedToDouble()) Flags |= (1u << 6);
		if (Type.IsMetadataNullable()) Flags |= (1u << 7);
		Out.Flags = Flags;

		uint8 Extra = 0;
		if (Type.HasIfHandleThenConst()) Extra |= (1u << 0);
		if (Type.HasAutoConstRef()) Extra |= (1u << 1);
		Out.ExtraFlags = Extra;

		if (const asCTypeInfo* Info = Type.GetTypeInfo())
		{
			// If this is a HostProcess native template specialization (materialized on demand),
			// record it in dependency order so the decoder can re-materialize it before use.
			if (const asCObjectType* Obj = CastToObjectType(const_cast<asCTypeInfo*>(Info)))
			{
				const asCDefinitions* InfoDefs = Obj->GetDefinitions();
				if (Obj->GetTemplateDefinition() && InfoDefs && InfoDefs != &OwnerDefs
					&& InfoDefs->GetOptions().Kind == asETypeInfoKind::HostProcess
					&& !RecordedHostTemplates.Contains(Obj->GetStableKey()))
				{
					RecordedHostTemplates.Add(Obj->GetStableKey());
					FEncodedTemplateSpec Spec;
					Spec.TypeUseKeyIdx = Tables.InternKey(Obj->GetStableKey());
					Spec.TemplateDefKeyIdx = Tables.InternKey(Obj->GetTemplateDefinition()->GetStableKey());
					for (asUINT i = 0; i < Obj->templateSubTypes.GetLength(); ++i)
					{
						Spec.Args.Add(EncodeDataType(
							Obj->templateSubTypes[i], Tables, OwnerDefs, OutHostTemplates, RecordedHostTemplates));
					}
					OutHostTemplates.Add(MoveTemp(Spec));
				}
			}
			Out.TypeInfoKeyIdx = Tables.InternKey(Info->GetStableKey());
		}
		return Out;
	}

	void WriteDataType(TArray<uint8>& Out, const FEncodedDataType& Dt)
	{
		WriteU8(Out, Dt.TokenType);
		WriteU8(Out, Dt.Flags);
		WriteU8(Out, Dt.ExtraFlags);
		WriteU32(Out, Dt.TypeInfoKeyIdx);
	}

	bool ReadDataType(FByteReader& Reader, FEncodedDataType& Out)
	{
		return Reader.ReadU8(Out.TokenType)
			&& Reader.ReadU8(Out.Flags)
			&& Reader.ReadU8(Out.ExtraFlags)
			&& Reader.ReadU32(Out.TypeInfoKeyIdx);
	}

	asCTypeInfo* FindTypeInGraph(asCDefinitions* Root, const asSStableKey& Key, TSet<const asCDefinitions*>& Visited)
	{
		if (!Root || Visited.Contains(Root)) return nullptr;
		Visited.Add(Root);
		if (asCTypeInfo* Found = Root->FindType(Key)) return Found;
		for (asCDefinitions* Dep : Root->GetDependencies())
		{
			if (asCTypeInfo* Found = FindTypeInGraph(Dep, Key, Visited)) return Found;
		}
		return nullptr;
	}

	asCTypeInfo* FindTypeInSetOrDeps(asCDefinitions& Set, TConstArrayView<asCDefinitions*> Deps, const asSStableKey& Key)
	{
		if (asCTypeInfo* Found = Set.FindType(Key)) return Found;
		TSet<const asCDefinitions*> Visited;
		Visited.Add(&Set);
		for (asCDefinitions* Dep : Set.GetDependencies())
		{
			if (asCTypeInfo* Found = FindTypeInGraph(Dep, Key, Visited)) return Found;
		}
		for (asCDefinitions* Dep : Deps)
		{
			if (asCTypeInfo* Found = FindTypeInGraph(Dep, Key, Visited)) return Found;
		}
		return nullptr;
	}

	bool MaterializeDataType(
		const FEncodedDataType& Enc,
		asCDefinitions& Set,
		TConstArrayView<asCDefinitions*> Deps,
		const TArray<asSStableKey>& KeyTable,
		asCDataType& Out)
	{
		if (Enc.TypeInfoKeyIdx == CodecInvalidIndex)
		{
			const eTokenType Token = static_cast<eTokenType>(Enc.TokenType);
			if (Enc.Flags & (1u << 4))
			{
				Out = asCDataType::CreateAuto((Enc.Flags & (1u << 0)) != 0);
			}
			else if (Token == ttUnrecognizedToken)
			{
				Out = asCDataType::CreateNullHandle();
			}
			else
			{
				Out = Set.Primitive(Token, (Enc.Flags & (1u << 0)) != 0);
			}
		}
		else
		{
			if (Enc.TypeInfoKeyIdx >= static_cast<uint32>(KeyTable.Num())) return false;
			asCTypeInfo* Info = FindTypeInSetOrDeps(Set, Deps, KeyTable[Enc.TypeInfoKeyIdx]);
			if (!Info) return false;
			Out = asCDataType::CreateType(Info, (Enc.Flags & (1u << 0)) != 0);
		}

		if (Enc.Flags & (1u << 1))
		{
			if (Out.MakeHandle(true, true) < 0) return false;
		}
		if (Enc.Flags & (1u << 2)) Out.MakeHandleToConst(true);
		if (Enc.Flags & (1u << 0))
		{
			if (!Out.IsObjectHandle()) Out.MakeReadOnly(true);
		}
		if (Enc.Flags & (1u << 3)) Out.MakeReference(true);
		if (Enc.Flags & (1u << 6)) Out.SetFloatExtendedToDouble(true);
		if (Enc.Flags & (1u << 7)) Out.SetMetadataNullable(true);
		if (Enc.ExtraFlags & (1u << 0)) Out.SetIfHandleThenConst(true);
		if (Enc.ExtraFlags & (1u << 1)) Out.SetAutoConstRef(true);
		return true;
	}

	FString FormatQualifiedTopLevelName(const char* Namespace, const char* Name)
	{
		const FString Ns(UTF8_TO_TCHAR(Namespace ? Namespace : ""));
		const FString Local(UTF8_TO_TCHAR(Name ? Name : ""));
		return Ns.IsEmpty() ? Local : (Ns + TEXT("::") + Local);
	}

	asSFingerprintDigest ComputeBlake3Digest(TConstArrayView<uint8> Bytes)
	{
		asSFingerprintDigest Out;
		const FBlake3Hash Hash = FBlake3::HashBuffer(Bytes.GetData(), Bytes.Num());
		asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Hash.GetBytes(), 32), Out);
		return Out;
	}

	void HashDataTypeCanonical(FBlake3& Hasher, const asCDataType& Dt)
	{
		const uint8 Token = static_cast<uint8>(Dt.GetTokenType());
		const uint8 Flags = (Dt.IsReadOnly() ? 1u : 0u)
			| (Dt.IsObjectHandle() ? 2u : 0u)
			| (Dt.IsHandleToConst() ? 4u : 0u)
			| (Dt.IsReference() ? 8u : 0u)
			| (Dt.IsAuto() ? 16u : 0u)
			| (Dt.IsMetadataNullable() ? 32u : 0u);
		Hasher.Update(&Token, 1);
		Hasher.Update(&Flags, 1);
		if (const asCTypeInfo* Info = Dt.GetTypeInfo())
		{
			const TConstArrayView<uint8> KeyBytes = Info->GetStableKey().GetBytes();
			Hasher.Update(KeyBytes.GetData(), KeyBytes.Num());
		}
	}
}

asEDefinitionsCodecStatus asCDefinitionsCodec::ComputeExportSummary(
	const asCDefinitions& Definitions,
	asSDefinitionsExportSummary& OutSummary)
{
	if (!Definitions.IsFrozen())
	{
		return asEDefinitionsCodecStatus::UnfrozenDefinitions;
	}

	OutSummary = asSDefinitionsExportSummary{};
	TArray<uint8> Encoded;
	const asEDefinitionsCodecStatus Status = Encode(Definitions, Encoded, &OutSummary);
	return Status;
}

asEDefinitionsCodecStatus asCDefinitionsCodec::ComputeHostDefinitionsDigest(
	const asCDefinitions& HostDefinitions,
	asSFingerprintDigest& OutDigest)
{
	if (!HostDefinitions.IsFrozen())
	{
		return asEDefinitionsCodecStatus::UnfrozenDefinitions;
	}

	static std::mutex HostDigestCacheMutex;
	static TMap<uint64, asSFingerprintDigest> HostDigestCache;
	const uint64 InstanceId = HostDefinitions.GetInstanceId();
	if (InstanceId != 0)
	{
		std::lock_guard<std::mutex> Lock(HostDigestCacheMutex);
		if (const asSFingerprintDigest* Cached = HostDigestCache.Find(InstanceId))
		{
			OutDigest = *Cached;
			return asEDefinitionsCodecStatus::Succeeded;
		}
	}

	FBlake3 Hasher;
	const char Tag[] = "AS_HOST_DEFS_V2";
	Hasher.Update(Tag, sizeof(Tag));

	const asSDefinitionOptions& Opts = HostDefinitions.GetOptions();
	const uint8 Flags = (Opts.FloatIsFloat64 ? 1u : 0u) | (Opts.ExpandDefaultArrayToTemplate ? 2u : 0u);
	Hasher.Update(&Flags, 1);
	Hasher.Update(&Opts.PointerByteSize, sizeof(Opts.PointerByteSize));

	// Sort keys deterministically so digest is order-independent without building per-type witness buffers.
	TArray<const asCTypeInfo*> SortedTypes;
	SortedTypes.Reserve(HostDefinitions.GetTypes().Num());
	for (asCTypeInfo* Type : HostDefinitions.GetTypes())
	{
		if (Type) SortedTypes.Add(Type);
	}
	SortedTypes.Sort([](const asCTypeInfo& A, const asCTypeInfo& B)
	{
		return FMemory::Memcmp(A.GetStableKey().GetBytes().GetData(), B.GetStableKey().GetBytes().GetData(), 32) < 0;
	});
	for (const asCTypeInfo* Type : SortedTypes)
	{
		Hasher.Update(Type->GetStableKey().GetBytes().GetData(), 32);
		Hasher.Update(&Type->flags, sizeof(Type->flags));
		Hasher.Update(&Type->size, sizeof(Type->size));
		Hasher.Update(&Type->alignment, sizeof(Type->alignment));
		if (const asCObjectType* Obj = CastToObjectType(const_cast<asCTypeInfo*>(Type)))
		{
			const uint32 PropCount = Obj->localProperties.GetLength();
			Hasher.Update(&PropCount, sizeof(PropCount));
			for (asUINT i = 0; i < PropCount; ++i)
			{
				if (const asCObjectProperty* P = Obj->localProperties[i])
				{
					Hasher.Update(P->name.AddressOf(), P->name.GetLength());
					Hasher.Update(&P->byteOffset, sizeof(P->byteOffset));
					HashDataTypeCanonical(Hasher, P->type);
				}
			}
		}
		else if (const asCEnumType* Enum = CastToEnumType(const_cast<asCTypeInfo*>(Type)))
		{
			const uint32 ValCount = Enum->enumValues.GetLength();
			Hasher.Update(&ValCount, sizeof(ValCount));
			for (asUINT i = 0; i < ValCount; ++i)
			{
				if (const asSEnumValue* V = Enum->enumValues[i])
				{
					Hasher.Update(V->name.AddressOf(), V->name.GetLength());
					Hasher.Update(&V->value, sizeof(V->value));
				}
			}
		}
	}

	TArray<const asCScriptFunction*> SortedFuncs;
	for (asCScriptFunction* Fn : HostDefinitions.GetFunctions())
	{
		if (Fn) SortedFuncs.Add(Fn);
	}
	SortedFuncs.Sort([](const asCScriptFunction& A, const asCScriptFunction& B)
	{
		return FMemory::Memcmp(A.GetStableKey().GetBytes().GetData(), B.GetStableKey().GetBytes().GetData(), 32) < 0;
	});
	for (const asCScriptFunction* Fn : SortedFuncs)
	{
		Hasher.Update(Fn->GetStableKey().GetBytes().GetData(), 32);
		Hasher.Update(&Fn->traits.traits, sizeof(Fn->traits.traits));
		HashDataTypeCanonical(Hasher, Fn->returnType);
		const uint32 ParamCount = Fn->parameterTypes.GetLength();
		Hasher.Update(&ParamCount, sizeof(ParamCount));
		for (asUINT i = 0; i < ParamCount; ++i)
		{
			HashDataTypeCanonical(Hasher, Fn->parameterTypes[i]);
			const uint32 Mode = static_cast<uint32>(Fn->inOutFlags[i]);
			Hasher.Update(&Mode, sizeof(Mode));
		}
	}

	TArray<const asCGlobalProperty*> SortedGlobals;
	for (asCGlobalProperty* G : HostDefinitions.GetGlobals())
	{
		if (G) SortedGlobals.Add(G);
	}
	SortedGlobals.Sort([](const asCGlobalProperty& A, const asCGlobalProperty& B)
	{
		return FMemory::Memcmp(A.GetStableKey().GetBytes().GetData(), B.GetStableKey().GetBytes().GetData(), 32) < 0;
	});
	for (const asCGlobalProperty* G : SortedGlobals)
	{
		Hasher.Update(G->GetStableKey().GetBytes().GetData(), 32);
		HashDataTypeCanonical(Hasher, G->type);
		const uint8 ConstFlag = G->isPureConstant ? 1u : 0u;
		Hasher.Update(&ConstFlag, 1);
		if (G->isPureConstant)
		{
			Hasher.Update(&G->storage, sizeof(G->storage));
		}
	}

	const FBlake3Hash Digest = Hasher.Finalize();
	asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Digest.GetBytes(), 32), OutDigest);
	if (InstanceId != 0)
	{
		std::lock_guard<std::mutex> Lock(HostDigestCacheMutex);
		HostDigestCache.Add(InstanceId, OutDigest);
	}
	return asEDefinitionsCodecStatus::Succeeded;
}

asEDefinitionsCodecStatus asCDefinitionsCodec::Encode(
	const asCDefinitions& Definitions,
	TArray<uint8>& OutBytes,
	asSDefinitionsExportSummary* OutSummary)
{
	if (!Definitions.IsFrozen())
	{
		return asEDefinitionsCodecStatus::UnfrozenDefinitions;
	}

	OutBytes.Reset();

	FInternTables Tables;
	TArray<FEncodedTemplateSpec> HostTemplates;
	TSet<asSStableKey> RecordedHostTemplates;

	// First record any HostProcess native template specializations attached as dependencies
	// (including body-only generic uses materialized during compilation).
	for (asCDefinitions* Dep : Definitions.GetDependencies())
	{
		if (!Dep || Dep->GetOptions().Kind != asETypeInfoKind::HostProcess) continue;
		for (asCTypeInfo* DepType : Dep->GetTypes())
		{
			const asCObjectType* Obj = CastToObjectType(DepType);
			if (!Obj || !Obj->GetTemplateDefinition()) continue;
			if (RecordedHostTemplates.Contains(Obj->GetStableKey())) continue;
			RecordedHostTemplates.Add(Obj->GetStableKey());
			FEncodedTemplateSpec Spec;
			Spec.TypeUseKeyIdx = Tables.InternKey(Obj->GetStableKey());
			Spec.TemplateDefKeyIdx = Tables.InternKey(Obj->GetTemplateDefinition()->GetStableKey());
			for (asUINT i = 0; i < Obj->templateSubTypes.GetLength(); ++i)
			{
				Spec.Args.Add(EncodeDataType(
					Obj->templateSubTypes[i], Tables, Definitions, HostTemplates, RecordedHostTemplates));
			}
			HostTemplates.Add(MoveTemp(Spec));
		}
	}

	// Build body bytes first (interning into Tables as we go), then prepend Header + STRTAB + KEYTAB.
	TArray<uint8> Body;

	// 1. Options
	const asSDefinitionOptions& Opts = Definitions.GetOptions();
	WriteU8(Body, Opts.FloatIsFloat64 ? 1 : 0);
	WriteU8(Body, Opts.ExpandDefaultArrayToTemplate ? 1 : 0);
	WriteU32(Body, Opts.PointerByteSize);
	WriteU32(Body, Tables.InternString(Opts.TargetProfile));
	WriteU8(Body, static_cast<uint8>(Opts.Kind));

	// Classify Types into Enums, Typedefs, Callables, Non-Template Objects, Script Template Instances.
	TArray<const asCEnumType*> Enums;
	TArray<const asCTypedefType*> Typedefs;
	TArray<const asCCallableType*> Callables;
	TArray<const asCObjectType*> Objects;
	TArray<const asCObjectType*> ScriptTemplates;

	for (asCTypeInfo* Type : Definitions.GetTypes())
	{
		if (!Type) continue;
		if (const asCEnumType* Enum = CastToEnumType(Type)) Enums.Add(Enum);
		else if (const asCTypedefType* Td = CastToTypedefType(Type)) Typedefs.Add(Td);
		else if (const asCCallableType* Cb = CastToCallableType(Type)) Callables.Add(Cb);
		else if (const asCObjectType* Obj = CastToObjectType(Type))
		{
			if (Obj->GetTemplateDefinition()) ScriptTemplates.Add(Obj);
			else Objects.Add(Obj);
		}
		else
		{
			return asEDefinitionsCodecStatus::UnsupportedEntity;
		}
	}

	// 2. Enums
	WriteU32(Body, static_cast<uint32>(Enums.Num()));
	for (const asCEnumType* Enum : Enums)
	{
		WriteU32(Body, Tables.InternKey(Enum->GetStableKey()));
		WriteU32(Body, Tables.InternString(Enum->name));
		WriteU32(Body, Tables.InternString(Enum->nameSpace ? Enum->nameSpace->name : asCString()));
		WriteU8(Body, static_cast<uint8>(Enum->GetDeclarationKind()));
		WriteU32(Body, Enum->GetDeclarationOwner() ? Tables.InternKey(Enum->GetDeclarationOwner()->GetStableKey()) : CodecInvalidIndex);
		WriteU32(Body, Enum->enumValues.GetLength());
		for (asUINT i = 0; i < Enum->enumValues.GetLength(); ++i)
		{
			WriteU32(Body, Tables.InternString(Enum->enumValues[i]->name));
			WriteI32(Body, Enum->enumValues[i]->value);
		}
	}

	// 3. Typedefs
	WriteU32(Body, static_cast<uint32>(Typedefs.Num()));
	for (const asCTypedefType* Td : Typedefs)
	{
		WriteU32(Body, Tables.InternKey(Td->GetStableKey()));
		WriteU32(Body, Tables.InternString(Td->name));
		WriteU32(Body, Tables.InternString(Td->nameSpace ? Td->nameSpace->name : asCString()));
		WriteU8(Body, static_cast<uint8>(Td->GetDeclarationKind()));
		WriteU32(Body, Td->GetDeclarationOwner() ? Tables.InternKey(Td->GetDeclarationOwner()->GetStableKey()) : CodecInvalidIndex);
		WriteDataType(Body, EncodeDataType(Td->aliasForType, Tables, Definitions, HostTemplates, RecordedHostTemplates));
	}

	// 4. Callables
	WriteU32(Body, static_cast<uint32>(Callables.Num()));
	for (const asCCallableType* Cb : Callables)
	{
		WriteU32(Body, Tables.InternKey(Cb->GetStableKey()));
		WriteU32(Body, Tables.InternString(Cb->name));
		WriteU32(Body, Tables.InternString(Cb->nameSpace ? Cb->nameSpace->name : asCString()));
		WriteU8(Body, static_cast<uint8>(Cb->GetDeclarationKind()));
		WriteU32(Body, Cb->GetDeclarationOwner() ? Tables.InternKey(Cb->GetDeclarationOwner()->GetStableKey()) : CodecInvalidIndex);
		WriteU32(Body, Cb->callableSignature ? Tables.InternKey(Cb->callableSignature->GetStableKey()) : CodecInvalidIndex);
		WriteU32(Body, Cb->sourceValueParameterBorrows.GetLength());
		for (asUINT i = 0; i < Cb->sourceValueParameterBorrows.GetLength(); ++i)
		{
			WriteU8(Body, Cb->sourceValueParameterBorrows[i] ? 1 : 0);
		}
		WriteU8(Body, static_cast<uint8>(Cb->GetStorageKind()));
		WriteU32(Body, Cb->GetNativeStorageSize());
		WriteU32(Body, Cb->GetNativeStorageAlignment());
	}

	// 5. Object Types (non-template-instance)
	WriteU32(Body, static_cast<uint32>(Objects.Num()));
	for (const asCObjectType* Obj : Objects)
	{
		WriteU32(Body, Tables.InternKey(Obj->GetStableKey()));
		WriteU32(Body, Tables.InternString(Obj->name));
		WriteU32(Body, Tables.InternString(Obj->nameSpace ? Obj->nameSpace->name : asCString()));
		WriteU64(Body, Obj->flags);
		WriteU8(Body, static_cast<uint8>(Obj->GetDeclarationKind()));
		WriteU32(Body, Obj->GetGenericArity());
		WriteU32(Body, Obj->GetDeclarationOwner() ? Tables.InternKey(Obj->GetDeclarationOwner()->GetStableKey()) : CodecInvalidIndex);
		WriteU8(Body, Definitions.HasValueTypeTag(*Obj) ? 1 : 0);
		WriteU8(Body, Obj->isInterfaceDeclaration ? 1 : 0);
		WriteU32(Body, Obj->derivedFrom ? Tables.InternKey(Obj->derivedFrom->GetStableKey()) : CodecInvalidIndex);
		WriteI32(Body, Obj->size);
		WriteU32(Body, static_cast<uint32>(Obj->alignment));
		WriteU8(Body, Obj->HasFixedTemplateLayout() ? 1 : 0);
		WriteI32(Body, Obj->basePropertyOffset);

		WriteU32(Body, Obj->interfaces.GetLength());
		for (asUINT i = 0; i < Obj->interfaces.GetLength(); ++i)
		{
			WriteU32(Body, Obj->interfaces[i] ? Tables.InternKey(Obj->interfaces[i]->GetStableKey()) : CodecInvalidIndex);
		}

		WriteU32(Body, Obj->childCallableTypes.GetLength());
		for (asUINT i = 0; i < Obj->childCallableTypes.GetLength(); ++i)
		{
			WriteU32(Body, Obj->childCallableTypes[i] ? Tables.InternKey(Obj->childCallableTypes[i]->GetStableKey()) : CodecInvalidIndex);
		}

		WriteU32(Body, Obj->accessSpecifiers.GetLength());
		for (asUINT i = 0; i < Obj->accessSpecifiers.GetLength(); ++i)
		{
			const asSAccessSpecifier* Spec = Obj->accessSpecifiers[i];
			WriteU32(Body, Tables.InternString(Spec->name));
			const uint8 SpecFlags = (Spec->bIsPrivate ? 1u : 0u)
				| (Spec->bIsProtected ? 2u : 0u)
				| (Spec->bAnyReadOnly ? 4u : 0u)
				| (Spec->bAnyEditDefaults ? 8u : 0u);
			WriteU8(Body, SpecFlags);
			WriteU32(Body, Spec->permissions.GetLength());
			for (asUINT p = 0; p < Spec->permissions.GetLength(); ++p)
			{
				const asSAccessPermission& Perm = Spec->permissions[p];
				WriteU32(Body, Tables.InternString(Perm.accessName));
				const uint8 PermFlags = (Perm.bInherited ? 1u : 0u)
					| (Perm.bReadOnly ? 2u : 0u)
					| (Perm.bEditDefaults ? 4u : 0u);
				WriteU8(Body, PermFlags);
			}
		}

		WriteU32(Body, Obj->localProperties.GetLength());
		for (asUINT i = 0; i < Obj->localProperties.GetLength(); ++i)
		{
			const asCObjectProperty* Prop = Obj->localProperties[i];
			WriteU32(Body, Tables.InternString(Prop->name));
			WriteDataType(Body, EncodeDataType(Prop->type, Tables, Definitions, HostTemplates, RecordedHostTemplates));
			const uint8 PropFlags = (Prop->isPrivate ? 1u : 0u)
				| (Prop->isProtected ? 2u : 0u)
				| (Prop->isNativeAddress ? 4u : 0u)
				| (Prop->isCompositeIndirect ? 8u : 0u);
			WriteU8(Body, PropFlags);
			WriteU32(Body, Prop->accessSpecifier ? Tables.InternString(Prop->accessSpecifier->name) : CodecInvalidIndex);
			WriteI32(Body, Prop->byteOffset);
			WriteU8(Body, static_cast<uint8>(Prop->nativeAddressMode));
			WriteU8(Body, Prop->nativeStorageByteSize);
			WriteI32(Body, Prop->compositeOffset);
		}

		WriteU32(Body, Obj->metadataBehaviours.GetLength());
		for (asUINT i = 0; i < Obj->metadataBehaviours.GetLength(); ++i)
		{
			WriteU32(Body, static_cast<uint32>(Obj->metadataBehaviours[i].kind));
			WriteU32(Body, Obj->metadataBehaviours[i].function
				? Tables.InternKey(Obj->metadataBehaviours[i].function->GetStableKey())
				: CodecInvalidIndex);
		}
	}

	// 6. Script-owned Template Instances
	WriteU32(Body, static_cast<uint32>(ScriptTemplates.Num()));
	for (const asCObjectType* Tpl : ScriptTemplates)
	{
		WriteU32(Body, Tables.InternKey(Tpl->GetStableKey()));
		WriteU32(Body, Tables.InternKey(Tpl->GetTemplateDefinition()->GetStableKey()));
		WriteU32(Body, Tpl->templateSubTypes.GetLength());
		for (asUINT i = 0; i < Tpl->templateSubTypes.GetLength(); ++i)
		{
			WriteDataType(Body, EncodeDataType(Tpl->templateSubTypes[i], Tables, Definitions, HostTemplates, RecordedHostTemplates));
		}
	}

	// 7. Functions
	const TConstArrayView<asCScriptFunction*> Funcs = Definitions.GetFunctions();
	WriteU32(Body, static_cast<uint32>(Funcs.Num()));
	for (const asCScriptFunction* Fn : Funcs)
	{
		if (!Fn) return asEDefinitionsCodecStatus::UnsupportedEntity;
		WriteU32(Body, Tables.InternKey(Fn->GetStableKey()));
		WriteU32(Body, Tables.InternString(Fn->name));
		WriteU32(Body, Tables.InternString(Fn->nameSpace ? Fn->nameSpace->name : asCString()));
		WriteU8(Body, static_cast<uint8>(Fn->funcType));
		WriteU8(Body, Fn->IsMetadataCallableSignature() ? 1 : 0);
		WriteU32(Body, Fn->objectType ? Tables.InternKey(Fn->objectType->GetStableKey()) : CodecInvalidIndex);
		WriteU8(Body, static_cast<uint8>(Fn->GetDeclarationKind()));
		WriteU32(Body, Fn->genericArity);
		WriteU32(Body, Fn->declarationOwner ? Tables.InternKey(Fn->declarationOwner->GetStableKey()) : CodecInvalidIndex);
		WriteU8(Body, Fn->IsMetadataStatic() ? 1 : 0);
		WriteU8(Body, Fn->IsMetadataLocal() ? 1 : 0);
		WriteU32(Body, Fn->traits.traits);
		WriteU32(Body, (Fn->objectType && Fn->accessSpecifier)
			? Tables.InternString(Fn->accessSpecifier->name)
			: CodecInvalidIndex);

		WriteDataType(Body, EncodeDataType(Fn->returnType, Tables, Definitions, HostTemplates, RecordedHostTemplates));
		const asUINT ParamCount = Fn->parameterTypes.GetLength();
		WriteU32(Body, ParamCount);
		for (asUINT i = 0; i < ParamCount; ++i)
		{
			const asCString ParamName = i < Fn->parameterNames.GetLength() ? Fn->parameterNames[i] : asCString();
			WriteU32(Body, Tables.InternString(ParamName));
			WriteDataType(Body, EncodeDataType(Fn->parameterTypes[i], Tables, Definitions, HostTemplates, RecordedHostTemplates));
			WriteU32(Body, i < Fn->inOutFlags.GetLength() ? static_cast<uint32>(Fn->inOutFlags[i]) : static_cast<uint32>(asTM_NONE));
			const asCString* DefArg = i < Fn->defaultArgs.GetLength() ? Fn->defaultArgs[i] : nullptr;
			WriteU32(Body, DefArg ? Tables.InternString(*DefArg) : CodecInvalidIndex);
		}

		WriteU32(Body, Fn->sourceValueParameterBorrows.GetLength());
		for (asUINT i = 0; i < Fn->sourceValueParameterBorrows.GetLength(); ++i)
		{
			WriteU8(Body, Fn->sourceValueParameterBorrows[i] ? 1 : 0);
		}
	}

	// 8. Globals
	const TConstArrayView<asCGlobalProperty*> Globals = Definitions.GetGlobals();
	WriteU32(Body, static_cast<uint32>(Globals.Num()));
	for (const asCGlobalProperty* G : Globals)
	{
		if (!G) return asEDefinitionsCodecStatus::UnsupportedEntity;
		WriteU32(Body, Tables.InternKey(G->GetStableKey()));
		WriteU32(Body, Tables.InternKey(G->metadataTypeUseKey));
		WriteU32(Body, Tables.InternString(G->name));
		WriteU32(Body, Tables.InternString(G->nameSpace ? G->nameSpace->name : asCString()));
		WriteDataType(Body, EncodeDataType(G->type, Tables, Definitions, HostTemplates, RecordedHostTemplates));
		WriteU8(Body, G->HasScriptStorage() ? 1 : 0);
		WriteU8(Body, G->isPureConstant ? 1 : 0);
		WriteU64(Body, G->isPureConstant ? G->storage : 0);
		const asCScriptFunction* InitFn = Definitions.GetGlobalInitializer(*G);
		WriteU32(Body, InitFn ? Tables.InternKey(InitFn->GetStableKey()) : CodecInvalidIndex);
	}

	// Assemble Payload = STRTAB + KEYTAB + HostTemplates + Body
	TArray<uint8> Payload;
	Payload.Reserve(Body.Num() + Tables.Strings.Num() * 16 + Tables.Keys.Num() * 32 + 256);

	WriteU32(Payload, static_cast<uint32>(Tables.Strings.Num()));
	for (const asCString& Str : Tables.Strings)
	{
		const uint32 Len = static_cast<uint32>(Str.GetLength());
		WriteU32(Payload, Len);
		if (Len > 0)
		{
			Payload.Append(reinterpret_cast<const uint8*>(Str.AddressOf()), Len);
		}
	}

	WriteU32(Payload, static_cast<uint32>(Tables.Keys.Num()));
	for (const asSStableKey& Key : Tables.Keys)
	{
		const TConstArrayView<uint8> KeyBytes = Key.GetBytes();
		Payload.Append(KeyBytes.GetData(), KeyBytes.Num());
	}

	WriteU32(Payload, static_cast<uint32>(HostTemplates.Num()));
	for (const FEncodedTemplateSpec& Spec : HostTemplates)
	{
		WriteU32(Payload, Spec.TypeUseKeyIdx);
		WriteU32(Payload, Spec.TemplateDefKeyIdx);
		WriteU32(Payload, static_cast<uint32>(Spec.Args.Num()));
		for (const FEncodedDataType& Arg : Spec.Args)
		{
			WriteDataType(Payload, Arg);
		}
	}

	Payload.Append(Body);

	const asSFingerprintDigest PayloadHash = ComputeBlake3Digest(Payload);

	// Final Output = Magic(4) + Version(2) + Reserved(2) + Blake3(32) + Payload
	OutBytes.Reserve(40 + Payload.Num());
	OutBytes.Append(MagicBytes, 4);
	WriteU16(OutBytes, CurrentVersion);
	WriteU16(OutBytes, 0);
	OutBytes.Append(PayloadHash.GetBytes().GetData(), 32);
	OutBytes.Append(Payload);

	if (OutSummary)
	{
		OutSummary->InterfaceHash = PayloadHash;
		OutSummary->TopLevelSymbolNames.Reset();
		OutSummary->SymbolContractDigests.Reset();

		TSet<FString> SeenNames;
		for (asCTypeInfo* Type : Definitions.GetTypes())
		{
			if (!Type) continue;
			if (const asCObjectType* Obj = CastToObjectType(Type))
			{
				if (Obj->GetTemplateDefinition()) continue;
			}
			if (Type->GetDeclarationOwner() == nullptr)
			{
				const FString FullName = FormatQualifiedTopLevelName(
					Type->nameSpace ? Type->nameSpace->name.AddressOf() : "", Type->name.AddressOf());
				if (!FullName.IsEmpty() && !SeenNames.Contains(FullName))
				{
					SeenNames.Add(FullName);
					OutSummary->TopLevelSymbolNames.Add(FullName);
				}
			}

			FBlake3 SymHash;
			SymHash.Update(Type->GetStableKey().GetBytes().GetData(), 32);
			SymHash.Update(&Type->flags, sizeof(Type->flags));
			asSSchemaHash Schema;
			asSLayoutHash Layout;
			if (Definitions.TryGetSchemaHash(*Type, Schema) == asEFingerprintStatus::Succeeded)
			{
				SymHash.Update(Schema.Digest.GetBytes().GetData(), 32);
			}
			if (Definitions.TryGetLayoutHash(*Type, Layout) == asEFingerprintStatus::Succeeded)
			{
				SymHash.Update(Layout.Digest.GetBytes().GetData(), 32);
			}
			asSFingerprintDigest SymDigest;
			const FBlake3Hash Final = SymHash.Finalize();
			asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Final.GetBytes(), 32), SymDigest);
			OutSummary->SymbolContractDigests.Add(Type->GetStableKey(), SymDigest);
		}

		for (asCScriptFunction* Fn : Definitions.GetFunctions())
		{
			if (!Fn || Fn->IsMetadataCallableSignature()) continue;
			if (Fn->objectType == nullptr && !Fn->traits.GetTrait(asTRAIT_GENERATED_FUNCTION))
			{
				const FString FullName = FormatQualifiedTopLevelName(
					Fn->nameSpace ? Fn->nameSpace->name.AddressOf() : "", Fn->name.AddressOf());
				if (!FullName.IsEmpty())
				{
					// Preserve multiplicity so adding/removing an overload changes DeltaTopLevelNames.
					OutSummary->TopLevelSymbolNames.Add(FullName);
				}
			}

			FBlake3 SymHash;
			SymHash.Update(Fn->GetStableKey().GetBytes().GetData(), 32);
			SymHash.Update(&Fn->traits.traits, sizeof(Fn->traits.traits));
			HashDataTypeCanonical(SymHash, Fn->returnType);
			const uint32 ParamCount = Fn->parameterTypes.GetLength();
			SymHash.Update(&ParamCount, sizeof(ParamCount));
			for (asUINT i = 0; i < ParamCount; ++i)
			{
				HashDataTypeCanonical(SymHash, Fn->parameterTypes[i]);
				const uint32 Mode = static_cast<uint32>(Fn->inOutFlags[i]);
				SymHash.Update(&Mode, sizeof(Mode));
				if (i < Fn->defaultArgs.GetLength() && Fn->defaultArgs[i])
				{
					SymHash.Update(Fn->defaultArgs[i]->AddressOf(), Fn->defaultArgs[i]->GetLength());
				}
			}
			asSFingerprintDigest SymDigest;
			const FBlake3Hash Final = SymHash.Finalize();
			asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Final.GetBytes(), 32), SymDigest);
			OutSummary->SymbolContractDigests.Add(Fn->GetStableKey(), SymDigest);
		}

		for (asCGlobalProperty* G : Definitions.GetGlobals())
		{
			if (!G) continue;
			const FString FullName = FormatQualifiedTopLevelName(
				G->nameSpace ? G->nameSpace->name.AddressOf() : "", G->name.AddressOf());
			if (!FullName.IsEmpty() && !SeenNames.Contains(FullName))
			{
				SeenNames.Add(FullName);
				OutSummary->TopLevelSymbolNames.Add(FullName);
			}

			FBlake3 SymHash;
			SymHash.Update(G->GetStableKey().GetBytes().GetData(), 32);
			HashDataTypeCanonical(SymHash, G->type);
			const uint8 ConstFlag = G->isPureConstant ? 1u : 0u;
			SymHash.Update(&ConstFlag, 1);
			if (G->isPureConstant)
			{
				SymHash.Update(&G->storage, sizeof(G->storage));
			}
			asSFingerprintDigest SymDigest;
			const FBlake3Hash Final = SymHash.Finalize();
			asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Final.GetBytes(), 32), SymDigest);
			OutSummary->SymbolContractDigests.Add(G->GetStableKey(), SymDigest);
		}

		OutSummary->TopLevelSymbolNames.Sort();
	}

	return asEDefinitionsCodecStatus::Succeeded;
}

asEDefinitionsCodecStatus asCDefinitionsCodec::Decode(
	TConstArrayView<uint8> Bytes,
	TConstArrayView<asCDefinitions*> Dependencies,
	TUniquePtr<asCDefinitions>& OutDefinitions,
	FString* OutErrorDetail)
{
	auto FailBuildAt = [&](int32 Line) -> asEDefinitionsCodecStatus
	{
		if (OutErrorDetail)
		{
			*OutErrorDetail = FString::Printf(TEXT("as_definitions_codec.cpp:%d"), Line);
		}
		return asEDefinitionsCodecStatus::DefinitionBuildFailed;
	};
	OutDefinitions.Reset();

	if (Bytes.Num() < 40)
	{
		return asEDefinitionsCodecStatus::Truncated;
	}
	if (FMemory::Memcmp(Bytes.GetData(), MagicBytes, 4) != 0)
	{
		return asEDefinitionsCodecStatus::BadMagic;
	}

	FByteReader Reader{ Bytes, 4 };
	uint16 Version = 0;
	uint16 Reserved = 0;
	uint8 ExpectedHashRaw[32] = {};
	if (!Reader.ReadU16(Version) || !Reader.ReadU16(Reserved) || !Reader.ReadRaw(ExpectedHashRaw, 32))
	{
		return asEDefinitionsCodecStatus::Truncated;
	}
	if (Version != CurrentVersion || Reserved != 0)
	{
		return asEDefinitionsCodecStatus::UnknownVersion;
	}

	asSFingerprintDigest ExpectedHash;
	if (!asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(ExpectedHashRaw, 32), ExpectedHash))
	{
		return asEDefinitionsCodecStatus::CorruptChecksum;
	}
	const TConstArrayView<uint8> PayloadView(Bytes.GetData() + 40, Bytes.Num() - 40);
	const asSFingerprintDigest ActualHash = ComputeBlake3Digest(PayloadView);
	if (ExpectedHash != ActualHash)
	{
		return asEDefinitionsCodecStatus::CorruptChecksum;
	}

	// 1. Read STRTAB
	uint32 StringCount = 0;
	if (!Reader.ReadU32(StringCount)) return asEDefinitionsCodecStatus::Truncated;
	if (StringCount > MaxStringTableCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<asCString> StringTable;
	StringTable.Reserve(static_cast<int32>(StringCount));
	for (uint32 i = 0; i < StringCount; ++i)
	{
		uint32 Len = 0;
		if (!Reader.ReadU32(Len)) return asEDefinitionsCodecStatus::Truncated;
		if (Len > MaxStringByteLength) return asEDefinitionsCodecStatus::Overflow;
		if (!Reader.HasBytes(static_cast<int32>(Len))) return asEDefinitionsCodecStatus::Truncated;
		asCString Str;
		if (Len > 0)
		{
			Str.Assign(reinterpret_cast<const char*>(Reader.Bytes.GetData() + Reader.Cursor), Len);
			Reader.Cursor += static_cast<int32>(Len);
		}
		StringTable.Add(MoveTemp(Str));
	}

	// 2. Read KEYTAB
	uint32 KeyCount = 0;
	if (!Reader.ReadU32(KeyCount)) return asEDefinitionsCodecStatus::Truncated;
	if (KeyCount > MaxKeyTableCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<asSStableKey> KeyTable;
	KeyTable.Reserve(static_cast<int32>(KeyCount));
	for (uint32 i = 0; i < KeyCount; ++i)
	{
		uint8 RawKey[asSStableKey::ByteCount] = {};
		if (!Reader.ReadRaw(RawKey, asSStableKey::ByteCount)) return asEDefinitionsCodecStatus::Truncated;
		asSStableKey Key;
		if (!asSStableKey::TryCreate(TConstArrayView<uint8>(RawKey, asSStableKey::ByteCount), Key))
		{
			return asEDefinitionsCodecStatus::CorruptChecksum;
		}
		KeyTable.Add(Key);
	}

	auto GetStr = [&](uint32 Idx, const char*& OutStr) -> bool
	{
		if (Idx >= static_cast<uint32>(StringTable.Num())) return false;
		OutStr = StringTable[Idx].AddressOf();
		return true;
	};
	auto GetKey = [&](uint32 Idx, asSStableKey& OutKey) -> bool
	{
		if (Idx >= static_cast<uint32>(KeyTable.Num())) return false;
		OutKey = KeyTable[Idx];
		return true;
	};

	// 3. Read HostTemplates list (defer materialization until after script type shells exist,
	//    since e.g. TArray<MyScriptStruct> references a script type owned by this Set).
	uint32 HostTemplateCount = 0;
	if (!Reader.ReadU32(HostTemplateCount)) return asEDefinitionsCodecStatus::Truncated;
	if (HostTemplateCount > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<FEncodedTemplateSpec> HostTemplates;
	HostTemplates.Reserve(static_cast<int32>(HostTemplateCount));
	for (uint32 i = 0; i < HostTemplateCount; ++i)
	{
		FEncodedTemplateSpec Spec;
		uint32 ArgCount = 0;
		if (!Reader.ReadU32(Spec.TypeUseKeyIdx) || !Reader.ReadU32(Spec.TemplateDefKeyIdx) || !Reader.ReadU32(ArgCount))
			return asEDefinitionsCodecStatus::Truncated;
		if (ArgCount > 64) return asEDefinitionsCodecStatus::Overflow;
		Spec.Args.Reserve(static_cast<int32>(ArgCount));
		for (uint32 a = 0; a < ArgCount; ++a)
		{
			FEncodedDataType Arg;
			if (!ReadDataType(Reader, Arg)) return asEDefinitionsCodecStatus::Truncated;
			Spec.Args.Add(Arg);
		}
		HostTemplates.Add(MoveTemp(Spec));
	}

	// 4. Read Options & create asCDefinitions
	asSDefinitionOptions Opts;
	uint8 Float64 = 0, ExpandArray = 0, KindByte = 0;
	uint32 ProfileIdx = 0;
	if (!Reader.ReadU8(Float64) || !Reader.ReadU8(ExpandArray) || !Reader.ReadU32(Opts.PointerByteSize)
		|| !Reader.ReadU32(ProfileIdx) || !Reader.ReadU8(KindByte))
	{
		return asEDefinitionsCodecStatus::Truncated;
	}
	const char* ProfileStr = nullptr;
	if (!GetStr(ProfileIdx, ProfileStr)) return asEDefinitionsCodecStatus::Overflow;
	Opts.FloatIsFloat64 = (Float64 != 0);
	Opts.ExpandDefaultArrayToTemplate = (ExpandArray != 0);
	Opts.TargetProfile = ProfileStr;
	Opts.Kind = static_cast<asETypeInfoKind>(KindByte);

	TUniquePtr<asCDefinitions> Set = asCDefinitions::Create(Opts);
	if (!Set) return FailBuildAt(__LINE__);
	Set->bRestoredFromVerifiedCodec = true;

	TSharedPtr<const asCTypeContext, ESPMode::ThreadSafe> ParentContext;
	for (asCDefinitions* Dep : Dependencies)
	{
		if (Dep)
		{
			if (!ParentContext.IsValid() && Dep->GetIdentityContext().IsValid())
			{
				ParentContext = Dep->GetIdentityContext();
			}
			if (Set->AddDependency(Dep) != asEDefinitionResult::Succeeded)
			{
				return FailBuildAt(__LINE__);
			}
		}
	}
	if (ParentContext.IsValid())
	{
		// Always wrap parent identity registry in a child context so decoding never mutates Host registry.
		TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> ChildContext =
			MakeShared<asCTypeContext, ESPMode::ThreadSafe>(
				ParentContext->GetOptions(),
				MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(ParentContext->GetIdentityRegistryOwner()));
		Set->SetIdentityContext(ChildContext);
	}
	else
	{
		asSTypeContextOptions CtxOpts;
		CtxOpts.FloatIsFloat64 = Opts.FloatIsFloat64;
		CtxOpts.ExpandDefaultArrayToTemplate = Opts.ExpandDefaultArrayToTemplate;
		CtxOpts.PointerByteSize = Opts.PointerByteSize;
		CtxOpts.TargetProfile = UTF8_TO_TCHAR(Opts.TargetProfile.AddressOf());
		TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> FreshContext =
			MakeShared<asCTypeContext, ESPMode::ThreadSafe>(CtxOpts);
		Set->SetIdentityContext(FreshContext);
	}

	// Parse all entity records from stream first into local structs, then build in two passes
	// (Pass 1: type/function shells; Pass 2: relationships, fields, signatures, globals, finalize).
	struct FEnumRec { uint32 KeyIdx, NameIdx, NsIdx, DeclOwnerIdx; uint8 DeclKind; TArray<TPair<uint32, int32>> Values; };
	struct FTypedefRec { uint32 KeyIdx, NameIdx, NsIdx, DeclOwnerIdx; uint8 DeclKind; FEncodedDataType Alias; };
	struct FCallableRec { uint32 KeyIdx, NameIdx, NsIdx, DeclOwnerIdx, SigKeyIdx, NativeSize, NativeAlign; uint8 DeclKind, StorageKind; TArray<uint8> Borrows; };
	struct FAccessPermRec { uint32 NameIdx; uint8 Flags; };
	struct FAccessSpecRec { uint32 NameIdx; uint8 Flags; TArray<FAccessPermRec> Perms; };
	struct FPropRec { uint32 NameIdx, AccessNameIdx; uint8 Flags, NativeAddressMode = 0, NativeStorageByteSize = 0; int32 ByteOffset = 0, CompositeOffset = 0; FEncodedDataType Type; };
	struct FBehavRec { uint32 Kind, FnKeyIdx; };
	struct FObjectRec
	{
		uint32 KeyIdx, NameIdx, NsIdx, GenericArity, DeclOwnerIdx, BaseKeyIdx;
		uint64 Flags;
		uint8 DeclKind, HasValueTag, IsInterface, HasFixedTemplateLayout = 0;
		int32 FinalSize = -1;
		uint32 Alignment = 0;
		int32 BasePropertyOffset = 0;
		TArray<uint32> InterfaceKeys;
		TArray<uint32> ChildCallableKeys;
		TArray<FAccessSpecRec> AccessSpecs;
		TArray<FPropRec> Props;
		TArray<FBehavRec> Behaviours;
	};
	struct FParamRec { uint32 NameIdx, Flags, DefArgIdx; FEncodedDataType Type; };
	struct FFuncRec
	{
		uint32 KeyIdx, NameIdx, NsIdx, OwnerTypeIdx, GenericArity, DeclOwnerIdx, Traits, AccessNameIdx;
		uint8 FuncType, IsCallableSig, DeclKind, IsStatic, IsLocal;
		FEncodedDataType RetType;
		TArray<FParamRec> Params;
		TArray<uint8> Borrows;
	};
	struct FGlobalRec
	{
		uint32 KeyIdx, TypeUseKeyIdx, NameIdx, NsIdx, InitFnKeyIdx;
		uint8 HasScriptStorage, IsPureConstant;
		uint64 ConstantValue;
		FEncodedDataType Type;
	};

	uint32 Count = 0;

	// Enums
	if (!Reader.ReadU32(Count)) return asEDefinitionsCodecStatus::Truncated;
	if (Count > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<FEnumRec> EnumRecs;
	EnumRecs.Reserve(static_cast<int32>(Count));
	for (uint32 i = 0; i < Count; ++i)
	{
		FEnumRec R;
		uint32 ValCount = 0;
		if (!Reader.ReadU32(R.KeyIdx) || !Reader.ReadU32(R.NameIdx) || !Reader.ReadU32(R.NsIdx)
			|| !Reader.ReadU8(R.DeclKind) || !Reader.ReadU32(R.DeclOwnerIdx) || !Reader.ReadU32(ValCount))
			return asEDefinitionsCodecStatus::Truncated;
		if (ValCount > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
		R.Values.Reserve(static_cast<int32>(ValCount));
		for (uint32 v = 0; v < ValCount; ++v)
		{
			uint32 VName = 0; int32 VVal = 0;
			if (!Reader.ReadU32(VName) || !Reader.ReadI32(VVal)) return asEDefinitionsCodecStatus::Truncated;
			R.Values.Add({ VName, VVal });
		}
		EnumRecs.Add(MoveTemp(R));
	}

	// Typedefs
	if (!Reader.ReadU32(Count)) return asEDefinitionsCodecStatus::Truncated;
	if (Count > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<FTypedefRec> TypedefRecs;
	TypedefRecs.Reserve(static_cast<int32>(Count));
	for (uint32 i = 0; i < Count; ++i)
	{
		FTypedefRec R;
		if (!Reader.ReadU32(R.KeyIdx) || !Reader.ReadU32(R.NameIdx) || !Reader.ReadU32(R.NsIdx)
			|| !Reader.ReadU8(R.DeclKind) || !Reader.ReadU32(R.DeclOwnerIdx) || !ReadDataType(Reader, R.Alias))
			return asEDefinitionsCodecStatus::Truncated;
		TypedefRecs.Add(MoveTemp(R));
	}

	// Callables
	if (!Reader.ReadU32(Count)) return asEDefinitionsCodecStatus::Truncated;
	if (Count > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<FCallableRec> CallableRecs;
	CallableRecs.Reserve(static_cast<int32>(Count));
	for (uint32 i = 0; i < Count; ++i)
	{
		FCallableRec R;
		uint32 BorrowCount = 0;
		if (!Reader.ReadU32(R.KeyIdx) || !Reader.ReadU32(R.NameIdx) || !Reader.ReadU32(R.NsIdx)
			|| !Reader.ReadU8(R.DeclKind) || !Reader.ReadU32(R.DeclOwnerIdx) || !Reader.ReadU32(R.SigKeyIdx)
			|| !Reader.ReadU32(BorrowCount))
			return asEDefinitionsCodecStatus::Truncated;
		if (BorrowCount > 256) return asEDefinitionsCodecStatus::Overflow;
		R.Borrows.SetNumUninitialized(static_cast<int32>(BorrowCount));
		if (!Reader.ReadRaw(R.Borrows.GetData(), static_cast<int32>(BorrowCount))) return asEDefinitionsCodecStatus::Truncated;
		if (!Reader.ReadU8(R.StorageKind) || !Reader.ReadU32(R.NativeSize) || !Reader.ReadU32(R.NativeAlign))
			return asEDefinitionsCodecStatus::Truncated;
		CallableRecs.Add(MoveTemp(R));
	}

	// Objects
	if (!Reader.ReadU32(Count)) return asEDefinitionsCodecStatus::Truncated;
	if (Count > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<FObjectRec> ObjectRecs;
	ObjectRecs.Reserve(static_cast<int32>(Count));
	for (uint32 i = 0; i < Count; ++i)
	{
		FObjectRec R;
		if (!Reader.ReadU32(R.KeyIdx) || !Reader.ReadU32(R.NameIdx) || !Reader.ReadU32(R.NsIdx)
			|| !Reader.ReadU64(R.Flags) || !Reader.ReadU8(R.DeclKind) || !Reader.ReadU32(R.GenericArity)
			|| !Reader.ReadU32(R.DeclOwnerIdx) || !Reader.ReadU8(R.HasValueTag) || !Reader.ReadU8(R.IsInterface)
			|| !Reader.ReadU32(R.BaseKeyIdx) || !Reader.ReadI32(R.FinalSize) || !Reader.ReadU32(R.Alignment)
			|| !Reader.ReadU8(R.HasFixedTemplateLayout) || !Reader.ReadI32(R.BasePropertyOffset))
			return asEDefinitionsCodecStatus::Truncated;

		uint32 SubCount = 0;
		if (!Reader.ReadU32(SubCount) || SubCount > MaxEntityCount) return asEDefinitionsCodecStatus::Truncated;
		R.InterfaceKeys.SetNum(static_cast<int32>(SubCount));
		for (uint32 k = 0; k < SubCount; ++k) if (!Reader.ReadU32(R.InterfaceKeys[k])) return asEDefinitionsCodecStatus::Truncated;

		if (!Reader.ReadU32(SubCount) || SubCount > MaxEntityCount) return asEDefinitionsCodecStatus::Truncated;
		R.ChildCallableKeys.SetNum(static_cast<int32>(SubCount));
		for (uint32 k = 0; k < SubCount; ++k) if (!Reader.ReadU32(R.ChildCallableKeys[k])) return asEDefinitionsCodecStatus::Truncated;

		if (!Reader.ReadU32(SubCount) || SubCount > MaxEntityCount) return asEDefinitionsCodecStatus::Truncated;
		R.AccessSpecs.Reserve(static_cast<int32>(SubCount));
		for (uint32 k = 0; k < SubCount; ++k)
		{
			FAccessSpecRec A;
			uint32 PermCount = 0;
			if (!Reader.ReadU32(A.NameIdx) || !Reader.ReadU8(A.Flags) || !Reader.ReadU32(PermCount))
				return asEDefinitionsCodecStatus::Truncated;
			if (PermCount > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
			A.Perms.Reserve(static_cast<int32>(PermCount));
			for (uint32 p = 0; p < PermCount; ++p)
			{
				FAccessPermRec P;
				if (!Reader.ReadU32(P.NameIdx) || !Reader.ReadU8(P.Flags)) return asEDefinitionsCodecStatus::Truncated;
				A.Perms.Add(P);
			}
			R.AccessSpecs.Add(MoveTemp(A));
		}

		if (!Reader.ReadU32(SubCount) || SubCount > MaxEntityCount) return asEDefinitionsCodecStatus::Truncated;
		R.Props.Reserve(static_cast<int32>(SubCount));
		for (uint32 k = 0; k < SubCount; ++k)
		{
			FPropRec P;
			if (!Reader.ReadU32(P.NameIdx) || !ReadDataType(Reader, P.Type)
				|| !Reader.ReadU8(P.Flags) || !Reader.ReadU32(P.AccessNameIdx)
				|| !Reader.ReadI32(P.ByteOffset) || !Reader.ReadU8(P.NativeAddressMode)
				|| !Reader.ReadU8(P.NativeStorageByteSize) || !Reader.ReadI32(P.CompositeOffset))
				return asEDefinitionsCodecStatus::Truncated;
			R.Props.Add(MoveTemp(P));
		}

		if (!Reader.ReadU32(SubCount) || SubCount > MaxEntityCount) return asEDefinitionsCodecStatus::Truncated;
		R.Behaviours.Reserve(static_cast<int32>(SubCount));
		for (uint32 k = 0; k < SubCount; ++k)
		{
			FBehavRec B;
			if (!Reader.ReadU32(B.Kind) || !Reader.ReadU32(B.FnKeyIdx)) return asEDefinitionsCodecStatus::Truncated;
			R.Behaviours.Add(B);
		}
		ObjectRecs.Add(MoveTemp(R));
	}

	// Script Templates
	if (!Reader.ReadU32(Count)) return asEDefinitionsCodecStatus::Truncated;
	if (Count > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<FEncodedTemplateSpec> ScriptTemplateRecs;
	ScriptTemplateRecs.Reserve(static_cast<int32>(Count));
	for (uint32 i = 0; i < Count; ++i)
	{
		FEncodedTemplateSpec Spec;
		uint32 ArgCount = 0;
		if (!Reader.ReadU32(Spec.TypeUseKeyIdx) || !Reader.ReadU32(Spec.TemplateDefKeyIdx) || !Reader.ReadU32(ArgCount))
			return asEDefinitionsCodecStatus::Truncated;
		if (ArgCount > 64) return asEDefinitionsCodecStatus::Overflow;
		Spec.Args.Reserve(static_cast<int32>(ArgCount));
		for (uint32 a = 0; a < ArgCount; ++a)
		{
			FEncodedDataType Arg;
			if (!ReadDataType(Reader, Arg)) return asEDefinitionsCodecStatus::Truncated;
			Spec.Args.Add(Arg);
		}
		ScriptTemplateRecs.Add(MoveTemp(Spec));
	}

	// Functions
	if (!Reader.ReadU32(Count)) return asEDefinitionsCodecStatus::Truncated;
	if (Count > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<FFuncRec> FuncRecs;
	FuncRecs.Reserve(static_cast<int32>(Count));
	for (uint32 i = 0; i < Count; ++i)
	{
		FFuncRec R;
		uint32 ParamCount = 0, BorrowCount = 0;
		if (!Reader.ReadU32(R.KeyIdx) || !Reader.ReadU32(R.NameIdx) || !Reader.ReadU32(R.NsIdx)
			|| !Reader.ReadU8(R.FuncType) || !Reader.ReadU8(R.IsCallableSig) || !Reader.ReadU32(R.OwnerTypeIdx)
			|| !Reader.ReadU8(R.DeclKind) || !Reader.ReadU32(R.GenericArity) || !Reader.ReadU32(R.DeclOwnerIdx)
			|| !Reader.ReadU8(R.IsStatic) || !Reader.ReadU8(R.IsLocal) || !Reader.ReadU32(R.Traits)
			|| !Reader.ReadU32(R.AccessNameIdx) || !ReadDataType(Reader, R.RetType) || !Reader.ReadU32(ParamCount))
			return asEDefinitionsCodecStatus::Truncated;
		if (ParamCount > 256) return asEDefinitionsCodecStatus::Overflow;
		R.Params.Reserve(static_cast<int32>(ParamCount));
		for (uint32 p = 0; p < ParamCount; ++p)
		{
			FParamRec P;
			if (!Reader.ReadU32(P.NameIdx) || !ReadDataType(Reader, P.Type)
				|| !Reader.ReadU32(P.Flags) || !Reader.ReadU32(P.DefArgIdx))
				return asEDefinitionsCodecStatus::Truncated;
			R.Params.Add(MoveTemp(P));
		}
		if (!Reader.ReadU32(BorrowCount) || BorrowCount > 256) return asEDefinitionsCodecStatus::Truncated;
		R.Borrows.SetNumUninitialized(static_cast<int32>(BorrowCount));
		if (!Reader.ReadRaw(R.Borrows.GetData(), static_cast<int32>(BorrowCount))) return asEDefinitionsCodecStatus::Truncated;
		FuncRecs.Add(MoveTemp(R));
	}

	// Globals
	if (!Reader.ReadU32(Count)) return asEDefinitionsCodecStatus::Truncated;
	if (Count > MaxEntityCount) return asEDefinitionsCodecStatus::Overflow;
	TArray<FGlobalRec> GlobalRecs;
	GlobalRecs.Reserve(static_cast<int32>(Count));
	for (uint32 i = 0; i < Count; ++i)
	{
		FGlobalRec R;
		if (!Reader.ReadU32(R.KeyIdx) || !Reader.ReadU32(R.TypeUseKeyIdx) || !Reader.ReadU32(R.NameIdx)
			|| !Reader.ReadU32(R.NsIdx) || !ReadDataType(Reader, R.Type) || !Reader.ReadU8(R.HasScriptStorage)
			|| !Reader.ReadU8(R.IsPureConstant) || !Reader.ReadU64(R.ConstantValue) || !Reader.ReadU32(R.InitFnKeyIdx))
			return asEDefinitionsCodecStatus::Truncated;
		GlobalRecs.Add(MoveTemp(R));
	}

	if (Reader.Cursor != Bytes.Num())
	{
		return asEDefinitionsCodecStatus::TrailingData;
	}

	// === Pass 1: Create all Type shells & Function shells ===
	TArray<asCEnumType*> CreatedEnums;
	CreatedEnums.Reserve(EnumRecs.Num());
	for (const FEnumRec& R : EnumRecs)
	{
		asSStableKey Key; const char* Name = nullptr; const char* Ns = nullptr;
		if (!GetKey(R.KeyIdx, Key) || !GetStr(R.NameIdx, Name) || !GetStr(R.NsIdx, Ns))
			return asEDefinitionsCodecStatus::Overflow;
		asCEnumType* Enum = nullptr;
		if (Set->CreateEnumType(Key, Name, Ns, Enum) != asEDefinitionResult::Succeeded || !Enum)
			return FailBuildAt(__LINE__);
		for (const TPair<uint32, int32>& V : R.Values)
		{
			const char* VName = nullptr;
			if (!GetStr(V.Key, VName)) return asEDefinitionsCodecStatus::Overflow;
			if (Set->AddEnumValue(*Enum, VName, V.Value) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
		}
		CreatedEnums.Add(Enum);
	}

	TArray<asCTypedefType*> CreatedTypedefs;
	CreatedTypedefs.Reserve(TypedefRecs.Num());
	for (const FTypedefRec& R : TypedefRecs)
	{
		asSStableKey Key; const char* Name = nullptr; const char* Ns = nullptr;
		if (!GetKey(R.KeyIdx, Key) || !GetStr(R.NameIdx, Name) || !GetStr(R.NsIdx, Ns))
			return asEDefinitionsCodecStatus::Overflow;
		asCTypedefType* Td = nullptr;
		if (Set->CreateTypedefType(Key, Name, Ns, Td) != asEDefinitionResult::Succeeded || !Td)
			return FailBuildAt(__LINE__);
		CreatedTypedefs.Add(Td);
	}

	TArray<asCObjectType*> CreatedObjects;
	CreatedObjects.Reserve(ObjectRecs.Num());
	for (const FObjectRec& R : ObjectRecs)
	{
		asSStableKey Key; const char* Name = nullptr; const char* Ns = nullptr;
		if (!GetKey(R.KeyIdx, Key) || !GetStr(R.NameIdx, Name) || !GetStr(R.NsIdx, Ns))
			return asEDefinitionsCodecStatus::Overflow;
		asCObjectType* Obj = nullptr;
		if (Set->CreateObjectType(Key, Name, Ns, R.Flags, Obj) != asEDefinitionResult::Succeeded || !Obj)
			return FailBuildAt(__LINE__);
		if (R.HasValueTag && Set->EnableValueTypeTag(*Obj) != asEDefinitionResult::Succeeded)
			return FailBuildAt(__LINE__);
		if (R.IsInterface && Set->SetInterfaceDeclaration(*Obj) != asEDefinitionResult::Succeeded)
			return FailBuildAt(__LINE__);
		CreatedObjects.Add(Obj);
	}

	// Create Function shells (including callable signatures before CallableTypes)
	TArray<asCScriptFunction*> CreatedFuncs;
	CreatedFuncs.Reserve(FuncRecs.Num());
	for (const FFuncRec& R : FuncRecs)
	{
		asSStableKey Key; const char* Name = nullptr; const char* Ns = nullptr;
		if (!GetKey(R.KeyIdx, Key) || !GetStr(R.NameIdx, Name) || !GetStr(R.NsIdx, Ns))
			return asEDefinitionsCodecStatus::Overflow;
		asCScriptFunction* Fn = nullptr;
		if (R.IsCallableSig)
		{
			if (Set->CreateCallableSignature(Key, Fn) != asEDefinitionResult::Succeeded || !Fn)
				return FailBuildAt(__LINE__);
		}
		else
		{
			if (Set->CreateFunction(Key, Name, Ns, static_cast<asEFuncType>(R.FuncType), Fn) != asEDefinitionResult::Succeeded || !Fn)
				return FailBuildAt(__LINE__);
		}
		CreatedFuncs.Add(Fn);
	}

	// Create CallableType shells
	TArray<asCCallableType*> CreatedCallables;
	CreatedCallables.Reserve(CallableRecs.Num());
	for (const FCallableRec& R : CallableRecs)
	{
		asSStableKey Key, SigKey; const char* Name = nullptr; const char* Ns = nullptr;
		if (!GetKey(R.KeyIdx, Key) || !GetKey(R.SigKeyIdx, SigKey) || !GetStr(R.NameIdx, Name) || !GetStr(R.NsIdx, Ns))
			return asEDefinitionsCodecStatus::Overflow;
		asCScriptFunction* Sig = Set->FindFunction(SigKey);
		if (!Sig) return FailBuildAt(__LINE__);
		asCCallableType* Cb = nullptr;
		if (Set->CreateCallableType(Key, Name, Ns, *Sig, Cb) != asEDefinitionResult::Succeeded || !Cb)
			return FailBuildAt(__LINE__);
		if (!R.Borrows.IsEmpty())
		{
			Cb->sourceValueParameterBorrows.SetLength(R.Borrows.Num());
			for (int32 b = 0; b < R.Borrows.Num(); ++b) Cb->sourceValueParameterBorrows[b] = (R.Borrows[b] != 0);
		}
		if (static_cast<asECallableStorage>(R.StorageKind) != asECallableStorage::Compact)
		{
			if (Set->SetCallableStorageLayout(*Cb, static_cast<asECallableStorage>(R.StorageKind), R.NativeSize, R.NativeAlign)
				!= asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
		}
		CreatedCallables.Add(Cb);
	}

	// Register decoded nominal type keys into IdentityContext so schema/layout fingerprinting
	// and bytecode linker InternTypeUse() succeed without a live AST registry.
	if (TSharedPtr<const asCTypeContext, ESPMode::ThreadSafe> Ctx = Set->GetIdentityContext())
	{
		asCStableIdentityRegistry& Registry = const_cast<asCTypeContext*>(Ctx.Get())->GetIdentityRegistry();
		auto RegisterNominal = [&](const asCTypeInfo* Type, asETypeDeclKind DeclKind, asUINT GenericArity, uint32 OwnerKeyIdx)
		{
			if (!Type || Type->GetStableKey().IsZero()) return;
			asSNominalTypeDescriptor Desc;
			Desc.StableScope = TEXT("codec-verified");
			Desc.Kind = DeclKind;
			Desc.Name = UTF8_TO_TCHAR(Type->name.AddressOf());
			Desc.GenericArity = GenericArity;
			if (Type->nameSpace && Type->nameSpace->name.GetLength() > 0)
			{
				FString(UTF8_TO_TCHAR(Type->nameSpace->name.AddressOf())).ParseIntoArray(Desc.NamespacePath, TEXT("::"), true);
			}
			if (OwnerKeyIdx != CodecInvalidIndex && OwnerKeyIdx < static_cast<uint32>(KeyTable.Num()))
			{
				Desc.Owner = KeyTable[OwnerKeyIdx];
			}
			Registry.RegisterVerifiedNominalKey(Type->GetStableKey(), Desc);
		};
		for (int32 i = 0; i < CreatedEnums.Num(); ++i)
			RegisterNominal(CreatedEnums[i], static_cast<asETypeDeclKind>(EnumRecs[i].DeclKind), 0, EnumRecs[i].DeclOwnerIdx);
		for (int32 i = 0; i < CreatedTypedefs.Num(); ++i)
			RegisterNominal(CreatedTypedefs[i], static_cast<asETypeDeclKind>(TypedefRecs[i].DeclKind), 0, TypedefRecs[i].DeclOwnerIdx);
		for (int32 i = 0; i < CreatedObjects.Num(); ++i)
			RegisterNominal(CreatedObjects[i], static_cast<asETypeDeclKind>(ObjectRecs[i].DeclKind), ObjectRecs[i].GenericArity, ObjectRecs[i].DeclOwnerIdx);
		for (int32 i = 0; i < CreatedCallables.Num(); ++i)
			RegisterNominal(CreatedCallables[i], static_cast<asETypeDeclKind>(CallableRecs[i].DeclKind), 0, CallableRecs[i].DeclOwnerIdx);
	}

	// Set Object declaration facts and native/fixed-template layouts before instantiating template specializations
	auto ResolveOwnerTypeEarly = [&](uint32 OwnerKeyIdx) -> asCTypeInfo*
	{
		if (OwnerKeyIdx == CodecInvalidIndex) return nullptr;
		asSStableKey Key;
		return GetKey(OwnerKeyIdx, Key) ? FindTypeInSetOrDeps(*Set, Dependencies, Key) : nullptr;
	};
	for (int32 i = 0; i < ObjectRecs.Num(); ++i)
	{
		const FObjectRec& R = ObjectRecs[i];
		asCObjectType* Obj = CreatedObjects[i];
		if (Set->SetTypeDeclarationFacts(*Obj, static_cast<asETypeDeclKind>(R.DeclKind), R.GenericArity,
			ResolveOwnerTypeEarly(R.DeclOwnerIdx)) != asEDefinitionResult::Succeeded)
			return FailBuildAt(__LINE__);
		if (R.HasFixedTemplateLayout && R.FinalSize >= 0 && R.Alignment > 0)
		{
			if (Set->SetFixedTemplateLayout(*Obj, static_cast<asUINT>(R.FinalSize), R.Alignment) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
		}
		else if (!(R.Flags & asOBJ_SCRIPT_OBJECT) && !R.IsInterface && R.FinalSize >= 0 && R.Alignment > 0)
		{
			if (Set->SetNativeLayout(*Obj, static_cast<asUINT>(R.FinalSize), R.Alignment) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
		}
	}

	// Materialize HostProcess native template specializations & Script/Host template instances
	TArray<asCDefinitionGraphLease> RetainedLeases;
	for (const FEncodedTemplateSpec& Spec : HostTemplates)
	{
		asSStableKey TypeUseKey, TemplateDefKey;
		if (!GetKey(Spec.TypeUseKeyIdx, TypeUseKey) || !GetKey(Spec.TemplateDefKeyIdx, TemplateDefKey))
			return asEDefinitionsCodecStatus::Overflow;
		if (FindTypeInSetOrDeps(*Set, Dependencies, TypeUseKey)) continue;
		asCObjectType* TemplateDef = CastToObjectType(FindTypeInSetOrDeps(*Set, Dependencies, TemplateDefKey));
		if (!TemplateDef || !TemplateDef->GetDefinitions()) return asEDefinitionsCodecStatus::MissingDependencyType;
		TArray<asCDataType> Args;
		Args.Reserve(Spec.Args.Num());
		for (const FEncodedDataType& ArgEnc : Spec.Args)
		{
			asCDataType Arg;
			if (!MaterializeDataType(ArgEnc, *Set, Dependencies, KeyTable, Arg))
				return asEDefinitionsCodecStatus::MissingDependencyType;
			Args.Add(MoveTemp(Arg));
		}
		asCDefinitionGraphLease Lease;
		if (TemplateDef->GetDefinitions()->MaterializeNativeTemplate(*TemplateDef, TypeUseKey, Args, Lease)
			!= asEDefinitionResult::Succeeded || !Lease)
			return FailBuildAt(__LINE__);
		if (Set->AddDependency(Lease.Get()) != asEDefinitionResult::Succeeded)
			return FailBuildAt(__LINE__);
		RetainedLeases.Add(MoveTemp(Lease));
	}

	// Materialize owned template instances (fixed-point loop to support nested templates like TArray<TSubclassOf<AActor>>)
	TArray<bool> TemplateDone;
	TemplateDone.Init(false, ScriptTemplateRecs.Num());
	int32 RemainingTemplates = ScriptTemplateRecs.Num();
	while (RemainingTemplates > 0)
	{
		int32 Progress = 0;
		for (int32 SpecIdx = 0; SpecIdx < ScriptTemplateRecs.Num(); ++SpecIdx)
		{
			if (TemplateDone[SpecIdx]) continue;
			const FEncodedTemplateSpec& Spec = ScriptTemplateRecs[SpecIdx];
			asSStableKey TypeUseKey, TemplateDefKey;
			if (!GetKey(Spec.TypeUseKeyIdx, TypeUseKey) || !GetKey(Spec.TemplateDefKeyIdx, TemplateDefKey))
				return asEDefinitionsCodecStatus::Overflow;
			asCObjectType* TemplateDef = CastToObjectType(FindTypeInSetOrDeps(*Set, Dependencies, TemplateDefKey));
			if (!TemplateDef) return asEDefinitionsCodecStatus::MissingDependencyType;
			TArray<asCDataType> Args;
			Args.Reserve(Spec.Args.Num());
			bool bAllArgsReady = true;
			for (const FEncodedDataType& ArgEnc : Spec.Args)
			{
				asCDataType Arg;
				if (!MaterializeDataType(ArgEnc, *Set, Dependencies, KeyTable, Arg))
				{
					bAllArgsReady = false;
					break;
				}
				Args.Add(MoveTemp(Arg));
			}
			if (!bAllArgsReady) continue;

			asCObjectType* Instance = nullptr;
			const asEDefinitionResult TplRes = Set->Owns(TemplateDef)
				? Set->CreateHostTemplateInstance(*TemplateDef, TypeUseKey, Args, Instance)
				: Set->CreateTemplateInstance(*TemplateDef, TypeUseKey, Args, Instance);
			if (TplRes != asEDefinitionResult::Succeeded || !Instance)
				return FailBuildAt(__LINE__);
			TemplateDone[SpecIdx] = true;
			++Progress;
			--RemainingTemplates;
		}
		if (Progress == 0)
		{
			return asEDefinitionsCodecStatus::MissingDependencyType;
		}
	}

	// === Pass 2: Relationships, declaration facts, access specifiers, properties, functions, globals ===
	auto ResolveOwnerType = [&](uint32 OwnerKeyIdx) -> asCTypeInfo*
	{
		if (OwnerKeyIdx == CodecInvalidIndex) return nullptr;
		asSStableKey Key;
		return GetKey(OwnerKeyIdx, Key) ? FindTypeInSetOrDeps(*Set, Dependencies, Key) : nullptr;
	};

	for (int32 i = 0; i < EnumRecs.Num(); ++i)
	{
		if (Set->SetTypeDeclarationFacts(*CreatedEnums[i], static_cast<asETypeDeclKind>(EnumRecs[i].DeclKind), 0,
			ResolveOwnerType(EnumRecs[i].DeclOwnerIdx)) != asEDefinitionResult::Succeeded)
			return FailBuildAt(__LINE__);
	}

	for (int32 i = 0; i < TypedefRecs.Num(); ++i)
	{
		asCDataType Alias;
		if (!MaterializeDataType(TypedefRecs[i].Alias, *Set, Dependencies, KeyTable, Alias))
			return asEDefinitionsCodecStatus::MissingDependencyType;
		if (Set->SetAlias(*CreatedTypedefs[i], Alias) != asEDefinitionResult::Succeeded
			|| Set->SetTypeDeclarationFacts(*CreatedTypedefs[i], static_cast<asETypeDeclKind>(TypedefRecs[i].DeclKind), 0,
				ResolveOwnerType(TypedefRecs[i].DeclOwnerIdx)) != asEDefinitionResult::Succeeded)
			return FailBuildAt(__LINE__);
	}

	for (int32 i = 0; i < CallableRecs.Num(); ++i)
	{
		if (Set->SetTypeDeclarationFacts(*CreatedCallables[i], static_cast<asETypeDeclKind>(CallableRecs[i].DeclKind), 0,
			ResolveOwnerType(CallableRecs[i].DeclOwnerIdx)) != asEDefinitionResult::Succeeded)
			return FailBuildAt(__LINE__);
	}

	// Object access specifiers, base/interfaces, child callables, properties
	TMap<TPair<asCObjectType*, FString>, asSAccessSpecifier*> AccessMap;
	for (int32 i = 0; i < ObjectRecs.Num(); ++i)
	{
		const FObjectRec& R = ObjectRecs[i];
		asCObjectType* Obj = CreatedObjects[i];

		if (R.BaseKeyIdx != CodecInvalidIndex)
		{
			asSStableKey BaseKey;
			if (!GetKey(R.BaseKeyIdx, BaseKey)) return asEDefinitionsCodecStatus::Overflow;
			asCObjectType* Base = CastToObjectType(FindTypeInSetOrDeps(*Set, Dependencies, BaseKey));
			if (!Base) return asEDefinitionsCodecStatus::MissingDependencyType;
			if (Set->SetBaseType(*Obj, *Base) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
		}

		for (uint32 IfaceKeyIdx : R.InterfaceKeys)
		{
			asSStableKey IfaceKey;
			if (!GetKey(IfaceKeyIdx, IfaceKey)) return asEDefinitionsCodecStatus::Overflow;
			asCObjectType* Iface = CastToObjectType(FindTypeInSetOrDeps(*Set, Dependencies, IfaceKey));
			if (!Iface) return asEDefinitionsCodecStatus::MissingDependencyType;
			if (Set->AddInterface(*Obj, *Iface) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
		}

		for (uint32 ChildCbIdx : R.ChildCallableKeys)
		{
			asSStableKey CbKey;
			if (!GetKey(ChildCbIdx, CbKey)) return asEDefinitionsCodecStatus::Overflow;
			asCCallableType* Cb = CastToCallableType(Set->FindType(CbKey));
			if (!Cb || Set->AddChildCallableType(*Obj, *Cb) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
		}

		for (const FAccessSpecRec& AR : R.AccessSpecs)
		{
			const char* AName = nullptr;
			if (!GetStr(AR.NameIdx, AName)) return asEDefinitionsCodecStatus::Overflow;
			asSAccessSpecifier Spec;
			Spec.name = AName;
			Spec.bIsPrivate = (AR.Flags & 1u) != 0;
			Spec.bIsProtected = (AR.Flags & 2u) != 0;
			Spec.bAnyReadOnly = (AR.Flags & 4u) != 0;
			Spec.bAnyEditDefaults = (AR.Flags & 8u) != 0;
			for (const FAccessPermRec& PR : AR.Perms)
			{
				const char* PName = nullptr;
				if (!GetStr(PR.NameIdx, PName)) return asEDefinitionsCodecStatus::Overflow;
				asSAccessPermission Perm;
				Perm.accessName = PName;
				Perm.bInherited = (PR.Flags & 1u) != 0;
				Perm.bReadOnly = (PR.Flags & 2u) != 0;
				Perm.bEditDefaults = (PR.Flags & 4u) != 0;
				Spec.permissions.PushLast(Perm);
			}
			asSAccessSpecifier* Actual = nullptr;
			if (Set->DefineAccessSpecifier(*Obj, Spec, Actual) != asEDefinitionResult::Succeeded || !Actual)
				return FailBuildAt(__LINE__);
			AccessMap.Add({ Obj, FString(UTF8_TO_TCHAR(AName)) }, Actual);
		}

		for (const FPropRec& PR : R.Props)
		{
			const char* PName = nullptr;
			if (!GetStr(PR.NameIdx, PName)) return asEDefinitionsCodecStatus::Overflow;
			asCDataType PropType;
			if (!MaterializeDataType(PR.Type, *Set, Dependencies, KeyTable, PropType))
				return asEDefinitionsCodecStatus::MissingDependencyType;
			asCObjectProperty* Prop = nullptr;
			if (Set->AddProperty(*Obj, PName, PropType, Prop, (PR.Flags & 1u) != 0, (PR.Flags & 2u) != 0)
				!= asEDefinitionResult::Succeeded || !Prop)
				return FailBuildAt(__LINE__);
			if ((PR.Flags & 4u) != 0)
			{
				Prop->byteOffset = PR.ByteOffset;
				Prop->compositeOffset = PR.CompositeOffset;
				Prop->isCompositeIndirect = (PR.Flags & 8u) != 0;
				Prop->isNativeAddress = true;
				Prop->nativeAddressMode = static_cast<asENativeAddressMode>(PR.NativeAddressMode);
				Prop->nativeStorageByteSize = PR.NativeStorageByteSize;
			}
			if (PR.AccessNameIdx != CodecInvalidIndex)
			{
				const char* AName = nullptr;
				if (!GetStr(PR.AccessNameIdx, AName)) return asEDefinitionsCodecStatus::Overflow;
				asSAccessSpecifier* Policy = AccessMap.FindRef({ Obj, FString(UTF8_TO_TCHAR(AName)) });
				if (!Policy || Set->SetPropertyAccess(*Obj, *Prop, *Policy) != asEDefinitionResult::Succeeded)
					return FailBuildAt(__LINE__);
			}
		}
	}

	// Define Functions
	for (int32 i = 0; i < FuncRecs.Num(); ++i)
	{
		const FFuncRec& R = FuncRecs[i];
		asCScriptFunction* Fn = CreatedFuncs[i];

		asCObjectType* OwnerObj = nullptr;
		if (R.OwnerTypeIdx != CodecInvalidIndex)
		{
			asSStableKey OwnerKey;
			if (!GetKey(R.OwnerTypeIdx, OwnerKey)) return asEDefinitionsCodecStatus::Overflow;
			OwnerObj = CastToObjectType(Set->FindType(OwnerKey));
			if (!OwnerObj) return FailBuildAt(__LINE__);
		}

		asCDataType RetType;
		if (!MaterializeDataType(R.RetType, *Set, Dependencies, KeyTable, RetType))
			return asEDefinitionsCodecStatus::MissingDependencyType;

		TArray<asSDefinitionParameter> Params;
		Params.Reserve(R.Params.Num());
		for (const FParamRec& PR : R.Params)
		{
			const char* PName = nullptr;
			if (!GetStr(PR.NameIdx, PName)) return asEDefinitionsCodecStatus::Overflow;
			asSDefinitionParameter P;
			P.Name = PName;
			if (!MaterializeDataType(PR.Type, *Set, Dependencies, KeyTable, P.Type))
				return asEDefinitionsCodecStatus::MissingDependencyType;
			P.Flags = PR.Flags;
			if (PR.DefArgIdx != CodecInvalidIndex)
			{
				const char* DefStr = nullptr;
				if (!GetStr(PR.DefArgIdx, DefStr)) return asEDefinitionsCodecStatus::Overflow;
				P.DefaultArgument = DefStr;
			}
			Params.Add(MoveTemp(P));
		}

		if (Set->DefineFunction(*Fn, RetType, Params, OwnerObj) != asEDefinitionResult::Succeeded)
			return FailBuildAt(__LINE__);

		if (!R.IsCallableSig)
		{
			Fn->traits.traits = R.Traits;
			if (Set->SetFunctionLocal(*Fn, R.IsLocal != 0) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
			if (!R.Borrows.IsEmpty())
			{
				Fn->sourceValueParameterBorrows.SetLength(R.Borrows.Num());
				for (int32 b = 0; b < R.Borrows.Num(); ++b) Fn->sourceValueParameterBorrows[b] = (R.Borrows[b] != 0);
			}
			if (Set->SetFunctionDeclarationFacts(*Fn, static_cast<asEFunctionIdentityKind>(R.DeclKind),
				ResolveOwnerType(R.DeclOwnerIdx), R.GenericArity, R.IsStatic != 0) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
			if (Fn->funcType == asFUNC_SYSTEM && OwnerObj
				&& (OwnerObj->flags & asOBJ_SCRIPT_OBJECT) && (OwnerObj->flags & asOBJ_VALUE))
			{
				if (asBindImplicitValueOperationForCodec(*Set, *OwnerObj, *Fn) != asEDefinitionResult::Succeeded)
					return FailBuildAt(__LINE__);
			}
			if (OwnerObj && R.AccessNameIdx != CodecInvalidIndex)
			{
				const char* AName = nullptr;
				if (!GetStr(R.AccessNameIdx, AName)) return asEDefinitionsCodecStatus::Overflow;
				asSAccessSpecifier* Policy = AccessMap.FindRef({ OwnerObj, FString(UTF8_TO_TCHAR(AName)) });
				if (!Policy || Set->SetFunctionAccess(*Fn, *Policy) != asEDefinitionResult::Succeeded)
					return FailBuildAt(__LINE__);
			}
		}
	}

	// Attach Object Behaviours (now that all functions are defined)
	for (int32 i = 0; i < ObjectRecs.Num(); ++i)
	{
		asCObjectType* Obj = CreatedObjects[i];
		for (const FBehavRec& B : ObjectRecs[i].Behaviours)
		{
			asSStableKey FnKey;
			if (!GetKey(B.FnKeyIdx, FnKey)) return asEDefinitionsCodecStatus::Overflow;
			asCScriptFunction* Fn = Set->FindFunction(FnKey);
			if (!Fn || Set->AddBehaviour(*Obj, static_cast<asEBehaviours>(B.Kind), *Fn) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
		}
	}

	// Globals
	for (const FGlobalRec& R : GlobalRecs)
	{
		asSStableKey Key, TypeUseKey;
		const char* Name = nullptr;
		const char* Ns = nullptr;
		if (!GetKey(R.KeyIdx, Key) || !GetKey(R.TypeUseKeyIdx, TypeUseKey)
			|| !GetStr(R.NameIdx, Name) || !GetStr(R.NsIdx, Ns))
			return asEDefinitionsCodecStatus::Overflow;
		asCDataType GlobalType;
		if (!MaterializeDataType(R.Type, *Set, Dependencies, KeyTable, GlobalType))
			return asEDefinitionsCodecStatus::MissingDependencyType;
		asCGlobalProperty* Global = nullptr;
		const asEDefinitionResult CreateRes = R.HasScriptStorage
			? Set->CreateScriptGlobalProperty(Key, TypeUseKey, Name, Ns, GlobalType, Global)
			: (Opts.Kind == asETypeInfoKind::HostProcess
				? Set->CreateNativeGlobalProperty(Key, TypeUseKey, Name, Ns, GlobalType, Global)
				: Set->CreateGlobalProperty(Key, TypeUseKey, Name, Ns, GlobalType, Global));
		if (CreateRes != asEDefinitionResult::Succeeded || !Global)
			return FailBuildAt(__LINE__);
		if (R.IsPureConstant && Set->SetScriptGlobalConstant(*Global, R.ConstantValue) != asEDefinitionResult::Succeeded)
			return FailBuildAt(__LINE__);
		if (R.InitFnKeyIdx != CodecInvalidIndex)
		{
			asSStableKey InitKey;
			if (!GetKey(R.InitFnKeyIdx, InitKey)) return asEDefinitionsCodecStatus::Overflow;
			asCScriptFunction* InitFn = Set->FindFunction(InitKey);
			if (!InitFn || Set->SetGlobalInitializer(*Global, *InitFn) != asEDefinitionResult::Succeeded)
				return FailBuildAt(__LINE__);
		}
	}

	// Retain any materialized native template leases on the decoded Set
	for (asCDefinitionGraphLease& Lease : RetainedLeases)
	{
		Set->RetainedDependencies.Add(MoveTemp(Lease));
	}

	if (Set->FinalizeNativeTemplateInstances() != asEDefinitionResult::Succeeded)
	{
		return FailBuildAt(__LINE__);
	}
	if (Set->FinalizeLayouts() != asEDefinitionResult::Succeeded)
	{
		return FailBuildAt(__LINE__);
	}

	// Re-apply UE UObject-subclass native prefix rebasing (performed between FinalizeLayouts and Freeze in AngelscriptEngine).
	for (int32 i = 0; i < ObjectRecs.Num(); ++i)
	{
		const FObjectRec& R = ObjectRecs[i];
		asCObjectType* Obj = CreatedObjects[i];
		if (R.FinalSize >= Obj->size && (R.FinalSize != Obj->size || R.BasePropertyOffset != Obj->basePropertyOffset))
		{
			Obj->size = R.FinalSize;
			Obj->basePropertyOffset = R.BasePropertyOffset;
			for (int32 p = 0; p < R.Props.Num() && p < static_cast<int32>(Obj->localProperties.GetLength()); ++p)
			{
				if (Obj->localProperties[p])
				{
					Obj->localProperties[p]->byteOffset = R.Props[p].ByteOffset;
				}
			}
		}
	}

	if (Set->Freeze() != asEDefinitionResult::Succeeded)
	{
		return FailBuildAt(__LINE__);
	}

	OutDefinitions = MoveTemp(Set);
	return asEDefinitionsCodecStatus::Succeeded;
}

void asCDefinitionsCodec::HydrateVerifiedIdentityRegistry(
	const asCDefinitions& Definitions,
	asCStableIdentityRegistry& Registry)
{
	if (!Definitions.IsRestoredFromVerifiedCodec())
	{
		return;
	}
	for (const asCTypeInfo* Type : Definitions.GetTypes())
	{
		if (!Type || Type->GetStableKey().IsZero()) continue;
		if (const asCObjectType* Obj = CastToObjectType(const_cast<asCTypeInfo*>(Type)); Obj && Obj->GetTemplateDefinition()) continue;
		asSNominalTypeDescriptor Desc;
		Desc.StableScope = TEXT("codec-verified");
		Desc.Kind = Type->GetDeclarationKind();
		Desc.Name = UTF8_TO_TCHAR(Type->name.AddressOf());
		Desc.GenericArity = Type->GetGenericArity();
		if (Type->nameSpace && Type->nameSpace->name.GetLength() > 0)
		{
			FString(UTF8_TO_TCHAR(Type->nameSpace->name.AddressOf())).ParseIntoArray(Desc.NamespacePath, TEXT("::"), true);
		}
		if (const asCTypeInfo* Owner = Type->GetDeclarationOwner())
		{
			Desc.Owner = Owner->GetStableKey();
		}
		Registry.RegisterVerifiedNominalKey(Type->GetStableKey(), Desc);
	}
	// Also intern TypeUse keys for template specializations (e.g. TArray<int>, TArrayIterator<int>,
	// TSubclassOf<AActor>) so FrozenCallableSignature() can resolve methods returning/taking them.
	TFunction<bool(const asCDataType&, asSStableKey&)> InternHostDataTypeUse;
	InternHostDataTypeUse = [&](const asCDataType& Type, asSStableKey& OutKey) -> bool
	{
		asSStableTypeUseDescriptor Use;
		if (Type.IsReadOnly() || Type.IsHandleToConst()) Use.Qualifiers = Use.Qualifiers | asETypeUseQualifiers::Const;
		if (Type.IsReference()) Use.Qualifiers = Use.Qualifiers | asETypeUseQualifiers::Reference;
		if (Type.IsObjectHandle()) Use.Qualifiers = Use.Qualifiers | asETypeUseQualifiers::Handle;
		if (Type.IsMetadataNullable()) Use.Qualifiers = Use.Qualifiers | asETypeUseQualifiers::Nullable;
		if (asCTypeInfo* Info = Type.GetTypeInfo())
		{
			Use.Kind = asETypeUseKind::Nominal;
			if (asCObjectType* Obj = CastToObjectType(Info); Obj && Obj->GetTemplateDefinition())
			{
				Use.Declaration = Obj->GetTemplateDefinition()->GetStableKey();
				for (asUINT Idx = 0; Idx < Obj->templateSubTypes.GetLength(); ++Idx)
				{
					asSStableKey ArgKey;
					if (!InternHostDataTypeUse(Obj->templateSubTypes[Idx], ArgKey)) return false;
					Use.Arguments.Add(ArgKey);
				}
			}
			else
			{
				Use.Declaration = Info->GetStableKey();
			}
		}
		else
		{
			Use.Kind = asETypeUseKind::Primitive;
			switch (Type.GetTokenType())
			{
			case ttVoid: Use.Primitive = asEPrimitiveType::Void; break;
			case ttBool: Use.Primitive = asEPrimitiveType::Bool; break;
			case ttInt8: Use.Primitive = asEPrimitiveType::Int8; break;
			case ttInt16: Use.Primitive = asEPrimitiveType::Int16; break;
			case ttInt: Use.Primitive = asEPrimitiveType::Int32; break;
			case ttInt64: Use.Primitive = asEPrimitiveType::Int64; break;
			case ttUInt8: Use.Primitive = asEPrimitiveType::UInt8; break;
			case ttUInt16: Use.Primitive = asEPrimitiveType::UInt16; break;
			case ttUInt: Use.Primitive = asEPrimitiveType::UInt32; break;
			case ttUInt64: Use.Primitive = asEPrimitiveType::UInt64; break;
			case ttFloat32: Use.Primitive = asEPrimitiveType::Float32; break;
			case ttFloat64: Use.Primitive = asEPrimitiveType::Float64; break;
			case ttDouble: Use.Primitive = asEPrimitiveType::Float64; break;
			case ttFloat: Use.Primitive = Definitions.GetOptions().FloatIsFloat64 ? asEPrimitiveType::Float64 : asEPrimitiveType::Float32; break;
			default: return false;
			}
		}
		return Registry.InternTypeUse(Use, OutKey) == asETypeIdentityStatus::Succeeded;
	};
	for (const asCTypeInfo* Type : Definitions.GetTypes())
	{
		if (const asCObjectType* Obj = CastToObjectType(const_cast<asCTypeInfo*>(Type)); Obj && Obj->GetTemplateDefinition())
		{
			asSStableKey UnusedKey;
			InternHostDataTypeUse(asCDataType::CreateType(const_cast<asCObjectType*>(Obj), false), UnusedKey);
		}
	}
	for (const asCScriptFunction* Fn : Definitions.GetFunctions())
	{
		if (!Fn || Fn->IsMetadataCallableSignature() || Fn->GetStableKey().IsZero() || Fn->name.GetLength() == 0) continue;
		asSFunctionIdentityDescriptor FnDesc;
		FnDesc.StableScope = TEXT("codec-verified");
		FnDesc.Kind = Fn->GetDeclarationKind();
		FnDesc.Name = UTF8_TO_TCHAR(Fn->name.AddressOf());
		FnDesc.GenericArity = Fn->genericArity;
		if (Fn->nameSpace && Fn->nameSpace->name.GetLength() > 0)
		{
			FString(UTF8_TO_TCHAR(Fn->nameSpace->name.AddressOf())).ParseIntoArray(FnDesc.NamespacePath, TEXT("::"), true);
		}
		if (Fn->objectType)
		{
			FnDesc.Owner = Fn->objectType->GetStableKey();
		}
		else if (const asCTypeInfo* DeclOwner = Fn->declarationOwner)
		{
			FnDesc.Owner = DeclOwner->GetStableKey();
		}
		if (Fn->IsReadOnly())
		{
			FnDesc.Modifiers = FnDesc.Modifiers | asEFunctionIdentityModifiers::ConstMethod;
		}
		Registry.RegisterVerifiedFunctionKey(Fn->GetStableKey(), FnDesc);
	}
	for (const asCGlobalProperty* Global : Definitions.GetGlobals())
	{
		if (!Global || Global->GetStableKey().IsZero()) continue;
		asSDeclarationIdentityDescriptor GDesc;
		GDesc.StableScope = TEXT("codec-verified");
		GDesc.Kind = asEDeclarationIdentityKind::GlobalVariable;
		GDesc.Name = UTF8_TO_TCHAR(Global->name.AddressOf());
		Registry.RegisterVerifiedDeclarationKey(Global->GetStableKey(), GDesc);
	}
}

END_AS_NAMESPACE
