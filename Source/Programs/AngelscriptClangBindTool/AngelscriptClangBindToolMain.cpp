#include "CoreMinimal.h"
#include "RequiredProgramMainCPPInclude.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/FileManager.h"
#include "Hash/Blake3.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#if WITH_ANGELSCRIPT_CLANG_LIBTOOLING
#pragma push_macro("check")
#pragma push_macro("verify")
#pragma push_macro("TEXT")
#pragma push_macro("PI")
#undef check
#undef verify
#undef PI
THIRD_PARTY_INCLUDES_START
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable: 4146 4805 4855)
#endif
#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/Attr.h"
#include "clang/AST/Comment.h"
#include "clang/AST/DeclCXX.h"
#include "clang/AST/RecordLayout.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Tooling/CompilationDatabase.h"
#include "clang/Tooling/Tooling.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
THIRD_PARTY_INCLUDES_END
#pragma pop_macro("PI")
#pragma pop_macro("TEXT")
#pragma pop_macro("verify")
#pragma pop_macro("check")
#endif

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

IMPLEMENT_APPLICATION(AngelscriptClangBindTool, "AngelscriptClangBindTool");

namespace AngelscriptClangBindTool_Private
{
	struct FNativeBindParam
	{
		FString Name;
		FString CppType;
		FString AsType;
		bool bIsConst = false;
		bool bIsReference = false;
		bool bIsPointer = false;
		bool bHasDefaultArg = false;
	};

	struct FNativeBindFunction
	{
		FString OwnerClass;
		bool bOwnerIsUObject = false;
		FString Name;
		FString ReturnCppType;
		FString ReturnAsType;
		TArray<FNativeBindParam> Params;
		bool bIsStatic = false;
		bool bIsConst = false;
		bool bIsInline = false;
		bool bIsVirtual = false;
		bool bIsDllExported = false;
		bool bIsDeprecated = false;
		bool bIsNoDiscard = false;
		bool bBindable = false;
		FString SkipReason;
		FString HeaderFile;
		int32 Line = 0;
		FString RawComment;
	};

	struct FNativeBindField
	{
		FString Name;
		FString CppType;
		FString AsType;
		int64 OffsetBits = 0;
		bool bBindable = false;
	};

	struct FNativeBindStruct
	{
		FString Name;
		bool bIsUObject = false;
		bool bIsDllExported = false;
		bool bTriviallyCopyable = false;
		int64 SizeBytes = 0;
		int64 AlignBytes = 0;
		FString HeaderFile;
		FString RawComment;
		TArray<FNativeBindField> Fields;
	};

	struct FNativeBindIR
	{
		FString ModuleName;
		FString TargetMode = TEXT("InModuleShard"); // InModuleShard | ExternalPluginShard
		FString InputFingerprint;
		TArray<FString> SourceHeaders;
		TArray<FNativeBindStruct> Structs;
		TArray<FNativeBindFunction> Functions;
	};

	static FString ToFString(const std::string& S)
	{
		return FString(UTF8_TO_TCHAR(S.c_str()));
	}

	static FString NormalizeHeaderPath(const FString& InPath)
	{
		FString Normalized = InPath;
		FPaths::NormalizeFilename(Normalized);
		return Normalized;
	}

	static bool TryMapCppTypeToAngelscript(
		const FString& RawCppType,
		const TSet<FString>& KnownValueStructs,
		bool bIsReturn,
		FString& OutAsType)
	{
		FString T = RawCppType.TrimStartAndEnd();
		T.ReplaceInline(TEXT("struct "), TEXT(""));
		T.ReplaceInline(TEXT("class "), TEXT(""));
		T.ReplaceInline(TEXT("enum "), TEXT(""));

		if (T == TEXT("void"))
		{
			OutAsType = TEXT("void");
			return bIsReturn;
		}

		bool bConst = false;
		if (T.StartsWith(TEXT("const ")))
		{
			bConst = true;
			T.RightChopInline(6);
			T.TrimStartAndEndInline();
		}

		bool bRef = false;
		bool bPtr = false;
		if (T.EndsWith(TEXT("&&")))
		{
			return false; // rvalue refs not directly bindable
		}
		if (T.EndsWith(TEXT("&")))
		{
			bRef = true;
			T.LeftChopInline(1);
			T.TrimStartAndEndInline();
		}
		else if (T.EndsWith(TEXT("*")))
		{
			bPtr = true;
			T.LeftChopInline(1);
			T.TrimStartAndEndInline();
		}

		if (T.EndsWith(TEXT(" const")))
		{
			bConst = true;
			T.LeftChopInline(6);
			T.TrimStartAndEndInline();
		}

		// Reject pointer-to-pointer or raw char* / void*
		if (T.Contains(TEXT("*")) || T.Contains(TEXT("<")) || T.Contains(TEXT("::")))
		{
			return false;
		}

		// Primitive scalars
		static const TMap<FString, FString> ScalarMap = {
			{ TEXT("bool"), TEXT("bool") },
			{ TEXT("int"), TEXT("int32") },
			{ TEXT("int32"), TEXT("int32") },
			{ TEXT("signed int"), TEXT("int32") },
			{ TEXT("unsigned int"), TEXT("uint32") },
			{ TEXT("uint32"), TEXT("uint32") },
			{ TEXT("long long"), TEXT("int64") },
			{ TEXT("int64"), TEXT("int64") },
			{ TEXT("unsigned long long"), TEXT("uint64") },
			{ TEXT("uint64"), TEXT("uint64") },
			{ TEXT("short"), TEXT("int16") },
			{ TEXT("int16"), TEXT("int16") },
			{ TEXT("unsigned short"), TEXT("uint16") },
			{ TEXT("uint16"), TEXT("uint16") },
			{ TEXT("unsigned char"), TEXT("uint8") },
			{ TEXT("uint8"), TEXT("uint8") },
			{ TEXT("signed char"), TEXT("int8") },
			{ TEXT("int8"), TEXT("int8") },
			{ TEXT("float"), TEXT("float32") },
			{ TEXT("double"), TEXT("float64") },
		};

		if (const FString* MappedScalar = ScalarMap.Find(T))
		{
			if (bPtr)
			{
				return false;
			}
			if (bRef)
			{
				OutAsType = bConst ? FString::Printf(TEXT("const %s&in"), **MappedScalar)
					: (bIsReturn ? FString::Printf(TEXT("%s&"), **MappedScalar) : FString::Printf(TEXT("%s&out"), **MappedScalar));
				return true;
			}
			OutAsType = *MappedScalar;
			return true;
		}

		// Known UE value types + discovered C++ value structs
		static const TSet<FString> KnownUEValueTypes = {
			TEXT("FString"), TEXT("FName"), TEXT("FText"),
			TEXT("FVector"), TEXT("FVector2D"), TEXT("FVector4"),
			TEXT("FRotator"), TEXT("FQuat"), TEXT("FTransform"),
			TEXT("FLinearColor"), TEXT("FColor"), TEXT("FGuid"),
		};

		if (KnownUEValueTypes.Contains(T) || KnownValueStructs.Contains(T))
		{
			if (bPtr)
			{
				return false;
			}
			if (bRef)
			{
				OutAsType = bConst
					? FString::Printf(TEXT("const %s&in"), *T)
					: (bIsReturn ? FString::Printf(TEXT("%s&"), *T) : FString::Printf(TEXT("%s&"), *T));
				return true;
			}
			OutAsType = T;
			return true;
		}

		// UObject* / AActor* / UWorld* pointer types
		if (bPtr && (T.StartsWith(TEXT("U")) || T.StartsWith(TEXT("A"))))
		{
			OutAsType = bConst ? FString::Printf(TEXT("const %s"), *T) : T;
			return true;
		}

		return false;
	}

#if WITH_ANGELSCRIPT_CLANG_LIBTOOLING
	static bool InheritsFromUObject(const clang::CXXRecordDecl* Record)
	{
		if (Record == nullptr || !Record->hasDefinition())
		{
			return false;
		}
		if (Record->getName() == "UObject" || Record->getName() == "AActor" || Record->getName() == "UActorComponent")
		{
			return true;
		}
		for (const clang::CXXBaseSpecifier& Base : Record->bases())
		{
			if (const clang::CXXRecordDecl* BaseDecl = Base.getType()->getAsCXXRecordDecl())
			{
				if (InheritsFromUObject(BaseDecl))
				{
					return true;
				}
			}
		}
		return false;
	}

