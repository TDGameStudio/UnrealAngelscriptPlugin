#include "ModuleCache/AngelscriptModuleDescCodec.h"

#include "Hash/Blake3.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "UObject/Class.h"

namespace UE::Angelscript::ModuleCache
{
	namespace ModuleDescCodec_Private
	{
		static constexpr uint8 DescMagic[4] = { 'A', 'S', 'M', 'D' };
		static constexpr int32 MaxDescArrayCount = 1 << 18;

		void SerializeStableKey(FArchive& Ar, AS_NAMESPACE_QUALIFIER asSStableKey& Key)
		{
			if (Ar.IsSaving())
			{
				const TConstArrayView<uint8> Bytes = Key.GetBytes();
				Ar.Serialize(const_cast<uint8*>(Bytes.GetData()), Bytes.Num());
			}
			else
			{
				uint8 Raw[AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount] = {};
				Ar.Serialize(Raw, sizeof(Raw));
				AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(TConstArrayView<uint8>(Raw, sizeof(Raw)), Key);
			}
		}

		void SerializeHash256(FArchive& Ar, FAngelscriptHash256& Hash)
		{
			Ar << Hash.Value;
		}

		void SerializeSourceAnchor(FArchive& Ar, FAngelscriptResolvedSourceAnchor& Anchor)
		{
			Ar << Anchor.LogicalSourceKey;
			Ar << Anchor.ContentRevision;
			Ar << Anchor.BeginByteOffset;
			Ar << Anchor.EndByteOffset;
		}

		void SerializeSemanticInfo(FArchive& Ar, FAngelscriptDescriptorSemanticInfo& Info)
		{
			uint8 Lifecycle = static_cast<uint8>(Info.Lifecycle);
			Ar << Lifecycle;
			if (Ar.IsLoading())
			{
				// Decoded descriptors start as Resolved/Parsed before ClassGen materializes UObjects.
				Info.Lifecycle = static_cast<EAngelscriptDescriptorLifecycle>(
					Lifecycle == static_cast<uint8>(EAngelscriptDescriptorLifecycle::Materialized)
						? static_cast<uint8>(EAngelscriptDescriptorLifecycle::Resolved)
						: Lifecycle);
			}
			SerializeStableKey(Ar, Info.StableDeclarationKey);
			SerializeStableKey(Ar, Info.StableTypeUseKey);
			SerializeStableKey(Ar, Info.StableOwnerKey);
			SerializeSourceAnchor(Ar, Info.SourceAnchor);
		}

		void SerializeMetaMap(FArchive& Ar, TMap<FName, FString>& Meta)
		{
			if (Ar.IsSaving())
			{
				int32 Count = Meta.Num();
				Ar << Count;
				for (const TPair<FName, FString>& Pair : Meta)
				{
					FString KeyStr = Pair.Key.ToString();
					FString ValStr = Pair.Value;
					Ar << KeyStr;
					Ar << ValStr;
				}
			}
			else
			{
				int32 Count = 0;
				Ar << Count;
				if (Count < 0 || Count > MaxDescArrayCount) { Ar.SetError(); return; }
				Meta.Empty(Count);
				for (int32 i = 0; i < Count; ++i)
				{
					FString KeyStr, ValStr;
					Ar << KeyStr;
					Ar << ValStr;
					Meta.Add(FName(*KeyStr), MoveTemp(ValStr));
				}
			}
		}

