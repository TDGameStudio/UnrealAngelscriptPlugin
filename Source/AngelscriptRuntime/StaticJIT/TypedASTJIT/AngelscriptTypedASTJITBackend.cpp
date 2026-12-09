#include "StaticJIT/TypedASTJIT/AngelscriptTypedASTJITBackend.h"

#if AS_CAN_GENERATE_JIT

#include "Async/ParallelFor.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "Hash/Blake3.h"
#include "AngelscriptDescriptors.h"
#include "AngelscriptType.h"
#include "Artifacts/AngelscriptArtifactIdentity.h"
#include "Core/Artifacts/AngelscriptEnvironmentIdentity.h"
#include "Core/Artifacts/AngelscriptStableSymbolIdentity.h"
#include "StaticJIT/AngelscriptStaticJITGenerator.h"
#include "StaticJIT/TypedASTJIT/AngelscriptTypedASTJITExecutionProfile.h"
#include "StaticJIT/TypedASTJIT/AngelscriptTypedASTJITModel.h"

#include "StartAngelscriptHeaders.h"
#include "as_definitions.h"
#include "as_module.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_expr.h"
#include "frontend/AST/as_stmt.h"
#include "frontend/AST/as_type.h"
#include "frontend/Compile/as_compilation_session.h"
#include "EndAngelscriptHeaders.h"

#include <cmath>

// Defined in AngelscriptBytecodeJIT.cpp (StaticJIT backend registry singleton).
FAngelscriptStaticJITBackendRegistry& GetAngelscriptStaticJITBackendRegistry();

namespace AngelscriptTypedASTJIT_Private
{
	static FAngelscriptHash256 HashUtf8Domain(const ANSICHAR* Domain, const FString& Payload)
	{
		FBlake3 Hasher;
		Hasher.Update(Domain, FCStringAnsi::Strlen(Domain) + 1);
		FTCHARToUTF8 Utf8(*Payload);
		if (Utf8.Length() > 0)
		{
			Hasher.Update(Utf8.Get(), Utf8.Length());
		}
		FAngelscriptHash256 Out;
		Out.Value = Hasher.Finalize();
		return Out;
	}

	static bool TrySpellPrimitiveCppType(asEPrimitiveType Primitive, FString& OutType, int32& OutSizeBytes, bool& OutIsSignedInt, bool& OutIsFloat)
	{
		OutIsSignedInt = false;
		OutIsFloat = false;
		switch (Primitive)
		{
		case asEPrimitiveType::Void:
			OutType = TEXT("void");
			OutSizeBytes = 0;
			return true;
		case asEPrimitiveType::Bool:
			OutType = TEXT("bool");
			OutSizeBytes = 1;
			return true;
		case asEPrimitiveType::Int8:
			OutType = TEXT("int8");
			OutSizeBytes = 1;
			OutIsSignedInt = true;
			return true;
		case asEPrimitiveType::Int16:
			OutType = TEXT("int16");
			OutSizeBytes = 2;
			OutIsSignedInt = true;
			return true;
		case asEPrimitiveType::Int32:
			OutType = TEXT("int32");
			OutSizeBytes = 4;
			OutIsSignedInt = true;
			return true;
		case asEPrimitiveType::Int64:
			OutType = TEXT("int64");
			OutSizeBytes = 8;
			OutIsSignedInt = true;
			return true;
		case asEPrimitiveType::UInt8:
			OutType = TEXT("uint8");
			OutSizeBytes = 1;
			return true;
		case asEPrimitiveType::UInt16:
			OutType = TEXT("uint16");
			OutSizeBytes = 2;
			return true;
		case asEPrimitiveType::UInt32:
			OutType = TEXT("uint32");
			OutSizeBytes = 4;
			return true;
		case asEPrimitiveType::UInt64:
			OutType = TEXT("uint64");
			OutSizeBytes = 8;
			return true;
		case asEPrimitiveType::Float32:
			OutType = TEXT("float");
			OutSizeBytes = 4;
			OutIsFloat = true;
			return true;
		case asEPrimitiveType::Float64:
			OutType = TEXT("double");
			OutSizeBytes = 8;
			OutIsFloat = true;
			return true;
		default:
			return false;
		}
	}

	static FAngelscriptHash256 HashDomainUtf8Parts(const ANSICHAR* Domain, TConstArrayView<FString> Parts)
	{
		FBlake3 Hasher;
		Hasher.Update(Domain, FCStringAnsi::Strlen(Domain) + 1);
		for (const FString& Part : Parts)
		{
			FTCHARToUTF8 Utf8(*Part);
			const uint32 Len = static_cast<uint32>(Utf8.Length());
			Hasher.Update(&Len, sizeof(Len));
			if (Len > 0)
			{
				Hasher.Update(Utf8.Get(), Len);
			}
		}
		FAngelscriptHash256 Out;
		Out.Value = Hasher.Finalize();
		return Out;
	}

	static FString ToUnsignedIntegerCppType(const FString& SignedType)
	{
		if (SignedType == TEXT("int8")) return TEXT("uint8");
		if (SignedType == TEXT("int16")) return TEXT("uint16");
		if (SignedType == TEXT("int32")) return TEXT("uint32");
		if (SignedType == TEXT("int64")) return TEXT("uint64");
		return FString();
	}

	static bool IsSupportedStackNativeValueCppType(const FString& CppType)
	{
		static const TSet<FString> Allowed = {
			TEXT("FVector"), TEXT("FVector2D"), TEXT("FVector4"),
			TEXT("FVector3f"), TEXT("FVector2f"), TEXT("FVector4f"),
			TEXT("FRotator"), TEXT("FRotator3f"),
			TEXT("FQuat"), TEXT("FQuat4f"),
			TEXT("FTransform"), TEXT("FTransform3f"),
			TEXT("FBox"), TEXT("FBox2D"), TEXT("FPlane"), TEXT("FSphere"), TEXT("FMatrix"),
			TEXT("FColor"), TEXT("FLinearColor"),
			TEXT("FIntPoint"), TEXT("FIntVector"),
			TEXT("FRandomStream"), TEXT("FGuid"), TEXT("FTimespan"), TEXT("FDateTime"),
			TEXT("FString"), TEXT("FName"), TEXT("FText"),
		};
		return Allowed.Contains(CppType);
	}

	static bool IsSupportedStackContainerCppType(const FString& CppType)
	{
		return CppType.StartsWith(TEXT("TArray<"))
			|| CppType.StartsWith(TEXT("TMap<"))
			|| CppType.StartsWith(TEXT("TSet<"));
	}

	static bool IsOpaqueNativeValueCppType(const FString& CppType)
	{
		return CppType.StartsWith(TEXT("TAsOpaqueNativeValue<"));
	}

	static bool IsSupportedStackObjectCppType(const FString& CppType)
	{
		return IsSupportedStackNativeValueCppType(CppType)
			|| IsSupportedStackContainerCppType(CppType)
			|| IsOpaqueNativeValueCppType(CppType);
	}

	static bool IsSupportedContainerIteratorTemplateName(const FString& Name)
	{
		return Name == TEXT("TArrayIterator") || Name == TEXT("TArrayConstIterator")
			|| Name == TEXT("TMapIterator") || Name == TEXT("TMapConstIterator")
			|| Name == TEXT("TSetIterator") || Name == TEXT("TSetConstIterator")
			|| Name == TEXT("TSubclassOf");
	}

	static bool TrySpellDataTypeCpp(
		const asCDataType& DataType,
		FString& OutCppType,
		FString& OutRawParamType,
		int32& OutStackDWords,
		bool& bOutIsRef,
		bool bAllowVoid,
		bool bAllowRef = false,
		bool bAllowNativeValue = false);

	static bool TrySpellGenericContainerTypeInfoCpp(
		const asCTypeInfo* TypeInfo,
		FString& OutCppType,
		FString* OutContainerKind = nullptr,
		FString* OutElem0 = nullptr,
		FString* OutElem1 = nullptr)
	{
		if (TypeInfo == nullptr
			|| (TypeInfo->GetFlags() & asOBJ_TEMPLATE) == 0
			|| (TypeInfo->GetFlags() & asOBJ_SCRIPT_OBJECT) != 0)
		{
			return false;
		}
		const asCObjectType* ObjType = CastToObjectType(const_cast<asCTypeInfo*>(TypeInfo));
		if (ObjType == nullptr)
		{
			return false;
		}
		const FString Name = UTF8_TO_TCHAR(ObjType->name.AddressOf());
		if (IsSupportedContainerIteratorTemplateName(Name) && ObjType->GetSize() > 0)
		{
			OutCppType = FString::Printf(TEXT("TAsOpaqueNativeValue<%d>"), ObjType->GetSize());
			if (OutContainerKind) *OutContainerKind = Name;
			return true;
		}
		if (Name == TEXT("TArray") || Name == TEXT("TSet"))
		{
			if (ObjType->templateSubTypes.GetLength() != 1)
			{
				return false;
			}
			FString ElemCpp, ElemRaw;
			int32 ElemDWords = 0;
			bool bElemRef = false;
			if (!TrySpellDataTypeCpp(ObjType->templateSubTypes[0], ElemCpp, ElemRaw, ElemDWords, bElemRef, /*bAllowVoid=*/false, /*bAllowRef=*/false, /*bAllowNativeValue=*/true))
			{
				return false;
			}
			if (IsSupportedStackContainerCppType(ElemCpp))
			{
				return false;
			}
			OutCppType = FString::Printf(TEXT("%s<%s>"), *Name, *ElemCpp);
			if (OutContainerKind) *OutContainerKind = Name;
			if (OutElem0) *OutElem0 = ElemCpp;
			return true;
		}
		if (Name == TEXT("TMap"))
		{
			if (ObjType->templateSubTypes.GetLength() != 2)
			{
				return false;
			}
			FString KeyCpp, KeyRaw, ValCpp, ValRaw;
			int32 KeyDWords = 0, ValDWords = 0;
			bool bKeyRef = false, bValRef = false;
			if (!TrySpellDataTypeCpp(ObjType->templateSubTypes[0], KeyCpp, KeyRaw, KeyDWords, bKeyRef, /*bAllowVoid=*/false, /*bAllowRef=*/false, /*bAllowNativeValue=*/true)
				|| !TrySpellDataTypeCpp(ObjType->templateSubTypes[1], ValCpp, ValRaw, ValDWords, bValRef, /*bAllowVoid=*/false, /*bAllowRef=*/false, /*bAllowNativeValue=*/true))
			{
				return false;
			}
			if (IsSupportedStackContainerCppType(KeyCpp) || IsSupportedStackContainerCppType(ValCpp))
			{
				return false;
			}
			OutCppType = FString::Printf(TEXT("TMap<%s, %s>"), *KeyCpp, *ValCpp);
			if (OutContainerKind) *OutContainerKind = Name;
			if (OutElem0) *OutElem0 = KeyCpp;
			if (OutElem1) *OutElem1 = ValCpp;
			return true;
		}
		return false;
	}

	static bool TrySpellNativeValueTypeInfoCpp(const asCTypeInfo* TypeInfo, FString& OutCppType)
	{
		if (TypeInfo == nullptr
			|| (TypeInfo->GetFlags() & asOBJ_VALUE) == 0
			|| (TypeInfo->GetFlags() & asOBJ_SCRIPT_OBJECT) != 0)
		{
			return false;
		}
		if (TypeInfo->GetSubTypeCount() != 0)
		{
			return TrySpellGenericContainerTypeInfoCpp(TypeInfo, OutCppType);
		}
		FAngelscriptTypeUsage Usage = FAngelscriptTypeUsage::FromTypeId(TypeInfo->GetTypeId());
		if (Usage.IsValid())
		{
			FAngelscriptType::FCppForm CppForm;
			if (Usage.GetCppForm(CppForm) && !CppForm.CppType.IsEmpty() && IsSupportedStackNativeValueCppType(CppForm.CppType))
			{
				OutCppType = CppForm.CppType;
				return true;
			}
		}
		const FString TypeName = UTF8_TO_TCHAR(TypeInfo->GetName());
		if (IsSupportedStackNativeValueCppType(TypeName))
		{
			OutCppType = TypeName;
			return true;
		}
		return false;
	}

	static bool IsUObjectHandleCppType(const FString& CppType)
	{
		return CppType == TEXT("UObject*") || CppType == TEXT("UClass*");
	}

	static bool IsUObjectRefTypeInfo(const asCTypeInfo* TypeInfo, FString& OutCppType)
	{
		if (TypeInfo == nullptr)
		{
			return false;
		}
		const asDWORD Flags = TypeInfo->GetFlags();
		if ((Flags & asOBJ_REF) == 0 || (Flags & asOBJ_NOCOUNT) == 0)
		{
			return false;
		}
		const FString Name = UTF8_TO_TCHAR(TypeInfo->GetName());
		if (Name == TEXT("UClass"))
		{
			OutCppType = TEXT("UClass*");
			return true;
		}
		OutCppType = TEXT("UObject*");
		return true;
	}

	static bool TrySpellDataTypeCpp(
		const asCDataType& DataType,
		FString& OutCppType,
		FString& OutRawParamType,
		int32& OutStackDWords,
		bool& bOutIsRef,
		bool bAllowVoid,
		bool bAllowRef,
		bool bAllowNativeValue)
	{
		bOutIsRef = false;
		if (DataType.IsObjectHandle() || (DataType.IsObject() && DataType.GetTypeInfo() != nullptr && (DataType.GetTypeInfo()->GetFlags() & asOBJ_REF) != 0))
		{
			if (!bAllowNativeValue)
			{
				return false;
			}
			if (DataType.IsReference())
			{
				if (!bAllowRef)
				{
					return false;
				}
				bOutIsRef = true;
			}
			FString HandleCpp;
			if (!IsUObjectRefTypeInfo(DataType.GetTypeInfo(), HandleCpp))
			{
				return false;
			}
			OutCppType = HandleCpp;
			OutRawParamType = bOutIsRef ? (HandleCpp + TEXT("*")) : HandleCpp;
			OutStackDWords = AS_PTR_SIZE;
			return true;
		}
		if (DataType.IsObject())
		{
			if (!bAllowNativeValue)
			{
				return false;
			}
			if (DataType.IsReference())
			{
				if (!bAllowRef)
				{
					return false;
				}
				bOutIsRef = true;
			}
			FString NativeCpp;
			if (!TrySpellNativeValueTypeInfoCpp(DataType.GetTypeInfo(), NativeCpp))
			{
				return false;
			}
			OutCppType = NativeCpp;
			OutRawParamType = NativeCpp + TEXT("*");
			OutStackDWords = AS_PTR_SIZE;
			return true;
		}
		if (DataType.IsReference())
		{
			if (!bAllowRef)
			{
				return false;
			}
			bOutIsRef = true;
		}
		auto Finalize = [&](const TCHAR* Cpp, const TCHAR* Raw, int32 ValDWords) -> bool
		{
			OutCppType = Cpp;
			OutRawParamType = bOutIsRef ? (FString(Cpp) + TEXT("*")) : FString(Raw);
			OutStackDWords = bOutIsRef ? 2 : ValDWords;
			return true;
		};
		if (DataType.IsEnumType())
		{
			const int32 Bytes = DataType.GetSizeInMemoryBytes();
			if (Bytes == 1) return Finalize(TEXT("uint8"), TEXT("asBYTE"), 1);
			if (Bytes == 2) return Finalize(TEXT("uint16"), TEXT("asWORD"), 1);
			if (Bytes == 4) return Finalize(TEXT("int32"), TEXT("asDWORD"), 1);
			if (Bytes == 8) return Finalize(TEXT("int64"), TEXT("asQWORD"), 2);
			return false;
		}
		switch (DataType.GetTokenType())
		{
		case ttVoid:
			if (!bAllowVoid || bOutIsRef) return false;
			OutCppType = TEXT("void"); OutRawParamType = TEXT("void"); OutStackDWords = 0; return true;
		case ttBool:
			return Finalize(TEXT("bool"), TEXT("asBYTE"), 1);
		case ttInt8:
			return Finalize(TEXT("int8"), TEXT("asBYTE"), 1);
		case ttInt16:
			return Finalize(TEXT("int16"), TEXT("asWORD"), 1);
		case ttInt:
			return Finalize(TEXT("int32"), TEXT("asDWORD"), 1);
		case ttInt64:
			return Finalize(TEXT("int64"), TEXT("asQWORD"), 2);
		case ttUInt8:
			return Finalize(TEXT("uint8"), TEXT("asBYTE"), 1);
		case ttUInt16:
			return Finalize(TEXT("uint16"), TEXT("asWORD"), 1);
		case ttUInt:
			return Finalize(TEXT("uint32"), TEXT("asDWORD"), 1);
		case ttUInt64:
			return Finalize(TEXT("uint64"), TEXT("asQWORD"), 2);
		case ttFloat32:
			return Finalize(TEXT("float"), TEXT("float"), 1);
		case ttFloat64:
			return Finalize(TEXT("double"), TEXT("double"), 2);
		default:
			return false;
		}
	}