	class FClangBindASTVisitor : public clang::RecursiveASTVisitor<FClangBindASTVisitor>
	{
	public:
		FClangBindASTVisitor(clang::ASTContext& InContext, FNativeBindIR& InIR, const FString& InHeaderFilter)
			: Context(InContext)
			, IR(InIR)
			, HeaderFilter(NormalizeHeaderPath(InHeaderFilter))
		{
		}

		bool ShouldInspectLocation(clang::SourceLocation Loc) const
		{
			if (Loc.isInvalid())
			{
				return false;
			}
			const clang::SourceManager& SM = Context.getSourceManager();
			const clang::SourceLocation SpellingLoc = SM.getSpellingLoc(Loc);
			if (SM.isInSystemHeader(SpellingLoc))
			{
				return false;
			}
			const FString FilePath = NormalizeHeaderPath(ToFString(SM.getFilename(SpellingLoc).str()));
			if (FilePath.IsEmpty())
			{
				return false;
			}
			if (HeaderFilter.IsEmpty())
			{
				return SM.isInMainFile(SpellingLoc);
			}
			return FilePath.Contains(HeaderFilter, ESearchCase::IgnoreCase);
		}

		bool VisitCXXRecordDecl(clang::CXXRecordDecl* Record)
		{
			if (Record == nullptr || !Record->isThisDeclarationADefinition() || !Record->isCompleteDefinition())
			{
				return true;
			}
			if (Record->isDependentType() || Record->isAnonymousStructOrUnion() || Record->getName().empty())
			{
				return true;
			}
			if (llvm::isa<clang::ClassTemplateSpecializationDecl>(Record))
			{
				return true;
			}
			if (!ShouldInspectLocation(Record->getLocation()))
			{
				return true;
			}
			if (Record->getAccess() == clang::AS_private || Record->getAccess() == clang::AS_protected)
			{
				return true;
			}

			const clang::SourceManager& SM = Context.getSourceManager();
			const FString HeaderPath = NormalizeHeaderPath(ToFString(SM.getFilename(SM.getSpellingLoc(Record->getLocation())).str()));
			FNativeBindStruct S;
			S.Name = ToFString(Record->getNameAsString());
			S.bIsUObject = InheritsFromUObject(Record);
			S.bIsDllExported = Record->hasAttr<clang::DLLExportAttr>();
			S.bTriviallyCopyable = Record->isTriviallyCopyable();
			S.HeaderFile = HeaderPath;
			if (!S.bIsUObject && !Record->isInvalidDecl())
			{
				const clang::ASTRecordLayout& Layout = Context.getASTRecordLayout(Record);
				S.SizeBytes = static_cast<int64>(Layout.getSize().getQuantity());
				S.AlignBytes = static_cast<int64>(Layout.getAlignment().getQuantity());

				unsigned FieldIdx = 0;
				for (const clang::FieldDecl* Field : Record->fields())
				{
					if (Field->getAccess() == clang::AS_public && !Field->isBitField() && !Field->isAnonymousStructOrUnion())
					{
						FNativeBindField F;
						F.Name = ToFString(Field->getNameAsString());
						const clang::QualType FT = Field->getType();
						F.CppType = ToFString(FT.getAsString(PrintingPolicy));
						if (F.CppType.Contains(TEXT("::")) && FT.getCanonicalType()->isBuiltinType())
						{
							F.CppType = ToFString(FT.getCanonicalType().getAsString(PrintingPolicy));
						}
						F.OffsetBits = static_cast<int64>(Layout.getFieldOffset(FieldIdx));
						S.Fields.Add(MoveTemp(F));
					}
					++FieldIdx;
				}
			}
			if (const clang::RawComment* RC = Context.getRawCommentForAnyRedecl(Record))
			{
				S.RawComment = ToFString(RC->getRawText(SM).str());
			}

			if (!S.bIsUObject)
			{
				KnownValueStructs.Add(S.Name);
			}

			IR.Structs.Add(MoveTemp(S));
			return true;
		}

		bool VisitFunctionDecl(clang::FunctionDecl* Fn)
		{
			if (Fn == nullptr || Fn->isImplicit() || Fn->isDeleted() || Fn->isTemplated() || Fn->isOverloadedOperator())
			{
				return true;
			}
			if (llvm::isa<clang::CXXConstructorDecl>(Fn) || llvm::isa<clang::CXXDestructorDecl>(Fn) || llvm::isa<clang::CXXConversionDecl>(Fn))
			{
				return true;
			}
			if (!ShouldInspectLocation(Fn->getLocation()))
			{
				return true;
			}

			const clang::CXXMethodDecl* Method = llvm::dyn_cast<clang::CXXMethodDecl>(Fn);
			if (Method != nullptr)
			{
				if (Method->getAccess() != clang::AS_public || Method->isPureVirtual())
				{
					return true;
				}
				if (Method->getParent() == nullptr || Method->getParent()->isDependentType() || Method->getParent()->getName().empty())
				{
					return true;
				}
			}

			const clang::SourceManager& SM = Context.getSourceManager();
			const clang::SourceLocation SpellingLoc = SM.getSpellingLoc(Fn->getLocation());

			FNativeBindFunction OutFn;
			if (Method != nullptr)
			{
				OutFn.OwnerClass = ToFString(Method->getParent()->getNameAsString());
				OutFn.bOwnerIsUObject = InheritsFromUObject(Method->getParent());
				OutFn.bIsStatic = Method->isStatic();
				OutFn.bIsConst = Method->isConst();
				OutFn.bIsVirtual = Method->isVirtual();
				OutFn.bIsDllExported = Method->hasAttr<clang::DLLExportAttr>() || Method->getParent()->hasAttr<clang::DLLExportAttr>();
			}
			else
			{
				OutFn.bIsStatic = true;
				OutFn.bIsDllExported = Fn->hasAttr<clang::DLLExportAttr>();
			}

			OutFn.Name = ToFString(Fn->getNameAsString());
			OutFn.ReturnCppType = ToFString(Fn->getReturnType().getAsString(PrintingPolicy));
			OutFn.bIsInline = Fn->isInlined() || Fn->isThisDeclarationADefinition();
			OutFn.bIsDeprecated = Fn->hasAttr<clang::DeprecatedAttr>();
			OutFn.bIsNoDiscard = Fn->hasAttr<clang::WarnUnusedResultAttr>();
			OutFn.HeaderFile = NormalizeHeaderPath(ToFString(SM.getFilename(SpellingLoc).str()));
			OutFn.Line = static_cast<int32>(SM.getSpellingLineNumber(SpellingLoc));
			if (const clang::RawComment* RC = Context.getRawCommentForAnyRedecl(Fn))
			{
				OutFn.RawComment = ToFString(RC->getRawText(SM).str());
			}

			for (const clang::ParmVarDecl* P : Fn->parameters())
			{
				FNativeBindParam Param;
				Param.Name = ToFString(P->getNameAsString());
				if (Param.Name.IsEmpty())
				{
					Param.Name = FString::Printf(TEXT("Arg%d"), OutFn.Params.Num());
				}
				const clang::QualType QT = P->getType();
				Param.CppType = ToFString(QT.getAsString(PrintingPolicy));
				Param.bIsConst = QT.isConstQualified() || (QT->isReferenceType() && QT.getNonReferenceType().isConstQualified());
				Param.bIsReference = QT->isReferenceType();
				Param.bIsPointer = QT->isPointerType();
				Param.bHasDefaultArg = P->hasDefaultArg();
				OutFn.Params.Add(MoveTemp(Param));
			}

			IR.Functions.Add(MoveTemp(OutFn));
			return true;
		}