		void SerializePropertyDesc(FArchive& Ar, FAngelscriptPropertyDesc& P)
		{
			SerializeSemanticInfo(Ar, P.Semantic);
			Ar << P.PropertyName;
			Ar << P.LiteralType;
			SerializeMetaMap(Ar, P.Meta);
			Ar << P.bBlueprintReadable;
			Ar << P.bBlueprintWritable;
			Ar << P.bEditableOnDefaults;
			Ar << P.bEditableOnInstance;
			Ar << P.bEditConst;
			Ar << P.bInstancedReference;
			Ar << P.bPersistentInstance;
			Ar << P.bAdvancedDisplay;
			Ar << P.bTransient;
			Ar << P.bHasUnrealProperty;
			Ar << P.bReplicated;
			Ar << P.bSkipReplication;
			Ar << P.bSkipSerialization;
			Ar << P.bSaveGame;
			uint8 Cond = static_cast<uint8>(P.ReplicationCondition.GetValue());
			Ar << Cond;
			if (Ar.IsLoading()) P.ReplicationCondition = static_cast<ELifetimeCondition>(Cond);
			Ar << P.bRepNotify;
			Ar << P.bConfig;
			Ar << P.bInterp;
			Ar << P.bAssetRegistrySearchable;
			Ar << P.bNoClear;
			Ar << P.bIsPrivate;
			Ar << P.bIsProtected;
			Ar << P.LineNumber;
		}

		void SerializeArgumentDesc(FArchive& Ar, FAngelscriptArgumentDesc& A)
		{
			SerializeSemanticInfo(Ar, A.Semantic);
			Ar << A.ArgumentName;
			Ar << A.DefaultValue;
			Ar << A.bBlueprintByValue;
			Ar << A.bBlueprintOutRef;
			Ar << A.bBlueprintInRef;
			Ar << A.bInRefForceCopyOut;
		}

		void SerializeFunctionDesc(FArchive& Ar, FAngelscriptFunctionDesc& F)
		{
			SerializeSemanticInfo(Ar, F.Semantic);
			Ar << F.FunctionName;
			Ar << F.OriginalFunctionName;
			Ar << F.ScriptFunctionName;
			SerializeMetaMap(Ar, F.Meta);

			int32 ArgCount = F.Arguments.Num();
			Ar << ArgCount;
			if (ArgCount < 0 || ArgCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) F.Arguments.SetNum(ArgCount);
			for (int32 i = 0; i < ArgCount; ++i)
			{
				SerializeArgumentDesc(Ar, F.Arguments[i]);
			}

			Ar << F.bBlueprintCallable;
			Ar << F.bBlueprintOverride;
			Ar << F.bBlueprintEvent;
			Ar << F.bBlueprintPure;
			Ar << F.bNetMulticast;
			Ar << F.bNetClient;
			Ar << F.bNetServer;
			Ar << F.bNetValidate;
			Ar << F.bUnreliable;
			Ar << F.bBlueprintAuthorityOnly;
			Ar << F.bExec;
			Ar << F.bCanOverrideEvent;
			Ar << F.bIsStatic;
			Ar << F.bIsConstMethod;
			Ar << F.bThreadSafe;
			Ar << F.bIsNoOp;
			Ar << F.bIsPrivate;
			Ar << F.bIsProtected;
			Ar << F.LineNumber;
		}