	static FString EscapeCppWideLiteral(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len() + 8);
		for (TCHAR Ch : In)
		{
			switch (Ch)
			{
			case TEXT('\\'): Out += TEXT("\\\\"); break;
			case TEXT('\"'): Out += TEXT("\\\""); break;
			case TEXT('\n'): Out += TEXT("\\n"); break;
			case TEXT('\r'): Out += TEXT("\\r"); break;
			case TEXT('\t'): Out += TEXT("\\t"); break;
			default: Out.AppendChar(Ch); break;
			}
		}
		return Out;
	}

	static const asCTypeInfo* ResolveNominalTypeInfo(const asCScriptEngine* Engine, const asIScriptModule* ScriptModule, const asCNominalType* Nominal, const asCCompilationSession* Session = nullptr)
	{
		if (Engine == nullptr || Nominal == nullptr)
		{
			return nullptr;
		}
		for (const asCDefinitions* Set : Engine->GetRegisteredDefinitions())
		{
			if (Set == nullptr) continue;
			if (const asCTypeInfo* TypeInfo = Set->FindType(Nominal->GetDeclarationIdentity()))
			{
				return TypeInfo;
			}
		}
		if (ScriptModule != nullptr && Session != nullptr)
		{
			if (const asCNamedDecl* Named = Session->FindNominalDeclaration(Nominal->GetDeclarationIdentity()))
			{
				const FTCHARToUTF8 NameUtf8(*Named->GetName());
				if (asITypeInfo* Found = ScriptModule->GetTypeInfoByName(NameUtf8.Get()))
				{
					return static_cast<const asCTypeInfo*>(Found);
				}
			}
		}
		return nullptr;
	}

	static bool TrySpellQualTypeCpp(const asCScriptEngine* Engine, const asCQualType& QualType, FString& OutCppType, bool bAllowVoid = false, bool bAllowNativeValue = false, bool bAllowRef = false, const asIScriptModule* ScriptModule = nullptr, const asCCompilationSession* Session = nullptr)
	{
		if (!QualType.IsValid() || (QualType.IsReference() && !bAllowRef))
		{
			return false;
		}
		if (QualType.IsHandle() && !bAllowNativeValue)
		{
			return false;
		}
		const asCType* Type = QualType.GetType();
		if (Type == nullptr)
		{
			return false;
		}
		if (const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type))
		{
			if (QualType.IsHandle())
			{
				return false;
			}
			int32 SizeBytes = 0;
			bool bSigned = false;
			bool bFloat = false;
			if (Builtin->GetPrimitive() == asEPrimitiveType::Void && !bAllowVoid)
			{
				return false;
			}
			return TrySpellPrimitiveCppType(Builtin->GetPrimitive(), OutCppType, SizeBytes, bSigned, bFloat);
		}
		if (const asCNominalType* Nominal = dyn_cast<asCNominalType>(Type))
		{
			if (const asCTypeInfo* TypeInfo = ResolveNominalTypeInfo(Engine, ScriptModule, Nominal, Session))
			{
				if (!QualType.IsHandle() && (TypeInfo->GetFlags() & asOBJ_ENUM) != 0)
				{
					const int32 Bytes = TypeInfo->GetSize();
					if (Bytes == 1) { OutCppType = TEXT("uint8"); return true; }
					if (Bytes == 2) { OutCppType = TEXT("uint16"); return true; }
					if (Bytes == 4) { OutCppType = TEXT("int32"); return true; }
					if (Bytes == 8) { OutCppType = TEXT("int64"); return true; }
				}
				if (bAllowNativeValue && IsUObjectRefTypeInfo(TypeInfo, OutCppType))
				{
					return true;
				}
				if (!QualType.IsHandle() && bAllowNativeValue && TrySpellNativeValueTypeInfoCpp(TypeInfo, OutCppType))
				{
					return true;
				}
			}
		}
		if (bAllowNativeValue)
		{
			if (const asCGenericType* Generic = dyn_cast<asCGenericType>(Type))
			{
				if (const asCNominalType* TemplateNominal = dyn_cast<asCNominalType>(Generic->GetTemplateType()))
				{
					const asCTypeInfo* TemplateInfo = nullptr;
					if (Engine != nullptr)
					{
						for (const asCDefinitions* Set : Engine->GetRegisteredDefinitions())
						{
							if (Set != nullptr)
							{
								TemplateInfo = Set->FindType(TemplateNominal->GetDeclarationIdentity());
								if (TemplateInfo != nullptr) break;
							}
						}
					}
					if (TemplateInfo != nullptr)
					{
						const FString TemplateName = UTF8_TO_TCHAR(TemplateInfo->GetName());
						const TConstArrayView<asCQualType> TypeArgs = Generic->GetArguments();
						if (IsSupportedContainerIteratorTemplateName(TemplateName))
						{
							int32 IterSize = TemplateInfo->GetSize();
							if (IterSize <= 0 && Engine != nullptr)
							{
								const asCTypeInfo* InstType = nullptr;
								for (const asCDefinitions* Set : Engine->GetRegisteredDefinitions())
								{
									if (Set == nullptr) continue;
									for (asCTypeInfo* Candidate : Set->GetTypes())
									{
										if (Candidate != nullptr && UTF8_TO_TCHAR(Candidate->GetName()) == TemplateName && Candidate->GetSize() > 0)
										{
											InstType = Candidate;
											break;
										}
									}
									if (InstType != nullptr) break;
								}
								if (InstType != nullptr)
								{
									IterSize = InstType->GetSize();
								}
							}
							if (IterSize > 0)
							{
								OutCppType = FString::Printf(TEXT("TAsOpaqueNativeValue<%d>"), IterSize);
								return true;
							}
						}
						if ((TemplateName == TEXT("TArray") || TemplateName == TEXT("TSet")) && TypeArgs.Num() == 1)
						{
							FString ElemCpp;
							if (TrySpellQualTypeCpp(Engine, TypeArgs[0], ElemCpp, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true)
								&& !IsSupportedStackContainerCppType(ElemCpp))
							{
								OutCppType = FString::Printf(TEXT("%s<%s>"), *TemplateName, *ElemCpp);
								return true;
							}
						}
						if (TemplateName == TEXT("TMap") && TypeArgs.Num() == 2)
						{
							FString KeyCpp, ValCpp;
							if (TrySpellQualTypeCpp(Engine, TypeArgs[0], KeyCpp, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true)
								&& TrySpellQualTypeCpp(Engine, TypeArgs[1], ValCpp, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true)
								&& !IsSupportedStackContainerCppType(KeyCpp)
								&& !IsSupportedStackContainerCppType(ValCpp))
							{
								OutCppType = FString::Printf(TEXT("TMap<%s, %s>"), *KeyCpp, *ValCpp);
								return true;
							}
						}
					}
				}
			}
		}
		return false;
	}

	static FString MakeSafeCppIdent(const FString& RawName, uint32 LocalId)
	{
		FString Safe;
		Safe.Reserve(RawName.Len() + 16);
		for (TCHAR Ch : RawName)
		{
			if (FChar::IsAlnum(Ch) || Ch == TEXT('_'))
			{
				Safe.AppendChar(Ch);
			}
			else
			{
				Safe.AppendChar(TEXT('_'));
			}
		}
		if (Safe.IsEmpty())
		{
			Safe = TEXT("v");
		}
		return FString::Printf(TEXT("v_%s_%u"), *Safe, LocalId);
	}

	static FString MakeIndent(int32 Depth)
	{
		FString Out;
		for (int32 i = 0; i < Depth; ++i)
		{
			Out += TEXT("\t");
		}
		return Out;
	}

	static void CollectFunctionDecls(const asCDeclContext* DeclCtx, const FString& CurrentNs, TArray<TPair<FString, const asCFunctionDecl*>>& OutDecls)
	{
		if (DeclCtx == nullptr)
		{
			return;
		}
		for (const asCDecl* Decl : DeclCtx->GetDecls())
		{
			if (Decl == nullptr)
			{
				continue;
			}
			if (const asCFunctionDecl* FnDecl = dyn_cast<asCFunctionDecl>(Decl))
			{
				OutDecls.Emplace(CurrentNs, FnDecl);
			}
			else if (const asCNamespaceDecl* NsDecl = dyn_cast<asCNamespaceDecl>(Decl))
			{
				const FString ChildNs = CurrentNs.IsEmpty()
					? NsDecl->GetName()
					: (CurrentNs + TEXT("::") + NsDecl->GetName());
				CollectFunctionDecls(NsDecl, ChildNs, OutDecls);
			}
		}
	}

	static const asCFunctionDecl* FindMatchingFunctionDecl(
		const asCCompilationSession& Session,
		const asCScriptFunction& ScriptFn)
	{
		if (ScriptFn.objectType != nullptr)
		{
			// Class methods are deferred until object/this lowering is enabled.
			return nullptr;
		}
		const asCTranslationUnitDecl* TU = Session.GetTranslationUnit();
		if (TU == nullptr)
		{
			return nullptr;
		}
		const FString TargetName = UTF8_TO_TCHAR(ScriptFn.GetName());
		const FString TargetNs = ScriptFn.nameSpace != nullptr
			? UTF8_TO_TCHAR(ScriptFn.nameSpace->name.AddressOf())
			: FString();
		const int32 TargetParamCount = static_cast<int32>(ScriptFn.parameterTypes.GetLength());

		TArray<TPair<FString, const asCFunctionDecl*>> AllFns;
		CollectFunctionDecls(TU, FString(), AllFns);

		const asCFunctionDecl* Match = nullptr;
		int32 MatchCount = 0;
		for (const TPair<FString, const asCFunctionDecl*>& Pair : AllFns)
		{
			const asCFunctionDecl* Candidate = Pair.Value;
			if (Candidate == nullptr || Candidate->GetBody() == nullptr)
			{
				continue;
			}
			if (Pair.Key != TargetNs || Candidate->GetName() != TargetName)
			{
				continue;
			}
			if (Candidate->GetParameters().Num() != TargetParamCount)
			{
				continue;
			}
			Match = Candidate;
			++MatchCount;
		}
		return MatchCount == 1 ? Match : nullptr;
	}

	struct FDirectCallSignatureInfo
	{
		FString SymbolBase;
		TArray<bool> ParamIsRef;
		TArray<FString> ParamCppTypes;
	};

	class FTypedASTCppEmitter
	{
	public:
		FTypedASTCppEmitter(
			const asCScriptEngine* InEngine,
			const asIScriptModule* InScriptModule,
			const asCCompilationSession* InSession,
			const TMap<asIScriptModule*, FAngelscriptStableModuleKey>& InModuleKeyByScriptModule,
			const FString& InReturnCppType,
			const TMap<const asCVarDecl*, FString>& InParamNames,
			const TMap<const asCFunctionDecl*, FDirectCallSignatureInfo>& InDirectCallSymbols,
			TArray<FAngelscriptJITGenerationReference>& InOutReferences)
			: Engine(InEngine)
			, ScriptModule(InScriptModule)
			, Session(InSession)
			, ModuleKeyByScriptModule(InModuleKeyByScriptModule)
			, ReturnCppType(InReturnCppType)
			, ParamNames(InParamNames)
			, DirectCallSymbols(InDirectCallSymbols)
			, OutReferences(InOutReferences)
		{
		}

		bool EmitBody(const asCStmt* BodyStmt, FString& OutCpp, FString& OutReason)
		{
			if (BodyStmt == nullptr)
			{
				OutReason = TEXT("Function has no AST body.");
				return false;
			}
			if (const asCCompoundStmt* Compound = dyn_cast<asCCompoundStmt>(BodyStmt))
			{
				for (const asCStmt* Child : Compound->GetStatements())
				{
					if (!EmitStmt(Child, 1, OutCpp, OutReason))
					{
						return false;
					}
				}
				return true;
			}
			return EmitStmt(BodyStmt, 1, OutCpp, OutReason);
		}

		const TSet<const asCFunctionDecl*>& GetDirectCallees() const
		{
			return DirectCallees;
		}

	private:
		const asCScriptEngine* Engine = nullptr;
		const asIScriptModule* ScriptModule = nullptr;
		const asCCompilationSession* Session = nullptr;
		const TMap<asIScriptModule*, FAngelscriptStableModuleKey>& ModuleKeyByScriptModule;
		FString ReturnCppType;
		const TMap<const asCVarDecl*, FString>& ParamNames;
		const TMap<const asCFunctionDecl*, FDirectCallSignatureInfo>& DirectCallSymbols;
		TArray<FAngelscriptJITGenerationReference>& OutReferences;
		TSet<const asCFunctionDecl*> DirectCallees;
		TMap<const asCVarDecl*, FString> LocalNames;
		TSet<const asCVarDecl*> MapIterVars;
		TMap<const asCGlobalProperty*, uint32> GlobalSlotByProp;
		TMap<const asCScriptFunction*, uint32> ExternalFuncSlotByFunc;
		TMap<const asCTypeInfo*, uint32> TypeSlotByType;

		bool TryGetOrAddTypeSlot(const asCTypeInfo* TypeInfo, uint32& OutSlot)
		{
			if (TypeInfo == nullptr)
			{
				return false;
			}
			if (const uint32* Existing = TypeSlotByType.Find(TypeInfo))
			{
				OutSlot = *Existing;
				return true;
			}
			FAngelscriptArtifactReference Ref;
			if (TypeInfo->module != nullptr)
			{
				const FAngelscriptStableModuleKey* FoundModKey = ModuleKeyByScriptModule.Find(TypeInfo->module);
				if (FoundModKey == nullptr)
				{
					return false;
				}
				FAngelscriptStableTypeKey TypeKey;
				if (!FAngelscriptCacheStableSymbolIdentity::TryBuildLocalTypeKey(*FoundModKey, *TypeInfo, TypeKey))
				{
					return false;
				}
				Ref.Kind = EAngelscriptArtifactReferenceKind::ScriptType;
				Ref.StableKey = TypeKey.Hash;
				Ref.ExpectedAbi = HashDomainUtf8Parts(
					"AS.StaticJIT.ScriptTypeAbi.v1", { UTF8_TO_TCHAR(TypeInfo->GetName()) });
			}
			else if (!FAngelscriptCacheEnvironmentIdentity::TryBuildTypeReference(*TypeInfo, Ref))
			{
				return false;
			}

			for (int32 i = 0; i < OutReferences.Num(); ++i)
			{
				if (OutReferences[i].Reference == Ref)
				{
					OutSlot = static_cast<uint32>(i);
					TypeSlotByType.Add(TypeInfo, OutSlot);
					return true;
				}
			}
			OutSlot = static_cast<uint32>(OutReferences.Num());
			FAngelscriptJITGenerationReference& GenRef = OutReferences.Emplace_GetRef();
			GenRef.Flags = EAngelscriptJITReferenceSlotFlags::None;
			GenRef.Reference = Ref;
			TypeSlotByType.Add(TypeInfo, OutSlot);
			return true;
		}

		bool TryEmitTier1TArrayMethodCall(
			const asCScriptFunction* ExtFn,
			const asCExpr* BaseExpr,
			const TConstArrayView<asCExpr*> Args,
			FString& Out,
			FString& OutReason)
		{
			if (ExtFn == nullptr || ExtFn->objectType == nullptr || BaseExpr == nullptr)
			{
				return false;
			}
			const FString MethodName = UTF8_TO_TCHAR(ExtFn->name.AddressOf());
			auto EmitBaseAndArgs = [&](TArray<FString>& OutArgs, FString& OutBase) -> bool
			{
				if (!EmitExpr(BaseExpr, OutBase, OutReason)) return false;
				OutArgs.Reserve(Args.Num());
				for (const asCExpr* Arg : Args)
				{
					FString S;
					if (!EmitExpr(Arg, S, OutReason)) return false;
					OutArgs.Add(MoveTemp(S));
				}
				return true;
			};

			// High-frequency UE value types (FVector / FString) direct C++ fast paths
			const FString OwnerTypeName = UTF8_TO_TCHAR(ExtFn->objectType->name.AddressOf());
			if (OwnerTypeName == TEXT("FVector"))
			{
				if (Args.Num() == 0)
				{
					if (MethodName == TEXT("Size") || MethodName == TEXT("SizeSquared")
						|| MethodName == TEXT("Size2D") || MethodName == TEXT("SizeSquared2D")
						|| MethodName == TEXT("IsZero") || MethodName == TEXT("GetAbs"))
					{
						FString BaseCpp; TArray<FString> EmittedArgs;
						if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
						Out = FString::Printf(TEXT("((%s).%s())"), *BaseCpp, *MethodName);
						return true;
					}
				}
				else if (Args.Num() == 1)
				{
					FString ArgCppType;
					const bool bArgIsVector = TrySpellQualTypeCpp(Engine, Args[0]->GetExpressionQualType(), ArgCppType, false, true, true)
						&& ArgCppType == TEXT("FVector");
					if (bArgIsVector)
					{
						if (MethodName == TEXT("DotProduct") || MethodName == TEXT("CrossProduct")
							|| MethodName == TEXT("Distance") || MethodName == TEXT("DistSquared"))
						{
							FString BaseCpp; TArray<FString> EmittedArgs;
							if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
							Out = FString::Printf(TEXT("FVector::%s(%s, %s)"), *MethodName, *BaseCpp, *EmittedArgs[0]);
							return true;
						}
						if (MethodName == TEXT("opAdd") || MethodName == TEXT("opSub") || MethodName == TEXT("opEquals"))
						{
							const TCHAR* Op = MethodName == TEXT("opAdd") ? TEXT("+") : (MethodName == TEXT("opSub") ? TEXT("-") : TEXT("=="));
							FString BaseCpp; TArray<FString> EmittedArgs;
							if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
							Out = FString::Printf(TEXT("((%s) %s (%s))"), *BaseCpp, Op, *EmittedArgs[0]);
							return true;
						}
					}
				}
			}
			else if (OwnerTypeName == TEXT("FTransform"))
			{
				if (Args.Num() == 0
					&& (MethodName == TEXT("GetLocation") || MethodName == TEXT("GetRotation")
						|| MethodName == TEXT("GetScale3D") || MethodName == TEXT("Inverse")))
				{
					FString BaseCpp; TArray<FString> EmittedArgs;
					if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
					Out = FString::Printf(TEXT("((%s).%s())"), *BaseCpp, *MethodName);
					return true;
				}
				if (Args.Num() == 1)
				{
					FString ArgCppType;
					if (TrySpellQualTypeCpp(Engine, Args[0]->GetExpressionQualType(), ArgCppType, false, true, true))
					{
						if (ArgCppType == TEXT("FTransform") && MethodName == TEXT("opMul"))
						{
							FString BaseCpp; TArray<FString> EmittedArgs;
							if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
							Out = FString::Printf(TEXT("((%s) * (%s))"), *BaseCpp, *EmittedArgs[0]);
							return true;
						}
						if (ArgCppType == TEXT("FVector")
							&& (MethodName == TEXT("TransformPosition") || MethodName == TEXT("TransformVector")
								|| MethodName == TEXT("InverseTransformPosition") || MethodName == TEXT("InverseTransformVector")))
						{
							FString BaseCpp; TArray<FString> EmittedArgs;
							if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
							Out = FString::Printf(TEXT("((%s).%s(%s))"), *BaseCpp, *MethodName, *EmittedArgs[0]);
							return true;
						}
					}
				}
			}
			else if (OwnerTypeName == TEXT("FQuat"))
			{
				if (Args.Num() == 0 && (MethodName == TEXT("Inverse") || MethodName == TEXT("GetNormalized")))
				{
					FString BaseCpp; TArray<FString> EmittedArgs;
					if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
					Out = FString::Printf(TEXT("((%s).%s())"), *BaseCpp, *MethodName);
					return true;
				}
				if (Args.Num() == 1)
				{
					FString ArgCppType;
					if (TrySpellQualTypeCpp(Engine, Args[0]->GetExpressionQualType(), ArgCppType, false, true, true))
					{
						if (ArgCppType == TEXT("FQuat") && MethodName == TEXT("opMul"))
						{
							FString BaseCpp; TArray<FString> EmittedArgs;
							if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
							Out = FString::Printf(TEXT("((%s) * (%s))"), *BaseCpp, *EmittedArgs[0]);
							return true;
						}
						if (ArgCppType == TEXT("FVector")
							&& (MethodName == TEXT("RotateVector") || MethodName == TEXT("UnrotateVector")))
						{
							FString BaseCpp; TArray<FString> EmittedArgs;
							if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
							Out = FString::Printf(TEXT("((%s).%s(%s))"), *BaseCpp, *MethodName, *EmittedArgs[0]);
							return true;
						}
					}
				}
			}
			else if (OwnerTypeName == TEXT("FRotator"))
			{
				if (Args.Num() == 0
					&& (MethodName == TEXT("Quaternion") || MethodName == TEXT("Vector") || MethodName == TEXT("GetNormalized")))
				{
					FString BaseCpp; TArray<FString> EmittedArgs;
					if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
					Out = FString::Printf(TEXT("((%s).%s())"), *BaseCpp, *MethodName);
					return true;
				}
				if (Args.Num() == 1 && (MethodName == TEXT("RotateVector") || MethodName == TEXT("UnrotateVector")))
				{
					FString ArgCppType;
					if (TrySpellQualTypeCpp(Engine, Args[0]->GetExpressionQualType(), ArgCppType, false, true, true)
						&& ArgCppType == TEXT("FVector"))
					{
						FString BaseCpp; TArray<FString> EmittedArgs;
						if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
						Out = FString::Printf(TEXT("((%s).%s(%s))"), *BaseCpp, *MethodName, *EmittedArgs[0]);
						return true;
					}
				}
			}
			else if (OwnerTypeName == TEXT("FString"))
			{
				if (Args.Num() == 0)
				{
					if (MethodName == TEXT("Len"))
					{
						FString BaseCpp; TArray<FString> EmittedArgs;
						if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
						Out = FString::Printf(TEXT("static_cast<int32>((%s).Len())"), *BaseCpp);
						return true;
					}
					if (MethodName == TEXT("IsEmpty") || MethodName == TEXT("Empty")
						|| MethodName == TEXT("ToUpper") || MethodName == TEXT("ToLower"))
					{
						FString BaseCpp; TArray<FString> EmittedArgs;
						if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
						Out = FString::Printf(TEXT("((%s).%s())"), *BaseCpp, *MethodName);
						return true;
					}
				}
				else if (Args.Num() == 1)
				{
					FString ArgCppType;
					const bool bArgIsString = TrySpellQualTypeCpp(Engine, Args[0]->GetExpressionQualType(), ArgCppType, false, true, true)
						&& ArgCppType == TEXT("FString");
					if (bArgIsString && (MethodName == TEXT("opAdd") || MethodName == TEXT("opEquals")))
					{
						const TCHAR* Op = MethodName == TEXT("opAdd") ? TEXT("+") : TEXT("==");
						FString BaseCpp; TArray<FString> EmittedArgs;
						if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
						Out = FString::Printf(TEXT("((%s) %s (%s))"), *BaseCpp, Op, *EmittedArgs[0]);
						return true;
					}
				}
			}

			FString ContainerCpp, Kind, ElemCpp;
			if (!TrySpellGenericContainerTypeInfoCpp(ExtFn->objectType, ContainerCpp, &Kind, &ElemCpp))
			{
				return false;
			}
			if (Kind == TEXT("TMap") || Kind == TEXT("TSet"))
			{
				if (MethodName == TEXT("Num") && Args.Num() == 0)
				{
					FString BaseCpp; TArray<FString> EmittedArgs;
					if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
					Out = FString::Printf(TEXT("static_cast<int32>((%s).Num())"), *BaseCpp);
					return true;
				}
				if ((MethodName == TEXT("IsEmpty") || MethodName == TEXT("Empty") || MethodName == TEXT("Reset")) && Args.Num() == 0)
				{
					FString BaseCpp; TArray<FString> EmittedArgs;
					if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
					Out = FString::Printf(TEXT("((%s).%s())"), *BaseCpp, *MethodName);
					return true;
				}
				if (MethodName == TEXT("Contains") && Args.Num() == 1)
				{
					FString BaseCpp; TArray<FString> EmittedArgs;
					if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
					Out = FString::Printf(TEXT("((%s).Contains(%s))"), *BaseCpp, *EmittedArgs[0]);
					return true;
				}
				if (Kind == TEXT("TMap") && !ContainerCpp.Contains(TEXT("TAsOpaqueNativeValue")))
				{
					if (MethodName == TEXT("Add") && Args.Num() == 2
						&& ExtFn->returnType.GetTokenType() == ttVoid)
					{
						FString BaseCpp; TArray<FString> EmittedArgs;
						if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
						Out = FString::Printf(TEXT("asjit_map_add(%s, %s, %s)"), *BaseCpp, *EmittedArgs[0], *EmittedArgs[1]);
						return true;
					}
					if (MethodName == TEXT("Find") && Args.Num() == 2
						&& ExtFn->returnType.GetTokenType() == ttBool)
					{
						FString BaseCpp; TArray<FString> EmittedArgs;
						if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
						Out = FString::Printf(TEXT("asjit_map_find(%s, %s, %s)"), *BaseCpp, *EmittedArgs[0], *EmittedArgs[1]);
						return true;
					}
				}
				return false;
			}
			if (Kind != TEXT("TArray"))
			{
				return false;
			}

			if (MethodName == TEXT("Num") && Args.Num() == 0)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("static_cast<int32>((%s).Num())"), *BaseCpp);
				return true;
			}
			if (MethodName == TEXT("IsEmpty") && Args.Num() == 0)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("((%s).IsEmpty())"), *BaseCpp);
				return true;
			}
			if (MethodName == TEXT("Empty") && (Args.Num() == 0 || Args.Num() == 1))
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = Args.Num() == 0
					? FString::Printf(TEXT("asjit_array_empty(%s)"), *BaseCpp)
					: FString::Printf(TEXT("asjit_array_empty(%s, static_cast<int32>(%s))"), *BaseCpp, *EmittedArgs[0]);
				return true;
			}
			if (MethodName == TEXT("Reset") && (Args.Num() == 0 || Args.Num() == 1))
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = Args.Num() == 0
					? FString::Printf(TEXT("asjit_array_reset(%s)"), *BaseCpp)
					: FString::Printf(TEXT("asjit_array_reset(%s, static_cast<int32>(%s))"), *BaseCpp, *EmittedArgs[0]);
				return true;
			}
			if (MethodName == TEXT("Reserve") && Args.Num() == 1)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("asjit_array_reserve(%s, static_cast<int32>(%s))"), *BaseCpp, *EmittedArgs[0]);
				return true;
			}
			if (MethodName == TEXT("Add") && Args.Num() == 1)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("asjit_array_add(Execution, %s, %s)"), *BaseCpp, *EmittedArgs[0]);
				return true;
			}
			if (MethodName == TEXT("AddUnique") && Args.Num() == 1)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("asjit_array_add_unique(Execution, %s, %s)"), *BaseCpp, *EmittedArgs[0]);
				return true;
			}
			if (MethodName == TEXT("Contains") && Args.Num() == 1)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("((%s).Contains(%s))"), *BaseCpp, *EmittedArgs[0]);
				return true;
			}
			if (MethodName == TEXT("FindIndex") && Args.Num() == 1)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("static_cast<int32>((%s).Find(%s))"), *BaseCpp, *EmittedArgs[0]);
				return true;
			}
			if (MethodName == TEXT("RemoveAt") && Args.Num() == 1)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("asjit_array_remove_at(Execution, %s, static_cast<int32>(%s))"), *BaseCpp, *EmittedArgs[0]);
				return true;
			}
			if (MethodName == TEXT("Insert") && Args.Num() == 2)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("asjit_array_insert(Execution, %s, %s, static_cast<int32>(%s))"), *BaseCpp, *EmittedArgs[0], *EmittedArgs[1]);
				return true;
			}
			if (MethodName == TEXT("Sort") && (Args.Num() == 0 || Args.Num() == 1))
			{
				const bool bComparableElem = ElemCpp == TEXT("int8") || ElemCpp == TEXT("int16")
					|| ElemCpp == TEXT("int32") || ElemCpp == TEXT("int64")
					|| ElemCpp == TEXT("uint8") || ElemCpp == TEXT("uint16")
					|| ElemCpp == TEXT("uint32") || ElemCpp == TEXT("uint64")
					|| ElemCpp == TEXT("float") || ElemCpp == TEXT("double")
					|| ElemCpp == TEXT("FString");
				if (bComparableElem)
				{
					FString BaseCpp; TArray<FString> EmittedArgs;
					if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
					Out = Args.Num() == 0
						? FString::Printf(TEXT("asjit_array_sort(%s)"), *BaseCpp)
						: FString::Printf(TEXT("asjit_array_sort(%s, static_cast<bool>(%s))"), *BaseCpp, *EmittedArgs[0]);
					return true;
				}
			}
			if (MethodName == TEXT("opIndex") && Args.Num() == 1)
			{
				FString BaseCpp; TArray<FString> EmittedArgs;
				if (!EmitBaseAndArgs(EmittedArgs, BaseCpp)) return false;
				Out = FString::Printf(TEXT("asjit_array_at(Execution, %s, static_cast<int32>(%s))"), *BaseCpp, *EmittedArgs[0]);
				return true;
			}
			return false;
		}

		bool TryGetOrAddExternalFunctionSlot(const asCScriptFunction* ExtFn, uint32& OutSlot)
		{
			if (ExtFn == nullptr)
			{
				return false;
			}
			if (const uint32* Existing = ExternalFuncSlotByFunc.Find(ExtFn))
			{
				OutSlot = *Existing;
				return true;
			}
			FAngelscriptArtifactReference Ref;
			if (!FAngelscriptCacheEnvironmentIdentity::TryBuildFunctionReference(*ExtFn, Ref))
			{
				return false;
			}
			for (int32 i = 0; i < OutReferences.Num(); ++i)
			{
				if (OutReferences[i].Reference == Ref)
				{
					OutSlot = static_cast<uint32>(i);
					ExternalFuncSlotByFunc.Add(ExtFn, OutSlot);
					return true;
				}
			}
			OutSlot = static_cast<uint32>(OutReferences.Num());
			FAngelscriptJITGenerationReference& GenRef = OutReferences.Emplace_GetRef();
			GenRef.Flags = EAngelscriptJITReferenceSlotFlags::None;
			GenRef.Reference = Ref;
			ExternalFuncSlotByFunc.Add(ExtFn, OutSlot);
			return true;
		}

		const asCTypeInfo* FindRegisteredTypeInfo(const asCQualType& QualType) const
		{
			if (Engine == nullptr || !QualType.IsValid())
			{
				return nullptr;
			}
			const asCNominalType* Nominal = dyn_cast<asCNominalType>(QualType.GetType());
			if (Nominal == nullptr)
			{
				return nullptr;
			}
			for (const asCDefinitions* Set : Engine->GetRegisteredDefinitions())
			{
				if (Set == nullptr)
				{
					continue;
				}
				if (const asCTypeInfo* TypeInfo = Set->FindType(Nominal->GetDeclarationIdentity()))
				{
					return TypeInfo;
				}
			}
			return nullptr;
		}

		bool EmitExternalNativeCall(
			const asCScriptFunction* ExtFn,
			const asCExpr* BaseExpr,
			const TConstArrayView<asCExpr*> Args,
			bool bIsConstructor,
			const FString& CtorTargetCppType,
			FString& Out,
			FString& OutReason)
		{
			if (ExtFn == nullptr || ExtFn->funcType != asFUNC_SYSTEM)
			{
				OutReason = TEXT("External function is null or not a native system function.");
				return false;
			}
			if (Args.Num() != static_cast<int32>(ExtFn->parameterTypes.GetLength()))
			{
				OutReason = FString::Printf(TEXT("External call '%s' arg count mismatch."), UTF8_TO_TCHAR(ExtFn->name.AddressOf()));
				return false;
			}
			if (ExtFn->parameterOffsets.GetLength() != ExtFn->parameterTypes.GetLength())
			{
				const_cast<asCScriptFunction*>(ExtFn)->CalculateParameterOffsets();
			}

			asSSystemFunctionInterface* SysFunc = ExtFn->sysFuncIntf;
			std::shared_ptr<asSSystemFunctionInterface> AcquiredSysFunc;
			if (SysFunc == nullptr && Engine != nullptr)
			{
				AcquiredSysFunc = const_cast<asCScriptEngine*>(Engine)->AcquireSystemInterface(const_cast<asCScriptFunction*>(ExtFn));
				SysFunc = AcquiredSysFunc.get();
			}
			if (SysFunc == nullptr)
			{
				OutReason = FString::Printf(TEXT("External call '%s' missing system function interface."), UTF8_TO_TCHAR(ExtFn->name.AddressOf()));
				return false;
			}

			const bool bHasObject = bIsConstructor
				|| SysFunc->callConv == ICC_GENERIC_METHOD
				|| SysFunc->callConv >= ICC_THISCALL;
			if (!bIsConstructor && bHasObject && BaseExpr == nullptr)
			{
				OutReason = FString::Printf(TEXT("External method '%s' missing base object expression."), UTF8_TO_TCHAR(ExtFn->name.AddressOf()));
				return false;
			}
			const bool bReturnOnStack = !bIsConstructor && ExtFn->DoesReturnOnStack();

			FString RetCppType;
			FString RetRawType;
			int32 RetDWords = 0;
			bool bRetIsRef = false;
			if (bIsConstructor)
			{
				RetCppType = CtorTargetCppType;
			}
			else if (!TrySpellDataTypeCpp(ExtFn->returnType, RetCppType, RetRawType, RetDWords, bRetIsRef, /*bAllowVoid=*/true, /*bAllowRef=*/true, /*bAllowNativeValue=*/true))
			{
				OutReason = FString::Printf(TEXT("Unsupported return type on external call '%s'."), UTF8_TO_TCHAR(ExtFn->name.AddressOf()));
				return false;
			}

			// Validate and emit all argument expressions first.
			FString BaseCpp;
			if (!bIsConstructor && bHasObject)
			{
				if (!EmitExpr(BaseExpr, BaseCpp, OutReason))
				{
					return false;
				}
			}

			TArray<FString> ArgCppList;
			TArray<FString> ParamCppTypes;
			ArgCppList.Reserve(Args.Num());
			ParamCppTypes.Reserve(Args.Num());
			int32 TotalStackDWords = 2;
			if (bHasObject)
			{
				TotalStackDWords = FMath::Max(TotalStackDWords, AS_PTR_SIZE);
			}
			if (bReturnOnStack)
			{
				TotalStackDWords = FMath::Max(TotalStackDWords, (bHasObject ? AS_PTR_SIZE : 0) + AS_PTR_SIZE);
			}

			for (int32 i = 0; i < Args.Num(); ++i)
			{
				const asCDataType& PType = ExtFn->parameterTypes[i];
				if (PType.GetTokenType() == ttQuestion)
				{
					OutReason = FString::Printf(TEXT("External call '%s' uses ttQuestion parameter (deferred to BytecodeJIT)."), UTF8_TO_TCHAR(ExtFn->name.AddressOf()));
					return false;
				}
				FString ParamCpp, ParamRaw;
				int32 ParamDWords = 0;
				bool bParamRef = false;
				if (!TrySpellDataTypeCpp(PType, ParamCpp, ParamRaw, ParamDWords, bParamRef, /*bAllowVoid=*/false, /*bAllowRef=*/true, /*bAllowNativeValue=*/true))
				{
					OutReason = FString::Printf(TEXT("Unsupported parameter %d type on external call '%s'."), i, UTF8_TO_TCHAR(ExtFn->name.AddressOf()));
					return false;
				}
				FString ArgCpp;
				if (!EmitExpr(Args[i], ArgCpp, OutReason))
				{
					return false;
				}
				ArgCppList.Add(MoveTemp(ArgCpp));
				ParamCppTypes.Add(MoveTemp(ParamCpp));

				const int32 POffset = static_cast<int32>(ExtFn->parameterOffsets[i]);
				const int32 StackSlots = (PType.IsObject() || PType.IsReference()) ? AS_PTR_SIZE : PType.GetSizeOnStackDWords();
				TotalStackDWords = FMath::Max(TotalStackDWords, POffset + StackSlots);
			}

			// Tier-0 direct C++ value-type constructors (avoids ScriptCallNative stack packing for hot UE math types).
			if (bIsConstructor)
			{
				if (RetCppType == TEXT("FVector") && Args.Num() == 3)
				{
					Out = FString::Printf(TEXT("FVector(static_cast<double>(%s), static_cast<double>(%s), static_cast<double>(%s))"),
						*ArgCppList[0], *ArgCppList[1], *ArgCppList[2]);
					return true;
				}
				if (RetCppType == TEXT("FVector2D") && Args.Num() == 2)
				{
					Out = FString::Printf(TEXT("FVector2D(static_cast<double>(%s), static_cast<double>(%s))"),
						*ArgCppList[0], *ArgCppList[1]);
					return true;
				}
				if (RetCppType == TEXT("FRotator") && Args.Num() == 3)
				{
					Out = FString::Printf(TEXT("FRotator(static_cast<double>(%s), static_cast<double>(%s), static_cast<double>(%s))"),
						*ArgCppList[0], *ArgCppList[1], *ArgCppList[2]);
					return true;
				}
				if (RetCppType == TEXT("FQuat") && Args.Num() == 2
					&& ParamCppTypes[0] == TEXT("FVector"))
				{
					Out = FString::Printf(TEXT("FQuat(%s, static_cast<double>(%s))"),
						*ArgCppList[0], *ArgCppList[1]);
					return true;
				}
				if (RetCppType == TEXT("FTransform") && Args.Num() == 3
					&& ParamCppTypes[0] == TEXT("FQuat")
					&& ParamCppTypes[1] == TEXT("FVector")
					&& ParamCppTypes[2] == TEXT("FVector"))
				{
					Out = FString::Printf(TEXT("FTransform(%s, %s, %s)"),
						*ArgCppList[0], *ArgCppList[1], *ArgCppList[2]);
					return true;
				}
			}

			uint32 SlotIdx = 0;
			if (!TryGetOrAddExternalFunctionSlot(ExtFn, SlotIdx))
			{
				OutReason = FString::Printf(TEXT("Failed to build environment function reference for '%s'."), UTF8_TO_TCHAR(ExtFn->name.AddressOf()));
				return false;
			}

			// Tier-1 generic native function-pointer direct call for standard Cdecl / ObjFirst / ObjLast bindings.
			// Covers all UHT & C++ bindings with scalar/pointer/ref params without per-class whitelists or ScriptCallNative overhead.
			const bool bEligibleGenericDirectCall = !bIsConstructor
				&& !bReturnOnStack
				&& !bRetIsRef
				&& !IsOpaqueNativeValueCppType(RetCppType)
				&& SysFunc->passFirstParamMetaData == asEFirstParamMetaData::None
				&& SysFunc->auxiliary == nullptr
				&& SysFunc->cleanArgs.GetLength() == 0
				&& SysFunc->baseOffset == 0
				&& (SysFunc->callConv == ICC_CDECL
					|| SysFunc->callConv == ICC_CDECL_OBJFIRST
					|| SysFunc->callConv == ICC_CDECL_OBJLAST)
				&& (RetCppType == TEXT("void")
					|| IsUObjectHandleCppType(RetCppType)
					|| (!ExtFn->returnType.IsObject() && !ExtFn->returnType.IsReference()));

			if (bEligibleGenericDirectCall)
			{
				bool bAllParamsDirect = true;
				TArray<FString> DirectParamTypes;
				TArray<FString> DirectArgExprs;
				for (int32 i = 0; i < Args.Num(); ++i)
				{
					const asCDataType& PType = ExtFn->parameterTypes[i];
					if (IsOpaqueNativeValueCppType(ParamCppTypes[i]))
					{
						bAllParamsDirect = false;
						break;
					}
					if (!PType.IsReference() && PType.IsObject() && !IsUObjectHandleCppType(ParamCppTypes[i]))
					{
						bAllParamsDirect = false;
						break;
					}
					if (PType.IsReference())
					{
						const FString ConstPrefix = PType.IsReadOnly() ? TEXT("const ") : TEXT("");
						DirectParamTypes.Add(FString::Printf(TEXT("%s%s&"), *ConstPrefix, *ParamCppTypes[i]));
						DirectArgExprs.Add(ArgCppList[i]);
					}
					else
					{
						DirectParamTypes.Add(ParamCppTypes[i]);
						DirectArgExprs.Add(FString::Printf(TEXT("static_cast<%s>(%s)"), *ParamCppTypes[i], *ArgCppList[i]));
					}
				}

				if (bAllParamsDirect)
				{
					const bool bSelfIsHandleDirect = bHasObject
						&& ExtFn->objectType != nullptr
						&& ((ExtFn->objectType->GetFlags() & asOBJ_REF) != 0);
					FString SelfParamType;
					if (bHasObject)
					{
						SelfParamType = TEXT("void*");
					}

					TArray<FString> FullParamTypes;
					TArray<FString> FullArgExprs;
					if (SysFunc->callConv == ICC_CDECL_OBJFIRST)
					{
						FullParamTypes.Add(SelfParamType);
						FullArgExprs.Add(TEXT("_selfPtr"));
					}
					for (int32 i = 0; i < DirectParamTypes.Num(); ++i)
					{
						FullParamTypes.Add(DirectParamTypes[i]);
						FullArgExprs.Add(DirectArgExprs[i]);
					}
					if (SysFunc->callConv == ICC_CDECL_OBJLAST)
					{
						FullParamTypes.Add(SelfParamType);
						FullArgExprs.Add(TEXT("_selfPtr"));
					}

					const FString ParamSig = FString::Join(FullParamTypes, TEXT(", "));
					const FString CallArgs = FString::Join(FullArgExprs, TEXT(", "));
					const FString DirectRetType = IsUObjectHandleCppType(RetCppType) ? TEXT("void*") : RetCppType;
					const bool bPassSelf = bHasObject;
					FString DirectCode = bPassSelf
						? FString::Printf(TEXT("([&](auto&& _selfObj) -> %s { "), *RetCppType)
						: FString::Printf(TEXT("([&]() -> %s { "), *RetCppType);
					if (bHasObject)
					{
						if (bSelfIsHandleDirect)
						{
							const FString NullRet = (RetCppType == TEXT("void"))
								? TEXT("return;")
								: (IsUObjectHandleCppType(RetCppType) ? TEXT("return nullptr;") : FString::Printf(TEXT("return %s{};"), *RetCppType));
							DirectCode += FString::Printf(
								TEXT("void* _selfPtr = static_cast<void*>(_selfObj); if (UNLIKELY(_selfPtr == nullptr)) { FStaticJITFunction::SetNullPointerException(Execution); %s } "),
								*NullRet);
						}
						else
						{
							DirectCode += TEXT("void* _selfPtr = const_cast<void*>(static_cast<const void*>(&_selfObj)); ");
						}
					}
					DirectCode += FString::Printf(
						TEXT("auto _directFn = reinterpret_cast<%s(*)(%s)>(FAngelscriptJITGeneratedReferenceAccess::GetSystemFunctionPointer(Execution, __ASJIT_REF_SLOT_%u__).GetFunction()); "),
						*DirectRetType, *ParamSig, SlotIdx);
					if (RetCppType == TEXT("void"))
					{
						DirectCode += FString::Printf(TEXT("_directFn(%s); "), *CallArgs);
					}
					else if (IsUObjectHandleCppType(RetCppType))
					{
						DirectCode += FString::Printf(TEXT("return static_cast<%s>(_directFn(%s)); "), *RetCppType, *CallArgs);
					}
					else
					{
						DirectCode += FString::Printf(TEXT("return _directFn(%s); "), *CallArgs);
					}
					DirectCode += bPassSelf
						? FString::Printf(TEXT("}(%s))"), *BaseCpp)
						: TEXT("}())");

					Out = MoveTemp(DirectCode);
					return true;
				}
			}

			FString LambdaRetSig = RetCppType;
			if (bRetIsRef)
			{
				LambdaRetSig += TEXT("&");
			}

			const bool bOpaqueRet = (bIsConstructor || bReturnOnStack) && IsOpaqueNativeValueCppType(RetCppType);
			uint32 OpaqueTypeSlot = UINT32_MAX;
			if (bOpaqueRet)
			{
				const asCTypeInfo* RetTypeInfo = bIsConstructor ? ExtFn->objectType : ExtFn->returnType.GetTypeInfo();
				if (RetTypeInfo != nullptr)
				{
					TryGetOrAddTypeSlot(RetTypeInfo, OpaqueTypeSlot);
				}
			}

			const bool bPassSelfAsParam = !bIsConstructor && bHasObject;
			FString Code = bPassSelfAsParam
				? FString::Printf(TEXT("([&](auto&& _selfObj) -> %s { "), *LambdaRetSig)
				: FString::Printf(TEXT("([&]() -> %s { "), *LambdaRetSig);
			if (bOpaqueRet)
			{
				Code += FString::Printf(TEXT("%s _retVal; "), *RetCppType);
			}
			else if (bIsConstructor || bReturnOnStack)
			{
				Code += FString::Printf(TEXT("alignas(%s) uint8 _retBuf[sizeof(%s)]; "), *RetCppType, *RetCppType);
			}
			Code += FString::Printf(TEXT("asDWORD _stk[%d] = {}; "), TotalStackDWords);

			const bool bSelfIsHandle = !bIsConstructor && bHasObject
				&& ExtFn->objectType != nullptr
				&& ((ExtFn->objectType->GetFlags() & asOBJ_REF) != 0);

			if (bIsConstructor)
			{
				Code += bOpaqueRet
					? TEXT("void* _selfPtr = _retVal.Storage; FMemory::Memcpy(&_stk[0], &_selfPtr, sizeof(void*)); ")
					: TEXT("void* _selfPtr = _retBuf; FMemory::Memcpy(&_stk[0], &_selfPtr, sizeof(void*)); ");
			}
			else if (bHasObject)
			{
				if (bSelfIsHandle)
				{
					FString NullRet = (RetCppType == TEXT("void"))
						? TEXT("return;")
						: (bRetIsRef ? FString::Printf(TEXT("static thread_local %s _nullDummy{}; return _nullDummy;"), *RetCppType)
							: (IsUObjectHandleCppType(RetCppType) ? TEXT("return nullptr;") : FString::Printf(TEXT("return %s{};"), *RetCppType)));
					Code += FString::Printf(
						TEXT("void* _selfPtr = static_cast<void*>(_selfObj); if (UNLIKELY(_selfPtr == nullptr)) { FStaticJITFunction::SetNullPointerException(Execution); %s } FMemory::Memcpy(&_stk[0], &_selfPtr, sizeof(void*)); "),
						*NullRet);
				}
				else
				{
					Code += TEXT("void* _selfPtr = const_cast<void*>(static_cast<const void*>(&_selfObj)); FMemory::Memcpy(&_stk[0], &_selfPtr, sizeof(void*)); ");
				}
			}

			if (bReturnOnStack)
			{
				const int32 RetPtrOffset = bHasObject ? AS_PTR_SIZE : 0;
				Code += bOpaqueRet
					? FString::Printf(TEXT("void* _retPtr = _retVal.Storage; FMemory::Memcpy(&_stk[%d], &_retPtr, sizeof(void*)); "), RetPtrOffset)
					: FString::Printf(TEXT("void* _retPtr = _retBuf; FMemory::Memcpy(&_stk[%d], &_retPtr, sizeof(void*)); "), RetPtrOffset);
			}

			for (int32 i = 0; i < Args.Num(); ++i)
			{
				const asCDataType& PType = ExtFn->parameterTypes[i];
				const int32 POffset = static_cast<int32>(ExtFn->parameterOffsets[i]);
				if (!PType.IsReference() && IsUObjectHandleCppType(ParamCppTypes[i]))
				{
					Code += FString::Printf(
						TEXT("void* _argPtr_%d = static_cast<void*>(static_cast<%s>(%s)); FMemory::Memcpy(&_stk[%d], &_argPtr_%d, sizeof(void*)); "),
						i, *ParamCppTypes[i], *ArgCppList[i], POffset, i);
				}
				else if (PType.IsObject() || PType.IsReference())
				{
					Code += FString::Printf(
						TEXT("auto&& _arg_%d = (%s); void* _argPtr_%d = const_cast<void*>(static_cast<const void*>(&_arg_%d)); FMemory::Memcpy(&_stk[%d], &_argPtr_%d, sizeof(void*)); "),
						i, *ArgCppList[i], i, i, POffset, i);
				}
				else
				{
					Code += FString::Printf(
						TEXT("const %s _arg_%d = static_cast<%s>(%s); FMemory::Memcpy(&_stk[%d], &_arg_%d, sizeof(_arg_%d)); "),
						*ParamCppTypes[i], i, *ParamCppTypes[i], *ArgCppList[i], POffset, i, i);
				}
			}

			Code += FString::Printf(
				TEXT("asQWORD _valReg = 0; void* _objReg = nullptr; asCScriptFunction* _fn = FAngelscriptJITGeneratedReferenceAccess::GetScriptFunction(Execution, __ASJIT_REF_SLOT_%u__); FStaticJITFunction::ScriptCallNative(Execution, _fn, reinterpret_cast<asBYTE*>(_stk), &_valReg, &_objReg); "),
				SlotIdx);

			const FString LambdaClose = bPassSelfAsParam
				? FString::Printf(TEXT(" }(%s))"), *BaseCpp)
				: TEXT(" }())");

			if (bOpaqueRet)
			{
				FString TypeExpr = (OpaqueTypeSlot != UINT32_MAX)
					? FString::Printf(TEXT("static_cast<asCObjectType*>(FAngelscriptJITGeneratedReferenceAccess::GetTypeInfo(Execution, __ASJIT_REF_SLOT_%u__))"), OpaqueTypeSlot)
					: TEXT("nullptr");
				Code += FString::Printf(
					TEXT("if (LIKELY(!Execution.bExceptionThrown)) { _retVal.bConstructed = true; _retVal.ObjectType = %s; } return _retVal;%s"),
					*TypeExpr, *LambdaClose);
			}
			else if (bIsConstructor || bReturnOnStack)
			{
				Code += FString::Printf(
					TEXT("if (UNLIKELY(Execution.bExceptionThrown)) { return %s{}; } %s _retVal = MoveTemp(*reinterpret_cast<%s*>(_retBuf)); reinterpret_cast<%s*>(_retBuf)->~%s(); return _retVal;%s"),
					*RetCppType, *RetCppType, *RetCppType, *RetCppType, *RetCppType, *LambdaClose);
			}
			else if (RetCppType == TEXT("void"))
			{
				Code += LambdaClose;
			}
			else if (bRetIsRef)
			{
				Code += FString::Printf(
					TEXT("if (UNLIKELY(Execution.bExceptionThrown || _valReg == 0)) { static thread_local %s _errDummy{}; return _errDummy; } return *reinterpret_cast<%s*>(static_cast<uintptr_t>(_valReg));%s"),
					*RetCppType, *RetCppType, *LambdaClose);
			}
			else if (IsUObjectHandleCppType(RetCppType))
			{
				Code += FString::Printf(TEXT("return reinterpret_cast<%s>(_objReg);%s"), *RetCppType, *LambdaClose);
			}
			else if (RetCppType == TEXT("bool"))
			{
				Code += FString::Printf(TEXT("return (_valReg & 0xFFu) != 0;%s"), *LambdaClose);
			}
			else
			{
				Code += FString::Printf(
					TEXT("%s _retVal{}; FMemory::Memcpy(&_retVal, &_valReg, sizeof(%s)); return _retVal;%s"),
					*RetCppType, *RetCppType, *LambdaClose);
			}

			Out = MoveTemp(Code);
			return true;
		}

		bool TryGetOrAddGlobalSlot(const asCGlobalProperty* Prop, uint32& OutSlot)
		{
			if (Prop == nullptr)
			{
				return false;
			}
			if (const uint32* Existing = GlobalSlotByProp.Find(Prop))
			{
				OutSlot = *Existing;
				return true;
			}
			const char* const CanonicalType = Engine != nullptr
				? Engine->GetTypeDeclaration(Engine->GetTypeIdFromDataType(Prop->type), true)
				: nullptr;
			if (CanonicalType == nullptr)
			{
				return false;
			}
			FAngelscriptGlobalIdentityDescriptor Identity;
			if (Prop->module != nullptr)
			{
				const FAngelscriptStableModuleKey* FoundModKey = ModuleKeyByScriptModule.Find(Prop->module);
				if (FoundModKey == nullptr)
				{
					return false;
				}
				Identity.ModuleKey = *FoundModKey;
			}
			Identity.Namespace = Prop->nameSpace != nullptr
				? UTF8_TO_TCHAR(Prop->nameSpace->name.AddressOf()) : FString();
			Identity.Kind = EAngelscriptArtifactEntityKind::GlobalVariable;
			Identity.Name = UTF8_TO_TCHAR(Prop->name.AddressOf());
			Identity.CanonicalType = UTF8_TO_TCHAR(CanonicalType);

			FAngelscriptArtifactReference Ref;
			Ref.Kind = EAngelscriptArtifactReferenceKind::ScriptGlobal;
			Ref.StableKey = FAngelscriptArtifactIdentityBuilder::BuildGlobalKey(Identity).Hash;
			Ref.ExpectedAbi = HashDomainUtf8Parts(
				"AS.StaticJIT.GlobalAbi.v1", { Identity.CanonicalType, Identity.Name });
			if (Ref.StableKey.IsZero() || Ref.ExpectedAbi.IsZero())
			{
				return false;
			}

			for (int32 i = 0; i < OutReferences.Num(); ++i)
			{
				if (OutReferences[i].Reference == Ref)
				{
					OutSlot = static_cast<uint32>(i);
					GlobalSlotByProp.Add(Prop, OutSlot);
					return true;
				}
			}

			OutSlot = static_cast<uint32>(OutReferences.Num());
			FAngelscriptJITGenerationReference& GenRef = OutReferences.Emplace_GetRef();
			GenRef.Flags = EAngelscriptJITReferenceSlotFlags::None;
			GenRef.Reference = Ref;
			GlobalSlotByProp.Add(Prop, OutSlot);
			return true;
		}

		const asCGlobalProperty* FindGlobalPropertyForVar(const asCVarDecl* VarDecl) const
		{
			if (Engine == nullptr || VarDecl == nullptr)
			{
				return nullptr;
			}
			const FTCHARToUTF8 TargetNameUtf8(*VarDecl->GetName());
			const asCGlobalProperty* FallbackMatch = nullptr;
			for (const asCDefinitions* Set : Engine->GetRegisteredDefinitions())
			{
				if (Set == nullptr)
				{
					continue;
				}
				for (const asCGlobalProperty* Prop : Set->GetGlobals())
				{
					if (Prop == nullptr || Prop->name != TargetNameUtf8.Get())
					{
						continue;
					}
					if (ScriptModule != nullptr && Prop->module == ScriptModule)
					{
						return Prop;
					}
					if (FallbackMatch == nullptr)
					{
						FallbackMatch = Prop;
					}
				}
			}
			return FallbackMatch;
		}

		FString ResolveVarName(const asCVarDecl* VarDecl)
		{
			if (const FString* ParamName = ParamNames.Find(VarDecl))
			{
				return *ParamName;
			}
			if (const FString* LocalName = LocalNames.Find(VarDecl))
			{
				return *LocalName;
			}
			const FString Generated = MakeSafeCppIdent(VarDecl->GetName(), static_cast<uint32>(LocalNames.Num()));
			LocalNames.Add(VarDecl, Generated);
			return Generated;
		}

		FString MakeExceptionReturn(int32 Depth) const
		{
			const FString Ind = MakeIndent(Depth);
			if (ReturnCppType == TEXT("void"))
			{
				return Ind + TEXT("if (UNLIKELY(Execution.bExceptionThrown)) { return; }\n");
			}
			if (IsUObjectHandleCppType(ReturnCppType))
			{
				return Ind + TEXT("if (UNLIKELY(Execution.bExceptionThrown)) { return nullptr; }\n");
			}
			return Ind + TEXT("if (UNLIKELY(Execution.bExceptionThrown)) { return ") + ReturnCppType + TEXT("{}; }\n");
		}

		bool EmitStmt(const asCStmt* Stmt, int32 Depth, FString& Out, FString& OutReason)
		{
			if (Stmt == nullptr)
			{
				return true;
			}
			const FString Ind = MakeIndent(Depth);
			switch (Stmt->GetKind())
			{
			case asEStmtKind::NullStmt:
				Out += Ind + TEXT(";\n");
				return true;

			case asEStmtKind::Compound:
			{
				const asCCompoundStmt* Compound = static_cast<const asCCompoundStmt*>(Stmt);
				Out += Ind + TEXT("{\n");
				for (const asCStmt* Child : Compound->GetStatements())
				{
					if (!EmitStmt(Child, Depth + 1, Out, OutReason))
					{
						return false;
					}
				}
				Out += Ind + TEXT("}\n");
				return true;
			}

			case asEStmtKind::DeclStmt:
			{
				const asCDeclStmt* DeclStmt = static_cast<const asCDeclStmt*>(Stmt);
				const asCVarDecl* Var = DeclStmt->GetDeclaration();
				if (Var == nullptr)
				{
					OutReason = TEXT("DeclStmt missing VarDecl.");
					return false;
				}
				FString VarCppType;
				const bool bVarIsRef = Var->GetResolvedQualType().IsReference();
				if (!TrySpellQualTypeCpp(Engine, Var->GetResolvedQualType(), VarCppType, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true, /*bAllowRef=*/true, ScriptModule, Session))
				{
					OutReason = FString::Printf(TEXT("Unsupported local variable type for '%s'."), *Var->GetName());
					return false;
				}
				const bool bIsStackContainer = IsSupportedStackContainerCppType(VarCppType);
				const bool bIsHandle = IsUObjectHandleCppType(VarCppType);
				const bool bIsNativeValue = IsSupportedStackObjectCppType(VarCppType);
				const FString VarName = ResolveVarName(Var);
				const asCExpr* Init = DeclStmt->GetInitializer();
				if (Init != nullptr)
				{
					FString InitCpp;
					if (!EmitExpr(Init, InitCpp, OutReason))
					{
						return false;
					}
					if (bVarIsRef)
					{
						Out += FString::Printf(TEXT("%s%s& %s = (%s);\n"), *Ind, *VarCppType, *VarName, *InitCpp);
					}
					else if (bIsNativeValue || bIsHandle)
					{
						Out += FString::Printf(TEXT("%s%s %s = (%s);\n"), *Ind, *VarCppType, *VarName, *InitCpp);
					}
					else
					{
						Out += FString::Printf(TEXT("%s%s %s = (%s)(%s);\n"), *Ind, *VarCppType, *VarName, *VarCppType, *InitCpp);
					}
					Out += MakeExceptionReturn(Depth);
				}
				else if (bIsHandle)
				{
					Out += FString::Printf(TEXT("%s%s %s = nullptr;\n"), *Ind, *VarCppType, *VarName);
				}
				else if (bIsStackContainer)
				{
					Out += FString::Printf(TEXT("%s%s %s;\n"), *Ind, *VarCppType, *VarName);
				}
				else if (bIsNativeValue)
				{
					const asCTypeInfo* TypeInfo = FindRegisteredTypeInfo(Var->GetResolvedQualType());
					const asCObjectType* ObjType = TypeInfo != nullptr ? CastToObjectType(const_cast<asCTypeInfo*>(TypeInfo)) : nullptr;
					const asCScriptFunction* DefaultCtor = (ObjType != nullptr && ObjType->beh.construct != 0 && Engine != nullptr)
						? Engine->GetScriptFunction(ObjType->beh.construct)
						: nullptr;
					FString DefaultInitCpp;
					if (DefaultCtor != nullptr
						&& DefaultCtor->funcType == asFUNC_SYSTEM
						&& DefaultCtor->parameterTypes.GetLength() == 0
						&& EmitExternalNativeCall(DefaultCtor, nullptr, {}, /*bIsConstructor=*/true, VarCppType, DefaultInitCpp, OutReason))
					{
						Out += FString::Printf(TEXT("%s%s %s = (%s);\n"), *Ind, *VarCppType, *VarName, *DefaultInitCpp);
						Out += MakeExceptionReturn(Depth);
					}
					else
					{
						Out += FString::Printf(TEXT("%s%s %s = {};\n"), *Ind, *VarCppType, *VarName);
					}
				}
				else
				{
					Out += FString::Printf(TEXT("%s%s %s = {};\n"), *Ind, *VarCppType, *VarName);
				}
				return true;
			}

			case asEStmtKind::DeclGroupStmt:
			{
				const asCDeclGroupStmt* Group = static_cast<const asCDeclGroupStmt*>(Stmt);
				for (const asCStmt* Child : Group->GetDeclarations())
				{
					if (!EmitStmt(Child, Depth, Out, OutReason))
					{
						return false;
					}
				}
				return true;
			}

			case asEStmtKind::If:
			{
				const asCIfStmt* IfStmt = static_cast<const asCIfStmt*>(Stmt);
				FString CondCpp;
				if (!EmitExpr(IfStmt->GetCondition(), CondCpp, OutReason))
				{
					return false;
				}
				Out += Ind + TEXT("if (") + CondCpp + TEXT(")\n");
				Out += Ind + TEXT("{\n");
				if (!EmitStmt(IfStmt->GetThen(), Depth + 1, Out, OutReason))
				{
					return false;
				}
				Out += Ind + TEXT("}\n");
				if (IfStmt->GetElse() != nullptr)
				{
					Out += Ind + TEXT("else\n");
					Out += Ind + TEXT("{\n");
					if (!EmitStmt(IfStmt->GetElse(), Depth + 1, Out, OutReason))
					{
						return false;
					}
					Out += Ind + TEXT("}\n");
				}
				return true;
			}

			case asEStmtKind::While:
			{
				const asCWhileStmt* WhileStmt = static_cast<const asCWhileStmt*>(Stmt);
				FString CondCpp;
				if (!EmitExpr(WhileStmt->GetCondition(), CondCpp, OutReason))
				{
					return false;
				}
				Out += Ind + TEXT("while (") + CondCpp + TEXT(")\n");
				Out += Ind + TEXT("{\n");
				if (!EmitStmt(WhileStmt->GetBody(), Depth + 1, Out, OutReason))
				{
					return false;
				}
				Out += MakeExceptionReturn(Depth + 1);
				Out += Ind + TEXT("}\n");
				return true;
			}

			case asEStmtKind::Do:
			{
				const asCDoStmt* DoStmt = static_cast<const asCDoStmt*>(Stmt);
				FString CondCpp;
				if (!EmitExpr(DoStmt->GetCondition(), CondCpp, OutReason))
				{
					return false;
				}
				Out += Ind + TEXT("do\n");
				Out += Ind + TEXT("{\n");
				if (!EmitStmt(DoStmt->GetBody(), Depth + 1, Out, OutReason))
				{
					return false;
				}
				Out += MakeExceptionReturn(Depth + 1);
				Out += Ind + TEXT("} while (") + CondCpp + TEXT(");\n");
				return true;
			}

			case asEStmtKind::For:
			{
				const asCForStmt* ForStmt = static_cast<const asCForStmt*>(Stmt);
				Out += Ind + TEXT("{\n");
				for (const asCStmt* InitStmt : ForStmt->GetInitializers())
				{
					if (!EmitStmt(InitStmt, Depth + 1, Out, OutReason))
					{
						return false;
					}
				}
				FString CondCpp = TEXT("true");
				if (ForStmt->GetCondition() != nullptr)
				{
					if (!EmitExpr(ForStmt->GetCondition(), CondCpp, OutReason))
					{
						return false;
					}
				}
				FString IncCpp;
				for (int32 i = 0; i < ForStmt->GetIncrements().Num(); ++i)
				{
					FString OneInc;
					if (!EmitExpr(ForStmt->GetIncrements()[i], OneInc, OutReason))
					{
						return false;
					}
					if (i > 0) IncCpp += TEXT(", ");
					IncCpp += OneInc;
				}
				const FString InnerInd = MakeIndent(Depth + 1);
				Out += InnerInd + TEXT("for (; ") + CondCpp + TEXT("; ") + IncCpp + TEXT(")\n");
				Out += InnerInd + TEXT("{\n");
				if (!EmitStmt(ForStmt->GetBody(), Depth + 2, Out, OutReason))
				{
					return false;
				}
				Out += MakeExceptionReturn(Depth + 2);
				Out += InnerInd + TEXT("}\n");
				Out += Ind + TEXT("}\n");
				return true;
			}

			case asEStmtKind::Foreach:
			{
				const asCForeachStmt* ForeachStmt = static_cast<const asCForeachStmt*>(Stmt);
				if (ForeachStmt->GetKeyStatement() != nullptr || ForeachStmt->GetValueStatement() == nullptr)
				{
					OutReason = TEXT("Unsupported Foreach key/value form in TypedASTJIT.");
					return false;
				}
				const asCVarDecl* ValVar = ForeachStmt->GetValueStatement()->GetDeclaration();
				if (ValVar == nullptr)
				{
					OutReason = TEXT("Foreach missing value VarDecl.");
					return false;
				}
				FString RangeTypeCpp;
				if (!TrySpellQualTypeCpp(Engine, ForeachStmt->GetRangeExpression()->GetExpressionQualType(), RangeTypeCpp, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true, /*bAllowRef=*/true)
					|| !IsSupportedStackContainerCppType(RangeTypeCpp))
				{
					OutReason = TEXT("Unsupported Foreach range container type in TypedASTJIT.");
					return false;
				}
				FString RangeCpp;
				if (!EmitExpr(ForeachStmt->GetRangeExpression(), RangeCpp, OutReason))
				{
					return false;
				}
				const FString ValName = ResolveVarName(ValVar);
				const FString InnerInd = MakeIndent(Depth + 1);
				if (RangeTypeCpp.StartsWith(TEXT("TMap<")))
				{
					MapIterVars.Add(ValVar);
					Out += FString::Printf(TEXT("%sfor (auto& %s : (%s))\n%s{\n"), *Ind, *ValName, *RangeCpp, *Ind);
					if (!EmitStmt(ForeachStmt->GetBody(), Depth + 1, Out, OutReason))
					{
						return false;
					}
					Out += MakeExceptionReturn(Depth + 1);
					Out += Ind + TEXT("}\n");
					return true;
				}
				FString ValCppType;
				const bool bValRef = ValVar->GetResolvedQualType().IsReference();
				if (bValRef)
				{
					Out += FString::Printf(TEXT("%sfor (auto& %s : (%s))\n%s{\n"), *Ind, *ValName, *RangeCpp, *Ind);
				}
				else
				{
					if (!TrySpellQualTypeCpp(Engine, ValVar->GetResolvedQualType(), ValCppType, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true))
					{
						OutReason = TEXT("Unsupported Foreach element variable type in TypedASTJIT.");
						return false;
					}
					Out += FString::Printf(TEXT("%sfor (const auto& _fe_%s : (%s))\n%s{\n%s%s %s = _fe_%s;\n"),
						*Ind, *ValName, *RangeCpp, *Ind, *InnerInd, *ValCppType, *ValName, *ValName);
				}
				if (!EmitStmt(ForeachStmt->GetBody(), Depth + 1, Out, OutReason))
				{
					return false;
				}
				Out += MakeExceptionReturn(Depth + 1);
				Out += Ind + TEXT("}\n");
				return true;
			}

			case asEStmtKind::Switch:
			{
				const asCSwitchStmt* SwitchStmt = static_cast<const asCSwitchStmt*>(Stmt);
				FString SelectorCpp;
				if (!EmitExpr(SwitchStmt->GetSelector(), SelectorCpp, OutReason))
				{
					return false;
				}
				bool bHasCaseClause = false;
				for (const asCSwitchClause* Clause : SwitchStmt->GetClauses())
				{
					if (dyn_cast<asCCaseStmt>(Clause) != nullptr)
					{
						bHasCaseClause = true;
						break;
					}
				}
				if (!bHasCaseClause)
				{
					// Avoid MSVC C4065 (switch with default but no case labels) while preserving break semantics
					Out += Ind + TEXT("do\n");
					Out += Ind + TEXT("{\n");
					Out += Ind + TEXT("\t(void)(") + SelectorCpp + TEXT(");\n");
					for (const asCSwitchClause* Clause : SwitchStmt->GetClauses())
					{
						for (const asCStmt* ClauseStmt : Clause->GetStatements())
						{
							if (!EmitStmt(ClauseStmt, Depth + 1, Out, OutReason))
							{
								return false;
							}
						}
					}
					Out += Ind + TEXT("} while (false);\n");
					return true;
				}
				Out += Ind + TEXT("switch (") + SelectorCpp + TEXT(")\n");
				Out += Ind + TEXT("{\n");
				for (const asCSwitchClause* Clause : SwitchStmt->GetClauses())
				{
					if (const asCCaseStmt* CaseStmt = dyn_cast<asCCaseStmt>(Clause))
					{
						if (CaseStmt->HasResolvedValue())
						{
							const uint64 RawBits = static_cast<uint64>(CaseStmt->GetResolvedValueBits());
							if (RawBits <= 0xFFFFFFFFULL)
							{
								Out += FString::Printf(TEXT("%scase %d:\n"), *Ind, static_cast<int32>(static_cast<uint32>(RawBits)));
							}
							else
							{
								Out += FString::Printf(TEXT("%scase %lldLL:\n"), *Ind, static_cast<int64>(RawBits));
							}
						}
						else
						{
							FString LabelCpp;
							if (!EmitExpr(CaseStmt->GetLabel(), LabelCpp, OutReason))
							{
								return false;
							}
							Out += Ind + TEXT("case ") + LabelCpp + TEXT(":\n");
						}
					}
					else if (dyn_cast<asCDefaultStmt>(Clause) != nullptr)
					{
						Out += Ind + TEXT("default:\n");
					}
					else
					{
						OutReason = TEXT("Unknown switch clause kind.");
						return false;
					}
					for (const asCStmt* ClauseStmt : Clause->GetStatements())
					{
						if (!EmitStmt(ClauseStmt, Depth + 1, Out, OutReason))
						{
							return false;
						}
					}
				}
				Out += Ind + TEXT("}\n");
				return true;
			}

			case asEStmtKind::Break:
				Out += Ind + TEXT("break;\n");
				return true;

			case asEStmtKind::Continue:
				Out += Ind + TEXT("continue;\n");
				return true;

			case asEStmtKind::Return:
			{
				const asCReturnStmt* RetStmt = static_cast<const asCReturnStmt*>(Stmt);
				if (RetStmt->GetValue() == nullptr)
				{
					Out += Ind + TEXT("return;\n");
					return true;
				}
				FString ValCpp;
				if (!EmitExpr(RetStmt->GetValue(), ValCpp, OutReason))
				{
					return false;
				}
				Out += FString::Printf(TEXT("%sreturn (%s)(%s);\n"), *Ind, *ReturnCppType, *ValCpp);
				return true;
			}

			default:
				if (const asCExpr* Expr = dyn_cast<asCExpr>(Stmt))
				{
					FString ExprCpp;
					if (!EmitExpr(Expr, ExprCpp, OutReason))
					{
						return false;
					}
					Out += Ind + ExprCpp + TEXT(";\n");
					Out += MakeExceptionReturn(Depth);
					return true;
				}
				OutReason = FString::Printf(TEXT("Unsupported AST statement kind %u."), static_cast<uint32>(Stmt->GetKind()));
				return false;
			}
		}

		bool EmitExpr(const asCExpr* Expr, FString& Out, FString& OutReason)
		{
			if (Expr == nullptr)
			{
				OutReason = TEXT("Null AST expression.");
				return false;
			}

			switch (Expr->GetKind())
			{
			case asEStmtKind::IntegerLiteral:
			{
				const asCIntegerLiteral* Lit = static_cast<const asCIntegerLiteral*>(Expr);
				FString TypeCpp;
				if (TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), TypeCpp))
				{
					if (TypeCpp.StartsWith(TEXT("uint")))
					{
						Out = FString::Printf(TEXT("static_cast<%s>(%lluULL)"), *TypeCpp, Lit->GetUnsignedValue());
					}
					else
					{
						Out = FString::Printf(TEXT("static_cast<%s>(%lldLL)"), *TypeCpp, Lit->GetValue());
					}
				}
				else
				{
					Out = FString::Printf(TEXT("%lldLL"), Lit->GetValue());
				}
				return true;
			}

			case asEStmtKind::BooleanLiteral:
			{
				const asCBooleanLiteral* Lit = static_cast<const asCBooleanLiteral*>(Expr);
				Out = Lit->GetValue() ? TEXT("true") : TEXT("false");
				return true;
			}

			case asEStmtKind::FloatingLiteral:
			{
				const asCFloatingLiteral* Lit = static_cast<const asCFloatingLiteral*>(Expr);
				FString TypeCpp;
				const bool bIsFloat32 = TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), TypeCpp) && TypeCpp == TEXT("float");
				if (bIsFloat32)
				{
					Out = FString::Printf(TEXT("static_cast<float>(%.17g)"), Lit->GetValue());
				}
				else
				{
					Out = FString::Printf(TEXT("static_cast<double>(%.17g)"), Lit->GetValue());
				}
				return true;
			}

			case asEStmtKind::NullPtrLiteral:
				Out = TEXT("nullptr");
				return true;

			case asEStmtKind::StringLiteral:
			{
				const asCStringLiteral* Lit = static_cast<const asCStringLiteral*>(Expr);
				const FString Escaped = EscapeCppWideLiteral(Lit->GetValue());
				FString StrTypeCpp;
				if (TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), StrTypeCpp, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true))
				{
					if (StrTypeCpp == TEXT("FName"))
					{
						Out = FString::Printf(TEXT("FName(TEXT(\"%s\"))"), *Escaped);
						return true;
					}
					if (StrTypeCpp == TEXT("FText"))
					{
						Out = FString::Printf(TEXT("FText::FromString(FString(TEXT(\"%s\")))"), *Escaped);
						return true;
					}
				}
				Out = FString::Printf(TEXT("FString(TEXT(\"%s\"))"), *Escaped);
				return true;
			}

			case asEStmtKind::MemberExpr:
			{
				const asCMemberExpr* Member = static_cast<const asCMemberExpr*>(Expr);
				if (const asCObjectProperty* ExtProp = Member->GetExternalProperty())
				{
					FString PropCppType, PropRawType;
					int32 PropDWords = 0;
					bool bPropRef = false;
					if (!TrySpellDataTypeCpp(ExtProp->type, PropCppType, PropRawType, PropDWords, bPropRef, /*bAllowVoid=*/false, /*bAllowRef=*/false, /*bAllowNativeValue=*/true))
					{
						OutReason = FString::Printf(TEXT("Unsupported external property type for '%s'."), *Member->GetExternalName());
						return false;
					}
					FString BaseCpp;
					if (!EmitExpr(Member->GetBase(), BaseCpp, OutReason))
					{
						return false;
					}
					Out = FString::Printf(
						TEXT("([&](auto&& _base) -> %s& { return *reinterpret_cast<%s*>(reinterpret_cast<uint8*>(const_cast<void*>(static_cast<const void*>(&_base))) + %d); }(%s))"),
						*PropCppType, *PropCppType, ExtProp->byteOffset, *BaseCpp);
					return true;
				}
				if (const asCVarDecl* FieldDecl = dyn_cast<asCVarDecl>(Member->GetMember()))
				{
					const asCNominalType* BaseNominal = dyn_cast<asCNominalType>(Member->GetBase()->GetExpressionQualType().GetType());
					const asCTypeInfo* BaseTypeInfo = ResolveNominalTypeInfo(Engine, ScriptModule, BaseNominal, Session);
					const asCObjectType* BaseObjType = BaseTypeInfo != nullptr ? CastToObjectType(const_cast<asCTypeInfo*>(BaseTypeInfo)) : nullptr;
					if (BaseObjType != nullptr)
					{
						const FTCHARToUTF8 FieldNameUtf8(*FieldDecl->GetName());
						const asCObjectProperty* MatchedProp = nullptr;
						for (asUINT pi = 0; pi < BaseObjType->properties.GetLength(); ++pi)
						{
							if (BaseObjType->properties[pi] != nullptr && BaseObjType->properties[pi]->name == FieldNameUtf8.Get())
							{
								MatchedProp = BaseObjType->properties[pi];
								break;
							}
						}
						FString PropCppType, PropRawType;
						int32 PropDWords = 0;
						bool bPropRef = false;
						if (MatchedProp != nullptr
							&& TrySpellDataTypeCpp(MatchedProp->type, PropCppType, PropRawType, PropDWords, bPropRef, /*bAllowVoid=*/false, /*bAllowRef=*/false, /*bAllowNativeValue=*/true))
						{
							FString BaseCpp;
							if (!EmitExpr(Member->GetBase(), BaseCpp, OutReason)) return false;
							FString HandleCpp;
							if (IsUObjectRefTypeInfo(BaseObjType, HandleCpp))
							{
								Out = FString::Printf(
									TEXT("asjit_checked_field<%s>(Execution, %s, %d)"),
									*PropCppType, *BaseCpp, MatchedProp->byteOffset);
								return true;
							}
						}
					}
				}
				OutReason = TEXT("Unsupported MemberExpr in TypedASTJIT.");
				return false;
			}

			case asEStmtKind::ParenExpr:
			{
				const asCParenExpr* Paren = static_cast<const asCParenExpr*>(Expr);
				FString Sub;
				if (!EmitExpr(Paren->GetSubExpr(), Sub, OutReason)) return false;
				Out = TEXT("(") + Sub + TEXT(")");
				return true;
			}

			case asEStmtKind::ImplicitCastExpr:
			{
				const asCImplicitCastExpr* Cast = static_cast<const asCImplicitCastExpr*>(Expr);
				FString Sub;
				if (!EmitExpr(Cast->GetOperand(), Sub, OutReason)) return false;
				if (Cast->GetConversionKind() == asEImplicitConversionKind::Numeric)
				{
					FString TargetType;
					if (TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), TargetType))
					{
						Out = FString::Printf(TEXT("static_cast<%s>(%s)"), *TargetType, *Sub);
						return true;
					}
				}
				Out = Sub;
				return true;
			}

			case asEStmtKind::ExplicitCastExpr:
			{
				const asCExplicitCastExpr* Cast = static_cast<const asCExplicitCastExpr*>(Expr);
				FString TargetType;
				if (!TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), TargetType, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true, /*bAllowRef=*/false, ScriptModule, Session))
				{
					OutReason = TEXT("Unsupported explicit cast target type.");
					return false;
				}
				FString Sub;
				if (!EmitExpr(Cast->GetOperand(), Sub, OutReason)) return false;
				if (IsUObjectHandleCppType(TargetType))
				{
					const asCNominalType* TargetNominal = dyn_cast<asCNominalType>(Expr->GetExpressionQualType().GetType());
					const asCTypeInfo* TargetTypeInfo = ResolveNominalTypeInfo(Engine, ScriptModule, TargetNominal, Session);
					uint32 TypeSlot = 0;
					if (TargetTypeInfo != nullptr && TryGetOrAddTypeSlot(TargetTypeInfo, TypeSlot))
					{
						Out = FString::Printf(
							TEXT("([&](UObject* _src) -> %s { if (_src == nullptr) { return nullptr; } asCTypeInfo* _ti = FAngelscriptJITGeneratedReferenceAccess::GetTypeInfo(Execution, __ASJIT_REF_SLOT_%u__); UClass* _cls = _ti != nullptr ? static_cast<UClass*>(_ti->GetUserData()) : nullptr; return (_cls != nullptr && _src->IsA(_cls)) ? static_cast<%s>(_src) : nullptr; }(static_cast<UObject*>(%s)))"),
							*TargetType, TypeSlot, *TargetType, *Sub);
						return true;
					}
					OutReason = TEXT("Failed to resolve UObject Cast<T> target type slot.");
					return false;
				}
				Out = FString::Printf(TEXT("static_cast<%s>(%s)"), *TargetType, *Sub);
				return true;
			}

			case asEStmtKind::ConstructExpr:
			{
				const asCConstructExpr* Ctor = static_cast<const asCConstructExpr*>(Expr);
				FString TargetType;
				if (!TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), TargetType, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true))
				{
					OutReason = TEXT("Unsupported ConstructExpr target type in TypedASTJIT.");
					return false;
				}
				const TConstArrayView<asCExpr*> Args = Ctor->GetArguments();
				if (const asCScriptFunction* ExtCtor = Ctor->GetExternalConstructor())
				{
					return EmitExternalNativeCall(ExtCtor, nullptr, Args, /*bIsConstructor=*/true, TargetType, Out, OutReason);
				}
				if (Args.Num() == 0)
				{
					Out = TargetType + TEXT("{}");
					return true;
				}
				if (Args.Num() == 1)
				{
					FString ArgStr;
					if (!EmitExpr(Args[0], ArgStr, OutReason)) return false;
					if (IsSupportedStackNativeValueCppType(TargetType))
					{
						Out = FString::Printf(TEXT("%s(%s)"), *TargetType, *ArgStr);
					}
					else
					{
						Out = FString::Printf(TEXT("static_cast<%s>(%s)"), *TargetType, *ArgStr);
					}
					return true;
				}
				OutReason = TEXT("Unsupported multi-argument ConstructExpr in TypedASTJIT.");
				return false;
			}

			case asEStmtKind::DeclRefExpr:
			{
				const asCDeclRefExpr* Ref = static_cast<const asCDeclRefExpr*>(Expr);
				if (const asCVarDecl* VarDecl = dyn_cast<asCVarDecl>(Ref->GetDecl()))
				{
					if (ParamNames.Contains(VarDecl) || LocalNames.Contains(VarDecl))
					{
						Out = ResolveVarName(VarDecl);
						return true;
					}
					const asCGlobalProperty* GlobalProp = FindGlobalPropertyForVar(VarDecl);
					FString GlobalCppType, GlobalRawType;
					int32 GlobalDWords = 0;
					bool bGlobalRef = false;
					if (GlobalProp != nullptr
						&& TrySpellDataTypeCpp(GlobalProp->type, GlobalCppType, GlobalRawType, GlobalDWords, bGlobalRef, /*bAllowVoid=*/false, /*bAllowRef=*/false))
					{
						if (GlobalProp->isPureConstant)
						{
							const void* Addr = const_cast<asCGlobalProperty*>(GlobalProp)->GetAddressOfValue();
							if (Addr == nullptr)
							{
								Addr = &GlobalProp->storage;
							}
							if (GlobalCppType == TEXT("bool"))
							{
								Out = (*static_cast<const uint8*>(Addr) != 0) ? TEXT("true") : TEXT("false");
								return true;
							}
							if (GlobalCppType == TEXT("int8")) { Out = FString::Printf(TEXT("static_cast<int8>(%d)"), static_cast<int32>(*static_cast<const int8*>(Addr))); return true; }
							if (GlobalCppType == TEXT("int16")) { Out = FString::Printf(TEXT("static_cast<int16>(%d)"), static_cast<int32>(*static_cast<const int16*>(Addr))); return true; }
							if (GlobalCppType == TEXT("int32")) { Out = FString::Printf(TEXT("static_cast<int32>(%lldLL)"), static_cast<int64>(*static_cast<const int32*>(Addr))); return true; }
							if (GlobalCppType == TEXT("int64")) { Out = FString::Printf(TEXT("static_cast<int64>(%lldLL)"), static_cast<long long>(*static_cast<const int64*>(Addr))); return true; }
							if (GlobalCppType == TEXT("uint8")) { Out = FString::Printf(TEXT("static_cast<uint8>(%uU)"), static_cast<uint32>(*static_cast<const uint8*>(Addr))); return true; }
							if (GlobalCppType == TEXT("uint16")) { Out = FString::Printf(TEXT("static_cast<uint16>(%uU)"), static_cast<uint32>(*static_cast<const uint16*>(Addr))); return true; }
							if (GlobalCppType == TEXT("uint32")) { Out = FString::Printf(TEXT("static_cast<uint32>(%uU)"), *static_cast<const uint32*>(Addr)); return true; }
							if (GlobalCppType == TEXT("uint64")) { Out = FString::Printf(TEXT("static_cast<uint64>(%lluULL)"), static_cast<unsigned long long>(*static_cast<const uint64*>(Addr))); return true; }
							if (GlobalCppType == TEXT("float")) { Out = FString::Printf(TEXT("static_cast<float>(%.9gf)"), *static_cast<const float*>(Addr)); return true; }
							if (GlobalCppType == TEXT("double")) { Out = FString::Printf(TEXT("static_cast<double>(%.17g)"), *static_cast<const double*>(Addr)); return true; }
						}
						uint32 SlotIdx = 0;
						if (TryGetOrAddGlobalSlot(GlobalProp, SlotIdx))
						{
							Out = FString::Printf(
								TEXT("(*reinterpret_cast<%s*>(FAngelscriptJITGeneratedReferenceAccess::GetGlobalStorage(Execution, __ASJIT_REF_SLOT_%u__)))"),
								*GlobalCppType, SlotIdx);
							return true;
						}
					}
					OutReason = FString::Printf(TEXT("Global/non-local variable '%s' not yet supported in TypedASTJIT."), *VarDecl->GetName());
					return false;
				}
				if (const asCEnumConstantDecl* EnumConst = dyn_cast<asCEnumConstantDecl>(Ref->GetDecl()))
				{
					Out = FString::Printf(TEXT("static_cast<int32>(%lldLL)"), EnumConst->GetValue());
					return true;
				}
				if (const asCGlobalProperty* ExtGlobal = Ref->GetExternalGlobal())
				{
					FString GlobalCppType, GlobalRawType;
					int32 GlobalDWords = 0;
					bool bGlobalRef = false;
					if (TrySpellDataTypeCpp(ExtGlobal->type, GlobalCppType, GlobalRawType, GlobalDWords, bGlobalRef, /*bAllowVoid=*/false, /*bAllowRef=*/false, /*bAllowNativeValue=*/true))
					{
						if (ExtGlobal->isPureConstant && !IsSupportedStackNativeValueCppType(GlobalCppType))
						{
							const void* Addr = const_cast<asCGlobalProperty*>(ExtGlobal)->GetAddressOfValue();
							if (Addr == nullptr)
							{
								Addr = &ExtGlobal->storage;
							}
							if (GlobalCppType == TEXT("bool")) { Out = (*static_cast<const uint8*>(Addr) != 0) ? TEXT("true") : TEXT("false"); return true; }
							if (GlobalCppType == TEXT("int32")) { Out = FString::Printf(TEXT("static_cast<int32>(%lldLL)"), static_cast<int64>(*static_cast<const int32*>(Addr))); return true; }
							if (GlobalCppType == TEXT("int64")) { Out = FString::Printf(TEXT("static_cast<int64>(%lldLL)"), static_cast<long long>(*static_cast<const int64*>(Addr))); return true; }
							if (GlobalCppType == TEXT("uint32")) { Out = FString::Printf(TEXT("static_cast<uint32>(%uU)"), *static_cast<const uint32*>(Addr)); return true; }
							if (GlobalCppType == TEXT("float")) { Out = FString::Printf(TEXT("static_cast<float>(%.9gf)"), *static_cast<const float*>(Addr)); return true; }
							if (GlobalCppType == TEXT("double")) { Out = FString::Printf(TEXT("static_cast<double>(%.17g)"), *static_cast<const double*>(Addr)); return true; }
						}
						uint32 SlotIdx = 0;
						if (TryGetOrAddGlobalSlot(ExtGlobal, SlotIdx))
						{
							Out = FString::Printf(
								TEXT("(*reinterpret_cast<%s*>(FAngelscriptJITGeneratedReferenceAccess::GetGlobalStorage(Execution, __ASJIT_REF_SLOT_%u__)))"),
								*GlobalCppType, SlotIdx);
							return true;
						}
					}
				}
				if (const asCEnumType* ExtEnum = Ref->GetExternalEnum())
				{
					if (Ref->GetExternalEnumIndex() < ExtEnum->enumValues.GetLength())
					{
						Out = FString::Printf(TEXT("static_cast<int32>(%lldLL)"), static_cast<int64>(ExtEnum->enumValues[Ref->GetExternalEnumIndex()]->value));
						return true;
					}
				}
				OutReason = TEXT("Unsupported DeclRefExpr target in TypedASTJIT.");
				return false;
			}

			case asEStmtKind::UnaryOperator:
			{
				const asCUnaryOperator* Un = static_cast<const asCUnaryOperator*>(Expr);
				FString Sub;
				if (!EmitExpr(Un->GetOperand(), Sub, OutReason)) return false;
				switch (Un->GetOperator())
				{
				case asEUnaryOperator::Plus:          Out = TEXT("(+") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::Minus:         Out = TEXT("(-") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::LogicalNot:    Out = TEXT("(!") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::BitwiseNot:    Out = TEXT("(~") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::PreIncrement:  Out = TEXT("(++") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::PreDecrement:  Out = TEXT("(--") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::PostIncrement: Out = TEXT("(") + Sub + TEXT("++)"); return true;
				case asEUnaryOperator::PostDecrement: Out = TEXT("(") + Sub + TEXT("--)"); return true;
				default:
					OutReason = TEXT("Unsupported unary operator.");
					return false;
				}
			}

			case asEStmtKind::BinaryOperator:
			{
				const asCBinaryOperator* Bin = static_cast<const asCBinaryOperator*>(Expr);
				FString Lhs, Rhs;
				if (!EmitExpr(Bin->GetLeft(), Lhs, OutReason)) return false;
				if (!EmitExpr(Bin->GetRight(), Rhs, OutReason)) return false;

				if (Bin->GetOperator() == asEBinaryOperator::Divide)
				{
					FString DivType;
					if (TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), DivType)
						&& (DivType == TEXT("float") || DivType == TEXT("double")))
					{
						Out = FString::Printf(TEXT("asjit_fdiv<%s>(Execution, %s, %s)"), *DivType, *Lhs, *Rhs);
						return true;
					}
				}
				const TCHAR* OpStr = nullptr;
				switch (Bin->GetOperator())
				{
				case asEBinaryOperator::Add: OpStr = TEXT("+"); break;
				case asEBinaryOperator::Subtract: OpStr = TEXT("-"); break;
				case asEBinaryOperator::Multiply: OpStr = TEXT("*"); break;
				case asEBinaryOperator::Divide: OpStr = TEXT("/"); break;
				case asEBinaryOperator::Modulo: OpStr = TEXT("%"); break;
				case asEBinaryOperator::ShiftLeft: OpStr = TEXT("<<"); break;
				case asEBinaryOperator::ShiftRight: OpStr = TEXT(">>"); break;
				case asEBinaryOperator::ShiftRightArithmetic: OpStr = TEXT(">>"); break;
				case asEBinaryOperator::BitwiseAnd: OpStr = TEXT("&"); break;
				case asEBinaryOperator::BitwiseXor: OpStr = TEXT("^"); break;
				case asEBinaryOperator::BitwiseOr: OpStr = TEXT("|"); break;
				case asEBinaryOperator::Less: OpStr = TEXT("<"); break;
				case asEBinaryOperator::Greater: OpStr = TEXT(">"); break;
				case asEBinaryOperator::LessEqual: OpStr = TEXT("<="); break;
				case asEBinaryOperator::GreaterEqual: OpStr = TEXT(">="); break;
				case asEBinaryOperator::Equal: OpStr = TEXT("=="); break;
				case asEBinaryOperator::NotEqual: OpStr = TEXT("!="); break;
				case asEBinaryOperator::LogicalAnd: OpStr = TEXT("&&"); break;
				case asEBinaryOperator::LogicalOr: OpStr = TEXT("||"); break;
				case asEBinaryOperator::LogicalXor:
					Out = FString::Printf(TEXT("(static_cast<bool>(%s) != static_cast<bool>(%s))"), *Lhs, *Rhs);
					return true;
				case asEBinaryOperator::Assign: OpStr = TEXT("="); break;
				case asEBinaryOperator::AddAssign: OpStr = TEXT("+="); break;
				case asEBinaryOperator::SubtractAssign: OpStr = TEXT("-="); break;
				case asEBinaryOperator::MultiplyAssign: OpStr = TEXT("*="); break;
				case asEBinaryOperator::DivideAssign: OpStr = TEXT("/="); break;
				case asEBinaryOperator::ModuloAssign: OpStr = TEXT("%="); break;
				case asEBinaryOperator::ShiftLeftAssign: OpStr = TEXT("<<="); break;
				case asEBinaryOperator::ShiftRightAssign: OpStr = TEXT(">>="); break;
				case asEBinaryOperator::ShiftRightArithmeticAssign: OpStr = TEXT(">>="); break;
				case asEBinaryOperator::BitwiseAndAssign: OpStr = TEXT("&="); break;
				case asEBinaryOperator::BitwiseXorAssign: OpStr = TEXT("^="); break;
				case asEBinaryOperator::BitwiseOrAssign: OpStr = TEXT("|="); break;
				default:
					OutReason = TEXT("Unsupported binary operator.");
					return false;
				}

				// AngelScript `>>` (ShiftRight) is logical (unsigned) right shift; `>>>` (ShiftRightArithmetic) is arithmetic (signed) right shift.
				if (Bin->GetOperator() == asEBinaryOperator::ShiftRight)
				{
					FString ResType;
					if (TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), ResType))
					{
						const FString UnsignedType = ToUnsignedIntegerCppType(ResType);
						if (!UnsignedType.IsEmpty())
						{
							Out = FString::Printf(TEXT("static_cast<%s>(static_cast<%s>(%s) >> (%s))"), *ResType, *UnsignedType, *Lhs, *Rhs);
							return true;
						}
					}
				}
				if (Bin->GetOperator() == asEBinaryOperator::ShiftRightAssign)
				{
					FString ResType;
					if (TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), ResType))
					{
						const FString UnsignedType = ToUnsignedIntegerCppType(ResType);
						if (!UnsignedType.IsEmpty())
						{
							Out = FString::Printf(TEXT("((%s) = static_cast<%s>(static_cast<%s>(%s) >> (%s)))"), *Lhs, *ResType, *UnsignedType, *Lhs, *Rhs);
							return true;
						}
					}
				}

				// Guard integer division/modulo by zero so TypedASTJIT matches VM exception semantics.
				if (Bin->GetOperator() == asEBinaryOperator::Divide || Bin->GetOperator() == asEBinaryOperator::Modulo)
				{
					FString ResType;
					if (TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), ResType)
						&& ResType != TEXT("float") && ResType != TEXT("double"))
					{
						Out = FString::Printf(
							TEXT("([&]() -> %s { const %s _l = (%s)(%s); const %s _r = (%s)(%s); if (_r == 0) { FStaticJITFunction::SetDivByZeroException(Execution); return %s{}; } return static_cast<%s>(_l %s _r); }())"),
							*ResType, *ResType, *ResType, *Lhs, *ResType, *ResType, *Rhs, *ResType, *ResType, OpStr);
						return true;
					}
				}
				if (Bin->GetOperator() == asEBinaryOperator::DivideAssign || Bin->GetOperator() == asEBinaryOperator::ModuloAssign)
				{
					FString ResType;
					if (TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), ResType)
						&& ResType != TEXT("float") && ResType != TEXT("double"))
					{
						const TCHAR* RawOp = (Bin->GetOperator() == asEBinaryOperator::DivideAssign) ? TEXT("/") : TEXT("%");
						Out = FString::Printf(
							TEXT("([&]() -> %s& { const %s _r = (%s)(%s); if (_r == 0) { FStaticJITFunction::SetDivByZeroException(Execution); return (%s); } (%s) = static_cast<%s>((%s) %s _r); return (%s); }())"),
							*ResType, *ResType, *ResType, *Rhs, *Lhs, *Lhs, *ResType, *Lhs, RawOp, *Lhs);
						return true;
					}
				}

				Out = FString::Printf(TEXT("(%s %s %s)"), *Lhs, OpStr, *Rhs);
				return true;
			}

			case asEStmtKind::ConditionalOperator:
			{
				const asCConditionalOperator* Cond = static_cast<const asCConditionalOperator*>(Expr);
				FString C, T, F;
				if (!EmitExpr(Cond->GetCondition(), C, OutReason)) return false;
				if (!EmitExpr(Cond->GetTrueExpr(), T, OutReason)) return false;
				if (!EmitExpr(Cond->GetFalseExpr(), F, OutReason)) return false;
				Out = FString::Printf(TEXT("((%s) ? (%s) : (%s))"), *C, *T, *F);
				return true;
			}

			case asEStmtKind::ValueInitExpr:
			{
				FString TypeCpp;
				if (!TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), TypeCpp, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true))
				{
					OutReason = TEXT("Unsupported ValueInitExpr type.");
					return false;
				}
				Out = TypeCpp + TEXT("{}");
				return true;
			}

			case asEStmtKind::DefaultArgumentExpr:
			{
				const asCDefaultArgumentExpr* DefArg = static_cast<const asCDefaultArgumentExpr*>(Expr);
				if (DefArg->GetParameter() != nullptr && DefArg->GetParameter()->GetInitializer() != nullptr)
				{
					return EmitExpr(DefArg->GetParameter()->GetInitializer(), Out, OutReason);
				}
				if (const asCScriptFunction* NativeFn = DefArg->GetNativeFunction())
				{
					const int32 Idx = DefArg->GetNativeParameterIndex();
					if (Idx >= 0 && Idx < static_cast<int32>(NativeFn->defaultArgs.GetLength())
						&& NativeFn->defaultArgs[Idx] != nullptr
						&& Idx < static_cast<int32>(NativeFn->parameterTypes.GetLength()))
					{
						FString RawDefault = UTF8_TO_TCHAR(NativeFn->defaultArgs[Idx]->AddressOf());
						RawDefault.TrimStartAndEndInline();
						const asCDataType& PType = NativeFn->parameterTypes[Idx];
						FString ParamCpp, ParamRaw;
						int32 ParamDWords = 0;
						bool bParamRef = false;
						if (TrySpellDataTypeCpp(PType, ParamCpp, ParamRaw, ParamDWords, bParamRef, /*bAllowVoid=*/false, /*bAllowRef=*/true, /*bAllowNativeValue=*/true))
						{
							if (RawDefault == TEXT("true") || RawDefault == TEXT("false"))
							{
								Out = RawDefault;
								return true;
							}
							if (RawDefault == TEXT("nullptr") || RawDefault == TEXT("null"))
							{
								Out = TEXT("nullptr");
								return true;
							}
							if (RawDefault == TEXT("NAME_None") && ParamCpp == TEXT("FName"))
							{
								Out = TEXT("FName(NAME_None)");
								return true;
							}
							if (RawDefault.Len() >= 2 && RawDefault.StartsWith(TEXT("\"")) && RawDefault.EndsWith(TEXT("\"")))
							{
								const FString Inner = RawDefault.Mid(1, RawDefault.Len() - 2);
								if (ParamCpp == TEXT("FString"))
								{
									Out = FString::Printf(TEXT("FString(TEXT(\"%s\"))"), *Inner);
									return true;
								}
								if (ParamCpp == TEXT("FName"))
								{
									Out = FString::Printf(TEXT("FName(TEXT(\"%s\"))"), *Inner);
									return true;
								}
								if (ParamCpp == TEXT("FText"))
								{
									Out = FString::Printf(TEXT("FText::FromString(FString(TEXT(\"%s\")))"), *Inner);
									return true;
								}
							}
							if (PType.IsEnumType())
							{
								if (const asCEnumType* EnumType = CastToEnumType(PType.GetTypeInfo()))
								{
									FString ValName = RawDefault;
									int32 ColonIdx = INDEX_NONE;
									if (ValName.FindLastChar(TEXT(':'), ColonIdx))
									{
										ValName = ValName.Mid(ColonIdx + 1);
									}
									const FTCHARToUTF8 ValNameUtf8(*ValName);
									for (asUINT e = 0; e < EnumType->enumValues.GetLength(); ++e)
									{
										if (EnumType->enumValues[e]->name == ValNameUtf8.Get())
										{
											Out = FString::Printf(TEXT("static_cast<%s>(%lldLL)"), *ParamCpp, static_cast<int64>(EnumType->enumValues[e]->value));
											return true;
										}
									}
								}
							}
							if (RawDefault == TEXT("KINDA_SMALL_NUMBER") || RawDefault == TEXT("UE_KINDA_SMALL_NUMBER")
								|| RawDefault == TEXT("SMALL_NUMBER") || RawDefault == TEXT("UE_SMALL_NUMBER")
								|| RawDefault == TEXT("BIG_NUMBER") || RawDefault == TEXT("UE_BIG_NUMBER")
								|| RawDefault == TEXT("PI") || RawDefault == TEXT("UE_PI"))
							{
								Out = FString::Printf(TEXT("static_cast<%s>(%s)"), *ParamCpp, *RawDefault);
								return true;
							}
							// Simple numeric literal default argument (e.g. 0, -1, 0.0001f, 1.e-4)
							bool bNumeric = !RawDefault.IsEmpty();
							for (TCHAR C : RawDefault)
							{
								if (!(FChar::IsDigit(C) || C == TEXT('-') || C == TEXT('+') || C == TEXT('.') || C == TEXT('e') || C == TEXT('E') || C == TEXT('f') || C == TEXT('F') || C == TEXT('u') || C == TEXT('U') || C == TEXT('x') || C == TEXT('X')))
								{
									bNumeric = false;
									break;
								}
							}
							if (bNumeric && !IsSupportedStackNativeValueCppType(ParamCpp))
							{
								Out = FString::Printf(TEXT("static_cast<%s>(%s)"), *ParamCpp, *RawDefault);
								return true;
							}
						}
					}
				}
				OutReason = TEXT("Unsupported DefaultArgumentExpr in TypedASTJIT.");
				return false;
			}

			case asEStmtKind::ArraySubscriptExpr:
			{
				const asCArraySubscriptExpr* Sub = static_cast<const asCArraySubscriptExpr*>(Expr);
				const TConstArrayView<asCExpr*> SubArgs = Sub->GetArguments();
				if (SubArgs.Num() != 1)
				{
					OutReason = TEXT("Unsupported multi-arg ArraySubscriptExpr in TypedASTJIT.");
					return false;
				}
				FString BaseTypeCpp;
				if (!TrySpellQualTypeCpp(Engine, Sub->GetBase()->GetExpressionQualType(), BaseTypeCpp, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true, /*bAllowRef=*/true)
					|| !BaseTypeCpp.StartsWith(TEXT("TArray<")))
				{
					OutReason = TEXT("Unsupported ArraySubscriptExpr base type in TypedASTJIT.");
					return false;
				}
				FString ElemCpp;
				if (!TrySpellQualTypeCpp(Engine, Expr->GetExpressionQualType(), ElemCpp, /*bAllowVoid=*/false, /*bAllowNativeValue=*/true, /*bAllowRef=*/true))
				{
					OutReason = TEXT("Unsupported ArraySubscriptExpr element type in TypedASTJIT.");
					return false;
				}
				FString BaseCpp, IdxCpp;
				if (!EmitExpr(Sub->GetBase(), BaseCpp, OutReason)) return false;
				if (!EmitExpr(SubArgs[0], IdxCpp, OutReason)) return false;
				Out = FString::Printf(
					TEXT("asjit_array_at(Execution, %s, static_cast<int32>(%s))"),
					*BaseCpp, *IdxCpp);
				return true;
			}

			case asEStmtKind::CallExpr:
			{
				const asCCallExpr* Call = static_cast<const asCCallExpr*>(Expr);
				const asCDeclRefExpr* CalleeRef = dyn_cast<asCDeclRefExpr>(Call->GetCallee());
				if (CalleeRef != nullptr && CalleeRef->GetExternalFunction() != nullptr)
				{
					return EmitExternalNativeCall(CalleeRef->GetExternalFunction(), nullptr, Call->GetArguments(), /*bIsConstructor=*/false, FString(), Out, OutReason);
				}
				if (const asCMemberExpr* MemberCallee = dyn_cast<asCMemberExpr>(Call->GetCallee()))
				{
					if (const asCDeclRefExpr* BaseRef = dyn_cast<asCDeclRefExpr>(MemberCallee->GetBase()))
					{
						if (const asCVarDecl* BaseVar = dyn_cast<asCVarDecl>(BaseRef->GetDecl()))
						{
							if (MapIterVars.Contains(BaseVar))
							{
								const FString MethodName = MemberCallee->GetExternalName();
								const FString IterVarName = ResolveVarName(BaseVar);
								if (MethodName == TEXT("GetKey") && Call->GetArguments().Num() == 0)
								{
									Out = FString::Printf(TEXT("(%s.Key)"), *IterVarName);
									return true;
								}
								if (MethodName == TEXT("GetValue") && Call->GetArguments().Num() == 0)
								{
									Out = FString::Printf(TEXT("(%s.Value)"), *IterVarName);
									return true;
								}
								if (MethodName == TEXT("SetValue") && Call->GetArguments().Num() == 1)
								{
									FString ValCpp;
									if (!EmitExpr(Call->GetArguments()[0], ValCpp, OutReason)) return false;
									Out = FString::Printf(TEXT("(%s.Value = (%s))"), *IterVarName, *ValCpp);
									return true;
								}
							}
						}
					}
					if (MemberCallee->GetExternalFunction() != nullptr)
					{
						if (TryEmitTier1TArrayMethodCall(MemberCallee->GetExternalFunction(), MemberCallee->GetBase(), Call->GetArguments(), Out, OutReason))
						{
							return true;
						}
						return EmitExternalNativeCall(MemberCallee->GetExternalFunction(), MemberCallee->GetBase(), Call->GetArguments(), /*bIsConstructor=*/false, FString(), Out, OutReason);
					}
				}
				const asCFunctionDecl* CalleeDecl = CalleeRef != nullptr ? dyn_cast<asCFunctionDecl>(CalleeRef->GetDecl()) : nullptr;
				if (CalleeDecl != nullptr && CalleeDecl->GetName() == TEXT("StaticClass") && Call->GetArguments().IsEmpty())
				{
					const asCDeclContext* ParentCtx = CalleeDecl->GetDeclContext();
					const asCNamedDecl* OwnerNamed = ParentCtx != nullptr ? dyn_cast<asCNamedDecl>(ParentCtx->GetOwnerDecl()) : nullptr;
					if (OwnerNamed != nullptr && ScriptModule != nullptr)
					{
						const FTCHARToUTF8 OwnerNameUtf8(*OwnerNamed->GetName());
						const asCTypeInfo* FoundType = static_cast<const asCTypeInfo*>(ScriptModule->GetTypeInfoByName(OwnerNameUtf8.Get()));
						uint32 TypeSlot = 0;
						if (FoundType != nullptr && TryGetOrAddTypeSlot(FoundType, TypeSlot))
						{
							Out = FString::Printf(
								TEXT("([&]() -> UClass* { asCTypeInfo* _ti = FAngelscriptJITGeneratedReferenceAccess::GetTypeInfo(Execution, __ASJIT_REF_SLOT_%u__); return _ti != nullptr ? static_cast<UClass*>(_ti->GetUserData()) : nullptr; }())"),
								TypeSlot);
							return true;
						}
					}
				}
				const FDirectCallSignatureInfo* DirectSig = CalleeDecl != nullptr ? DirectCallSymbols.Find(CalleeDecl) : nullptr;
				if (DirectSig == nullptr)
				{
					OutReason = TEXT("Call target is not an eligible direct TypedASTJIT function.");
					return false;
				}
				DirectCallees.Add(CalleeDecl);
				const TConstArrayView<asCExpr*> CallArgs = Call->GetArguments();
				if (CallArgs.Num() != DirectSig->ParamIsRef.Num())
				{
					OutReason = TEXT("Call argument count mismatch in TypedASTJIT.");
					return false;
				}
				bool bNeedsTempLambda = false;
				TArray<FString> EmittedArgs;
				EmittedArgs.Reserve(CallArgs.Num());
				TArray<bool> ArgIsLValue;
				ArgIsLValue.Reserve(CallArgs.Num());
				for (int32 i = 0; i < CallArgs.Num(); ++i)
				{
					FString ArgStr;
					if (!EmitExpr(CallArgs[i], ArgStr, OutReason)) return false;
					EmittedArgs.Add(MoveTemp(ArgStr));
					const asCExpr* Stripped = CallArgs[i];
					while (const asCParenExpr* P = dyn_cast<asCParenExpr>(Stripped))
					{
						Stripped = P->GetSubExpr();
					}
					const bool bLVal = dyn_cast<asCDeclRefExpr>(Stripped) != nullptr;
					ArgIsLValue.Add(bLVal);
					if (DirectSig->ParamIsRef[i] && !bLVal)
					{
						bNeedsTempLambda = true;
					}
				}
				if (!bNeedsTempLambda)
				{
					FString ArgsCpp = TEXT("Execution");
					for (int32 i = 0; i < EmittedArgs.Num(); ++i)
					{
						if (DirectSig->ParamIsRef[i])
						{
							ArgsCpp += FString::Printf(TEXT(", &(%s)"), *EmittedArgs[i]);
						}
						else
						{
							ArgsCpp += TEXT(", ") + EmittedArgs[i];
						}
					}
					Out = FString::Printf(TEXT("%s(%s)"), *DirectSig->SymbolBase, *ArgsCpp);
					return true;
				}
				// Materialize rvalue arguments for const& scalar reference parameters.
				FString Lambda = TEXT("([&]() { ");
				FString ArgsCpp = TEXT("Execution");
				for (int32 i = 0; i < EmittedArgs.Num(); ++i)
				{
					if (DirectSig->ParamIsRef[i])
					{
						if (ArgIsLValue[i])
						{
							ArgsCpp += FString::Printf(TEXT(", &(%s)"), *EmittedArgs[i]);
						}
						else
						{
							Lambda += FString::Printf(TEXT("%s _reftmp_%d = (%s)(%s); "),
								*DirectSig->ParamCppTypes[i], i, *DirectSig->ParamCppTypes[i], *EmittedArgs[i]);
							ArgsCpp += FString::Printf(TEXT(", &_reftmp_%d"), i);
						}
					}
					else
					{
						ArgsCpp += TEXT(", ") + EmittedArgs[i];
					}
				}
				Lambda += FString::Printf(TEXT("return %s(%s); }())"), *DirectSig->SymbolBase, *ArgsCpp);
				Out = MoveTemp(Lambda);
				return true;
			}

			default:
				OutReason = FString::Printf(TEXT("Unsupported AST expression kind %u."), static_cast<uint32>(Expr->GetKind()));
				return false;
			}
		}
	};

	class FTypedASTStaticBackendFactory final : public IAngelscriptStaticJITBackendFactory
	{
	public:
		FAngelscriptStaticJITBackendId GetBackendId() const override
		{
			return FAngelscriptStaticJITBackendId::TypedAST();
		}

		TUniquePtr<IAngelscriptStaticJITBackend> CreateBackend() const override
		{
			return MakeUnique<FAngelscriptTypedASTJIT>();
		}
	};

	static FTypedASTStaticBackendFactory GFactory;
}