		TSet<FString> KnownValueStructs;

	private:
		clang::ASTContext& Context;
		FNativeBindIR& IR;
		FString HeaderFilter;
		clang::PrintingPolicy PrintingPolicy = Context.getPrintingPolicy();
	};

	class FClangBindASTConsumer : public clang::ASTConsumer
	{
	public:
		FClangBindASTConsumer(FNativeBindIR& InIR, const FString& InHeaderFilter, TSet<FString>& InOutStructs)
			: IR(InIR), HeaderFilter(InHeaderFilter), KnownStructs(InOutStructs)
		{
		}

		virtual void HandleTranslationUnit(clang::ASTContext& Context) override
		{
			FClangBindASTVisitor Visitor(Context, IR, HeaderFilter);
			Visitor.TraverseDecl(Context.getTranslationUnitDecl());
			KnownStructs.Append(Visitor.KnownValueStructs);
		}

	private:
		FNativeBindIR& IR;
		FString HeaderFilter;
		TSet<FString>& KnownStructs;
	};

	class FClangBindFrontendAction : public clang::ASTFrontendAction
	{
	public:
		FClangBindFrontendAction(FNativeBindIR& InIR, const FString& InHeaderFilter, TSet<FString>& InOutStructs)
			: IR(InIR), HeaderFilter(InHeaderFilter), KnownStructs(InOutStructs)
		{
		}

		virtual std::unique_ptr<clang::ASTConsumer> CreateASTConsumer(clang::CompilerInstance&, llvm::StringRef) override
		{
			return std::make_unique<FClangBindASTConsumer>(IR, HeaderFilter, KnownStructs);
		}

	private:
		FNativeBindIR& IR;
		FString HeaderFilter;
		TSet<FString>& KnownStructs;
	};
#endif

	static void FinalizeBindability(FNativeBindIR& IR, const TSet<FString>& KnownValueStructs)
	{
		for (FNativeBindStruct& S : IR.Structs)
		{
			for (FNativeBindField& F : S.Fields)
			{
				F.bBindable = TryMapCppTypeToAngelscript(F.CppType, KnownValueStructs, false, F.AsType);
			}
		}

		const bool bExternalOnly = IR.TargetMode.Equals(TEXT("ExternalPluginShard"), ESearchCase::IgnoreCase);
		for (FNativeBindFunction& Fn : IR.Functions)
		{
			if (bExternalOnly && !Fn.bIsDllExported && !Fn.bIsInline)
			{
				Fn.bBindable = false;
				Fn.SkipReason = TEXT("unexported-external-symbol");
				continue;
			}
			if (!TryMapCppTypeToAngelscript(Fn.ReturnCppType, KnownValueStructs, true, Fn.ReturnAsType))
			{
				Fn.bBindable = false;
				Fn.SkipReason = FString::Printf(TEXT("unsupported-return:%s"), *Fn.ReturnCppType);
				continue;
			}
			bool bAllParamsOk = true;
			for (FNativeBindParam& P : Fn.Params)
			{
				if (!TryMapCppTypeToAngelscript(P.CppType, KnownValueStructs, false, P.AsType))
				{
					Fn.bBindable = false;
					Fn.SkipReason = FString::Printf(TEXT("unsupported-param:%s"), *P.CppType);
					bAllParamsOk = false;
					break;
				}
			}
			if (bAllParamsOk)
			{
				Fn.bBindable = true;
			}
		}
	}

	static FString ComputeInputFingerprint(const TArray<FString>& Headers, const TArray<FString>& ExtraArgs, const FString& TargetMode)
	{
		FBlake3 Hasher;
		const FTCHARToUTF8 ModeUtf8(*TargetMode);
		Hasher.Update(ModeUtf8.Get(), ModeUtf8.Length());
		for (const FString& Arg : ExtraArgs)
		{
			const FTCHARToUTF8 Utf8(*Arg);
			Hasher.Update(Utf8.Get(), Utf8.Length());
		}
		for (const FString& Header : Headers)
		{
			TArray<uint8> Bytes;
			if (FFileHelper::LoadFileToArray(Bytes, *Header))
			{
				Hasher.Update(Bytes.GetData(), Bytes.Num());
			}
		}
		return LexToString(Hasher.Finalize());
	}

	static FString BuildAsSignature(const FNativeBindFunction& Fn)
	{
		FString ParamsText;
		for (int32 i = 0; i < Fn.Params.Num(); ++i)
		{
			if (i > 0)
			{
				ParamsText += TEXT(", ");
			}
			ParamsText += FString::Printf(TEXT("%s %s"), *Fn.Params[i].AsType, *Fn.Params[i].Name);
		}
		return FString::Printf(TEXT("%s %s(%s)%s"),
			*Fn.ReturnAsType,
			*Fn.Name,
			*ParamsText,
			(!Fn.bIsStatic && Fn.bIsConst) ? TEXT(" const") : TEXT(""));
	}