		void SerializeClassDesc(FArchive& Ar, FAngelscriptClassDesc& C)
		{
			SerializeSemanticInfo(Ar, C.Semantic);
			Ar << C.ClassName;
			Ar << C.SuperClass;
			FString CodeSuperPath = (Ar.IsSaving() && C.CodeSuperClass) ? C.CodeSuperClass->GetPathName() : FString();
			Ar << CodeSuperPath;
			if (Ar.IsLoading() && !CodeSuperPath.IsEmpty())
			{
				C.CodeSuperClass = FindObject<UClass>(nullptr, *CodeSuperPath);
			}
			Ar << C.bSuperIsCodeClass;
			Ar << C.bIsStaticsClass;
			Ar << C.bAbstract;
			Ar << C.bTransient;
			Ar << C.bHideDropdown;
			Ar << C.bDefaultToInstanced;
			Ar << C.bEditInlineNew;
			Ar << C.bIsDeprecatedClass;
			Ar << C.bPlaceable;
			Ar << C.bIsStruct;
			Ar << C.ImplementedInterfaces;
			Ar << C.ConfigName;
			Ar << C.StaticClassGlobalVariableName;
			Ar << C.DefaultsCode;
			Ar << C.LineNumber;
			SerializeMetaMap(Ar, C.Meta);
			Ar << C.ComposeOntoClass;
			bool bHasNs = C.Namespace.IsSet();
			Ar << bHasNs;
			if (bHasNs)
			{
				FString Ns = Ar.IsSaving() ? C.Namespace.GetValue() : FString();
				Ar << Ns;
				if (Ar.IsLoading()) C.Namespace = MoveTemp(Ns);
			}

			int32 PropCount = C.Properties.Num();
			Ar << PropCount;
			if (PropCount < 0 || PropCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) C.Properties.Empty(PropCount);
			for (int32 i = 0; i < PropCount; ++i)
			{
				if (Ar.IsLoading())
				{
					TSharedRef<FAngelscriptPropertyDesc> Prop = MakeShared<FAngelscriptPropertyDesc>();
					SerializePropertyDesc(Ar, *Prop);
					C.Properties.Add(Prop);
				}
				else
				{
					SerializePropertyDesc(Ar, *C.Properties[i]);
				}
			}

			int32 MethodCount = C.Methods.Num();
			Ar << MethodCount;
			if (MethodCount < 0 || MethodCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) C.Methods.Empty(MethodCount);
			for (int32 i = 0; i < MethodCount; ++i)
			{
				if (Ar.IsLoading())
				{
					TSharedRef<FAngelscriptFunctionDesc> Fn = MakeShared<FAngelscriptFunctionDesc>();
					SerializeFunctionDesc(Ar, *Fn);
					C.Methods.Add(Fn);
				}
				else
				{
					SerializeFunctionDesc(Ar, *C.Methods[i]);
				}
			}
		}

		void SerializeEnumDesc(FArchive& Ar, FAngelscriptEnumDesc& E)
		{
			SerializeSemanticInfo(Ar, E.Semantic);
			Ar << E.EnumName;
			Ar << E.Namespace;
			Ar << E.Documentation;

			int32 ValCount = E.ValueNames.Num();
			Ar << ValCount;
			if (ValCount < 0 || ValCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) E.ValueNames.SetNum(ValCount);
			for (int32 i = 0; i < ValCount; ++i)
			{
				FString NameStr = Ar.IsSaving() ? E.ValueNames[i].ToString() : FString();
				Ar << NameStr;
				if (Ar.IsLoading()) E.ValueNames[i] = FName(*NameStr);
			}
			Ar << E.EnumValues;
			Ar << E.LineNumber;

			if (Ar.IsSaving())
			{
				int32 MetaCount = E.Meta.Num();
				Ar << MetaCount;
				for (const TPair<TPair<FName, int32>, FString>& Pair : E.Meta)
				{
					FString K = Pair.Key.Key.ToString();
					int32 Idx = Pair.Key.Value;
					FString V = Pair.Value;
					Ar << K << Idx << V;
				}
			}
			else
			{
				int32 MetaCount = 0;
				Ar << MetaCount;
				if (MetaCount < 0 || MetaCount > MaxDescArrayCount) { Ar.SetError(); return; }
				E.Meta.Empty(MetaCount);
				for (int32 i = 0; i < MetaCount; ++i)
				{
					FString K, V;
					int32 Idx = 0;
					Ar << K << Idx << V;
					E.Meta.Add(TPair<FName, int32>(FName(*K), Idx), MoveTemp(V));
				}
			}
		}

		void SerializeDelegateDesc(FArchive& Ar, FAngelscriptDelegateDesc& D)
		{
			SerializeSemanticInfo(Ar, D.Semantic);
			Ar << D.DelegateName;
			Ar << D.bIsMulticast;
			Ar << D.bIsDynamic;
			bool bHasSig = D.Signature.IsValid();
			Ar << bHasSig;
			if (bHasSig)
			{
				if (Ar.IsLoading()) D.Signature = MakeShared<FAngelscriptFunctionDesc>();
				SerializeFunctionDesc(Ar, *D.Signature);
			}
			Ar << D.LineNumber;
		}