FAngelscriptTypedASTJIT::FAngelscriptTypedASTJIT() = default;
FAngelscriptTypedASTJIT::~FAngelscriptTypedASTJIT() = default;

bool FAngelscriptTypedASTJIT::Generate(
	const FAngelscriptStaticJITBackendRequest& Request,
	FAngelscriptStaticJITBackendOutput& OutOutput,
	FString* OutError)
{
	OutOutput = {};
	if (bTaskConsumed)
	{
		OutOutput.Disposition = EAngelscriptStaticJITTaskDisposition::FatalError;
		OutOutput.Detail = TEXT("FAngelscriptTypedASTJIT instance cannot be reused.");
		if (OutError != nullptr) *OutError = OutOutput.Detail;
		return false;
	}
	bTaskConsumed = true;

	// Populate module descriptors matching emitted functions
	TMap<asIScriptModule*, FAngelscriptStableModuleKey> ModuleKeyByScriptModule;
	for (const FAngelscriptStaticJITCompiledFunctionView& FnView : Request.CompiledSourceGraph.Functions)
	{
		const asCScriptFunction* ScriptFn = static_cast<const asCScriptFunction*>(FnView.EngineLocalFunction);
		if (ScriptFn != nullptr && ScriptFn->module != nullptr)
		{
			ModuleKeyByScriptModule.FindOrAdd(ScriptFn->module) = FnView.ModuleKey;
		}
	}
	TMap<FString, FString> VirtualPathByModuleHash;
	for (const FAngelscriptModuleDesc* ModDesc : Request.CompiledSourceGraph.ResolvedModuleDescriptors)
	{
		if (ModDesc == nullptr || ModDesc->ScriptModule == nullptr)
		{
			continue;
		}
		const FAngelscriptStableModuleKey* FoundKey = ModuleKeyByScriptModule.Find(ModDesc->ScriptModule);
		if (FoundKey == nullptr)
		{
			continue;
		}
		FAngelscriptJITGenerationModule& OutMod = OutOutput.Modules.Emplace_GetRef();
		OutMod.ModuleKey = *FoundKey;
		OutMod.CanonicalModuleName = ModDesc->ModuleName;
		OutMod.VirtualSourcePath = (!ModDesc->Code.IsEmpty() && !ModDesc->Code[0].VirtualPath.IsEmpty())
			? ModDesc->Code[0].VirtualPath
			: ModDesc->ModuleName;
		VirtualPathByModuleHash.Add(FoundKey->Hash.ToHexString(), OutMod.VirtualSourcePath);
	}

	// Pre-index eligible direct call symbols within this generation batch
	TMap<const asCFunctionDecl*, AngelscriptTypedASTJIT_Private::FDirectCallSignatureInfo> DirectCallSymbols;
	struct FResolvedFunctionEntry
	{
		const FAngelscriptStaticJITCompiledFunctionView* View = nullptr;
		const asCFunctionDecl* Decl = nullptr;
		const asCTypeInfo* StaticClassTargetType = nullptr;
		FString ReturnCppType;
		FString ReturnRawType;
		TArray<FString> ParamCppTypes;
		TArray<FString> ParamRawTypes;
		TArray<int32> ParamDWords;
		TArray<bool> ParamIsRef;
		FString SymbolBase;
		FString RejectionReason;
	};
	TArray<FResolvedFunctionEntry> Resolved;
	Resolved.Reserve(Request.CompiledSourceGraph.Functions.Num());

	for (const FAngelscriptStaticJITCompiledFunctionView& FnView : Request.CompiledSourceGraph.Functions)
	{
		FResolvedFunctionEntry& Entry = Resolved.Emplace_GetRef();
		Entry.View = &FnView;

		const asCScriptFunction* ScriptFn = static_cast<const asCScriptFunction*>(FnView.EngineLocalFunction);
		const asCCompilationSession* Session = static_cast<const asCCompilationSession*>(FnView.SealedAST);
		if (ScriptFn == nullptr || Session == nullptr || !Session->IsASTVerified())
		{
			Entry.RejectionReason = TEXT("Missing verified CompilationSession AST for function.");
			continue;
		}
		// Synthetic UObject::StaticClass() wrapper generated by Unreal Angelscript for script UObject classes.
		if (ScriptFn->name == "StaticClass"
			&& ScriptFn->parameterTypes.GetLength() == 0
			&& ScriptFn->module != nullptr
			&& ScriptFn->returnType.GetTypeInfo() != nullptr
			&& ScriptFn->returnType.GetTypeInfo()->name == "UClass")
		{
			const asCTypeInfo* TargetType = ScriptFn->objectType;
			if (TargetType == nullptr && ScriptFn->nameSpace != nullptr)
			{
				TargetType = static_cast<const asCTypeInfo*>(ScriptFn->module->GetTypeInfoByName(ScriptFn->nameSpace->name.AddressOf()));
			}
			if (TargetType != nullptr && ModuleKeyByScriptModule.Contains(TargetType->module))
			{
				Entry.StaticClassTargetType = TargetType;
				Entry.ReturnCppType = TEXT("UClass*");
				Entry.ReturnRawType = TEXT("UClass*");
				Entry.SymbolBase = FString::Printf(TEXT("ASJIT_%s_%s"),
					*FnView.FunctionKey.Hash.ToHexString(),
					*FnView.ExecutionHash.ToHexString());
				continue;
			}
		}
		Entry.Decl = AngelscriptTypedASTJIT_Private::FindMatchingFunctionDecl(*Session, *ScriptFn);
		if (Entry.Decl == nullptr)
		{
			Entry.RejectionReason = TEXT("Function has no matching top-level/namespace AST FunctionDecl.");
			continue;
		}

		int32 RetDWords = 0;
		bool bRetIsRef = false;
		const bool bAllowTopLevelHandleReturn = !ScriptFn->DoesReturnOnStack()
			&& ScriptFn->returnType.GetTypeInfo() != nullptr
			&& (ScriptFn->returnType.GetTypeInfo()->GetFlags() & asOBJ_REF) != 0;
		if (!AngelscriptTypedASTJIT_Private::TrySpellDataTypeCpp(
			ScriptFn->returnType, Entry.ReturnCppType, Entry.ReturnRawType, RetDWords, bRetIsRef, /*bAllowVoid=*/true, /*bAllowRef=*/false, bAllowTopLevelHandleReturn))
		{
			Entry.RejectionReason = TEXT("Return type is not a supported scalar/enum/handle/void type in TypedASTJIT.");
			continue;
		}

		bool bParamsOk = true;
		for (asUINT PIdx = 0; PIdx < ScriptFn->parameterTypes.GetLength(); ++PIdx)
		{
			FString ParamCpp, ParamRaw;
			int32 ParamDW = 0;
			bool bParamIsRef = false;
			if (!AngelscriptTypedASTJIT_Private::TrySpellDataTypeCpp(
				ScriptFn->parameterTypes[PIdx], ParamCpp, ParamRaw, ParamDW, bParamIsRef, /*bAllowVoid=*/false, /*bAllowRef=*/true))
			{
				Entry.RejectionReason = FString::Printf(TEXT("Parameter %u is not a supported scalar/enum type in TypedASTJIT."), PIdx);
				bParamsOk = false;
				break;
			}
			Entry.ParamCppTypes.Add(ParamCpp);
			Entry.ParamRawTypes.Add(ParamRaw);
			Entry.ParamDWords.Add(ParamDW);
			Entry.ParamIsRef.Add(bParamIsRef);
		}
		if (!bParamsOk)
		{
			continue;
		}

		Entry.SymbolBase = FString::Printf(TEXT("ASJIT_%s_%s"),
			*FnView.FunctionKey.Hash.ToHexString(),
			*FnView.ExecutionHash.ToHexString());
		AngelscriptTypedASTJIT_Private::FDirectCallSignatureInfo SigInfo;
		SigInfo.SymbolBase = Entry.SymbolBase;
		SigInfo.ParamIsRef = Entry.ParamIsRef;
		SigInfo.ParamCppTypes = Entry.ParamCppTypes;
		DirectCallSymbols.Add(Entry.Decl, MoveTemp(SigInfo));
	}

	// Emit each function
	TArray<TSet<const asCFunctionDecl*>> DirectCalleesPerFn;
	DirectCalleesPerFn.SetNum(Resolved.Num());
	TMap<const asCFunctionDecl*, int32> ResolvedIndexByDecl;
	for (int32 i = 0; i < Resolved.Num(); ++i)
	{
		if (Resolved[i].Decl != nullptr)
		{
			ResolvedIndexByDecl.Add(Resolved[i].Decl, i);
		}
	}

	TMap<FAngelscriptStableModuleKey, TArray<int32>> PeerIndicesByModule;
	for (int32 i = 0; i < Resolved.Num(); ++i)
	{
		if (Resolved[i].RejectionReason.IsEmpty() && Resolved[i].Decl != nullptr && !Resolved[i].SymbolBase.IsEmpty())
		{
			PeerIndicesByModule.FindOrAdd(Resolved[i].View->ModuleKey).Add(i);
		}
	}

	OutOutput.Functions.SetNum(Resolved.Num());
	const bool bRunParallelEmit = FAngelscriptThreadingPolicy::IsThreadingEnabled() && Resolved.Num() >= 8;
	const EParallelForFlags EmitParallelFlags = bRunParallelEmit
		? EParallelForFlags::Unbalanced
		: EParallelForFlags::ForceSingleThread;

	ParallelFor(Resolved.Num(), [&](int32 EntryIdx)
	{
		const FResolvedFunctionEntry& Entry = Resolved[EntryIdx];
		const FAngelscriptStaticJITCompiledFunctionView& FnView = *Entry.View;
		FAngelscriptStaticJITFunctionResult& FnResult = OutOutput.Functions[EntryIdx];
		FnResult.FunctionKey = FnView.FunctionKey;
		FnResult.ActualBackendId = FAngelscriptStaticJITBackendId::TypedAST();

		auto RejectFn = [&](const FString& Reason)
		{
			FnResult.Disposition = EAngelscriptStaticJITFunctionDisposition::Unsupported;
			FnResult.Detail = Reason;
			FAngelscriptStaticJITTypedFunctionDiagnostic Diag;
			Diag.FallbackReason = EAngelscriptTypedASTJITFallbackReason::UnsupportedExpression;
			Diag.Detail = Reason;
			FnResult.TypedDiagnostic = MoveTemp(Diag);
		};

		if (!Entry.RejectionReason.IsEmpty() || (Entry.Decl == nullptr && Entry.StaticClassTargetType == nullptr))
		{
			RejectFn(Entry.RejectionReason.IsEmpty() ? TEXT("Function not eligible for TypedASTJIT.") : Entry.RejectionReason);
			return;
		}

		const asCScriptFunction* ScriptFn = static_cast<const asCScriptFunction*>(FnView.EngineLocalFunction);
		TArray<FAngelscriptJITGenerationReference> EmittedReferences;
		FString BodyCpp;
		if (Entry.StaticClassTargetType != nullptr)
		{
			const FAngelscriptStableModuleKey* FoundModKey = ModuleKeyByScriptModule.Find(Entry.StaticClassTargetType->module);
			FAngelscriptStableTypeKey TypeKey;
			if (FoundModKey == nullptr
				|| !FAngelscriptCacheStableSymbolIdentity::TryBuildLocalTypeKey(*FoundModKey, *Entry.StaticClassTargetType, TypeKey))
			{
				RejectFn(TEXT("Failed to build ScriptType reference for synthetic StaticClass."));
				return;
			}
			FAngelscriptJITGenerationReference& GenRef = EmittedReferences.Emplace_GetRef();
			GenRef.Flags = EAngelscriptJITReferenceSlotFlags::None;
			GenRef.Reference.Kind = EAngelscriptArtifactReferenceKind::ScriptType;
			GenRef.Reference.StableKey = TypeKey.Hash;
			GenRef.Reference.ExpectedAbi = AngelscriptTypedASTJIT_Private::HashDomainUtf8Parts(
				"AS.StaticJIT.ScriptTypeAbi.v1", { UTF8_TO_TCHAR(Entry.StaticClassTargetType->GetName()) });
			BodyCpp = TEXT("\tasCTypeInfo* _ti = FAngelscriptJITGeneratedReferenceAccess::GetTypeInfo(Execution, 0u);\n\treturn _ti != nullptr ? static_cast<UClass*>(_ti->GetUserData()) : nullptr;\n");
		}
		else
		{
			TMap<const asCVarDecl*, FString> ParamNames;
			for (int32 i = 0; i < Entry.Decl->GetParameters().Num(); ++i)
			{
				if (i < Entry.ParamIsRef.Num() && Entry.ParamIsRef[i])
				{
					ParamNames.Add(Entry.Decl->GetParameters()[i], FString::Printf(TEXT("(*p_%d)"), i));
				}
				else
				{
					ParamNames.Add(Entry.Decl->GetParameters()[i], FString::Printf(TEXT("p_%d"), i));
				}
			}

			AngelscriptTypedASTJIT_Private::FTypedASTCppEmitter Emitter(
				ScriptFn != nullptr ? ScriptFn->engine : nullptr,
				ScriptFn != nullptr ? ScriptFn->module : nullptr,
				static_cast<const asCCompilationSession*>(FnView.SealedAST),
				ModuleKeyByScriptModule,
				Entry.ReturnCppType,
				ParamNames,
				DirectCallSymbols,
				EmittedReferences);

			FString EmitReason;
			if (!Emitter.EmitBody(Entry.Decl->GetBody(), BodyCpp, EmitReason))
			{
				RejectFn(EmitReason);
				return;
			}
			DirectCalleesPerFn[EntryIdx] = Emitter.GetDirectCallees();
		}

		// Canonicalize reference slots to match AngelscriptJITGeneration's ReferenceLess sort order
		// and patch placeholder tokens in BodyCpp to final sorted slot indices.
		if (!EmittedReferences.IsEmpty())
		{
			TArray<int32> Order;
			Order.Reserve(EmittedReferences.Num());
			for (int32 i = 0; i < EmittedReferences.Num(); ++i)
			{
				Order.Add(i);
			}
			Order.Sort([&EmittedReferences](int32 LeftIdx, int32 RightIdx)
			{
				const FAngelscriptJITGenerationReference& Left = EmittedReferences[LeftIdx];
				const FAngelscriptJITGenerationReference& Right = EmittedReferences[RightIdx];
				if (Left.Reference != Right.Reference)
				{
					return Left.Reference < Right.Reference;
				}
				return static_cast<uint32>(Left.Flags) < static_cast<uint32>(Right.Flags);
			});

			TArray<FAngelscriptJITGenerationReference> SortedRefs;
			SortedRefs.Reserve(EmittedReferences.Num());
			for (int32 NewIdx = 0; NewIdx < Order.Num(); ++NewIdx)
			{
				const int32 OldIdx = Order[NewIdx];
				SortedRefs.Add(EmittedReferences[OldIdx]);
				BodyCpp.ReplaceInline(
					*FString::Printf(TEXT("__ASJIT_REF_SLOT_%u__"), static_cast<uint32>(OldIdx)),
					*FString::Printf(TEXT("%uu"), static_cast<uint32>(NewIdx)),
					ESearchCase::CaseSensitive);
			}
			EmittedReferences = MoveTemp(SortedRefs);
		}

		// Build RawEntry signature + declaration
		auto FormatParamList = [](const TArray<FString>& CppTypes, const TArray<bool>& IsRefFlags) -> FString
		{
			FString Params = TEXT("FScriptExecution& Execution");
			for (int32 i = 0; i < CppTypes.Num(); ++i)
			{
				const bool bRef = (i < IsRefFlags.Num() && IsRefFlags[i]);
				Params += FString::Printf(TEXT(", %s%s p_%d"), *CppTypes[i], bRef ? TEXT("*") : TEXT(""), i);
			}
			return Params;
		};

		FString RawParams = FormatParamList(Entry.ParamCppTypes, Entry.ParamIsRef);
		FString RawDecl = FString::Printf(TEXT("%s %s(%s);"),
			*Entry.ReturnCppType, *Entry.SymbolBase, *RawParams);

		// Build ImplementationTemplate with forward declarations for same-module peers (enables mutual recursion)
		FString Impl;
		if (const TArray<int32>* PeerIndices = PeerIndicesByModule.Find(FnView.ModuleKey))
		{
			for (int32 PeerIdx : *PeerIndices)
			{
				const FResolvedFunctionEntry& Peer = Resolved[PeerIdx];
				if (Peer.SymbolBase != Entry.SymbolBase)
				{
					const FString PeerParams = FormatParamList(Peer.ParamCppTypes, Peer.ParamIsRef);
					Impl += FString::Printf(TEXT("%s %s(%s);\n"), *Peer.ReturnCppType, *Peer.SymbolBase, *PeerParams);
				}
			}
		}
		const bool bEmitDebugCallstackFrame = !EmittedReferences.IsEmpty();
		if (bEmitDebugCallstackFrame)
		{
			const FString DebugModName = (ScriptFn != nullptr && ScriptFn->module != nullptr)
				? FString(UTF8_TO_TCHAR(ScriptFn->module->GetName()))
				: FString();
			const FString DebugSym = TEXT("MODULENAME_") + Entry.SymbolBase;
			Impl += FString::Printf(
				TEXT("#if AS_JIT_DEBUG_CALLSTACKS\n")
				TEXT("#undef SCRIPT_DEBUG_FILENAME\n")
				TEXT("static const char* %s = \"%s\";\n")
				TEXT("#define SCRIPT_DEBUG_FILENAME %s\n")
				TEXT("#endif\n"),
				*DebugSym,
				*DebugModName.Replace(TEXT("\\"), TEXT("\\\\")).Replace(TEXT("\""), TEXT("\\\"")),
				*DebugSym);
		}
		Impl += TEXT("{RAW_ENTRY_COMMENT}\n");
		Impl += FString::Printf(TEXT("%s {RAW_SYMBOL}(%s)\n{\n"), *Entry.ReturnCppType, *RawParams);
		Impl += TEXT("\t(void)Execution;\n");
		if (bEmitDebugCallstackFrame)
		{
			const FString EscapedDecl = FString(FnView.CanonicalDeclaration).Replace(TEXT("\\"), TEXT("\\\\")).Replace(TEXT("\""), TEXT("\\\""));
			Impl += FString::Printf(TEXT("\tSCRIPT_DEBUG_CALLSTACK_FRAME(\"%s\", 1);\n"), *EscapedDecl);
		}
		Impl += BodyCpp;
		if (Entry.ReturnCppType != TEXT("void"))
		{
			Impl += AngelscriptTypedASTJIT_Private::IsUObjectHandleCppType(Entry.ReturnCppType)
				? TEXT("\treturn nullptr;\n")
				: FString::Printf(TEXT("\treturn %s{};\n"), *Entry.ReturnCppType);
		}
		Impl += TEXT("}\n");

		if (FnView.bHasVMEntry)
		{
			Impl += TEXT("{VM_ENTRY_COMMENT}\n");
			Impl += TEXT("void {VM_SYMBOL}(FScriptExecution& Execution, asDWORD* l_fp, asQWORD* l_outValue)\n{\n");
			Impl += TEXT("\t(void)l_fp;\n\t(void)l_outValue;\n");
			FString CallArgs = TEXT("Execution");
			int32 FrameOffset = 0;
			for (int32 i = 0; i < Entry.ParamCppTypes.Num(); ++i)
			{
				if (Entry.ParamIsRef[i])
				{
					CallArgs += FString::Printf(TEXT(", *reinterpret_cast<%s**>(l_fp + %d)"),
						*Entry.ParamCppTypes[i], FrameOffset);
				}
				else
				{
					CallArgs += FString::Printf(TEXT(", *reinterpret_cast<const %s*>(l_fp + %d)"),
						*Entry.ParamCppTypes[i], FrameOffset);
				}
				FrameOffset += Entry.ParamDWords[i];
			}
			if (Entry.ReturnCppType == TEXT("void"))
			{
				Impl += FString::Printf(TEXT("\t{RAW_SYMBOL}(%s);\n"), *CallArgs);
			}
			else
			{
				Impl += FString::Printf(TEXT("\t*reinterpret_cast<%s*>(l_outValue) = {RAW_SYMBOL}(%s);\n"),
					*Entry.ReturnCppType, *CallArgs);
			}
			Impl += TEXT("}\n");
		}

		if (FnView.bHasParmsEntry)
		{
			Impl += TEXT("{PARMS_ENTRY_COMMENT}\n");
			Impl += TEXT("void {PARMS_SYMBOL}(FScriptExecution& Execution, void* Object, void* Parms)\n{\n");
			Impl += TEXT("\t(void)Object;\n\t(void)Parms;\n");
			Impl += TEXT("\tSIZE_T ParmsOffset = 0;\n");
			FString CallArgs = TEXT("Execution");
			for (int32 i = 0; i < Entry.ParamCppTypes.Num(); ++i)
			{
				Impl += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *Entry.ParamCppTypes[i]);
				Impl += FString::Printf(TEXT("\tconst SIZE_T ParmOffset_%d = ParmsOffset;\n"), i);
				Impl += FString::Printf(TEXT("\tParmsOffset += sizeof(%s);\n"), *Entry.ParamCppTypes[i]);
				if (Entry.ParamIsRef[i])
				{
					CallArgs += FString::Printf(TEXT(", reinterpret_cast<%s*>(reinterpret_cast<uint8*>(Parms) + ParmOffset_%d)"),
						*Entry.ParamCppTypes[i], i);
				}
				else
				{
					CallArgs += FString::Printf(TEXT(", *reinterpret_cast<const %s*>(reinterpret_cast<const uint8*>(Parms) + ParmOffset_%d)"),
						*Entry.ParamCppTypes[i], i);
				}
			}
			if (Entry.ReturnCppType == TEXT("void"))
			{
				Impl += FString::Printf(TEXT("\t{RAW_SYMBOL}(%s);\n"), *CallArgs);
			}
			else
			{
				Impl += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *Entry.ReturnCppType);
				Impl += FString::Printf(TEXT("\t*reinterpret_cast<%s*>(reinterpret_cast<uint8*>(Parms) + ParmsOffset) = {RAW_SYMBOL}(%s);\n"),
					*Entry.ReturnCppType, *CallArgs);
			}
			Impl += TEXT("}\n");
		}

		FAngelscriptJITGenerationFunction GenFn;
		GenFn.ModuleKey = FnView.ModuleKey;
		GenFn.FunctionKey = FnView.FunctionKey;
		GenFn.ExecutionHash = FnView.ExecutionHash;
		GenFn.DebugHash = FnView.DebugHash;
		GenFn.EntryAbiHash = FnView.EntryAbiHash;
		GenFn.CanonicalDeclaration = FString(FnView.CanonicalDeclaration);
		const FString* FoundVirtualPath = VirtualPathByModuleHash.Find(FnView.ModuleKey.Hash.ToHexString());
		GenFn.SourceSection = FoundVirtualPath != nullptr ? *FoundVirtualPath : TEXT("/Angelscript/Game/Unknown.as");
		GenFn.SourceLine = 1;
		GenFn.SourceColumn = 1;
		GenFn.bHasVMEntry = FnView.bHasVMEntry;
		GenFn.bHasRawEntry = FnView.bHasRawEntry;
		GenFn.bHasParmsEntry = FnView.bHasParmsEntry;
		GenFn.VMEntrySymbol = Entry.SymbolBase + TEXT("_VMEntry");
		GenFn.RawEntrySymbol = Entry.SymbolBase;
		GenFn.ParmsEntrySymbol = Entry.SymbolBase + TEXT("_ParmsEntry");
		GenFn.RawEntryDeclaration = RawDecl;
		GenFn.References = MoveTemp(EmittedReferences);
		GenFn.ImplementationTemplate = MoveTemp(Impl);

		FnResult.Disposition = EAngelscriptStaticJITFunctionDisposition::Emitted;
		FnResult.EmittedFunction = MoveTemp(GenFn);
	}, EmitParallelFlags);

	// Fixed-point validation: a direct C++ call to a *different* same-module function
	// shares the caller's FScriptExecution reference table, so the callee must be
	// emitted and must not depend on its own reference slots.
	bool bDemotedAny = true;
	while (bDemotedAny)
	{
		bDemotedAny = false;
		for (int32 i = 0; i < OutOutput.Functions.Num(); ++i)
		{
			FAngelscriptStaticJITFunctionResult& FnResult = OutOutput.Functions[i];
			if (FnResult.Disposition != EAngelscriptStaticJITFunctionDisposition::Emitted)
			{
				continue;
			}
			const asCFunctionDecl* SelfDecl = Resolved[i].Decl;
			for (const asCFunctionDecl* CalleeDecl : DirectCalleesPerFn[i])
			{
				if (CalleeDecl == nullptr || CalleeDecl == SelfDecl)
				{
					continue;
				}
				const int32* CalleeIdxPtr = ResolvedIndexByDecl.Find(CalleeDecl);
				const bool bCalleeUnsafe = (CalleeIdxPtr == nullptr)
					|| (OutOutput.Functions[*CalleeIdxPtr].Disposition != EAngelscriptStaticJITFunctionDisposition::Emitted)
					|| (OutOutput.Functions[*CalleeIdxPtr].EmittedFunction.IsSet()
						&& !OutOutput.Functions[*CalleeIdxPtr].EmittedFunction->References.IsEmpty());
				if (bCalleeUnsafe)
				{
					FnResult.Disposition = EAngelscriptStaticJITFunctionDisposition::Unsupported;
					FnResult.EmittedFunction.Reset();
					FnResult.Detail = TEXT("Direct callee requires its own reference table or was not emitted by TypedASTJIT.");
					FAngelscriptStaticJITTypedFunctionDiagnostic Diag;
					Diag.FallbackReason = EAngelscriptTypedASTJITFallbackReason::UnsupportedExpression;
					Diag.Detail = FnResult.Detail;
					FnResult.TypedDiagnostic = MoveTemp(Diag);
					bDemotedAny = true;
					break;
				}
			}
		}
	}

	OutOutput.Disposition = EAngelscriptStaticJITTaskDisposition::Succeeded;
	return true;
}