	static bool WriteIRJson(const FNativeBindIR& IR, const FString& OutPath)
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutPath), true);
		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetStringField(TEXT("module"), IR.ModuleName);
		Root->SetStringField(TEXT("targetMode"), IR.TargetMode);
		Root->SetStringField(TEXT("fingerprint"), IR.InputFingerprint);

		int32 BindableFunctionCount = 0;
		for (const FNativeBindFunction& Fn : IR.Functions)
		{
			if (Fn.bBindable) ++BindableFunctionCount;
		}
		Root->SetNumberField(TEXT("bindableFunctionCount"), BindableFunctionCount);

		TArray<TSharedPtr<FJsonValue>> StructsArr;
		for (const FNativeBindStruct& S : IR.Structs)
		{
			TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
			Obj->SetStringField(TEXT("name"), S.Name);
			Obj->SetBoolField(TEXT("isUObject"), S.bIsUObject);
			Obj->SetBoolField(TEXT("isDllExported"), S.bIsDllExported);
			Obj->SetNumberField(TEXT("sizeBytes"), static_cast<double>(S.SizeBytes));
			Obj->SetNumberField(TEXT("alignBytes"), static_cast<double>(S.AlignBytes));
			Obj->SetStringField(TEXT("header"), S.HeaderFile);
			if (!S.RawComment.IsEmpty())
			{
				Obj->SetStringField(TEXT("comment"), S.RawComment);
			}
			TArray<TSharedPtr<FJsonValue>> FieldsArr;
			for (const FNativeBindField& F : S.Fields)
			{
				TSharedRef<FJsonObject> FObj = MakeShared<FJsonObject>();
				FObj->SetStringField(TEXT("name"), F.Name);
				FObj->SetStringField(TEXT("cppType"), F.CppType);
				FObj->SetStringField(TEXT("asType"), F.AsType);
				FObj->SetNumberField(TEXT("offsetBits"), static_cast<double>(F.OffsetBits));
				FObj->SetBoolField(TEXT("bindable"), F.bBindable);
				FieldsArr.Add(MakeShared<FJsonValueObject>(FObj));
			}
			Obj->SetArrayField(TEXT("fields"), FieldsArr);
			StructsArr.Add(MakeShared<FJsonValueObject>(Obj));
		}
		Root->SetArrayField(TEXT("structs"), StructsArr);

		TArray<TSharedPtr<FJsonValue>> FuncsArr;
		for (const FNativeBindFunction& Fn : IR.Functions)
		{
			TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
			Obj->SetStringField(TEXT("owner"), Fn.OwnerClass);
			Obj->SetBoolField(TEXT("ownerIsUObject"), Fn.bOwnerIsUObject);
			Obj->SetStringField(TEXT("name"), Fn.Name);
			Obj->SetStringField(TEXT("returnCppType"), Fn.ReturnCppType);
			Obj->SetStringField(TEXT("returnAsType"), Fn.ReturnAsType);
			Obj->SetBoolField(TEXT("isStatic"), Fn.bIsStatic);
			Obj->SetBoolField(TEXT("isConst"), Fn.bIsConst);
			Obj->SetBoolField(TEXT("isInline"), Fn.bIsInline);
			Obj->SetBoolField(TEXT("isDllExported"), Fn.bIsDllExported);
			Obj->SetBoolField(TEXT("isDeprecated"), Fn.bIsDeprecated);
			Obj->SetBoolField(TEXT("isNoDiscard"), Fn.bIsNoDiscard);
			Obj->SetBoolField(TEXT("bindable"), Fn.bBindable);
			if (!Fn.SkipReason.IsEmpty())
			{
				Obj->SetStringField(TEXT("skipReason"), Fn.SkipReason);
			}
			Obj->SetStringField(TEXT("header"), Fn.HeaderFile);
			Obj->SetNumberField(TEXT("line"), Fn.Line);
			if (!Fn.RawComment.IsEmpty())
			{
				Obj->SetStringField(TEXT("comment"), Fn.RawComment);
			}
			FuncsArr.Add(MakeShared<FJsonValueObject>(Obj));
		}
		Root->SetArrayField(TEXT("functions"), FuncsArr);

		FString OutJson;
		TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutJson);
		FJsonSerializer::Serialize(Root, Writer);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutPath), true);
		return FFileHelper::SaveStringToFile(OutJson, *OutPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	static FString EscapeCStringLiteral(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len() + 16);
		for (TCHAR C : In)
		{
			if (C == TEXT('\\')) Out += TEXT("\\\\");
			else if (C == TEXT('"')) Out += TEXT("\\\"");
			else if (C == TEXT('\n')) Out += TEXT("\\n");
			else if (C == TEXT('\r')) continue;
			else if (C == TEXT('\t')) Out += TEXT("\\t");
			else Out.AppendChar(C);
		}
		return Out;
	}

	static FString StripConstAndRef(const FString& InCppType)
	{
		FString T = InCppType.TrimStartAndEnd();
		if (T.EndsWith(TEXT("&")))
		{
			T.LeftChopInline(1);
			T.TrimStartAndEndInline();
		}
		if (T.EndsWith(TEXT(" const")))
		{
			T.LeftChopInline(6);
			T.TrimStartAndEndInline();
		}
		if (T.StartsWith(TEXT("const ")))
		{
			T.RightChopInline(6);
			T.TrimStartAndEndInline();
		}
		return T;
	}

	static bool WriteInModuleTableCpp(
		const FNativeBindIR& IR,
		const FString& OutDir,
		const FString& IncludePrefix,
		const TArray<FString>& ExplicitIncludes)
	{
		IFileManager::Get().MakeDirectory(*OutDir, true);

		TArray<const FNativeBindStruct*> ValueStructs;
		for (const FNativeBindStruct& S : IR.Structs)
		{
			const bool bLooksLikeUObject = S.bIsUObject
				|| (S.Name.Len() >= 2 && (S.Name[0] == TEXT('U') || S.Name[0] == TEXT('A')) && FChar::IsUpper(S.Name[1]));
			if (!bLooksLikeUObject && S.SizeBytes > 0)
			{
				// Skip pure-static utility classes with no fields and size 1 that only own static methods
				bool bHasNonStaticMethod = false;
				for (const FNativeBindFunction& Fn : IR.Functions)
				{
					if (Fn.bBindable && !Fn.bIsStatic && Fn.OwnerClass == S.Name)
					{
						bHasNonStaticMethod = true;
						break;
					}
				}
				if (S.Fields.Num() > 0 || bHasNonStaticMethod)
				{
					ValueStructs.Add(&S);
				}
			}
		}

		TArray<const FNativeBindFunction*> BindableFuncs;
		for (const FNativeBindFunction& Fn : IR.Functions)
		{
			if (Fn.bBindable)
			{
				BindableFuncs.Add(&Fn);
			}
		}

		TArray<FString> Includes = ExplicitIncludes;
		if (Includes.IsEmpty())
		{
			TSet<FString> Seen;
			for (const FString& H : IR.SourceHeaders)
			{
				const FString Inc = IncludePrefix.IsEmpty()
					? FPaths::GetCleanFilename(H)
					: (IncludePrefix + FPaths::GetCleanFilename(H));
				if (!Seen.Contains(Inc))
				{
					Seen.Add(Inc);
					Includes.Add(Inc);
				}
			}
		}

		const FString NsName = FString::Printf(TEXT("AngelscriptNativeTable_%s"), *IR.ModuleName);
		FString Cpp;
		Cpp += TEXT("// @generated by AngelscriptClangBindTool (InModuleTable pure C ABI)\n");
		Cpp += TEXT("// Zero dependency on AngelscriptRuntime or IModularFeatures; compiled directly inside the owning module DLL.\n");
		Cpp += TEXT("#if !UE_BUILD_SHIPPING\n\n");
		Cpp += TEXT("#include <cstddef>\n");
		Cpp += TEXT("#include <cstdint>\n");
		Cpp += TEXT("#include <new>\n");
		for (const FString& Inc : Includes)
		{
			Cpp += FString::Printf(TEXT("#include \"%s\"\n"), *Inc);
		}
		Cpp += TEXT("\n");
		Cpp += FString::Printf(TEXT("namespace %s\n{\n"), *NsName);
		Cpp += TEXT("\tstruct FCallFrame\n\t{\n");
		Cpp += TEXT("\t\tvoid* const* ArgSlots;\n");
		Cpp += TEXT("\t\tvoid* ReturnSlot;\n");
		Cpp += TEXT("\t\tvoid* Self;\n");
		Cpp += TEXT("\t\tuint16_t ArgCount;\n");
		Cpp += TEXT("\t\tuint16_t RetSize;\n");
		Cpp += TEXT("\t\tuint32_t Flags;\n");
		Cpp += TEXT("\t};\n\n");
		Cpp += TEXT("\ttypedef void (*FThunkFn)(void* Self, FCallFrame* Frame);\n\n");
		Cpp += TEXT("\tstruct FFieldDesc\n\t{\n");
		Cpp += TEXT("\t\tconst char* Name;\n");
		Cpp += TEXT("\t\tconst char* AsDecl;\n");
		Cpp += TEXT("\t\tuint32_t OffsetBytes;\n");
		Cpp += TEXT("\t\tuint32_t Flags;\n");
		Cpp += TEXT("\t};\n\n");
		Cpp += TEXT("\tstruct FStructDesc\n\t{\n");
		Cpp += TEXT("\t\tconst char* Name;\n");
		Cpp += TEXT("\t\tconst char* DocComment;\n");
		Cpp += TEXT("\t\tuint32_t SizeBytes;\n");
		Cpp += TEXT("\t\tuint32_t AlignBytes;\n");
		Cpp += TEXT("\t\tuint32_t Flags;\n");
		Cpp += TEXT("\t\tuint32_t FieldCount;\n");
		Cpp += TEXT("\t\tconst FFieldDesc* Fields;\n");
		Cpp += TEXT("\t\tvoid (*Construct)(void* Addr);\n");
		Cpp += TEXT("\t\tvoid (*CopyConstruct)(void* Addr, const void* Src);\n");
		Cpp += TEXT("\t\tvoid (*Destruct)(void* Addr);\n");
		Cpp += TEXT("\t\tvoid* (*Assign)(void* Dst, const void* Src);\n");
		Cpp += TEXT("\t};\n\n");
		Cpp += TEXT("\tstruct FFuncDesc\n\t{\n");
		Cpp += TEXT("\t\tconst char* OwnerType;\n");
		Cpp += TEXT("\t\tconst char* Name;\n");
		Cpp += TEXT("\t\tconst char* AsSignature;\n");
		Cpp += TEXT("\t\tconst char* DocComment;\n");
		Cpp += TEXT("\t\tFThunkFn Thunk;\n");
		Cpp += TEXT("\t\tuint16_t ArgCount;\n");
		Cpp += TEXT("\t\tuint16_t RetSize;\n");
		Cpp += TEXT("\t\tuint32_t Flags;\n");
		Cpp += TEXT("\t};\n\n");
		Cpp += TEXT("\tstruct FModuleTable\n\t{\n");
		Cpp += TEXT("\t\tuint32_t Magic;\n");
		Cpp += TEXT("\t\tuint32_t AbiVersion;\n");
		Cpp += TEXT("\t\tuint32_t StructSize;\n");
		Cpp += TEXT("\t\tuint32_t TableFlags;\n");
		Cpp += TEXT("\t\tconst char* ModuleName;\n");
		Cpp += TEXT("\t\tuint32_t StructCount;\n");
		Cpp += TEXT("\t\tuint32_t FuncCount;\n");
		Cpp += TEXT("\t\tconst FStructDesc* Structs;\n");
		Cpp += TEXT("\t\tconst FFuncDesc* Funcs;\n");
		Cpp += TEXT("\t};\n\n");
		Cpp += TEXT("\tstatic_assert(sizeof(FCallFrame) == 32, \"FCallFrame ABI mismatch\");\n");
		Cpp += TEXT("\tstatic_assert(sizeof(FFieldDesc) == 24, \"FFieldDesc ABI mismatch\");\n");
		Cpp += TEXT("\tstatic_assert(sizeof(FStructDesc) == 72, \"FStructDesc ABI mismatch\");\n");
		Cpp += TEXT("\tstatic_assert(sizeof(FFuncDesc) == 48, \"FFuncDesc ABI mismatch\");\n");
		Cpp += TEXT("\tstatic_assert(sizeof(FModuleTable) == 48, \"FModuleTable ABI mismatch\");\n\n");

		// Value struct lifecycle thunks & field offset tables
		for (const FNativeBindStruct* S : ValueStructs)
		{
			Cpp += FString::Printf(TEXT("\tstatic void Construct_%s(void* Addr) { new (Addr) %s(); }\n"), *S->Name, *S->Name);
			Cpp += FString::Printf(TEXT("\tstatic void CopyConstruct_%s(void* Addr, const void* Src) { new (Addr) %s(*static_cast<const %s*>(Src)); }\n"), *S->Name, *S->Name, *S->Name);
			if (!S->bTriviallyCopyable)
			{
				Cpp += FString::Printf(TEXT("\tstatic void Destruct_%s(void* Addr) { static_cast<%s*>(Addr)->~%s(); }\n"), *S->Name, *S->Name, *S->Name);
			}
			Cpp += FString::Printf(TEXT("\tstatic void* Assign_%s(void* Dst, const void* Src) { *static_cast<%s*>(Dst) = *static_cast<const %s*>(Src); return Dst; }\n"), *S->Name, *S->Name, *S->Name);

			TArray<const FNativeBindField*> BindableFields;
			for (const FNativeBindField& F : S->Fields)
			{
				if (F.bBindable) BindableFields.Add(&F);
			}
			if (!BindableFields.IsEmpty())
			{
				Cpp += FString::Printf(TEXT("\tstatic const FFieldDesc GFields_%s[] =\n\t{\n"), *S->Name);
				for (const FNativeBindField* F : BindableFields)
				{
					const FString AsDecl = FString::Printf(TEXT("%s %s"), *F->AsType, *F->Name);
					Cpp += FString::Printf(TEXT("\t\t{ \"%s\", \"%s\", static_cast<uint32_t>(offsetof(%s, %s)), 0u },\n"),
						*F->Name, *AsDecl, *S->Name, *F->Name);
				}
				Cpp += TEXT("\t};\n");
			}
			Cpp += TEXT("\n");
		}

		// Struct descriptor table
		if (!ValueStructs.IsEmpty())
		{
			Cpp += TEXT("\tstatic const FStructDesc GStructs[] =\n\t{\n");
			for (const FNativeBindStruct* S : ValueStructs)
			{
				int32 BindableFieldCount = 0;
				for (const FNativeBindField& F : S->Fields)
				{
					if (F.bBindable) ++BindableFieldCount;
				}
				uint32 StructFlags = 0;
				if (S->bTriviallyCopyable) StructFlags |= (1u << 0) | (1u << 1);
				if (!S->bIsDllExported) StructFlags |= (1u << 2);
				const FString FieldsRef = BindableFieldCount > 0 ? FString::Printf(TEXT("GFields_%s"), *S->Name) : TEXT("nullptr");
				const FString DestructRef = S->bTriviallyCopyable ? TEXT("nullptr") : FString::Printf(TEXT("&Destruct_%s"), *S->Name);
				Cpp += FString::Printf(TEXT("\t\t{ \"%s\", nullptr, static_cast<uint32_t>(sizeof(%s)), static_cast<uint32_t>(alignof(%s)), %uu, %du, %s, &Construct_%s, &CopyConstruct_%s, %s, &Assign_%s },\n"),
					*S->Name, *S->Name, *S->Name, StructFlags, BindableFieldCount, *FieldsRef, *S->Name, *S->Name, *DestructRef, *S->Name);
			}
			Cpp += TEXT("\t};\n\n");
		}

		// Function thunks
		for (int32 idx = 0; idx < BindableFuncs.Num(); ++idx)
		{
			const FNativeBindFunction& Fn = *BindableFuncs[idx];
			Cpp += FString::Printf(TEXT("\tstatic void Thunk_%d(void* Self, FCallFrame* Frame)\n\t{\n"), idx);
			if (Fn.bIsStatic || Fn.OwnerClass.IsEmpty())
			{
				Cpp += TEXT("\t\t(void)Self;\n");
			}
			if (Fn.Params.IsEmpty() && Fn.ReturnAsType == TEXT("void"))
			{
				Cpp += TEXT("\t\t(void)Frame;\n");
			}

			FString CallArgs;
			for (int32 p = 0; p < Fn.Params.Num(); ++p)
			{
				const FNativeBindParam& P = Fn.Params[p];
				if (p > 0) CallArgs += TEXT(", ");
				const FString BaseType = StripConstAndRef(P.CppType);
				if (P.bIsReference && !P.bIsConst)
				{
					Cpp += FString::Printf(TEXT("\t\t%s& Arg%d = *static_cast<%s*>(Frame->ArgSlots[%d]);\n"), *BaseType, p, *BaseType, p);
				}
				else
				{
					Cpp += FString::Printf(TEXT("\t\tconst %s& Arg%d = *static_cast<const %s*>(Frame->ArgSlots[%d]);\n"), *BaseType, p, *BaseType, p);
				}
				CallArgs += FString::Printf(TEXT("Arg%d"), p);
			}

			FString CallExpr;
			if (Fn.OwnerClass.IsEmpty())
			{
				CallExpr = FString::Printf(TEXT("::%s(%s)"), *Fn.Name, *CallArgs);
			}
			else if (Fn.bIsStatic)
			{
				CallExpr = FString::Printf(TEXT("%s::%s(%s)"), *Fn.OwnerClass, *Fn.Name, *CallArgs);
			}
			else if (Fn.bIsConst)
			{
				CallExpr = FString::Printf(TEXT("static_cast<const %s*>(Self)->%s(%s)"), *Fn.OwnerClass, *Fn.Name, *CallArgs);
			}
			else
			{
				CallExpr = FString::Printf(TEXT("static_cast<%s*>(Self)->%s(%s)"), *Fn.OwnerClass, *Fn.Name, *CallArgs);
			}

			if (Fn.ReturnAsType == TEXT("void"))
			{
				Cpp += FString::Printf(TEXT("\t\t%s;\n"), *CallExpr);
			}
			else
			{
				const FString RetBase = StripConstAndRef(Fn.ReturnCppType);
				Cpp += FString::Printf(TEXT("\t\t%s RetVal = %s;\n"), *RetBase, *CallExpr);
				Cpp += FString::Printf(TEXT("\t\tif (Frame->ReturnSlot != nullptr) { new (Frame->ReturnSlot) %s(RetVal); }\n"), *RetBase);
			}
			Cpp += TEXT("\t}\n");
		}

		if (!BindableFuncs.IsEmpty())
		{
			Cpp += TEXT("\n\tstatic const FFuncDesc GFuncs[] =\n\t{\n");
			for (int32 idx = 0; idx < BindableFuncs.Num(); ++idx)
			{
				const FNativeBindFunction& Fn = *BindableFuncs[idx];
				const FString AsSig = BuildAsSignature(Fn);
				uint32 FuncFlags = (1u << 7); // NonShippingOnly
				if (Fn.bIsStatic || Fn.OwnerClass.IsEmpty()) FuncFlags |= (1u << 0);
				if (Fn.bIsConst) FuncFlags |= (1u << 1);
				if (Fn.bIsNoDiscard) FuncFlags |= (1u << 3);
				if (Fn.bIsDeprecated) FuncFlags |= (1u << 4);
				if (!Fn.bIsDllExported && !Fn.bIsInline) FuncFlags |= (1u << 5);
				const FString RetSizeExpr = (Fn.ReturnAsType == TEXT("void"))
					? TEXT("0u")
					: FString::Printf(TEXT("static_cast<uint16_t>(sizeof(%s))"), *StripConstAndRef(Fn.ReturnCppType));
				const FString OwnerLit = Fn.OwnerClass.IsEmpty()
					? TEXT("nullptr")
					: FString::Printf(TEXT("\"%s\""), *Fn.OwnerClass);
				Cpp += FString::Printf(TEXT("\t\t{ %s, \"%s\", \"%s\", nullptr, &Thunk_%d, %du, %s, %uu },\n"),
					*OwnerLit, *Fn.Name, *EscapeCStringLiteral(AsSig), idx, Fn.Params.Num(), *RetSizeExpr, FuncFlags);
			}
			Cpp += TEXT("\t};\n\n");
		}

		const FString StructsRef = ValueStructs.IsEmpty() ? TEXT("nullptr") : TEXT("GStructs");
		const FString FuncsRef = BindableFuncs.IsEmpty() ? TEXT("nullptr") : TEXT("GFuncs");
		Cpp += TEXT("\tstatic const FModuleTable GModuleTable =\n\t{\n");
		Cpp += TEXT("\t\t0x41534E42u,\n");
		Cpp += TEXT("\t\t1u,\n");
		Cpp += TEXT("\t\tstatic_cast<uint32_t>(sizeof(FModuleTable)),\n");
		Cpp += TEXT("\t\t1u,\n");
		Cpp += FString::Printf(TEXT("\t\t\"%s\",\n"), *IR.ModuleName);
		Cpp += FString::Printf(TEXT("\t\t%du,\n"), ValueStructs.Num());
		Cpp += FString::Printf(TEXT("\t\t%du,\n"), BindableFuncs.Num());
		Cpp += FString::Printf(TEXT("\t\t%s,\n"), *StructsRef);
		Cpp += FString::Printf(TEXT("\t\t%s\n"), *FuncsRef);
		Cpp += TEXT("\t};\n");
		Cpp += TEXT("}\n\n");
		Cpp += TEXT("#if defined(_MSC_VER)\n");
		Cpp += FString::Printf(TEXT("extern \"C\" __declspec(dllexport) const void* Angelscript_GetNativeBindingTable_%s()\n"), *IR.ModuleName);
		Cpp += TEXT("#else\n");
		Cpp += FString::Printf(TEXT("extern \"C\" __attribute__((visibility(\"default\"))) const void* Angelscript_GetNativeBindingTable_%s()\n"), *IR.ModuleName);
		Cpp += TEXT("#endif\n");
		Cpp += FString::Printf(TEXT("{\n\treturn &%s::GModuleTable;\n}\n"), *NsName);
		Cpp += TEXT("#endif // !UE_BUILD_SHIPPING\n");

		const FString OutFile = OutDir / FString::Printf(TEXT("AS_NativeBinding_%s.gen.cpp"), *IR.ModuleName);
		return FFileHelper::SaveStringToFile(Cpp, *OutFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	static bool WriteShardedBindings(const FNativeBindIR& IR, const FString& OutDir, const FString& IncludePrefix)
	{
		IFileManager::Get().MakeDirectory(*OutDir, true);

		// Collect bindable value structs and bindable functions
		TArray<const FNativeBindStruct*> ValueStructs;
		for (const FNativeBindStruct& S : IR.Structs)
		{
			if (!S.bIsUObject)
			{
				ValueStructs.Add(&S);
			}
		}

		TArray<const FNativeBindFunction*> BindableFuncs;
		for (const FNativeBindFunction& Fn : IR.Functions)
		{
			if (Fn.bBindable)
			{
				BindableFuncs.Add(&Fn);
			}
		}

		// Clean up stale shards for this module/mode
		const FString FilePrefix = FString::Printf(TEXT("AS_ClangBind_%s_%s_"), *IR.ModuleName, *IR.TargetMode);
		TArray<FString> ExistingFiles;
		IFileManager::Get().FindFiles(ExistingFiles, *(OutDir / (FilePrefix + TEXT("*.cpp"))), true, false);
		TSet<FString> WrittenFiles;

		constexpr int32 EntriesPerShard = 256;
		const int32 TotalShards = FMath::Max(1, (BindableFuncs.Num() + EntriesPerShard - 1) / EntriesPerShard);

		for (int32 Shard = 0; Shard < TotalShards; ++Shard)
		{
			const int32 Begin = Shard * EntriesPerShard;
			const int32 End = FMath::Min(BindableFuncs.Num(), Begin + EntriesPerShard);

			TSet<FString> UniqueIncludes;
			for (const FString& H : IR.SourceHeaders)
			{
				if (!IncludePrefix.IsEmpty())
				{
					UniqueIncludes.Add(IncludePrefix + FPaths::GetCleanFilename(H));
				}
				else
				{
					UniqueIncludes.Add(FPaths::GetCleanFilename(H));
				}
			}

			FString Cpp;
			Cpp += TEXT("// @generated by AngelscriptClangBindTool (Clang LibTooling / clangAST)\n");
			Cpp += TEXT("#if !UE_BUILD_SHIPPING\n");
			Cpp += FString::Printf(TEXT("// Module: %s | Mode: %s | Shard: %03d | ValueStructs: %d | Functions: %d\n\n"),
				*IR.ModuleName, *IR.TargetMode, Shard, Shard == 0 ? ValueStructs.Num() : 0, End - Begin);

			Cpp += TEXT("#include \"CoreMinimal.h\"\n");
			Cpp += TEXT("#include \"Core/AngelscriptBinds.h\"\n");
			for (const FString& Inc : UniqueIncludes)
			{
				Cpp += FString::Printf(TEXT("#include \"%s\"\n"), *Inc);
			}
			Cpp += TEXT("\n");

			const FString NsName = FString::Printf(TEXT("AngelscriptClangBind_%s_%s_%03d"), *IR.ModuleName, *IR.TargetMode, Shard);
			Cpp += FString::Printf(TEXT("namespace %s\n{\n"), *NsName);

			// Emit construct/copy/destruct helpers for pure C++ value structs on Shard 0
			if (Shard == 0 && !ValueStructs.IsEmpty())
			{
				for (const FNativeBindStruct* S : ValueStructs)
				{
					Cpp += FString::Printf(TEXT("\tstatic void Construct_%s(%s* Address) { new (Address) %s(); }\n"), *S->Name, *S->Name, *S->Name);
					Cpp += FString::Printf(TEXT("\tstatic void CopyConstruct_%s(%s* Address, const %s& Other) { new (Address) %s(Other); }\n"), *S->Name, *S->Name, *S->Name, *S->Name);
					if (!S->bTriviallyCopyable)
					{
						Cpp += FString::Printf(TEXT("\tstatic void Destruct_%s(%s* Address) { Address->~%s(); }\n"), *S->Name, *S->Name, *S->Name);
					}
					Cpp += FString::Printf(TEXT("\tstatic %s& Assign_%s(%s* Self, const %s& Other) { *Self = Other; return *Self; }\n"), *S->Name, *S->Name, *S->Name, *S->Name);
				}
				Cpp += TEXT("\n");

				Cpp += FString::Printf(TEXT("\tAS_FORCE_LINK const FAngelscriptBind GClangBindTypes_%s(\n"), *IR.ModuleName);
				Cpp += FString::Printf(TEXT("\t\tTEXT(\"ClangBind.%s.Types\"),\n"), *IR.ModuleName);
				Cpp += TEXT("\t\tEAngelscriptBindPhase::TypeDeclarations,\n");
				Cpp += TEXT("\t\t[](FAngelscriptBinds& Binds)\n\t\t{\n");
				for (const FNativeBindStruct* S : ValueStructs)
				{
					Cpp += TEXT("\t\t\t{\n\t\t\t\tFBindFlags Flags;\n");
					Cpp += FString::Printf(TEXT("\t\t\t\tFlags.bPOD = %s;\n"), S->bTriviallyCopyable ? TEXT("true") : TEXT("false"));
					Cpp += FString::Printf(TEXT("\t\t\t\tBinds.ValueClassForTarget<%s>(\"%s\", Flags);\n\t\t\t}\n"), *S->Name, *S->Name);
				}
				Cpp += TEXT("\t\t});\n\n");
			}

			// Emit member & free function bindings
			Cpp += FString::Printf(TEXT("\tAS_FORCE_LINK const FAngelscriptBind GClangBindFuncs_%s_%03d(\n"), *IR.ModuleName, Shard);
			Cpp += FString::Printf(TEXT("\t\tTEXT(\"ClangBind.%s.Shard%03d\"),\n"), *IR.ModuleName, Shard);
			Cpp += TEXT("\t\tEAngelscriptBindPhase::ExplicitBindings,\n");
			Cpp += TEXT("\t\t[](FAngelscriptBinds& Binds)\n\t\t{\n");

			if (Shard == 0)
			{
				for (const FNativeBindStruct* S : ValueStructs)
				{
					Cpp += FString::Printf(TEXT("\t\t\t{\n\t\t\t\tauto Type = Binds.ExistingClassForTarget(\"%s\");\n"), *S->Name);
					Cpp += FString::Printf(TEXT("\t\t\t\tType.Constructor(\"void f()\", &Construct_%s);\n"), *S->Name);
					Cpp += FString::Printf(TEXT("\t\t\t\tType.Constructor(\"void f(const %s&in Other)\", &CopyConstruct_%s);\n"), *S->Name, *S->Name);
					if (!S->bTriviallyCopyable)
					{
						Cpp += FString::Printf(TEXT("\t\t\t\tType.Destructor(\"void f()\", &Destruct_%s);\n"), *S->Name);
					}
					Cpp += FString::Printf(TEXT("\t\t\t\tType.Method(\"%s& opAssign(const %s&in Other)\", &Assign_%s);\n"), *S->Name, *S->Name, *S->Name);
					for (const FNativeBindField& F : S->Fields)
					{
						if (F.bBindable)
						{
							Cpp += FString::Printf(TEXT("\t\t\t\tType.Property(\"%s %s\", &%s::%s);\n"), *F.AsType, *F.Name, *S->Name, *F.Name);
						}
					}
					Cpp += TEXT("\t\t\t}\n");
				}
			}

			for (int32 i = Begin; i < End; ++i)
			{
				const FNativeBindFunction& Fn = *BindableFuncs[i];
				const FString AsSig = BuildAsSignature(Fn);
				if (Fn.OwnerClass.IsEmpty())
				{
					Cpp += FString::Printf(TEXT("\t\t\t{\n\t\t\t\tFAngelscriptBinds::FNamespace Ns(Binds, \"%s\");\n"), *IR.ModuleName);
					Cpp += FString::Printf(TEXT("\t\t\t\tBinds.BindGlobalFunctionForTarget(\"%s\", &%s);\n\t\t\t}\n"), *AsSig, *Fn.Name);
				}
				else if (Fn.bIsStatic)
				{
					Cpp += FString::Printf(TEXT("\t\t\t{\n\t\t\t\tFAngelscriptBinds::FNamespace Ns(Binds, \"%s\");\n"), *Fn.OwnerClass);
					Cpp += FString::Printf(TEXT("\t\t\t\tBinds.BindGlobalFunctionForTarget(\"%s\", &%s::%s);\n\t\t\t}\n"), *AsSig, *Fn.OwnerClass, *Fn.Name);
				}
				else
				{
					// Build explicit member function pointer cast for overload safety
					FString CppParamList;
					for (int32 p = 0; p < Fn.Params.Num(); ++p)
					{
						if (p > 0) CppParamList += TEXT(", ");
						CppParamList += Fn.Params[p].CppType;
					}
					const TCHAR* ConstQual = Fn.bIsConst ? TEXT(" const") : TEXT("");
					Cpp += FString::Printf(TEXT("\t\t\t{\n\t\t\t\tauto Type = Binds.ExistingClassForTarget(\"%s\");\n"), *Fn.OwnerClass);
					Cpp += FString::Printf(TEXT("\t\t\t\tType.Method(\"%s\", static_cast<%s (%s::*)(%s)%s>(&%s::%s));\n\t\t\t}\n"),
						*AsSig, *Fn.ReturnCppType, *Fn.OwnerClass, *CppParamList, ConstQual, *Fn.OwnerClass, *Fn.Name);
				}
			}

			Cpp += TEXT("\t\t});\n");
			Cpp += TEXT("}\n");
			Cpp += TEXT("#endif // !UE_BUILD_SHIPPING\n");
			Cpp += FString::Printf(TEXT("namespace UE::Angelscript::Private { int32 LinkClangBind_%s_Shard%03d() { return 1; } }\n"), *IR.ModuleName, Shard);

			const FString ShardFilename = FString::Printf(TEXT("%s%03d.cpp"), *FilePrefix, Shard);
			const FString ShardPath = OutDir / ShardFilename;
			WrittenFiles.Add(ShardFilename);
			if (!FFileHelper::SaveStringToFile(Cpp, *ShardPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
			{
				return false;
			}
		}

		// Delete stale shards
		for (const FString& Existing : ExistingFiles)
		{
			if (!WrittenFiles.Contains(Existing))
			{
				IFileManager::Get().Delete(*(OutDir / Existing));
			}
		}

		return true;
	}
	static int32 RunClangBindToolMain(int32 ArgC, TCHAR* ArgV[])
	{
		FNativeBindIR IR;
	IR.ModuleName = TEXT("PilotModule");

	TArray<FString> Headers;
	TArray<FString> IncludeDirs;
	TArray<FString> Defines;
	TArray<FString> ExplicitIncludes;
	TSet<FString> OnlyClasses;
	TSet<FString> OnlyFuncs;
	FString CompileCommandsDir;
	FString SourceFile;
	FString HeaderFilter;
	FString IncludePrefix;
	FString OutIRPath;
	FString OutShardsDir;
	FString CacheFilePath;

	for (int32 i = 1; i < ArgC; ++i)
	{
		const FString Arg = ArgV[i];
		if (Arg == TEXT("--header") && i + 1 < ArgC) Headers.Add(ArgV[++i]);
		else if (Arg == TEXT("--compile-commands") && i + 1 < ArgC) CompileCommandsDir = ArgV[++i];
		else if (Arg == TEXT("--source") && i + 1 < ArgC) SourceFile = ArgV[++i];
		else if (Arg == TEXT("--filter-header") && i + 1 < ArgC) HeaderFilter = ArgV[++i];
		else if (Arg == TEXT("--include-prefix") && i + 1 < ArgC) IncludePrefix = ArgV[++i];
		else if (Arg == TEXT("--include") && i + 1 < ArgC) ExplicitIncludes.Add(ArgV[++i]);
		else if (Arg == TEXT("--only-class") && i + 1 < ArgC) OnlyClasses.Add(ArgV[++i]);
		else if (Arg == TEXT("--only-func") && i + 1 < ArgC) OnlyFuncs.Add(ArgV[++i]);
		else if (Arg == TEXT("--module") && i + 1 < ArgC) IR.ModuleName = ArgV[++i];
		else if (Arg == TEXT("--target-mode") && i + 1 < ArgC) IR.TargetMode = ArgV[++i];
		else if (Arg == TEXT("--out-ir") && i + 1 < ArgC) OutIRPath = ArgV[++i];
		else if (Arg == TEXT("--out-shards") && i + 1 < ArgC) OutShardsDir = ArgV[++i];
		else if (Arg == TEXT("--cache-file") && i + 1 < ArgC) CacheFilePath = ArgV[++i];
		else if (Arg == TEXT("-I") && i + 1 < ArgC) IncludeDirs.Add(ArgV[++i]);
		else if (Arg.StartsWith(TEXT("-I"))) IncludeDirs.Add(Arg.Mid(2));
		else if (Arg == TEXT("-D") && i + 1 < ArgC) Defines.Add(ArgV[++i]);
		else if (Arg.StartsWith(TEXT("-D"))) Defines.Add(Arg.Mid(2));
	}

	if (Headers.IsEmpty() && CompileCommandsDir.IsEmpty())
	{
		fprintf(stderr, "Usage: AngelscriptClangBindTool --header <path> [--module <name>] [--target-mode InModuleShard|ExternalPluginShard] [--out-ir <ir.json>] [--out-shards <dir>] [--compile-commands <dir> --source <file>]\n");
		return 2;
	}

	IR.SourceHeaders = Headers;
	TArray<FString> FingerprintArgs = IncludeDirs;
	FingerprintArgs.Append(Defines);
	IR.InputFingerprint = ComputeInputFingerprint(Headers, FingerprintArgs, IR.TargetMode);

	// Incremental fingerprint cache check
	if (!CacheFilePath.IsEmpty() && FPaths::FileExists(CacheFilePath))
	{
		FString CachedFp;
		if (FFileHelper::LoadFileToString(CachedFp, *CacheFilePath) && CachedFp.TrimStartAndEnd() == IR.InputFingerprint)
		{
			fprintf(stdout, "[AngelscriptClangBindTool] Cache hit (fingerprint=%s); skipping regeneration.\n", TCHAR_TO_UTF8(*IR.InputFingerprint));
			return 0;
		}
	}

#if WITH_ANGELSCRIPT_CLANG_LIBTOOLING
	TSet<FString> KnownValueStructs;

	if (!CompileCommandsDir.IsEmpty() && !SourceFile.IsEmpty())
	{
		std::string ErrMsg;
		std::unique_ptr<clang::tooling::CompilationDatabase> CompDb =
			clang::tooling::CompilationDatabase::loadFromDirectory(TCHAR_TO_UTF8(*CompileCommandsDir), ErrMsg);
		if (!CompDb)
		{
			fprintf(stderr, "Failed to load compile_commands.json from '%s': %s\n", TCHAR_TO_UTF8(*CompileCommandsDir), ErrMsg.c_str());
			return 1;
		}
		std::vector<std::string> Sources = { std::string(TCHAR_TO_UTF8(*SourceFile)) };
		clang::tooling::ClangTool Tool(*CompDb, Sources);

		class FActionFactory : public clang::tooling::FrontendActionFactory
		{
		public:
			FActionFactory(FNativeBindIR& InIR, const FString& InFilter, TSet<FString>& InStructs)
				: IR(InIR), Filter(InFilter), Structs(InStructs) {}
			virtual std::unique_ptr<clang::FrontendAction> create() override
			{
				return std::make_unique<FClangBindFrontendAction>(IR, Filter, Structs);
			}
			FNativeBindIR& IR;
			FString Filter;
			TSet<FString>& Structs;
		};

		FActionFactory Factory(IR, HeaderFilter, KnownValueStructs);
		Tool.run(&Factory);
	}
	else
	{
		std::vector<std::string> ClangArgs = {
			"-x", "c++",
			"-std=c++20",
			"-fms-extensions",
			"-fms-compatibility",
			"-Wno-everything",
			"-D__ANGELSCRIPT_CLANG_BIND_TOOL__=1",
		};
		for (const FString& Inc : IncludeDirs)
		{
			ClangArgs.push_back(std::string("-I") + TCHAR_TO_UTF8(*Inc));
		}
		for (const FString& Def : Defines)
		{
			ClangArgs.push_back(std::string("-D") + TCHAR_TO_UTF8(*Def));
		}

		for (const FString& Header : Headers)
		{
			FString Code;
			if (!FFileHelper::LoadFileToString(Code, *Header))
			{
				fprintf(stderr, "Failed to read header: %s\n", TCHAR_TO_UTF8(*Header));
				return 1;
			}
			const FString EffectiveFilter = HeaderFilter.IsEmpty() ? Header : HeaderFilter;
			auto Action = std::make_unique<FClangBindFrontendAction>(IR, EffectiveFilter, KnownValueStructs);
			const FTCHARToUTF8 CodeUtf8(*Code);
			const FTCHARToUTF8 FileUtf8(*Header);
			clang::tooling::runToolOnCodeWithArgs(
				std::move(Action),
				llvm::StringRef(CodeUtf8.Get(), CodeUtf8.Length()),
				ClangArgs,
				llvm::StringRef(FileUtf8.Get(), FileUtf8.Length()));
		}
	}

	FinalizeBindability(IR, KnownValueStructs);
	if (!OnlyClasses.IsEmpty())
	{
		IR.Structs.RemoveAll([&OnlyClasses](const FNativeBindStruct& S) { return !OnlyClasses.Contains(S.Name); });
		IR.Functions.RemoveAll([&OnlyClasses](const FNativeBindFunction& F) { return !OnlyClasses.Contains(F.OwnerClass); });
	}
	if (!OnlyFuncs.IsEmpty())
	{
		IR.Functions.RemoveAll([&OnlyFuncs](const FNativeBindFunction& F) { return !OnlyFuncs.Contains(F.Name); });
	}
#else
	fprintf(stderr, "AngelscriptClangBindTool built without WITH_ANGELSCRIPT_CLANG_LIBTOOLING.\n");
	return 1;
#endif

	if (!OutIRPath.IsEmpty() && !WriteIRJson(IR, OutIRPath))
	{
		fprintf(stderr, "Failed to write IR JSON: %s\n", TCHAR_TO_UTF8(*OutIRPath));
		return 1;
	}
	if (!OutShardsDir.IsEmpty())
	{
		const bool bEmitOk = IR.TargetMode.Equals(TEXT("InModuleTable"), ESearchCase::IgnoreCase)
			? WriteInModuleTableCpp(IR, OutShardsDir, IncludePrefix, ExplicitIncludes)
			: WriteShardedBindings(IR, OutShardsDir, IncludePrefix);
		if (!bEmitOk)
		{
			fprintf(stderr, "Failed to write binding output to: %s\n", TCHAR_TO_UTF8(*OutShardsDir));
			return 1;
		}
	}
	if (!CacheFilePath.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(CacheFilePath), true);
		FFileHelper::SaveStringToFile(IR.InputFingerprint, *CacheFilePath);
	}

	int32 BindableCount = 0;
	for (const FNativeBindFunction& Fn : IR.Functions)
	{
		if (Fn.bBindable) ++BindableCount;
	}
	fprintf(stdout, "[AngelscriptClangBindTool] Module=%s Mode=%s Structs=%d Functions=%d Bindable=%d\n",
		TCHAR_TO_UTF8(*IR.ModuleName), TCHAR_TO_UTF8(*IR.TargetMode), IR.Structs.Num(), IR.Functions.Num(), BindableCount);
	fflush(stdout);
	return 0;
	}
}

INT32_MAIN_INT32_ARGC_TCHAR_ARGV()
{
	GEngineLoop.PreInit(TEXT(""));
	const int32 ExitCode = AngelscriptClangBindTool_Private::RunClangBindToolMain(ArgC, ArgV);
	fflush(stdout);
	fflush(stderr);
	FEngineLoop::AppExit();
	return ExitCode;
}