		void SerializeModuleDescBody(FArchive& Ar, FAngelscriptModuleDesc& M)
		{
			SerializeSemanticInfo(Ar, M.Semantic);
			Ar << M.ModuleName;
			Ar << M.CodeHash;
			Ar << M.CombinedDependencyHash;

			int32 CodeCount = M.Code.Num();
			Ar << CodeCount;
			if (CodeCount < 0 || CodeCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) M.Code.SetNum(CodeCount);
			for (int32 i = 0; i < CodeCount; ++i)
			{
				// Deliberately omit bulky preprocessed Code string on cache hit; keep paths & hashes for source navigation.
				Ar << M.Code[i].VirtualPath;
				Ar << M.Code[i].RelativeFilename;
				Ar << M.Code[i].AbsoluteFilename;
				Ar << M.Code[i].CodeHash;
				SerializeHash256(Ar, M.Code[i].SourceTextHash);
			}

			int32 ClassCount = M.Classes.Num();
			Ar << ClassCount;
			if (ClassCount < 0 || ClassCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) M.Classes.Empty(ClassCount);
			for (int32 i = 0; i < ClassCount; ++i)
			{
				if (Ar.IsLoading())
				{
					TSharedRef<FAngelscriptClassDesc> Cls = MakeShared<FAngelscriptClassDesc>();
					SerializeClassDesc(Ar, *Cls);
					M.Classes.Add(Cls);
				}
				else
				{
					SerializeClassDesc(Ar, *M.Classes[i]);
				}
			}

			int32 GlobalFnCount = M.GlobalFunctions.Num();
			Ar << GlobalFnCount;
			if (GlobalFnCount < 0 || GlobalFnCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) M.GlobalFunctions.Empty(GlobalFnCount);
			for (int32 i = 0; i < GlobalFnCount; ++i)
			{
				if (Ar.IsLoading())
				{
					TSharedRef<FAngelscriptFunctionDesc> Fn = MakeShared<FAngelscriptFunctionDesc>();
					SerializeFunctionDesc(Ar, *Fn);
					M.GlobalFunctions.Add(Fn);
				}
				else
				{
					SerializeFunctionDesc(Ar, *M.GlobalFunctions[i]);
				}
			}

			int32 EnumCount = M.Enums.Num();
			Ar << EnumCount;
			if (EnumCount < 0 || EnumCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) M.Enums.Empty(EnumCount);
			for (int32 i = 0; i < EnumCount; ++i)
			{
				if (Ar.IsLoading())
				{
					TSharedRef<FAngelscriptEnumDesc> En = MakeShared<FAngelscriptEnumDesc>();
					SerializeEnumDesc(Ar, *En);
					M.Enums.Add(En);
				}
				else
				{
					SerializeEnumDesc(Ar, *M.Enums[i]);
				}
			}

			int32 DelCount = M.Delegates.Num();
			Ar << DelCount;
			if (DelCount < 0 || DelCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) M.Delegates.Empty(DelCount);
			for (int32 i = 0; i < DelCount; ++i)
			{
				if (Ar.IsLoading())
				{
					TSharedRef<FAngelscriptDelegateDesc> Del = MakeShared<FAngelscriptDelegateDesc>();
					SerializeDelegateDesc(Ar, *Del);
					M.Delegates.Add(Del);
				}
				else
				{
					SerializeDelegateDesc(Ar, *M.Delegates[i]);
				}
			}

			Ar << M.ImportedModules;
			Ar << M.PostInitFunctions;

			int32 LitCount = M.LiteralAssetFunctions.Num();
			Ar << LitCount;
			if (LitCount < 0 || LitCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) M.LiteralAssetFunctions.SetNum(LitCount);
			for (int32 i = 0; i < LitCount; ++i)
			{
				Ar << M.LiteralAssetFunctions[i].AssetName;
				Ar << M.LiteralAssetFunctions[i].DeclaredTypeName;
				Ar << M.LiteralAssetFunctions[i].GetterFunctionName;
				Ar << M.LiteralAssetFunctions[i].InitializerFunctionName;
				Ar << M.LiteralAssetFunctions[i].PostInitFunctionIndex;
			}

#if WITH_EDITOR
			int32 RestrictCount = M.UsageRestrictions.Num();
			Ar << RestrictCount;
			if (RestrictCount < 0 || RestrictCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) M.UsageRestrictions.SetNum(RestrictCount);
			for (int32 i = 0; i < RestrictCount; ++i)
			{
				Ar << M.UsageRestrictions[i].bIsAllow;
				Ar << M.UsageRestrictions[i].Pattern;
			}

			int32 EdOnlyCount = M.EditorOnlyBlockLines.Num();
			Ar << EdOnlyCount;
			if (EdOnlyCount < 0 || EdOnlyCount > MaxDescArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) M.EditorOnlyBlockLines.SetNum(EdOnlyCount);
			for (int32 i = 0; i < EdOnlyCount; ++i)
			{
				Ar << M.EditorOnlyBlockLines[i].Key;
				Ar << M.EditorOnlyBlockLines[i].Value;
			}
#endif
		}
	}