bool RegisterAngelscriptTypedASTJITBackend(FString* OutError)
{
	FAngelscriptStaticJITBackendRegistry& Registry =
		GetAngelscriptStaticJITBackendRegistry();
	const IAngelscriptStaticJITBackendFactory* const Existing =
		Registry.FindFactory(FAngelscriptStaticJITBackendId::TypedAST());
	if (Existing == &AngelscriptTypedASTJIT_Private::GFactory)
	{
		return true;
	}
	if (Existing != nullptr)
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT("StaticJIT backend registration rejected duplicate 'typed-ast' factory.");
		}
		return false;
	}
	const FAngelscriptStaticJITBackendRegistrationResult Result =
		Registry.RegisterFactory(AngelscriptTypedASTJIT_Private::GFactory);
	if (!Result.IsAccepted())
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT("StaticJIT failed to register the built-in 'typed-ast' backend.");
		}
		return false;
	}
	return true;
}

bool FAngelscriptTypedASTJITGenerationCapabilityProfile::IsValid() const
{
	return !IdentityHash.IsZero();
}

FString FAngelscriptTypedASTJITGenerationCapabilityProfile::DumpNormalized() const
{
	return FString::Printf(TEXT("v%u:%u"), SchemaRevision, static_cast<uint32>(AvailableCapabilities));
}