	bool FModuleDescCodec::Encode(const FAngelscriptModuleDesc& Desc, TArray<uint8>& OutBytes)
	{
		OutBytes.Reset();
		TArray<uint8> Payload;
		FMemoryWriter Writer(Payload, true);
		FAngelscriptModuleDesc& MutableDesc = const_cast<FAngelscriptModuleDesc&>(Desc);
		ModuleDescCodec_Private::SerializeModuleDescBody(Writer, MutableDesc);
		if (Writer.IsError())
		{
			return false;
		}

		const FBlake3Hash Hash = FBlake3::HashBuffer(Payload.GetData(), Payload.Num());
		OutBytes.Reserve(40 + Payload.Num());
		OutBytes.Append(ModuleDescCodec_Private::DescMagic, 4);
		uint16 Ver = CurrentVersion;
		uint16 Reserved = 0;
		OutBytes.Append(reinterpret_cast<const uint8*>(&Ver), 2);
		OutBytes.Append(reinterpret_cast<const uint8*>(&Reserved), 2);
		OutBytes.Append(Hash.GetBytes(), 32);
		OutBytes.Append(Payload);
		return true;
	}

	bool FModuleDescCodec::Decode(TConstArrayView<uint8> Bytes, TSharedPtr<FAngelscriptModuleDesc>& OutDesc)
	{
		OutDesc.Reset();
		if (Bytes.Num() < 40 || FMemory::Memcmp(Bytes.GetData(), ModuleDescCodec_Private::DescMagic, 4) != 0)
		{
			return false;
		}
		uint16 Ver = 0, Reserved = 0;
		FMemory::Memcpy(&Ver, Bytes.GetData() + 4, 2);
		FMemory::Memcpy(&Reserved, Bytes.GetData() + 6, 2);
		if (Ver != CurrentVersion || Reserved != 0)
		{
			return false;
		}

		const TConstArrayView<uint8> Payload(Bytes.GetData() + 40, Bytes.Num() - 40);
		const FBlake3Hash ActualHash = FBlake3::HashBuffer(Payload.GetData(), Payload.Num());
		if (FMemory::Memcmp(Bytes.GetData() + 8, ActualHash.GetBytes(), 32) != 0)
		{
			return false;
		}

		TSharedRef<FAngelscriptModuleDesc> Result = MakeShared<FAngelscriptModuleDesc>();
		FMemoryReaderView Reader(Payload, true);
		ModuleDescCodec_Private::SerializeModuleDescBody(Reader, *Result);
		if (Reader.IsError() || Reader.Tell() != Payload.Num())
		{
			return false;
		}

		Result->bLoadedIncrementalCache = true;
		OutDesc = Result;
		return true;
	}
}