bool FAngelscriptTypedASTJITExecutionRequirementsSnapshot::IsValid() const
{
	return !IdentityHash.IsZero();
}

FString FAngelscriptTypedASTJITExecutionRequirementsSnapshot::DumpNormalized() const
{
	return FString::Printf(TEXT("v%u:%u"), SchemaRevision, static_cast<uint32>(RequiredCapabilities));
}

bool BuildAngelscriptTypedASTJITGenerationCapabilityProfile(
	EAngelscriptTypedASTJITDirectCapability AvailableCapabilities,
	FAngelscriptTypedASTJITGenerationCapabilityProfile& OutProfile,
	FString* OutError)
{
	(void)OutError;
	OutProfile = {};
	OutProfile.AvailableCapabilities = AvailableCapabilities;
	OutProfile.IdentityHash = AngelscriptTypedASTJIT_Private::HashUtf8Domain(
		"AS.TypedASTJIT.CapabilityProfile.v1",
		OutProfile.DumpNormalized());
	return OutProfile.IsValid();
}

bool BuildAngelscriptTypedASTJITExecutionRequirementsSnapshot(
	const FAngelscriptTypedASTJITExecutionRequirementsInput& Input,
	FAngelscriptTypedASTJITExecutionRequirementsSnapshot& OutSnapshot,
	FString* OutError)
{
	EAngelscriptTypedASTJITDirectCapability Caps = EAngelscriptTypedASTJITDirectCapability::None;
	if (Input.bRequireFramePosition) Caps |= EAngelscriptTypedASTJITDirectCapability::FramePosition;
	if (Input.bBreakpointActive) Caps |= EAngelscriptTypedASTJITDirectCapability::LineCallback;
	if (Input.bStepActive) Caps |= EAngelscriptTypedASTJITDirectCapability::DebuggerStep;
	if (Input.bDebuggerLocalsRequired) Caps |= EAngelscriptTypedASTJITDirectCapability::DebuggerLocals;
	if (Input.bCoverageRecording) Caps |= EAngelscriptTypedASTJITDirectCapability::Coverage;
	if (Input.bLoopTimeoutRequired) Caps |= EAngelscriptTypedASTJITDirectCapability::LoopTimeout;
	if (Input.bAbortOrSuspendPollingRequired) Caps |= EAngelscriptTypedASTJITDirectCapability::AbortSuspend;
	if (Input.bRecursionBudgetRequired) Caps |= EAngelscriptTypedASTJITDirectCapability::RecursionBudget;
	return BuildAngelscriptTypedASTJITExecutionRequirementsSnapshot(Caps, OutSnapshot, OutError);
}

bool BuildAngelscriptTypedASTJITExecutionRequirementsSnapshot(
	EAngelscriptTypedASTJITDirectCapability RequiredCapabilities,
	FAngelscriptTypedASTJITExecutionRequirementsSnapshot& OutSnapshot,
	FString* OutError)
{
	(void)OutError;
	OutSnapshot = {};
	OutSnapshot.RequiredCapabilities = RequiredCapabilities;
	OutSnapshot.IdentityHash = AngelscriptTypedASTJIT_Private::HashUtf8Domain(
		"AS.TypedASTJIT.RequirementsSnapshot.v1",
		OutSnapshot.DumpNormalized());
	return OutSnapshot.IsValid();
}

FAngelscriptTypedASTJITExecutionRouteEligibility
EvaluateAngelscriptTypedASTJITExecutionRoute(
	const FAngelscriptTypedASTJITGenerationCapabilityProfile& Profile,
	const FAngelscriptTypedASTJITExecutionRequirementsSnapshot& Requirements,
	bool bDirectCalleeMismatch)
{
	FAngelscriptTypedASTJITExecutionRouteEligibility Result;
	if (!Profile.IsValid() || !Requirements.IsValid() || bDirectCalleeMismatch)
	{
		Result.Route = EAngelscriptTypedASTJITExecutionRoute::VM;
		Result.Reason = EAngelscriptTypedASTJITFallbackReason::BackendUnavailable;
		Result.StableDetail = TEXT("Invalid profile or callee mismatch.");
		return Result;
	}
	const EAngelscriptTypedASTJITDirectCapability Missing =
		Requirements.RequiredCapabilities & ~Profile.AvailableCapabilities;
	if (Missing != EAngelscriptTypedASTJITDirectCapability::None)
	{
		Result.Route = EAngelscriptTypedASTJITExecutionRoute::VM;
		Result.MissingCapabilities = Missing;
		Result.Reason = EAngelscriptTypedASTJITFallbackReason::BackendUnavailable;
		Result.StableDetail = LexToString(Missing);
		return Result;
	}
	Result.Route = EAngelscriptTypedASTJITExecutionRoute::TypedASTJIT;
	Result.Reason = EAngelscriptTypedASTJITFallbackReason::None;
	Result.StableDetail = TEXT("Eligible");
	return Result;
}

FAngelscriptHash256 BuildAngelscriptTypedASTJITProfiledContentIdentity(
	const FAngelscriptHash256& SourceExecutionHash,
	const FAngelscriptTypedASTJITGenerationCapabilityProfile& Profile)
{
	return AngelscriptTypedASTJIT_Private::HashUtf8Domain(
		"AS.TypedASTJIT.ProfiledContent.v1",
		SourceExecutionHash.ToHexString() + TEXT("|") + Profile.IdentityHash.ToHexString());
}

#endif // AS_CAN_GENERATE_JIT
