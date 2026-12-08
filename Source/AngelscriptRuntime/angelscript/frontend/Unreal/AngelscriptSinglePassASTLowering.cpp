#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"

#include "Async/ParallelFor.h"
#include "frontend/Unreal/Helper_CommentFormat.h"

#include "AngelscriptSettings.h"
#include "AngelscriptSourceProvider.h"
#include "AngelscriptType.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "GameFramework/Actor.h"
#include "Misc/Paths.h"
#include "Subsystems/EngineSubsystem.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "Subsystems/Subsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#if WITH_EDITOR
#include "EditorSubsystem.h"
#endif

#define XXH_PRIVATE_API
#include "Hash/xxhash.h"

#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_attr.h"
#include "frontend/AST/as_decl.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/Lexer/as_directive_tree.h"
#include "EndAngelscriptHeaders.h"

namespace AngelscriptSinglePassASTLowering_Private
{
	struct FActiveConditionalSpan
	{
		asCSourceFileID FileID;
		asUINT StartByte = 0;
		asUINT EndByte = 0;
		bool bIsEditorOnly = false;
		bool bIsDeclaredEnabledFlag = false;
	};

	struct FDetectedRecord
	{
		int32 UnitIndex = INDEX_NONE;
		asCRecordDecl* Record = nullptr;
		const asCAnnotationAttr* ClassAttr = nullptr;
		TSharedPtr<FAngelscriptClassDesc> ClassDesc;
	};

	struct FGlobalFunctionEntry
	{
		int32 UnitIndex = INDEX_NONE;
		asCFunctionDecl* Function = nullptr;
		const asCAnnotationAttr* FunctionAttr = nullptr;
	};

	struct FUnitState
	{
		FAngelscriptSinglePassModuleUnit* Unit = nullptr;
		asCCompilationSession* Session = nullptr;
		const asCSourceManager* SourceManager = nullptr;
		TArray<FActiveConditionalSpan> ActiveConditionalSpans;
		TSharedPtr<FAngelscriptClassDesc> StaticsClass;
		FString SyntheticCompanionCode;
		bool bHasError = false;
	};

	struct FBatchState
	{
		const FAngelscriptPreprocessorContext& Context;
		FAngelscriptEngine* Engine = nullptr;
		TArray<FUnitState> Units;
		TSet<FString> BatchModuleNames;
		TMap<FString, FDetectedRecord> BatchClasses;
		TArray<FDetectedRecord> OrderedRecords;
		TArray<FGlobalFunctionEntry> GlobalFunctions;
		TSet<FString> BatchEnums;
		TSet<const FAngelscriptClassDesc*> ResolvingClasses;
		bool bHasError = false;
		FString FirstError;
		FString FirstErrorFilename;

		FBatchState(const FAngelscriptPreprocessorContext& InContext, FAngelscriptEngine* InEngine)
			: Context(InContext)
			, Engine(InEngine)
		{
		}

		void EmitDiagnostic(
			int32 UnitIndex,
			const asCSourceLocation& Location,
			const FString& Message,
			bool bIsError = true)
		{
			FUnitState& UnitState = Units[UnitIndex];
			const FString& Filename = !UnitState.Unit->AbsoluteFilename.IsEmpty()
				? UnitState.Unit->AbsoluteFilename
				: UnitState.Unit->RelativeFilename;

			int32 Line = 1;
			int32 Column = 1;
			if (UnitState.SourceManager != nullptr && Location.IsValid())
			{
				asSSourceLineColumn LineCol;
				if (UnitState.SourceManager->TryGetLineColumn(Location, LineCol))
				{
					Line = static_cast<int32>(LineCol.Line);
					Column = static_cast<int32>(LineCol.Column);
				}
			}

			FAngelscriptEngine::FDiagnostic Diag;
			Diag.Message = Message;
			Diag.Row = Line;
			Diag.Column = Column;
			Diag.bIsError = bIsError;
			Diag.bIsInfo = false;

			if (Context.DiagnosticSink)
			{
				Context.DiagnosticSink(Filename, Diag);
			}
			else if (Engine != nullptr)
			{
				Engine->ScriptCompileError(Filename, Diag);
			}
			else if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
			{
				CurrentEngine->ScriptCompileError(Filename, Diag);
			}

			if (bIsError)
			{
				UnitState.bHasError = true;
				bHasError = true;
				if (FirstError.IsEmpty())
				{
					FirstError = Message;
					FirstErrorFilename = Filename;
				}
			}
		}

		TSharedPtr<FAngelscriptType> LookupAngelscriptType(const FString& TypeName) const
		{
			if (Context.TypeDatabase != nullptr)
			{
				if (const TSharedRef<FAngelscriptType>* Found = Context.TypeDatabase->TypesByAngelscriptName.Find(TypeName))
				{
					return *Found;
				}
				return nullptr;
			}
			if (Engine != nullptr)
			{
				if (const FAngelscriptTypeDatabase* DB = Engine->GetTypeDatabase())
				{
					if (const TSharedRef<FAngelscriptType>* Found = DB->TypesByAngelscriptName.Find(TypeName))
					{
						return *Found;
					}
				}
				return nullptr;
			}
			if (FAngelscriptEngine::TryGetCurrentEngine() != nullptr)
			{
				return FAngelscriptType::GetByAngelscriptTypeName(TypeName);
			}
			return nullptr;
		}

		TSharedPtr<FAngelscriptClassDesc> LookupExistingClass(
			const FString& ClassName,
			TSharedPtr<FAngelscriptModuleDesc>* OutModule = nullptr) const
		{
			if (Context.ClassLookup)
			{
				return Context.ClassLookup(ClassName, OutModule);
			}
			if (Engine != nullptr)
			{
				return Engine->GetClass(ClassName, OutModule);
			}
			if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
			{
				return CurrentEngine->GetClass(ClassName, OutModule);
			}
			return nullptr;
		}

		int32 InternStaticName(const FName& Name) const
		{
			if (Context.StaticNameInterner)
			{
				return Context.StaticNameInterner(Name);
			}
			return FAngelscriptEngine::GetOrAddStaticName(Name);
		}
	};

	FString Utf8BytesToFString(TConstArrayView<uint8> Bytes)
	{
		if (Bytes.IsEmpty())
		{
			return FString();
		}
		FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString::ConstructFromPtrSize(Conv.Get(), Conv.Length());
	}

	FString ExtractUtf8Slice(const asCSourceManager& SourceManager, const asCSourceRange& Range)
	{
		TConstArrayView<uint8> Bytes;
		if (!Range.IsOrdered() || !SourceManager.TryGetBytes(Range, Bytes) || Bytes.IsEmpty())
		{
			return FString();
		}
		return Utf8BytesToFString(Bytes);
	}

	int32 GetLineNumber(const asCSourceManager& SourceManager, const asCSourceLocation& Location)
	{
		if (!Location.IsValid())
		{
			return 1;
		}
		asSSourceLineColumn LineCol;
		if (SourceManager.TryGetLineColumn(Location, LineCol))
		{
			return static_cast<int32>(LineCol.Line);
		}
		return 1;
	}

	bool IsEditorOnlyConditionText(const FString& ConditionText)
	{
		const FString Trimmed = ConditionText.TrimStartAndEnd();
		return Trimmed.Equals(TEXT("EDITOR"), ESearchCase::CaseSensitive)
			|| Trimmed.Equals(TEXT("EDITORONLY_DATA"), ESearchCase::CaseSensitive);
	}

	void EvaluateMacroConditionals(
		TConstArrayView<FActiveConditionalSpan> Spans,
		asCSourceFileID FileID,
		asUINT MacroByteOffset,
		asUINT ClassStartByteOffset,
		bool& bOutIsEditorOnly,
		bool& bOutHasDisallowedCondition)
	{
		bOutIsEditorOnly = false;
		bOutHasDisallowedCondition = false;
		for (const FActiveConditionalSpan& Span : Spans)
		{
			if (Span.FileID != FileID)
			{
				continue;
			}
			if (MacroByteOffset >= Span.StartByte && MacroByteOffset < Span.EndByte)
			{
				if (Span.bIsEditorOnly)
				{
					bOutIsEditorOnly = true;
				}
				if (Span.StartByte >= ClassStartByteOffset && !Span.bIsEditorOnly && !Span.bIsDeclaredEnabledFlag)
				{
					bOutHasDisallowedCondition = true;
				}
			}
		}
	}

	FString ExtractPrecedingDocComment(const asCSourceManager& SourceManager, const asCSourceLocation& BeforeLoc)
	{
		if (!BeforeLoc.IsValid() || BeforeLoc.ByteOffset == 0)
		{
			return FString();
		}

		TConstArrayView<uint8> Bytes;
		if (!SourceManager.TryGetBytes(BeforeLoc.FileID, Bytes) || Bytes.IsEmpty())
		{
			return FString();
		}

		int32 End = FMath::Clamp(static_cast<int32>(BeforeLoc.ByteOffset), 0, Bytes.Num());

		// Skip trailing whitespace directly before the target location
		while (End > 0)
		{
			const uint8 Ch = Bytes[End - 1];
			if (Ch == ' ' || Ch == '\t' || Ch == '\r' || Ch == '\n')
			{
				--End;
			}
			else
			{
				break;
			}
		}

		if (End <= 0)
		{
			return FString();
		}

		// Case 1: Block comment ending with */
		if (End >= 2 && Bytes[End - 2] == '*' && Bytes[End - 1] == '/')
		{
			int32 Pos = End - 2;
			while (Pos >= 2)
			{
				if (Bytes[Pos - 2] == '/' && Bytes[Pos - 1] == '*')
				{
					const int32 Start = Pos - 2;
					return Utf8BytesToFString(Bytes.Slice(Start, End - Start));
				}
				--Pos;
			}
			return FString();
		}

		// Case 2: One or more contiguous // line comments
		TArray<FString> CommentLines;
		int32 LineEnd = End;
		while (LineEnd > 0)
		{
			int32 LineStart = LineEnd;
			while (LineStart > 0 && Bytes[LineStart - 1] != '\n')
			{
				--LineStart;
			}

			int32 FirstNonWs = LineStart;
			while (FirstNonWs < LineEnd && (Bytes[FirstNonWs] == ' ' || Bytes[FirstNonWs] == '\t' || Bytes[FirstNonWs] == '\r'))
			{
				++FirstNonWs;
			}

			if (FirstNonWs + 1 < LineEnd && Bytes[FirstNonWs] == '/' && Bytes[FirstNonWs + 1] == '/')
			{
				int32 TrimmedEnd = LineEnd;
				while (TrimmedEnd > FirstNonWs && Bytes[TrimmedEnd - 1] == '\r')
				{
					--TrimmedEnd;
				}
				CommentLines.Add(Utf8BytesToFString(Bytes.Slice(FirstNonWs, TrimmedEnd - FirstNonWs)));

				if (LineStart == 0)
				{
					break;
				}
				LineEnd = LineStart - 1;
				if (LineEnd > 0 && Bytes[LineEnd - 1] == '\r')
				{
					--LineEnd;
				}
			}
			else
			{
				break;
			}
		}

		if (CommentLines.IsEmpty())
		{
			return FString();
		}

		Algo::Reverse(CommentLines);
		return FString::Join(CommentLines, TEXT("\n"));
	}

	FString ExtractDeclDocComment(
		const asCSourceManager& SourceManager,
		const asCDecl& Decl,
		const asCAnnotationAttr* PrimaryAttr)
	{
		if (PrimaryAttr != nullptr && PrimaryAttr->GetSourceRange().Begin.IsValid())
		{
			FString Comment = ExtractPrecedingDocComment(SourceManager, PrimaryAttr->GetSourceRange().Begin);
			if (!Comment.IsEmpty())
			{
				return Comment;
			}
		}
		return ExtractPrecedingDocComment(SourceManager, Decl.GetSourceRange().Begin);
	}

	const asCAnnotationAttr* FindAnnotation(const asCDecl& Decl, asEAnnotationKind Kind)
	{
		for (const asCAttr* Attr : Decl.GetAttrs())
		{
			if (const asCAnnotationAttr* Annotation = dyn_cast<asCAnnotationAttr>(Attr))
			{
				if (Annotation->GetAnnotationKind() == Kind)
				{
					return Annotation;
				}
			}
		}
		return nullptr;
	}

	FName FindRemovedAccessorRequest(TConstArrayView<asSAnnotationArgument> Arguments)
	{
		static const FName Getter(TEXT("BlueprintGetter"));
		static const FName Setter(TEXT("BlueprintSetter"));
		for (const asSAnnotationArgument& Arg : Arguments)
		{
			const FName ArgName(*Arg.Name);
			if (ArgName == Getter || ArgName == Setter)
			{
				return ArgName;
			}
			if (Arg.Kind == asEAnnotationValueKind::Group)
			{
				const FName Nested = FindRemovedAccessorRequest(Arg.Arguments);
				if (!Nested.IsNone())
				{
					return Nested;
				}
			}
		}
		return NAME_None;
	}

	FString MakeIdentifier(const FString& Str)
	{
		FString Result;
		Result.Reserve(Str.Len());
		for (TCHAR Char : Str)
		{
			if (FAngelscriptEngine::IsValidIdentifierCharacter(static_cast<int16>(Char)))
			{
				Result += Char;
			}
			else
			{
				Result += TEXT('_');
			}
		}
		return Result;
	}

	FString UnqualifiedName(const FString& Qualified)
	{
		int32 LastColon = INDEX_NONE;
		if (Qualified.FindLastChar(TEXT(':'), LastColon))
		{
			return Qualified.Mid(LastColon + 1).TrimStartAndEnd();
		}
		return Qualified.TrimStartAndEnd();
	}

	FString GetReturnInit(const FString& ReturnType, bool bScriptFloatIsFloat64)
	{
		static const TMap<FString, FString> InitMap = {
			{ TEXT("bool"), TEXT(" = false") },
			{ TEXT("int"), TEXT(" = 0") },
			{ TEXT("int16"), TEXT(" = 0") },
			{ TEXT("int32"), TEXT(" = 0") },
			{ TEXT("int64"), TEXT(" = 0") },
			{ TEXT("int8"), TEXT(" = 0") },
			{ TEXT("uint"), TEXT(" = 0") },
			{ TEXT("uint16"), TEXT(" = 0") },
			{ TEXT("uint32"), TEXT(" = 0") },
			{ TEXT("uint64"), TEXT(" = 0") },
			{ TEXT("float32"), TEXT(" = 0.f") },
			{ TEXT("float64"), TEXT(" = 0.0") },
			{ TEXT("double"), TEXT(" = 0.0") },
		};

		if (ReturnType == TEXT("float"))
		{
			return bScriptFloatIsFloat64 ? TEXT(" = 0.0") : TEXT(" = 0.f");
		}

		if (const FString* ReturnInit = InitMap.Find(ReturnType))
		{
			return *ReturnInit;
		}
		return TEXT("");
	}

	void StripCommentsFromLine(FString& Line)
	{
		bool bInString = false;
		bool bInLineComment = false;
		bool bInBlockComment = false;
		const int32 Count = Line.Len();
		for (int32 i = 0; i < Count; ++i)
		{
			const TCHAR Char = Line[i];
			if (bInString && Char == TEXT('\\') && i + 1 < Count)
			{
				++i;
				continue;
			}
			if (Char == TEXT('"') && !bInLineComment && !bInBlockComment)
			{
				bInString = !bInString;
			}
			if (Char == TEXT('/') && (i < Count - 1) && !bInString && !bInLineComment && !bInBlockComment)
			{
				const TCHAR NextChar = Line[i + 1];
				if (NextChar == TEXT('/'))
				{
					bInLineComment = true;
				}
				else if (NextChar == TEXT('*'))
				{
					bInBlockComment = true;
				}
			}
			if (Char == TEXT('\n') && bInLineComment)
			{
				bInLineComment = false;
			}
			if (bInBlockComment || bInLineComment)
			{
				Line[i] = TEXT(' ');
			}
			if (Char == TEXT('*') && (i < Count - 1) && bInBlockComment && Line[i + 1] == TEXT('/'))
			{
				Line[i + 1] = TEXT(' ');
				bInBlockComment = false;
			}
		}
	}

	FString NormalizeTypeSpelling(const asCSourceManager& SourceManager, const asSTypeSyntax& Syntax, const FString& Fallback)
	{
		FString Slice = ExtractUtf8Slice(SourceManager, Syntax.Range);
		if (Slice.IsEmpty())
		{
			Slice = Fallback;
		}
		for (TCHAR& Ch : Slice)
		{
			if (Ch == TEXT('\n') || Ch == TEXT('\r'))
			{
				Ch = TEXT(' ');
			}
		}
		Slice.TrimStartAndEndInline();
		return Slice;
	}

	FString GenerateStaticNameExpr(const FBatchState& Batch, const FString& InName)
	{
		const FName Name(*InName);
		const int32 Index = Batch.InternStaticName(Name);
		const FString EscapedCanonicalName = Name.ToString().ReplaceCharWithEscapedChar();
		return FString::Printf(TEXT("__STATIC_NAME(%d, \"%s\")"), Index, *EscapedCanonicalName);
	}

	FString GenerateBlueprintEventWrapperCode(
		const FBatchState& Batch,
		const asCSourceManager& SourceManager,
		const asCFunctionDecl& Fn,
		const FAngelscriptFunctionDesc& FunctionDesc)
	{
		FString AccessPrefix;
		if (Fn.GetAccess() == asEAccessSpecifier::Private)
		{
			AccessPrefix = TEXT("private ");
		}
		else if (Fn.GetAccess() == asEAccessSpecifier::Protected)
		{
			AccessPrefix = TEXT("protected ");
		}

		const asSTypeSyntax& ReturnSyntax = Fn.GetReturnTypeSyntax();
		const FString FullReturnType = NormalizeTypeSpelling(SourceManager, ReturnSyntax, Fn.GetReturnTypeSpelling());
		FString UnqualifiedReturnType = FullReturnType;
		if (ReturnSyntax.bConst)
		{
			UnqualifiedReturnType.RemoveFromStart(TEXT("const "));
			UnqualifiedReturnType.TrimStartAndEndInline();
		}
		const bool bHaveReturn = (UnqualifiedReturnType != TEXT("void"));

		TArray<FString> ParamDeclParts;
		TArray<FString> ArgumentNames;
		TArray<FString> ArgumentTypes;
		const TConstArrayView<asCVarDecl*> Params = Fn.GetParameters();
		ParamDeclParts.Reserve(Params.Num());
		ArgumentNames.Reserve(Params.Num());
		ArgumentTypes.Reserve(Params.Num());

		for (int32 Index = 0; Index < Params.Num(); ++Index)
		{
			const asCVarDecl* Param = Params[Index];
			if (Param == nullptr)
			{
				continue;
			}

			const FString ParamType = NormalizeTypeSpelling(SourceManager, Param->GetTypeSyntax(), Param->GetTypeSpelling());
			FString ParamName = Param->GetName();
			if (ParamName.IsEmpty())
			{
				ParamName = FString::Printf(TEXT("__EventParam%d"), Index);
			}

			FString ParamDecl = FString::Printf(TEXT("%s %s"), *ParamType, *ParamName);
			if (Param->HasDeferredInitializer())
			{
				FString DefaultExpr = ExtractUtf8Slice(SourceManager, Param->GetDeferredInitializerRange());
				for (TCHAR& Ch : DefaultExpr)
				{
					if (Ch == TEXT('\n') || Ch == TEXT('\r'))
					{
						Ch = TEXT(' ');
					}
				}
				DefaultExpr.TrimStartAndEndInline();
				if (!DefaultExpr.IsEmpty())
				{
					ParamDecl += TEXT(" = ") + DefaultExpr;
				}
			}

			ParamDeclParts.Add(MoveTemp(ParamDecl));
			ArgumentNames.Add(MoveTemp(ParamName));
			ArgumentTypes.Add(ParamType);
		}

		const FString ArgumentsList = FString::Join(ParamDeclParts, TEXT(", "));
		FString Code = FString::Printf(
			TEXT("%s%s %s(%s) %sfinal {"),
			*AccessPrefix,
			*FullReturnType,
			*FunctionDesc.FunctionName,
			*ArgumentsList,
			Fn.IsConstMethod() ? TEXT("const ") : TEXT(""));

		if (bHaveReturn)
		{
			Code += FString::Printf(
				TEXT(" %s __ReturnValue%s;"),
				*UnqualifiedReturnType,
				*GetReturnInit(UnqualifiedReturnType, Batch.Context.bScriptFloatIsFloat64));
		}

		TArray<FString> CallArguments = ArgumentNames;
		for (int32 Index = 0; Index < ArgumentTypes.Num(); ++Index)
		{
			FString Type = ArgumentTypes[Index].TrimStartAndEnd();
			const bool bExplicitConst = Type.RemoveFromStart(TEXT("const "));
			int32 ReferencePos = INDEX_NONE;
			const bool bReference = Type.FindChar(TEXT('&'), ReferencePos);

			// Writable references retain their original writeback target; value and const-reference inputs get private storage
			if (bReference && !bExplicitConst)
			{
				continue;
			}
			if (bReference)
			{
				Type.LeftInline(ReferencePos);
			}
			Type.TrimStartAndEndInline();
			CallArguments[Index] = FString::Printf(TEXT("__EventArgument%d"), Index);
			Code += FString::Printf(TEXT(" %s %s = %s;"), *Type, *CallArguments[Index], *ArgumentNames[Index]);
		}

		Code += FString::Printf(
			TEXT(" __AS_InvokeBlueprintEvent%s(this, %s"),
			bHaveReturn ? TEXT("Return") : TEXT(""),
			*GenerateStaticNameExpr(Batch, FunctionDesc.FunctionName));
		for (const FString& Argument : CallArguments)
		{
			Code += TEXT(", ") + Argument;
		}
		if (bHaveReturn)
		{
			Code += TEXT(", __ReturnValue");
		}
		Code += TEXT(");");
		if (bHaveReturn)
		{
			Code += TEXT(" return __ReturnValue;");
		}
		Code += TEXT("}\n");
		return Code;
	}

	TSharedRef<FAngelscriptClassDesc> GetOrCreateStaticsClass(FBatchState& Batch, int32 UnitIndex)
	{
		FUnitState& UnitState = Batch.Units[UnitIndex];
		if (UnitState.StaticsClass.IsValid())
		{
			return UnitState.StaticsClass.ToSharedRef();
		}

		FString ClassName = TEXT("Module_");
		ClassName += MakeIdentifier(UnitState.Unit->Module->ModuleName);
		ClassName += TEXT("Statics");

		TSharedRef<FAngelscriptClassDesc> ClassDesc = MakeShared<FAngelscriptClassDesc>();
		ClassDesc->ClassName = ClassName;
		ClassDesc->SuperClass = TEXT("UObject");
		ClassDesc->bIsStaticsClass = true;
		ClassDesc->bSuperIsCodeClass = true;
		ClassDesc->CodeSuperClass = UObject::StaticClass();
		ClassDesc->Meta.Add(TEXT("DisplayName"), FPaths::GetBaseFilename(UnitState.Unit->RelativeFilename));

		UnitState.Unit->Module->Classes.Add(ClassDesc);
		UnitState.StaticsClass = ClassDesc;
		return ClassDesc;
	}

	// --- Pass 1: Directives (asCDirectiveTree) ---

	void ProcessDirectivesForUnit(FBatchState& Batch, int32 UnitIndex)
	{
		FUnitState& UnitState = Batch.Units[UnitIndex];
		const asCSourceManager& SourceManager = *UnitState.SourceManager;
		FAngelscriptModuleDesc& Module = *UnitState.Unit->Module;

		for (const asSDirectiveProcessResult& Prep : UnitState.Unit->Builder->GetPreprocessedSources())
		{
			const asCDirectiveTree& Tree = Prep.DirectiveTree;

#if WITH_EDITOR
			for (const asSRestrictionDirective& Restriction : Tree.GetRestrictions())
			{
				if (!Restriction.bActive)
				{
					continue;
				}
				FAngelscriptModuleDesc::FUsageRestriction OutR;
				OutR.bIsAllow = (Restriction.Policy == asERestrictionPolicy::Allow);
				OutR.Pattern = Restriction.Pattern;
				Module.UsageRestrictions.Add(MoveTemp(OutR));
			}
#endif

			for (const asSConditionalBranch& Branch : Tree.GetBranches())
			{
				const FString TrimmedCond = ExtractUtf8Slice(SourceManager, Branch.ConditionRange).TrimStartAndEnd();

				if ((Branch.IntroducerKind == asEDirectiveKind::If || Branch.IntroducerKind == asEDirectiveKind::Elif)
					&& Branch.Evaluation != asEConditionEvaluation::NotEvaluated
					&& (TrimmedCond.Contains(TEXT("&&")) || TrimmedCond.Contains(TEXT("||"))))
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						Branch.DirectiveRange.Begin,
						FString::Printf(TEXT("Invalid preprocessor condition: %s"), *TrimmedCond));
				}

				if (!Branch.bTaken)
				{
					continue;
				}

				if (!Branch.BodyRange.IsOrdered()
					|| Branch.BodyRange.Begin.ByteOffset >= Branch.BodyRange.End.ByteOffset)
				{
					continue;
				}

				const bool bIsPositiveDirective = (Branch.IntroducerKind == asEDirectiveKind::If
					|| Branch.IntroducerKind == asEDirectiveKind::Ifdef
					|| Branch.IntroducerKind == asEDirectiveKind::Elif);
				const bool bEditorOnly = bIsPositiveDirective && IsEditorOnlyConditionText(TrimmedCond);
				const bool bDeclaredEnabled = bIsPositiveDirective
					&& Batch.Context.PreprocessorFlags.Contains(TrimmedCond)
					&& Batch.Context.PreprocessorFlags[TrimmedCond];

				FActiveConditionalSpan& Span = UnitState.ActiveConditionalSpans.AddDefaulted_GetRef();
				Span.FileID = Branch.BodyRange.Begin.FileID;
				Span.StartByte = Branch.BodyRange.Begin.ByteOffset;
				Span.EndByte = Branch.BodyRange.End.ByteOffset;
				Span.bIsEditorOnly = bEditorOnly;
				Span.bIsDeclaredEnabledFlag = bDeclaredEnabled;

#if WITH_EDITOR
				if (bEditorOnly)
				{
					asSSourceLineColumn StartLC;
					asSSourceLineColumn EndLC;
					if (SourceManager.TryGetLineColumn(Branch.BodyRange.Begin, StartLC)
						&& SourceManager.TryGetLineColumn(Branch.BodyRange.End, EndLC))
					{
						Module.EditorOnlyBlockLines.Emplace(
							static_cast<int>(StartLC.Line),
							static_cast<int>(EndLC.Line));
					}
				}
#endif
			}
		}
	}

	// --- Pass 2: Detect Classes, Structs, Enums, and Global UFUNCTIONs ---

	void ProjectEnumDecl(
		FBatchState& Batch,
		int32 UnitIndex,
		asCRecordDecl& Record,
		const asCAnnotationAttr* EnumAttr,
		const TOptional<FString>& Namespace)
	{
		static const FName NAME_ToolTip(TEXT("ToolTip"));
		static const FName NAME_Category(TEXT("Category"));
		static const FName NAME_Keywords(TEXT("Keywords"));
		static const FName NAME_DisplayName(TEXT("DisplayName"));
		static const FName NAME_BlueprintType(TEXT("BlueprintType"));
		static const FName NAME_Meta(TEXT("Meta"));

		FUnitState& UnitState = Batch.Units[UnitIndex];
		const asCSourceManager& SourceManager = *UnitState.SourceManager;
		FAngelscriptModuleDesc& Module = *UnitState.Unit->Module;

		const FString& EnumName = Record.GetName();
		if (Batch.BatchEnums.Contains(EnumName))
		{
			Batch.EmitDiagnostic(
				UnitIndex,
				Record.GetSourceRange().Begin,
				FString::Printf(TEXT("Duplicate UENUM declaration %s in module %s."), *EnumName, *Module.ModuleName));
			return;
		}
		Batch.BatchEnums.Add(EnumName);

		TSharedRef<FAngelscriptEnumDesc> EnumDesc = MakeShared<FAngelscriptEnumDesc>();
		EnumDesc->LineNumber = GetLineNumber(SourceManager, Record.GetSourceRange().Begin);
		EnumDesc->EnumName = EnumName;
		EnumDesc->Namespace = Namespace.IsSet() ? Namespace.GetValue() : FString();
		EnumDesc->Documentation = FormatCommentForToolTip(ExtractDeclDocComment(SourceManager, Record, EnumAttr));

		if (EnumAttr != nullptr)
		{
			const FName RemovedEnumAccessor = FindRemovedAccessorRequest(EnumAttr->GetArguments());
			if (!RemovedEnumAccessor.IsNone())
			{
				Batch.EmitDiagnostic(
					UnitIndex,
					EnumAttr->GetSourceRange().Begin,
					FString::Printf(
						TEXT("AS-authored %s is unsupported (blueprint-accessor-metadata-removed). Use an ordinary UPROPERTY and explicit UFUNCTION methods."),
						*RemovedEnumAccessor.ToString()));
			}
			else
			{
				for (const asSAnnotationArgument& Arg : EnumAttr->GetArguments())
				{
					const FName SpecName(*Arg.Name);
					if (SpecName == NAME_Category
						|| SpecName == NAME_Keywords
						|| SpecName == NAME_ToolTip
						|| SpecName == NAME_DisplayName
						|| SpecName == NAME_BlueprintType)
					{
						EnumDesc->Meta.Add(TPair<FName, int32>(SpecName, INDEX_NONE), Arg.Value);
					}
					else if (SpecName == NAME_Meta)
					{
						for (const asSAnnotationArgument& Elem : Arg.Arguments)
						{
							const FName ElemName(*Elem.Name);
							if (!ElemName.IsNone())
							{
								EnumDesc->Meta.Add(TPair<FName, int32>(ElemName, INDEX_NONE), Elem.Value);
							}
						}
					}
					else
					{
						Batch.EmitDiagnostic(
							UnitIndex,
							Arg.Range.Begin.IsValid() ? Arg.Range.Begin : EnumAttr->GetSourceRange().Begin,
							FString::Printf(TEXT("Unknown enum specifier %s on enum %s."), *SpecName.ToString(), *EnumDesc->EnumName));
					}
				}
			}
		}

		int32 ValueIndex = 0;
		for (asCDecl* Member : Record.GetDecls())
		{
			asCEnumConstantDecl* Constant = dyn_cast<asCEnumConstantDecl>(Member);
			if (Constant == nullptr)
			{
				continue;
			}

			const FString ValueComment = ExtractPrecedingDocComment(SourceManager, Constant->GetSourceRange().Begin);
			const FString FormattedValueComment = FormatCommentForToolTip(ValueComment);
			const TPair<FName, int32> ToolTipKey(NAME_ToolTip, ValueIndex);
			if (!FormattedValueComment.IsEmpty() && !EnumDesc->Meta.Contains(ToolTipKey))
			{
				EnumDesc->Meta.Add(ToolTipKey, FormattedValueComment);
			}

			for (const asCAttr* Attr : Constant->GetAttrs())
			{
				const asCAnnotationAttr* MetaAttr = dyn_cast<asCAnnotationAttr>(Attr);
				if (MetaAttr == nullptr || MetaAttr->GetAnnotationKind() != asEAnnotationKind::UMeta)
				{
					continue;
				}

				const FName RemovedMetaAccessor = FindRemovedAccessorRequest(MetaAttr->GetArguments());
				if (!RemovedMetaAccessor.IsNone())
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						MetaAttr->GetSourceRange().Begin,
						FString::Printf(
							TEXT("AS-authored %s is unsupported (blueprint-accessor-metadata-removed). Use an ordinary UPROPERTY and explicit UFUNCTION methods."),
							*RemovedMetaAccessor.ToString()));
					continue;
				}

				for (const asSAnnotationArgument& Arg : MetaAttr->GetArguments())
				{
					EnumDesc->Meta.Add(TPair<FName, int32>(FName(*Arg.Name), ValueIndex), Arg.Value);
				}
			}

			++ValueIndex;
		}

		Module.Enums.Add(MoveTemp(EnumDesc));
	}

	void DetectRecordDecl(
		FBatchState& Batch,
		int32 UnitIndex,
		asCRecordDecl& Record,
		const TOptional<FString>& Namespace)
	{
		const asETypeDeclKind DeclKind = Record.GetDeclaredTypeKind();
		if (DeclKind == asETypeDeclKind::Enum)
		{
			ProjectEnumDecl(Batch, UnitIndex, Record, FindAnnotation(Record, asEAnnotationKind::UEnum), Namespace);
			return;
		}
		if (DeclKind != asETypeDeclKind::Class && DeclKind != asETypeDeclKind::Struct)
		{
			return;
		}

		const asCAnnotationAttr* UClassAttr = FindAnnotation(Record, asEAnnotationKind::UClass);
		const asCAnnotationAttr* UStructAttr = FindAnnotation(Record, asEAnnotationKind::UStruct);

		FUnitState& UnitState = Batch.Units[UnitIndex];
		const asCSourceManager& SourceManager = *UnitState.SourceManager;
		FAngelscriptModuleDesc& Module = *UnitState.Unit->Module;
		const bool bIsStruct = (DeclKind == asETypeDeclKind::Struct) || (UStructAttr != nullptr);
		const asCAnnotationAttr* PrimaryAttr = bIsStruct ? UStructAttr : UClassAttr;
		const FString& ClassName = Record.GetName();

		TSharedRef<FAngelscriptClassDesc> ClassDesc = MakeShared<FAngelscriptClassDesc>();
		ClassDesc->LineNumber = GetLineNumber(SourceManager, Record.GetSourceRange().Begin);
		ClassDesc->ClassName = ClassName;
		ClassDesc->Namespace = Namespace;
		ClassDesc->bIsStruct = bIsStruct;

#if WITH_EDITOR
		const FString RawComment = ExtractDeclDocComment(SourceManager, Record, PrimaryAttr);
		if (!RawComment.IsEmpty())
		{
			ClassDesc->Meta.Add(FName(TEXT("ToolTip")), FormatCommentForToolTip(RawComment));
		}
#endif

		const TConstArrayView<FString> UnresolvedBases = Record.GetUnresolvedBases();
		if (UnresolvedBases.IsEmpty())
		{
			if (!bIsStruct)
			{
				ClassDesc->SuperClass = TEXT("UObject");
				Record.SetUnresolvedBases({ TEXT("UObject") });
			}
		}
		else
		{
			ClassDesc->SuperClass = UnqualifiedName(UnresolvedBases[0]);
			if (!bIsStruct && UnresolvedBases.Num() > 1)
			{
				for (int32 BaseIdx = 1; BaseIdx < UnresolvedBases.Num(); ++BaseIdx)
				{
					const FString InterfaceName = UnresolvedBases[BaseIdx].TrimStartAndEnd();
					if (!InterfaceName.IsEmpty())
					{
						ClassDesc->ImplementedInterfaces.Add(InterfaceName);
					}
				}
				Record.SetUnresolvedBases({ UnresolvedBases[0] });
			}
		}

		// Check duplicate class/struct names against already-published modules and current batch
		if (const FDetectedRecord* ExistingInBatch = Batch.BatchClasses.Find(ClassName))
		{
			const FString& ExistingModuleName = Batch.Units[ExistingInBatch->UnitIndex].Unit->Module->ModuleName;
			Batch.EmitDiagnostic(
				UnitIndex,
				Record.GetSourceRange().Begin,
				FString::Printf(
					TEXT("Cannot declare class %s in module %s. A class with this name already exists in module %s."),
					*ClassName,
					*Module.ModuleName,
					*ExistingModuleName));
			return;
		}

		TSharedPtr<FAngelscriptModuleDesc> ExistingModule;
		TSharedPtr<FAngelscriptClassDesc> ExistingClass = Batch.LookupExistingClass(ClassName, &ExistingModule);
		if (ExistingClass.IsValid() && ExistingModule.IsValid() && !Batch.BatchModuleNames.Contains(ExistingModule->ModuleName))
		{
			Batch.EmitDiagnostic(
				UnitIndex,
				Record.GetSourceRange().Begin,
				FString::Printf(
					TEXT("Cannot declare class %s in module %s. A class with this name already exists in module %s."),
					*ClassName,
					*Module.ModuleName,
					*ExistingModule->ModuleName));
			return;
		}

		Module.Classes.Add(ClassDesc);

		FDetectedRecord Detected;
		Detected.UnitIndex = UnitIndex;
		Detected.Record = &Record;
		Detected.ClassAttr = PrimaryAttr;
		Detected.ClassDesc = ClassDesc;
		Batch.BatchClasses.Add(ClassName, Detected);
		Batch.OrderedRecords.Add(Detected);

		if (!bIsStruct)
		{
			const FString ClassVar = FString::Printf(TEXT("__StaticType_%s"), *ClassDesc->ClassName);
			ClassDesc->StaticClassGlobalVariableName = ClassVar;

			if (Batch.Context.StaticClassDeprecation == EAngelscriptStaticClassMode::Disallowed)
			{
				if (ClassDesc->Namespace.IsSet())
				{
					UnitState.SyntheticCompanionCode += FString::Printf(
						TEXT("namespace %s { const TSubclassOf<UObject> %s; }\n"),
						*ClassDesc->Namespace.GetValue(),
						*ClassVar);
				}
				else
				{
					UnitState.SyntheticCompanionCode += FString::Printf(
						TEXT("const TSubclassOf<UObject> %s;\n"),
						*ClassVar);
				}
			}
			else
			{
				const FString FunctionSpecifiers = (Batch.Context.StaticClassDeprecation == EAngelscriptStaticClassMode::Deprecated)
					? TEXT(" deprecated")
					: TEXT("");
				if (ClassDesc->Namespace.IsSet())
				{
					UnitState.SyntheticCompanionCode += FString::Printf(
						TEXT("namespace %s { const TSubclassOf<UObject> %s; namespace %s { UClass StaticClass() __generated%s { return %s.Get(); } } }\n"),
						*ClassDesc->Namespace.GetValue(),
						*ClassVar,
						*ClassDesc->ClassName,
						*FunctionSpecifiers,
						*ClassVar);
				}
				else
				{
					UnitState.SyntheticCompanionCode += FString::Printf(
						TEXT("const TSubclassOf<UObject> %s; namespace %s { UClass StaticClass() __generated%s { return %s.Get(); } }\n"),
						*ClassVar,
						*ClassDesc->ClassName,
						*FunctionSpecifiers,
						*ClassVar);
				}
			}
		}
	}

	void WalkTopLevelDeclarations(
		FBatchState& Batch,
		int32 UnitIndex,
		TConstArrayView<asCDecl*> Decls,
		const TOptional<FString>& CurrentNamespace)
	{
		for (asCDecl* Decl : Decls)
		{
			if (Decl == nullptr || Decl->IsInvalid())
			{
				continue;
			}

			if (asCNamespaceDecl* Ns = dyn_cast<asCNamespaceDecl>(Decl))
			{
				TOptional<FString> NestedNamespace;
				if (CurrentNamespace.IsSet())
				{
					NestedNamespace = CurrentNamespace.GetValue() + TEXT("::") + Ns->GetName();
				}
				else
				{
					NestedNamespace = Ns->GetName();
				}
				WalkTopLevelDeclarations(Batch, UnitIndex, Ns->GetDecls(), NestedNamespace);
			}
			else if (asCRecordDecl* Record = dyn_cast<asCRecordDecl>(Decl))
			{
				DetectRecordDecl(Batch, UnitIndex, *Record, CurrentNamespace);
			}
			else if (asCFunctionDecl* Fn = dyn_cast<asCFunctionDecl>(Decl))
			{
				if (const asCAnnotationAttr* FnAttr = FindAnnotation(*Fn, asEAnnotationKind::UFunction))
				{
					Batch.GlobalFunctions.Add(FGlobalFunctionEntry{ UnitIndex, Fn, FnAttr });
				}
			}
		}
	}

	// --- Pass 3: Superclass Resolution & Companion Statics ---

	void ResolveSuperClass(
		FBatchState& Batch,
		const FDetectedRecord& Detected,
		bool bShowError)
	{
		TSharedPtr<FAngelscriptClassDesc> ClassDesc = Detected.ClassDesc;
		if (!ClassDesc.IsValid() || ClassDesc->CodeSuperClass != nullptr)
		{
			return;
		}

		Batch.ResolvingClasses.Add(ClassDesc.Get());
		ClassDesc->bSuperIsCodeClass = false;

		TSharedPtr<FAngelscriptType> SuperType = Batch.LookupAngelscriptType(ClassDesc->SuperClass);
		if (SuperType.IsValid())
		{
			UClass* NativeClass = SuperType->GetClass(FAngelscriptTypeUsage::DefaultUsage);
			if (NativeClass != nullptr)
			{
				ClassDesc->bSuperIsCodeClass = true;
				ClassDesc->CodeSuperClass = NativeClass;

#if WITH_EDITOR
				static const FName NAME_CannotDeriveAngelscript(TEXT("CannotDeriveAngelscript"));
				if (NativeClass->HasMetaData(NAME_CannotDeriveAngelscript))
				{
					Batch.EmitDiagnostic(
						Detected.UnitIndex,
						Detected.Record->GetSourceRange().Begin,
						FString::Printf(
							TEXT("Class %s cannot inherit from C++ class %s which specifies CannotDeriveAngelscript meta"),
							*ClassDesc->ClassName,
							*ClassDesc->SuperClass));
				}
#endif
			}
		}

		if (!ClassDesc->bSuperIsCodeClass && ClassDesc->SuperClass == TEXT("UObject"))
		{
			ClassDesc->bSuperIsCodeClass = true;
			ClassDesc->CodeSuperClass = UObject::StaticClass();
		}

		if (!ClassDesc->bSuperIsCodeClass)
		{
			TSharedPtr<FAngelscriptClassDesc> SuperClassDesc;
			if (const FDetectedRecord* SuperDetected = Batch.BatchClasses.Find(ClassDesc->SuperClass))
			{
				SuperClassDesc = SuperDetected->ClassDesc;
				if (Batch.ResolvingClasses.Contains(SuperClassDesc.Get()))
				{
					SuperClassDesc.Reset();
				}
				else
				{
					ResolveSuperClass(Batch, *SuperDetected, false);
				}
			}
			else
			{
				SuperClassDesc = Batch.LookupExistingClass(ClassDesc->SuperClass);
			}

			if (SuperClassDesc.IsValid())
			{
				TSharedPtr<FAngelscriptClassDesc> Supermost = SuperClassDesc;
				TSet<const FAngelscriptClassDesc*> Visited;
				Visited.Add(ClassDesc.Get());
				Visited.Add(Supermost.Get());

				while (!Supermost->bSuperIsCodeClass)
				{
					TSharedPtr<FAngelscriptClassDesc> CheckSuper;
					const FDetectedRecord* CheckDetected = Batch.BatchClasses.Find(Supermost->SuperClass);
					if (CheckDetected != nullptr)
					{
						CheckSuper = CheckDetected->ClassDesc;
					}
					else
					{
						CheckSuper = Batch.LookupExistingClass(Supermost->SuperClass);
					}

					if (!CheckSuper.IsValid() || Visited.Contains(CheckSuper.Get()))
					{
						break;
					}
					Visited.Add(CheckSuper.Get());

					if (CheckDetected != nullptr && !Batch.ResolvingClasses.Contains(CheckSuper.Get()))
					{
						ResolveSuperClass(Batch, *CheckDetected, false);
					}
					Supermost = CheckSuper;
				}

				ClassDesc->CodeSuperClass = Supermost->CodeSuperClass;
			}
			else
			{
				if (bShowError)
				{
					Batch.EmitDiagnostic(
						Detected.UnitIndex,
						Detected.Record->GetSourceRange().Begin,
						FString::Printf(
							TEXT("Class %s has an unknown super type %s."),
							*ClassDesc->ClassName,
							*ClassDesc->SuperClass));
				}
				else
				{
					Batch.bHasError = true;
					Batch.Units[Detected.UnitIndex].bHasError = true;
				}
			}
		}

		Batch.ResolvingClasses.Remove(ClassDesc.Get());
	}

	void AnalyzeDetectedRecord(FBatchState& Batch, FDetectedRecord& Detected)
	{
		TSharedPtr<FAngelscriptClassDesc> ClassDesc = Detected.ClassDesc;
		if (!ClassDesc.IsValid())
		{
			return;
		}

		if (ClassDesc->bIsStruct)
		{
			if (!ClassDesc->SuperClass.IsEmpty())
			{
				Batch.EmitDiagnostic(
					Detected.UnitIndex,
					Detected.Record->GetSourceRange().Begin,
					FString::Printf(
						TEXT("Error parsing script struct %s. Structs may not inherit from anything."),
						*ClassDesc->ClassName));
			}
			return;
		}

		ResolveSuperClass(Batch, Detected, true);
		if (ClassDesc->CodeSuperClass == nullptr)
		{
			FAngelscriptModuleDesc& Module = *Batch.Units[Detected.UnitIndex].Unit->Module;
			Module.Classes.RemoveAll(
				[&ClassDesc](const TSharedRef<FAngelscriptClassDesc>& Other)
				{
					return &Other.Get() == ClassDesc.Get();
				});
			Batch.BatchClasses.Remove(ClassDesc->ClassName);
			Detected.ClassDesc.Reset();
			return;
		}

		// Synthesize companion static helpers for AActor, UActorComponent, USubsystem, and custom ClassAnalyze hooks
		FString ClassNamespace;
		if (ClassDesc->Namespace.IsSet())
		{
			ClassNamespace = ClassDesc->Namespace.GetValue() + TEXT("::");
		}

		FString GeneratedStatics = FString::Printf(TEXT("namespace %s%s {"), *ClassNamespace, *ClassDesc->ClassName);
		bool bHasStatics = false;

		if (ClassDesc->CodeSuperClass->IsChildOf(AActor::StaticClass()))
		{
			GeneratedStatics += FString::Printf(
				TEXT("\n %s Spawn(const FVector& Location = FVector::ZeroVector,")
				TEXT(" const FRotator& Rotation = FRotator::ZeroRotator,")
				TEXT(" const FName& Name = NAME_None, bool bDeferredSpawn = false, ULevel Level = nullptr) __generated {")
				TEXT("return Cast<%s>(SpawnActor(%s.Get(), Location, Rotation, Name, bDeferredSpawn, Level));")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName);
			GeneratedStatics += FString::Printf(
				TEXT("\n %s Spawn(const FTransform& SpawnTransform,")
				TEXT(" const FActorSpawnParameters& SpawnParameters) __generated {")
				TEXT("return Cast<%s>(SpawnActor(%s.Get(), SpawnTransform, SpawnParameters));")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName);
			bHasStatics = true;
		}
		else if (ClassDesc->CodeSuperClass->IsChildOf(UActorComponent::StaticClass()))
		{
			GeneratedStatics += FString::Printf(
				TEXT("\n %s Get(const AActor Actor, FName WithName = NAME_None) __generated {")
				TEXT("%s Value; __Actor_GetComponentByClass(Actor, %s, Value, WithName); return Value;")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName);
			GeneratedStatics += FString::Printf(
				TEXT("\n %s GetOrCreate(AActor Actor, FName WithName = NAME_None) __generated {")
				TEXT("%s Value; __Actor_GetOrCreateComponentByClass(Actor, %s, Value, WithName); return Value;")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName);
			GeneratedStatics += FString::Printf(
				TEXT("\n %s Create(AActor Actor, FName WithName = NAME_None) __generated {")
				TEXT("%s Value; __Actor_CreateComponentByClass(Actor, %s, Value, WithName); return Value;")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName);
			bHasStatics = true;
		}
		else if (ClassDesc->CodeSuperClass->IsChildOf(USubsystem::StaticClass()))
		{
			if (ClassDesc->CodeSuperClass->IsChildOf(UEngineSubsystem::StaticClass()))
			{
				bHasStatics = true;
				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get() __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetEngineSubsystem(%s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName);
			}
#if WITH_EDITOR
			else if (ClassDesc->CodeSuperClass->IsChildOf(UEditorSubsystem::StaticClass()))
			{
				bHasStatics = true;
				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get() __generated {")
					TEXT("return Cast<%s>(UEditorSubsystemLibrary::GetEditorSubsystem(%s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName);
			}
#endif
			else if (ClassDesc->CodeSuperClass->IsChildOf(UGameInstanceSubsystem::StaticClass()))
			{
				bHasStatics = true;
				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get() __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetGameInstanceSubsystem(%s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName);
			}
			else if (ClassDesc->CodeSuperClass->IsChildOf(UWorldSubsystem::StaticClass()))
			{
				bHasStatics = true;
				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get() __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetWorldSubsystem(%s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName);
			}
			else if (ClassDesc->CodeSuperClass->IsChildOf(ULocalPlayerSubsystem::StaticClass()))
			{
				bHasStatics = true;
				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get(ULocalPlayer LocalPlayer) __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetLocalPlayerSubsystemFromLocalPlayer(LocalPlayer, %s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName);
				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get(APlayerController PlayerController) __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetLocalPlayerSubsystemFromPlayerController(PlayerController, %s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName);
			}
		}

		FAngelscriptEngine* TargetEngine = (Batch.Engine != nullptr) ? Batch.Engine : FAngelscriptEngine::TryGetCurrentEngine();
		if (TargetEngine != nullptr)
		{
			FAngelscriptClassAnalyzeDelegate& ClassAnalyzeDelegate = TargetEngine->GetClassAnalyze();
			if (ClassAnalyzeDelegate.IsBound())
			{
				ClassAnalyzeDelegate.Execute(GeneratedStatics, ClassDesc, bHasStatics);
			}
		}

		GeneratedStatics += TEXT("}\n");

		if (bHasStatics)
		{
			Batch.Units[Detected.UnitIndex].SyntheticCompanionCode += GeneratedStatics;
		}
	}

	// --- Pass 4: Specifier Processing, Defaults Extraction, and BlueprintEvent Synthesis ---

	void ProcessClassSpecifiers(FBatchState& Batch, const FDetectedRecord& Detected)
	{
		static const FName NAME_HideCategories(TEXT("HideCategories"));
		static const FName NAME_ComponentWrapperClass(TEXT("ComponentWrapperClass"));
		static const FName NAME_NotPlaceable(TEXT("NotPlaceable"));
		static const FName NAME_NotBlueprintable(TEXT("NotBlueprintable"));
		static const FName NAME_Blueprintable(TEXT("Blueprintable"));
		static const FName NAME_Abstract(TEXT("Abstract"));
		static const FName NAME_Transient(TEXT("Transient"));
		static const FName NAME_HideDropdown(TEXT("HideDropdown"));
		static const FName NAME_Deprecated(TEXT("Deprecated"));
		static const FName NAME_Config(TEXT("Config"));
		static const FName NAME_DefaultConfig(TEXT("DefaultConfig"));
		static const FName NAME_ClassGroup(TEXT("ClassGroup"));
		static const FName NAME_ClassGroupNames(TEXT("ClassGroupNames"));
		static const FName NAME_DefaultToInstanced(TEXT("DefaultToInstanced"));
		static const FName NAME_EditInlineNew(TEXT("EditInlineNew"));
		static const FName NAME_BlueprintType(TEXT("BlueprintType"));
		static const FName NAME_Meta(TEXT("Meta"));

		if (Detected.ClassAttr == nullptr || !Detected.ClassDesc.IsValid())
		{
			return;
		}

		const FName RemovedAccessor = FindRemovedAccessorRequest(Detected.ClassAttr->GetArguments());
		if (!RemovedAccessor.IsNone())
		{
			Batch.EmitDiagnostic(
				Detected.UnitIndex,
				Detected.ClassAttr->GetSourceRange().Begin,
				FString::Printf(
					TEXT("AS-authored %s is unsupported (blueprint-accessor-metadata-removed). Use an ordinary UPROPERTY and explicit UFUNCTION methods."),
					*RemovedAccessor.ToString()));
			return;
		}

		FAngelscriptClassDesc& ClassDesc = *Detected.ClassDesc;
		for (const asSAnnotationArgument& Arg : Detected.ClassAttr->GetArguments())
		{
			const FName SpecName(*Arg.Name);
			if (SpecName == NAME_NotPlaceable)
			{
				ClassDesc.bPlaceable = false;
			}
			else if (SpecName == NAME_NotBlueprintable)
			{
				ClassDesc.Meta.Add(TEXT("NotBlueprintable"), TEXT("true"));
				ClassDesc.Meta.Add(TEXT("IsBlueprintBase"), TEXT("false"));
			}
			else if (SpecName == NAME_Blueprintable)
			{
				ClassDesc.Meta.Add(TEXT("IsBlueprintBase"), TEXT("true"));
				ClassDesc.Meta.Add(TEXT("Blueprintable"), TEXT("true"));
			}
			else if (SpecName == NAME_Abstract)
			{
				ClassDesc.bAbstract = true;
			}
			else if (SpecName == NAME_Transient)
			{
				ClassDesc.bTransient = true;
			}
			else if (SpecName == NAME_HideDropdown)
			{
				ClassDesc.bHideDropdown = true;
			}
			else if (SpecName == NAME_DefaultToInstanced)
			{
				ClassDesc.bDefaultToInstanced = true;
			}
			else if (SpecName == NAME_EditInlineNew)
			{
				ClassDesc.bEditInlineNew = true;
			}
			else if (SpecName == NAME_Deprecated)
			{
				ClassDesc.bIsDeprecatedClass = true;
			}
			else if (SpecName == NAME_Config)
			{
				ClassDesc.ConfigName = Arg.Value;
			}
			else if (SpecName == NAME_ClassGroup)
			{
				ClassDesc.Meta.Add(NAME_ClassGroupNames, Arg.Value);
			}
			else if (SpecName == NAME_HideCategories
				|| SpecName == NAME_DefaultConfig
				|| SpecName == NAME_ComponentWrapperClass)
			{
				ClassDesc.Meta.Add(SpecName, Arg.Value);
			}
			else if (SpecName == NAME_Meta)
			{
				for (const asSAnnotationArgument& Elem : Arg.Arguments)
				{
					const FName ElemName(*Elem.Name);
					if (!ElemName.IsNone())
					{
						ClassDesc.Meta.Add(ElemName, Elem.Value);
					}
				}
			}
			else if (SpecName == NAME_BlueprintType)
			{
				ClassDesc.Meta.Add(TEXT("BlueprintType"), TEXT("true"));
			}
			else
			{
				Batch.EmitDiagnostic(
					Detected.UnitIndex,
					Arg.Range.Begin.IsValid() ? Arg.Range.Begin : Detected.ClassAttr->GetSourceRange().Begin,
					FString::Printf(TEXT("Unknown class specifier %s on class %s."), *SpecName.ToString(), *ClassDesc.ClassName));
			}
		}
	}

	void ProcessPropertyDecl(
		FBatchState& Batch,
		const FDetectedRecord& Detected,
		const asCVarDecl& Var,
		const asCAnnotationAttr& PropAttr)
	{
		static const FName NAME_DefaultComponent(TEXT("DefaultComponent"));
		static const FName NAME_OverrideComponent(TEXT("OverrideComponent"));
		static const FName NAME_ShowOnActor(TEXT("ShowOnActor"));
		static const FName NAME_RootComponent(TEXT("RootComponent"));
		static const FName NAME_Attach(TEXT("Attach"));
		static const FName NAME_AttachSocket(TEXT("AttachSocket"));
		static const FName NAME_BlueprintReadWrite(TEXT("BlueprintReadWrite"));
		static const FName NAME_BlueprintReadOnly(TEXT("BlueprintReadOnly"));
		static const FName NAME_BlueprintHidden(TEXT("BlueprintHidden"));
		static const FName NAME_BlueprintAssignable(TEXT("BlueprintAssignable"));
		static const FName NAME_NotVisible(TEXT("NotVisible"));
		static const FName NAME_NotEditable(TEXT("NotEditable"));
		static const FName NAME_EditConst(TEXT("EditConst"));
		static const FName NAME_EditInline(TEXT("EditInline"));
		static const FName NAME_EditInlineDefaults(TEXT("EditInlineDefaults"));
		static const FName NAME_EditInstanceOnly(TEXT("EditInstanceOnly"));
		static const FName NAME_EditDefaultsOnly(TEXT("EditDefaultsOnly"));
		static const FName NAME_VisibleInstanceOnly(TEXT("VisibleInstanceOnly"));
		static const FName NAME_VisibleDefaultsOnly(TEXT("VisibleDefaultsOnly"));
		static const FName NAME_VisibleAnywhere(TEXT("VisibleAnywhere"));
		static const FName NAME_EditAnywhere(TEXT("EditAnywhere"));
		static const FName NAME_Replicated(TEXT("Replicated"));
		static const FName NAME_ReplicationCondition(TEXT("ReplicationCondition"));
		static const FName NAME_ReplicatedUsing(TEXT("ReplicatedUsing"));
		static const FName NAME_EditFixedSize(TEXT("EditFixedSize"));
		static const FName NAME_NotReplicated(TEXT("NotReplicated"));
		static const FName NAME_Instanced(TEXT("Instanced"));
		static const FName NAME_SkipSerialization(TEXT("SkipSerialization"));
		static const FName NAME_SaveGame(TEXT("SaveGame"));
		static const FName NAME_AdvancedDisplay(TEXT("AdvancedDisplay"));
		static const FName NAME_Transient(TEXT("Transient"));
		static const FName NAME_Config(TEXT("Config"));
		static const FName NAME_Interp(TEXT("Interp"));
		static const FName NAME_AssetRegistrySearchable(TEXT("AssetRegistrySearchable"));
		static const FName NAME_NoClear(TEXT("NoClear"));
		static const FName NAME_ExposeOnSpawn(TEXT("ExposeOnSpawn"));
		static const FName NAME_BindWidget(TEXT("BindWidget"));
		static const FName NAME_Category(TEXT("Category"));
		static const FName NAME_Keywords(TEXT("Keywords"));
		static const FName NAME_ToolTip(TEXT("ToolTip"));
		static const FName NAME_DisplayName(TEXT("DisplayName"));
		static const FName NAME_BlueprintProtected(TEXT("BlueprintProtected"));
		static const FName NAME_Meta(TEXT("Meta"));
		static const FName NAME_EditorOnly(TEXT("EditorOnly"));

		FUnitState& UnitState = Batch.Units[Detected.UnitIndex];
		const asCSourceManager& SourceManager = *UnitState.SourceManager;
		FAngelscriptClassDesc& ClassDesc = *Detected.ClassDesc;

		bool bMacroEditorOnly = false;
		bool bDisallowedCond = false;
		EvaluateMacroConditionals(
			UnitState.ActiveConditionalSpans,
			PropAttr.GetSourceRange().Begin.FileID,
			PropAttr.GetSourceRange().Begin.ByteOffset,
			Detected.Record->GetSourceRange().Begin.ByteOffset,
			bMacroEditorOnly,
			bDisallowedCond);

		if (bDisallowedCond)
		{
			Batch.EmitDiagnostic(
				Detected.UnitIndex,
				PropAttr.GetSourceRange().Begin,
				TEXT("Cannot put a UPROPERTY or UFUNCTION inside preprocessor conditions other than EDITOR or flags declared in configuration."));
		}

		const FName RemovedAccessor = FindRemovedAccessorRequest(PropAttr.GetArguments());
		if (!RemovedAccessor.IsNone())
		{
			Batch.EmitDiagnostic(
				Detected.UnitIndex,
				PropAttr.GetSourceRange().Begin,
				FString::Printf(
					TEXT("AS-authored %s is unsupported (blueprint-accessor-metadata-removed). Use an ordinary UPROPERTY and explicit UFUNCTION methods."),
					*RemovedAccessor.ToString()));
			return;
		}

		TSharedRef<FAngelscriptPropertyDesc> PropDesc = MakeShared<FAngelscriptPropertyDesc>();
		PropDesc->LineNumber = GetLineNumber(SourceManager, PropAttr.GetSourceRange().Begin);
		PropDesc->PropertyName = Var.GetName();
		PropDesc->LiteralType = NormalizeTypeSpelling(SourceManager, Var.GetTypeSyntax(), Var.GetTypeSpelling());
		PropDesc->bEditConst = false;

		const EAngelscriptPropertyEditSpecifier EditSpecifier = ClassDesc.bIsStruct
			? Batch.Context.DefaultPropertyEditSpecifierForStructs
			: Batch.Context.DefaultPropertyEditSpecifier;
		switch (EditSpecifier)
		{
			case EAngelscriptPropertyEditSpecifier::EditAnywhere:
				PropDesc->bEditableOnDefaults = true;
				PropDesc->bEditableOnInstance = true;
				break;
			case EAngelscriptPropertyEditSpecifier::EditInstanceOnly:
				PropDesc->bEditableOnDefaults = false;
				PropDesc->bEditableOnInstance = true;
				break;
			case EAngelscriptPropertyEditSpecifier::EditDefaultsOnly:
				PropDesc->bEditableOnDefaults = true;
				PropDesc->bEditableOnInstance = false;
				break;
			case EAngelscriptPropertyEditSpecifier::NotEditable:
				PropDesc->bEditableOnDefaults = false;
				PropDesc->bEditableOnInstance = false;
				break;
		}

		switch (Batch.Context.DefaultPropertyBlueprintSpecifier)
		{
			case EAngelscriptPropertyBlueprintSpecifier::BlueprintReadWrite:
				PropDesc->bBlueprintReadable = true;
				PropDesc->bBlueprintWritable = true;
				break;
			case EAngelscriptPropertyBlueprintSpecifier::BlueprintReadOnly:
				PropDesc->bBlueprintReadable = true;
				PropDesc->bBlueprintWritable = false;
				break;
			case EAngelscriptPropertyBlueprintSpecifier::BlueprintHidden:
				PropDesc->bBlueprintReadable = false;
				PropDesc->bBlueprintWritable = false;
				break;
		}

		if (bMacroEditorOnly)
		{
			PropDesc->Meta.Add(NAME_EditorOnly, TEXT(""));
		}

#if WITH_EDITOR
		const FString RawComment = ExtractDeclDocComment(SourceManager, Var, &PropAttr);
		if (!RawComment.IsEmpty())
		{
			PropDesc->Meta.Add(NAME_ToolTip, FormatCommentForToolTip(RawComment));
		}
#endif

		bool bHadShowOnActor = false;
		bool bHadRootComponent = false;
		bool bHadAttachment = false;
		bool bIsDefaultComponent = false;
		bool bIsOverrideComponent = false;

		for (const asSAnnotationArgument& Arg : PropAttr.GetArguments())
		{
			const FName SpecName(*Arg.Name);
			if (SpecName == NAME_BlueprintReadWrite)
			{
				PropDesc->bBlueprintWritable = true;
				PropDesc->bBlueprintReadable = true;
			}
			else if (SpecName == NAME_BlueprintReadOnly)
			{
				PropDesc->bBlueprintWritable = false;
				PropDesc->bBlueprintReadable = true;
			}
			else if (SpecName == NAME_BlueprintHidden)
			{
				PropDesc->bBlueprintWritable = false;
				PropDesc->bBlueprintReadable = false;
			}
			else if (SpecName == NAME_BlueprintAssignable)
			{
				PropDesc->Meta.Add(SpecName, TEXT(""));
			}
			else if (SpecName == NAME_EditInstanceOnly)
			{
				PropDesc->bEditableOnDefaults = false;
				PropDesc->bEditableOnInstance = true;
			}
			else if (SpecName == NAME_EditDefaultsOnly)
			{
				PropDesc->bEditableOnDefaults = true;
				PropDesc->bEditableOnInstance = false;
			}
			else if (SpecName == NAME_EditAnywhere)
			{
				PropDesc->bEditableOnDefaults = true;
				PropDesc->bEditableOnInstance = true;
			}
			else if (SpecName == NAME_NotVisible || SpecName == NAME_NotEditable)
			{
				PropDesc->bEditableOnDefaults = false;
				PropDesc->bEditableOnInstance = false;
			}
			else if (SpecName == NAME_EditConst)
			{
				PropDesc->bEditConst = true;
			}
			else if (SpecName == NAME_VisibleAnywhere)
			{
				PropDesc->bEditConst = true;
				PropDesc->bEditableOnDefaults = true;
				PropDesc->bEditableOnInstance = true;
			}
			else if (SpecName == NAME_VisibleInstanceOnly)
			{
				PropDesc->bEditConst = true;
				PropDesc->bEditableOnDefaults = false;
				PropDesc->bEditableOnInstance = true;
			}
			else if (SpecName == NAME_VisibleDefaultsOnly)
			{
				PropDesc->bEditConst = true;
				PropDesc->bEditableOnDefaults = true;
				PropDesc->bEditableOnInstance = false;
			}
			else if (SpecName == NAME_BindWidget)
			{
				PropDesc->Meta.Add(NAME_BindWidget, TEXT(""));
				PropDesc->bEditableOnDefaults = false;
				PropDesc->bEditableOnInstance = false;
				PropDesc->bBlueprintWritable = false;
				PropDesc->bBlueprintReadable = true;
			}
			else if (SpecName == NAME_Replicated)
			{
				PropDesc->bReplicated = true;
			}
			else if (SpecName == NAME_ReplicationCondition)
			{
				if (Arg.Value == TEXT("None"))
				{
					PropDesc->ReplicationCondition = COND_None;
				}
				else if (Arg.Value == TEXT("InitialOnly"))
				{
					PropDesc->ReplicationCondition = COND_InitialOnly;
				}
				else if (Arg.Value == TEXT("OwnerOnly"))
				{
					PropDesc->ReplicationCondition = COND_OwnerOnly;
				}
				else if (Arg.Value == TEXT("SkipOwner"))
				{
					PropDesc->ReplicationCondition = COND_SkipOwner;
				}
				else if (Arg.Value == TEXT("SimulatedOnly"))
				{
					PropDesc->ReplicationCondition = COND_SimulatedOnly;
				}
				else if (Arg.Value == TEXT("AutonomousOnly"))
				{
					PropDesc->ReplicationCondition = COND_AutonomousOnly;
				}
				else if (Arg.Value == TEXT("SimulatedOrPhysics"))
				{
					PropDesc->ReplicationCondition = COND_SimulatedOrPhysics;
				}
				else if (Arg.Value == TEXT("InitialOrOwner"))
				{
					PropDesc->ReplicationCondition = COND_InitialOrOwner;
				}
				else if (Arg.Value == TEXT("Custom"))
				{
					PropDesc->ReplicationCondition = COND_Custom;
				}
				else if (Arg.Value == TEXT("ReplayOrOwner"))
				{
					PropDesc->ReplicationCondition = COND_ReplayOrOwner;
				}
				else if (Arg.Value == TEXT("ReplayOnly"))
				{
					PropDesc->ReplicationCondition = COND_ReplayOnly;
				}
				else if (Arg.Value == TEXT("SimulatedOnlyNoReplay"))
				{
					PropDesc->ReplicationCondition = COND_SimulatedOnlyNoReplay;
				}
				else if (Arg.Value == TEXT("SimulatedOrPhysicsNoReplay"))
				{
					PropDesc->ReplicationCondition = COND_SimulatedOrPhysicsNoReplay;
				}
				else if (Arg.Value == TEXT("SkipReplay"))
				{
					PropDesc->ReplicationCondition = COND_SkipReplay;
				}
				else
				{
					Batch.EmitDiagnostic(
						Detected.UnitIndex,
						Arg.Range.Begin.IsValid() ? Arg.Range.Begin : PropAttr.GetSourceRange().Begin,
						FString::Printf(
							TEXT("Unknown ReplicationCondition %s on property %s::%s."),
							*Arg.Value,
							*ClassDesc.ClassName,
							*PropDesc->PropertyName));
				}
			}
			else if (SpecName == NAME_ReplicatedUsing)
			{
				if (!Arg.Value.IsEmpty())
				{
					PropDesc->bReplicated = true;
					PropDesc->bRepNotify = true;
					PropDesc->Meta.Add(NAME_ReplicatedUsing, Arg.Value);
				}
				else
				{
					Batch.EmitDiagnostic(
						Detected.UnitIndex,
						Arg.Range.Begin.IsValid() ? Arg.Range.Begin : PropAttr.GetSourceRange().Begin,
						FString::Printf(
							TEXT("No function specified for ReplicatedUsing on property %s::%s."),
							*ClassDesc.ClassName,
							*PropDesc->PropertyName));
				}
			}
			else if (SpecName == NAME_NotReplicated)
			{
				if (!ClassDesc.bIsStruct)
				{
					Batch.EmitDiagnostic(
						Detected.UnitIndex,
						Arg.Range.Begin.IsValid() ? Arg.Range.Begin : PropAttr.GetSourceRange().Begin,
						FString::Printf(TEXT("The %s specifier is only allowed structs."), *NAME_NotReplicated.ToString()));
				}
				else
				{
					PropDesc->bSkipReplication = true;
				}
			}
			else if (SpecName == NAME_SkipSerialization)
			{
				PropDesc->bSkipSerialization = true;
			}
			else if (SpecName == NAME_SaveGame)
			{
				PropDesc->bSaveGame = true;
			}
			else if (SpecName == NAME_AdvancedDisplay)
			{
				PropDesc->bAdvancedDisplay = true;
			}
			else if (SpecName == NAME_Transient)
			{
				PropDesc->bTransient = true;
			}
			else if (SpecName == NAME_Config)
			{
				PropDesc->bConfig = true;
			}
			else if (SpecName == NAME_Interp)
			{
				PropDesc->bInterp = true;
			}
			else if (SpecName == NAME_AssetRegistrySearchable)
			{
				PropDesc->bAssetRegistrySearchable = true;
			}
			else if (SpecName == NAME_NoClear)
			{
				PropDesc->bNoClear = true;
			}
			else if (SpecName == NAME_OverrideComponent)
			{
				PropDesc->bEditConst = false;
				PropDesc->bEditableOnDefaults = false;
				PropDesc->bEditableOnInstance = false;
				PropDesc->bBlueprintWritable = false;
				PropDesc->bBlueprintReadable = false;
				PropDesc->bInstancedReference = true;
				PropDesc->Meta.Add(SpecName, Arg.Value);
				bIsOverrideComponent = true;
			}
			else if (SpecName == NAME_DefaultComponent)
			{
				if (!bHadShowOnActor)
				{
					PropDesc->bEditConst = false;
					PropDesc->bEditableOnDefaults = true;
					PropDesc->bEditableOnInstance = false;
				}
				PropDesc->bBlueprintWritable = false;
				PropDesc->bBlueprintReadable = true;
				PropDesc->bInstancedReference = true;
				bIsDefaultComponent = true;
				PropDesc->Meta.Add(NAME_EditInlineDefaults, TEXT("true"));
				PropDesc->Meta.Add(SpecName, TEXT("True"));
			}
			else if (SpecName == NAME_ShowOnActor)
			{
				bHadShowOnActor = true;
				PropDesc->bEditConst = false;
				PropDesc->bEditableOnDefaults = true;
				PropDesc->bEditableOnInstance = true;
				PropDesc->Meta.Add(NAME_EditInline, TEXT("true"));
			}
			else if (SpecName == NAME_Category
				|| SpecName == NAME_Keywords
				|| SpecName == NAME_ToolTip
				|| SpecName == NAME_DisplayName
				|| SpecName == NAME_EditInline
				|| SpecName == NAME_ExposeOnSpawn
				|| SpecName == NAME_EditFixedSize
				|| SpecName == NAME_BlueprintProtected)
			{
				PropDesc->Meta.Add(SpecName, Arg.Value);
			}
			else if (SpecName == NAME_RootComponent)
			{
				bHadRootComponent = true;
				PropDesc->Meta.Add(SpecName, Arg.Value);
			}
			else if (SpecName == NAME_Attach || SpecName == NAME_AttachSocket)
			{
				bHadAttachment = true;
				PropDesc->Meta.Add(SpecName, Arg.Value);
			}
			else if (SpecName == NAME_Meta)
			{
				for (const asSAnnotationArgument& Elem : Arg.Arguments)
				{
					const FName ElemName(*Elem.Name);
					if (!ElemName.IsNone())
					{
						PropDesc->Meta.Add(ElemName, Elem.Value);
					}
				}
			}
			else if (SpecName == NAME_Instanced)
			{
				PropDesc->bPersistentInstance = true;
			}
			else
			{
				Batch.EmitDiagnostic(
					Detected.UnitIndex,
					Arg.Range.Begin.IsValid() ? Arg.Range.Begin : PropAttr.GetSourceRange().Begin,
					FString::Printf(
						TEXT("Unknown property specifier %s on property %s::%s."),
						*SpecName.ToString(),
						*ClassDesc.ClassName,
						*PropDesc->PropertyName));
			}
		}

		if (bHadShowOnActor && !PropDesc->bInstancedReference && !PropDesc->bPersistentInstance)
		{
			Batch.EmitDiagnostic(
				Detected.UnitIndex,
				PropAttr.GetSourceRange().Begin,
				TEXT("ShowOnActor can only be used on default components in actors"));
		}

		if (!bIsDefaultComponent)
		{
			if (bHadAttachment)
			{
				Batch.EmitDiagnostic(
					Detected.UnitIndex,
					PropAttr.GetSourceRange().Begin,
					TEXT("Attachments can only be specified on DefaultComponents"));
			}
			if (bHadRootComponent)
			{
				Batch.EmitDiagnostic(
					Detected.UnitIndex,
					PropAttr.GetSourceRange().Begin,
					TEXT("RootComponent can only be specified on DefaultComponents"));
			}
		}
		else if (bIsOverrideComponent)
		{
			Batch.EmitDiagnostic(
				Detected.UnitIndex,
				PropAttr.GetSourceRange().Begin,
				TEXT("OverrideComponent and DefaultComponent should not be used simultaneously"));
		}

		if (!UnitState.bHasError)
		{
			ClassDesc.Properties.Add(MoveTemp(PropDesc));
		}
	}

	void ProcessFunctionDecl(
		FBatchState& Batch,
		int32 UnitIndex,
		asCRecordDecl* OwnerRecord,
		TSharedRef<FAngelscriptClassDesc> ClassDesc,
		asCFunctionDecl& Fn,
		const asCAnnotationAttr& FnAttr,
		bool bIsGlobalFunction,
		FString& OutPendingSyntheticMembers)
	{
		static const FName NAME_BlueprintCallable(TEXT("BlueprintCallable"));
		static const FName NAME_NotBlueprintCallable(TEXT("NotBlueprintCallable"));
		static const FName NAME_BlueprintPure(TEXT("BlueprintPure"));
		static const FName NAME_BlueprintEvent(TEXT("BlueprintEvent"));
		static const FName NAME_NetMulticast(TEXT("NetMulticast"));
		static const FName NAME_WithValidation(TEXT("WithValidation"));
		static const FName NAME_NetClient(TEXT("Client"));
		static const FName NAME_NetServer(TEXT("Server"));
		static const FName NAME_Reliable(TEXT("Reliable"));
		static const FName NAME_Unreliable(TEXT("Unreliable"));
		static const FName NAME_BlueprintOverride(TEXT("BlueprintOverride"));
		static const FName NAME_Meta(TEXT("Meta"));
		static const FName NAME_DisplayName(TEXT("DisplayName"));
		static const FName NAME_Keywords(TEXT("Keywords"));
		static const FName NAME_Category(TEXT("Category"));
		static const FName NAME_ToolTip(TEXT("ToolTip"));
		static const FName NAME_CallInEditor(TEXT("CallInEditor"));
		static const FName NAME_ForcedAssets(TEXT("ForcedAssets"));
		static const FName NAME_BlueprintAuthorityOnly(TEXT("BlueprintAuthorityOnly"));
		static const FName NAME_Exec(TEXT("Exec"));
		static const FName NAME_BlueprintProtected(TEXT("BlueprintProtected"));
		static const FName NAME_EditorOnly(TEXT("EditorOnly"));
		static const FName NAME_AngelscriptTest(TEXT("AngelscriptTest"));

		FUnitState& UnitState = Batch.Units[UnitIndex];
		const asCSourceManager& SourceManager = *UnitState.SourceManager;

		bool bMacroEditorOnly = false;
		bool bDisallowedCond = false;
		if (!bIsGlobalFunction && OwnerRecord != nullptr)
		{
			EvaluateMacroConditionals(
				UnitState.ActiveConditionalSpans,
				FnAttr.GetSourceRange().Begin.FileID,
				FnAttr.GetSourceRange().Begin.ByteOffset,
				OwnerRecord->GetSourceRange().Begin.ByteOffset,
				bMacroEditorOnly,
				bDisallowedCond);

			if (bDisallowedCond)
			{
				Batch.EmitDiagnostic(
					UnitIndex,
					FnAttr.GetSourceRange().Begin,
					TEXT("Cannot put a UPROPERTY or UFUNCTION inside preprocessor conditions other than EDITOR or flags declared in configuration."));
			}
		}

		const FName RemovedAccessor = FindRemovedAccessorRequest(FnAttr.GetArguments());
		if (!RemovedAccessor.IsNone())
		{
			Batch.EmitDiagnostic(
				UnitIndex,
				FnAttr.GetSourceRange().Begin,
				FString::Printf(
					TEXT("AS-authored %s is unsupported (blueprint-accessor-metadata-removed). Use an ordinary UPROPERTY and explicit UFUNCTION methods."),
					*RemovedAccessor.ToString()));
			return;
		}

		TSharedRef<FAngelscriptFunctionDesc> FunctionDesc = MakeShared<FAngelscriptFunctionDesc>();
		FunctionDesc->LineNumber = GetLineNumber(SourceManager, Fn.GetSourceRange().Begin);
		FunctionDesc->bIsStatic = bIsGlobalFunction;
		FunctionDesc->bBlueprintCallable = Batch.Context.bDefaultFunctionBlueprintCallable;
		FunctionDesc->FunctionName = Fn.GetName();
		FunctionDesc->ScriptFunctionName = Fn.GetName();

		ClassDesc->Methods.Add(FunctionDesc);

		if (ClassDesc->bIsStruct)
		{
			Batch.EmitDiagnostic(
				UnitIndex,
				FnAttr.GetSourceRange().Begin,
				FString::Printf(TEXT("Error parsing script struct %s. Structs may not have any UFUNCTION()s."), *ClassDesc->ClassName));
		}

		// Collect UPARAM(ref) parameter indices from parameter AST annotations
		TArray<int32> UParamRefIndices;
		const TConstArrayView<asCVarDecl*> Params = Fn.GetParameters();
		for (int32 ParamIndex = 0; ParamIndex < Params.Num(); ++ParamIndex)
		{
			const asCVarDecl* Param = Params[ParamIndex];
			if (Param == nullptr)
			{
				continue;
			}
			for (const asCAttr* ParamAttr : Param->GetAttrs())
			{
				const asCAnnotationAttr* UParamAttr = dyn_cast<asCAnnotationAttr>(ParamAttr);
				if (UParamAttr == nullptr || UParamAttr->GetAnnotationKind() != asEAnnotationKind::UParam)
				{
					continue;
				}
				for (const asSAnnotationArgument& UArg : UParamAttr->GetArguments())
				{
					if (UArg.Name.Equals(TEXT("ref"), ESearchCase::IgnoreCase))
					{
						UParamRefIndices.AddUnique(ParamIndex);
					}
				}
			}
		}
		if (!UParamRefIndices.IsEmpty())
		{
			const FString RefList = FString::JoinBy(
				UParamRefIndices,
				TEXT(","),
				[](int32 Idx) { return FString::FromInt(Idx); });
			FunctionDesc->Meta.Add(TEXT("__AS_UPARAM_RefParams"), RefList);
		}

		if (bMacroEditorOnly)
		{
			FunctionDesc->Meta.Add(NAME_EditorOnly, TEXT(""));
		}

#if WITH_EDITOR
		const FString RawComment = ExtractDeclDocComment(SourceManager, Fn, &FnAttr);
		if (!RawComment.IsEmpty())
		{
			FunctionDesc->Meta.Add(NAME_ToolTip, FormatCommentForToolTip(RawComment));
		}
#endif

		bool bHadNotCallable = false;
		bool bHadCallable = false;
		bool bNeedsEventWrapper = false;
		const TConstArrayView<asSAnnotationArgument> Args = FnAttr.GetArguments();

		const auto HasSpec = [&Args](const FName& Target) -> bool
		{
			for (const asSAnnotationArgument& Candidate : Args)
			{
				if (FName(*Candidate.Name) == Target)
				{
					return true;
				}
			}
			return false;
		};

		for (const asSAnnotationArgument& Arg : Args)
		{
			const FName SpecName(*Arg.Name);
			if (SpecName == NAME_BlueprintCallable)
			{
				FunctionDesc->bBlueprintCallable = true;
				bHadCallable = true;
			}
			else if (SpecName == NAME_NotBlueprintCallable)
			{
				FunctionDesc->bBlueprintCallable = false;
				bHadNotCallable = true;
			}
			else if (SpecName == NAME_BlueprintPure)
			{
				FunctionDesc->bBlueprintCallable = true;
				FunctionDesc->bBlueprintPure = true;
			}
			else if (SpecName == NAME_BlueprintEvent)
			{
				if (FunctionDesc->bIsStatic)
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						FnAttr.GetSourceRange().Begin,
						FString::Printf(TEXT("Global UFUNCTION() %s may not be marked BlueprintEvent."), *FunctionDesc->FunctionName));
					continue;
				}
				if (FunctionDesc->bBlueprintOverride)
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						FnAttr.GetSourceRange().Begin,
						FString::Printf(TEXT("UFUNCTION() %s cannot be both BlueprintEvent and BlueprintOverride."), *FunctionDesc->FunctionName));
					continue;
				}

				const bool bAlreadyHasWrapper = FunctionDesc->bBlueprintEvent;
				if (!bHadCallable)
				{
					FunctionDesc->bBlueprintCallable = false;
				}
				FunctionDesc->bBlueprintEvent = true;
				FunctionDesc->bCanOverrideEvent = true;

				if (!bAlreadyHasWrapper)
				{
					bNeedsEventWrapper = true;
					FunctionDesc->ScriptFunctionName += TEXT("_Implementation");
				}
			}
			else if (SpecName == NAME_NetMulticast || SpecName == NAME_NetServer || SpecName == NAME_NetClient)
			{
				if (FunctionDesc->bBlueprintOverride)
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						FnAttr.GetSourceRange().Begin,
						FString::Printf(TEXT("UFUNCTION() %s cannot both be BlueprintOverride and have network specifiers"), *FunctionDesc->FunctionName));
					continue;
				}
				if (FunctionDesc->bIsStatic)
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						FnAttr.GetSourceRange().Begin,
						TEXT("Static UFUNCTION()s cannot use network specifiers"));
					continue;
				}

				const bool bAlreadyHasWrapper = FunctionDesc->bBlueprintEvent;
				if (!bHadNotCallable)
				{
					FunctionDesc->bBlueprintCallable = true;
				}
				FunctionDesc->bBlueprintEvent = true;
				FunctionDesc->bNetMulticast = (SpecName == NAME_NetMulticast);
				FunctionDesc->bNetClient = (SpecName == NAME_NetClient);
				FunctionDesc->bNetServer = (SpecName == NAME_NetServer);

#if AS_ENFORCE_SERVER_RPC_VALIDATION
				if (FunctionDesc->bNetServer && !HasSpec(NAME_WithValidation))
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						FnAttr.GetSourceRange().Begin,
						FString::Printf(
							TEXT("UFUNCTION() %s is marked as Server but does not have the WithValidation property specified!"),
							*FunctionDesc->FunctionName));
					continue;
				}
#endif

				if (!bAlreadyHasWrapper)
				{
					FunctionDesc->bCanOverrideEvent = false;
					bNeedsEventWrapper = true;
					FunctionDesc->ScriptFunctionName += TEXT("_Implementation");
				}
			}
			else if (SpecName == NAME_WithValidation)
			{
				if (HasSpec(NAME_NetServer) || HasSpec(NAME_NetClient))
				{
					FunctionDesc->bNetValidate = true;
				}
				else
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						FnAttr.GetSourceRange().Begin,
						FString::Printf(
							TEXT("UFUNCTION() %s has the WithValidation property without the Server or Client property!"),
							*FunctionDesc->FunctionName));
					continue;
				}
			}
			else if (SpecName == NAME_BlueprintAuthorityOnly)
			{
				FunctionDesc->bBlueprintAuthorityOnly = true;
			}
			else if (SpecName == NAME_Exec)
			{
				FunctionDesc->bExec = true;
			}
			else if (SpecName == NAME_Unreliable)
			{
				FunctionDesc->bUnreliable = true;
			}
			else if (SpecName == NAME_Reliable)
			{
				FunctionDesc->bUnreliable = false;
			}
			else if (SpecName == NAME_BlueprintOverride)
			{
				if (FunctionDesc->bIsStatic)
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						FnAttr.GetSourceRange().Begin,
						FString::Printf(TEXT("Global UFUNCTION() %s may not be BlueprintOverride."), *FunctionDesc->FunctionName));
					continue;
				}
				if (FunctionDesc->bBlueprintEvent)
				{
					Batch.EmitDiagnostic(
						UnitIndex,
						FnAttr.GetSourceRange().Begin,
						FString::Printf(TEXT("UFUNCTION() %s cannot be both BlueprintEvent and BlueprintOverride."), *FunctionDesc->FunctionName));
					continue;
				}

				if (!bHadCallable)
				{
					FunctionDesc->bBlueprintCallable = false;
				}
				FunctionDesc->bBlueprintEvent = true;
				FunctionDesc->bBlueprintOverride = true;
				FunctionDesc->ScriptFunctionName += TEXT("_Implementation");
			}
			else if (SpecName == NAME_CallInEditor)
			{
				FunctionDesc->Meta.Add(SpecName, TEXT("true"));
			}
			else if (SpecName == NAME_Category
				|| SpecName == NAME_Keywords
				|| SpecName == NAME_ToolTip
				|| SpecName == NAME_DisplayName
				|| SpecName == NAME_BlueprintProtected)
			{
				FunctionDesc->Meta.Add(SpecName, Arg.Value);
			}
			else if (SpecName == NAME_Meta)
			{
				for (const asSAnnotationArgument& Elem : Arg.Arguments)
				{
					const FName ElemName(*Elem.Name);
					if (!ElemName.IsNone())
					{
						FunctionDesc->Meta.Add(ElemName, Elem.Value);
					}
				}
			}
			else if (SpecName == NAME_ForcedAssets)
			{
				FString AssetsMeta;
				for (const asSAnnotationArgument& Elem : Arg.Arguments)
				{
					if (!AssetsMeta.IsEmpty())
					{
						AssetsMeta += TEXT(";");
					}
					AssetsMeta += FString::Printf(TEXT("%s=%s"), *Elem.Name, *Elem.Value);
				}
				FunctionDesc->Meta.Add(NAME_ForcedAssets, AssetsMeta);
			}
			else
			{
				Batch.EmitDiagnostic(
					UnitIndex,
					Arg.Range.Begin.IsValid() ? Arg.Range.Begin : FnAttr.GetSourceRange().Begin,
					FString::Printf(
						TEXT("Unknown function specifier %s on method %s::%s."),
						*SpecName.ToString(),
						*ClassDesc->ClassName,
						*FunctionDesc->ScriptFunctionName));
			}
		}

		if (FunctionDesc->Meta.Contains(NAME_AngelscriptTest))
		{
			FunctionDesc->bBlueprintCallable = false;
			FunctionDesc->bBlueprintPure = false;
		}

		// Synthesize BlueprintEvent / RPC wrapper before renaming authored method in place
		if (bNeedsEventWrapper && !bIsGlobalFunction)
		{
			OutPendingSyntheticMembers += GenerateBlueprintEventWrapperCode(Batch, SourceManager, Fn, *FunctionDesc);
		}

		if (FunctionDesc->ScriptFunctionName != Fn.GetName())
		{
			Fn.SetName(FunctionDesc->ScriptFunctionName);
		}
	}

	void ProcessRecordMembersAndDefaults(FBatchState& Batch, const FDetectedRecord& Detected)
	{
		if (!Detected.ClassDesc.IsValid() || Detected.Record == nullptr)
		{
			return;
		}

		ProcessClassSpecifiers(Batch, Detected);

		FUnitState& UnitState = Batch.Units[Detected.UnitIndex];
		const asCSourceManager& SourceManager = *UnitState.SourceManager;
		FString PendingSyntheticMembers;
		FString GeneratedDefaults;

		// Snapshot member pointers before any AST mutations
		TArray<asCDecl*> Members;
		Members.Append(Detected.Record->GetDecls().GetData(), Detected.Record->GetDecls().Num());

		for (asCDecl* Member : Members)
		{
			if (Member == nullptr || Member->IsInvalid())
			{
				continue;
			}

			if (asCVarDecl* Var = dyn_cast<asCVarDecl>(Member))
			{
				if (const asCAnnotationAttr* PropAttr = FindAnnotation(*Var, asEAnnotationKind::UProperty))
				{
					ProcessPropertyDecl(Batch, Detected, *Var, *PropAttr);
				}
			}
			else if (asCFunctionDecl* Fn = dyn_cast<asCFunctionDecl>(Member))
			{
				if (Fn->GetFunctionKind() == asEFunctionKind::ClassDefault)
				{
					for (const asCSourceRange& StmtRange : Fn->GetDeferredStatementRanges())
					{
						FString Line = ExtractUtf8Slice(SourceManager, StmtRange);
						Line.TrimStartAndEndInline();
						if (Line.StartsWith(TEXT("default"), ESearchCase::CaseSensitive))
						{
							Line.RightChopInline(7);
							Line.TrimStartAndEndInline();
						}
						StripCommentsFromLine(Line);
						Line.TrimStartAndEndInline();
						GeneratedDefaults += Line;
						if (!Line.IsEmpty() && !Line.EndsWith(TEXT(";")))
						{
							GeneratedDefaults += TEXT(";");
						}
					}
				}
				else if (const asCAnnotationAttr* FnAttr = FindAnnotation(*Fn, asEAnnotationKind::UFunction))
				{
					ProcessFunctionDecl(
						Batch,
						Detected.UnitIndex,
						Detected.Record,
						Detected.ClassDesc.ToSharedRef(),
						*Fn,
						*FnAttr,
						/*bIsGlobalFunction=*/false,
						PendingSyntheticMembers);
				}
			}
		}

		if (!GeneratedDefaults.IsEmpty())
		{
			Detected.ClassDesc->DefaultsCode = MoveTemp(GeneratedDefaults);
		}

		if (!PendingSyntheticMembers.IsEmpty() && !UnitState.bHasError)
		{
			const FString LogicalKey = FString::Printf(
				TEXT("/Angelscript/Generated/%s.%s.__generated.as"),
				*UnitState.Unit->Module->ModuleName,
				*Detected.ClassDesc->ClassName);
			if (!UnitState.Session->AppendSyntheticRecordMembers(*Detected.Record, LogicalKey, PendingSyntheticMembers))
			{
				Batch.EmitDiagnostic(
					Detected.UnitIndex,
					Detected.Record->GetSourceRange().Begin,
					FString::Printf(TEXT("Failed to synthesize BlueprintEvent wrappers for class %s."), *Detected.ClassDesc->ClassName));
			}
		}
	}
}

FString FAngelscriptSinglePassASTLowering::FilenameToModuleName(const FString& Filename)
{
	FString NormalizedFilename = Filename.Replace(TEXT("\\"), TEXT("/"));
	NormalizedFilename.RemoveFromEnd(TEXT(".as"));
	return NormalizedFilename.Replace(TEXT("/"), TEXT("."));
}

bool FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
	TConstArrayView<FAngelscriptRawModuleBuildInput> Inputs,
	IAngelscriptSourceProvider* SourceProvider,
	TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules,
	FString& OutError,
	const FAngelscriptPreprocessorContext* OptionalDiagnosticContext)
{
	OutModules.Reset();
	OutError.Reset();
	if (Inputs.IsEmpty())
	{
		return true;
	}

	FAngelscriptDiskSourceProvider DefaultSourceProvider;
	IAngelscriptSourceProvider* EffectiveSourceProvider =
		SourceProvider != nullptr ? SourceProvider : &DefaultSourceProvider;

	struct FPreparedSlot
	{
		TSharedPtr<FAngelscriptModuleDesc> Module;
		FString Error;
		FString ErrorFile;
	};
	TArray<FPreparedSlot> Slots;
	Slots.SetNum(Inputs.Num());

	auto BuildOne = [&](int32 Index)
	{
		const FAngelscriptRawModuleBuildInput& Input = Inputs[Index];
		FPreparedSlot& Slot = Slots[Index];
		if (Input.Source == nullptr || !Input.Source->VirtualPath.IsValid())
		{
			Slot.Error = TEXT("Invalid Angelscript source descriptor: virtual path is missing or invalid.");
			return;
		}

		const FAngelscriptSource& Source = *Input.Source;
		TSharedRef<FAngelscriptModuleDesc> Module = MakeShared<FAngelscriptModuleDesc>();
		Module->ModuleName = Source.ModuleName.IsEmpty()
			? FilenameToModuleName(Source.RelativeFilename)
			: Source.ModuleName;
		Module->bNeedsSinglePassLowering = true;

		FUtf8String RawUtf8;
		if (!Input.bTreatAsDeleted)
		{
			if (Source.bHasSourceText)
			{
				RawUtf8 = Source.GetSourceText();
			}
			else
			{
				bool bLoaded = false;
				for (int32 Tries = 0; Tries < 6; ++Tries)
				{
					if (EffectiveSourceProvider->LoadSourceUtf8(Source, RawUtf8))
					{
						bLoaded = true;
						break;
					}
					if (Tries >= 4)
					{
						FPlatformProcess::Sleep(0.2f);
					}
					else if (Tries >= 3)
					{
						FPlatformProcess::Sleep(0.1f);
					}
					else if (Tries >= 2)
					{
						FPlatformProcess::Sleep(0.01f);
					}
				}
				if (!bLoaded)
				{
					Slot.ErrorFile = !Source.AbsoluteFilename.IsEmpty()
						? Source.AbsoluteFilename
						: Source.VirtualPath.ToString();
					Slot.Error = FString::Printf(
						TEXT("Failed to load script source file: %s"),
						*Slot.ErrorFile);
					return;
				}
			}
		}

		FAngelscriptModuleDesc::FCodeSection Section;
		Section.VirtualPath = Source.VirtualPath.ToString();
		Section.RelativeFilename = Source.RelativeFilename;
		Section.AbsoluteFilename = Source.AbsoluteFilename;
		Section.SourceTextHash = BuildAngelscriptSourceTextHashUtf8(FUtf8StringView(RawUtf8));
		Section.CodeHash = RawUtf8.Len() > 0
			? static_cast<int64>(XXH64(RawUtf8.GetCharArray().GetData(), static_cast<size_t>(RawUtf8.Len()), 0))
			: 0;
		Module->CodeHash = Section.CodeHash;

		if (RawUtf8.Len() > 0 && RawUtf8[RawUtf8.Len() - 1] != UTF8CHAR('\n'))
		{
			RawUtf8.AppendChar(UTF8CHAR('\n'));
		}
		Section.PrebuiltUtf8Source = MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(
			Module->ModuleName,
			MoveTemp(RawUtf8));
		Module->Code.Emplace(MoveTemp(Section));
		Slot.Module = Module;
	};

	const bool bRunParallel = Inputs.Num() >= 8
		&& FAngelscriptThreadingPolicy::ShouldParallelPreprocess(
			OptionalDiagnosticContext != nullptr ? OptionalDiagnosticContext->ThreadingOptions.GetPtrOrNull() : nullptr);
	if (bRunParallel)
	{
		ParallelFor(Inputs.Num(), BuildOne, EParallelForFlags::Unbalanced);
	}
	else
	{
		for (int32 Index = 0; Index < Inputs.Num(); ++Index)
		{
			BuildOne(Index);
		}
	}

	OutModules.Reserve(Inputs.Num());
	bool bAnyFailed = false;
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FPreparedSlot& Slot = Slots[Index];
		if (!Slot.Error.IsEmpty() || !Slot.Module.IsValid())
		{
			bAnyFailed = true;
			if (OutError.IsEmpty())
			{
				OutError = Slot.Error.IsEmpty() ? TEXT("Failed to build raw module shell.") : Slot.Error;
			}
			if (OptionalDiagnosticContext != nullptr && OptionalDiagnosticContext->DiagnosticSink)
			{
				FAngelscriptEngine::FDiagnostic Diag;
				Diag.Message = Slot.Error;
				Diag.Row = 1;
				Diag.Column = 1;
				Diag.bIsError = true;
				OptionalDiagnosticContext->DiagnosticSink(Slot.ErrorFile, Diag);
			}
			continue;
		}
		OutModules.Add(Slot.Module.ToSharedRef());
	}

	if (bAnyFailed)
	{
		OutModules.Reset();
		return false;
	}
	return true;
}

TArray<FString> FAngelscriptSinglePassASTLowering::BuildPreprocessorFlags(const FAngelscriptPreprocessorContext& Context)
{
	TArray<FString> EnabledFlags;
	EnabledFlags.Reserve(Context.PreprocessorFlags.Num());
	for (const TPair<FString, bool>& Entry : Context.PreprocessorFlags)
	{
		if (Entry.Value)
		{
			EnabledFlags.Add(Entry.Key);
		}
	}
	EnabledFlags.Sort();
	return EnabledFlags;
}

TMap<FString, bool> FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(const FAngelscriptPreprocessorContext& Context)
{
	return Context.PreprocessorFlags;
}

bool FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(
	const FAngelscriptPreprocessorContext& Context,
	FAngelscriptEngine* Engine,
	TArrayView<FAngelscriptSinglePassModuleUnit> Units,
	FString& OutError,
	FString* OutFailureFilename)
{
	using namespace AngelscriptSinglePassASTLowering_Private;

	OutError.Reset();
	if (OutFailureFilename != nullptr)
	{
		OutFailureFilename->Reset();
	}

	FBatchState Batch(Context, Engine);
	Batch.Units.SetNum(Units.Num());

	for (int32 UnitIndex = 0; UnitIndex < Units.Num(); ++UnitIndex)
	{
		FAngelscriptSinglePassModuleUnit& Unit = Units[UnitIndex];
		if (Unit.Module == nullptr || Unit.Builder == nullptr)
		{
			OutError = TEXT("Invalid single-pass module unit: Module or Builder is null.");
			if (OutFailureFilename != nullptr)
			{
				*OutFailureFilename = !Unit.AbsoluteFilename.IsEmpty() ? Unit.AbsoluteFilename : Unit.RelativeFilename;
			}
			return false;
		}

		asCCompilationSession* Session = Unit.Builder->GetCompilationSession();
		const asCSourceManager* SourceManager = Unit.Builder->GetSourceManager();
		if (Session == nullptr || SourceManager == nullptr || Session->GetTranslationUnit() == nullptr)
		{
			OutError = FString::Printf(TEXT("Module %s builder has no compilation session or source manager."), *Unit.Module->ModuleName);
			if (OutFailureFilename != nullptr)
			{
				*OutFailureFilename = !Unit.AbsoluteFilename.IsEmpty() ? Unit.AbsoluteFilename : Unit.RelativeFilename;
			}
			return false;
		}

		if (Session->GetPhase() != asECompilationPhase::DeclarationsCollected)
		{
			OutError = FString::Printf(TEXT("Module %s compilation session must be at DeclarationsCollected phase."), *Unit.Module->ModuleName);
			if (OutFailureFilename != nullptr)
			{
				*OutFailureFilename = !Unit.AbsoluteFilename.IsEmpty() ? Unit.AbsoluteFilename : Unit.RelativeFilename;
			}
			return false;
		}

		FUnitState& UnitState = Batch.Units[UnitIndex];
		UnitState.Unit = &Unit;
		UnitState.Session = Session;
		UnitState.SourceManager = SourceManager;
		Batch.BatchModuleNames.Add(Unit.Module->ModuleName);
	}

	// Pass 1: Directives (UsageRestrictions, EditorOnlyBlockLines, compound-condition validation, conditional spans)
	for (int32 UnitIndex = 0; UnitIndex < Batch.Units.Num(); ++UnitIndex)
	{
		ProcessDirectivesForUnit(Batch, UnitIndex);
	}

	// Pass 2: Detect UCLASS / USTRUCT / UENUM and top-level UFUNCTIONs across all units
	for (int32 UnitIndex = 0; UnitIndex < Batch.Units.Num(); ++UnitIndex)
	{
		const asCTranslationUnitDecl* TU = Batch.Units[UnitIndex].Session->GetTranslationUnit();
		WalkTopLevelDeclarations(Batch, UnitIndex, TU->GetDecls(), TOptional<FString>());
	}

	// Pass 3: Resolve superclasses (cross-module & native) and synthesize companion statics
	for (FDetectedRecord& Detected : Batch.OrderedRecords)
	{
		AnalyzeDetectedRecord(Batch, Detected);
	}

	// Fail closed for units that hit analysis errors so downstream passes never consume stale descriptors
	for (int32 UnitIndex = 0; UnitIndex < Batch.Units.Num(); ++UnitIndex)
	{
		if (Batch.Units[UnitIndex].bHasError)
		{
			for (FDetectedRecord& Detected : Batch.OrderedRecords)
			{
				if (Detected.UnitIndex == UnitIndex && Detected.ClassDesc.IsValid())
				{
					Batch.BatchClasses.Remove(Detected.ClassDesc->ClassName);
					Detected.ClassDesc.Reset();
				}
			}
			Batch.Units[UnitIndex].Unit->Module->Classes.Empty();
		}
	}

	// Pass 4: Process UCLASS/USTRUCT/UPROPERTY/UFUNCTION specifiers, default blocks, and BlueprintEvent synthesis
	for (const FDetectedRecord& Detected : Batch.OrderedRecords)
	{
		ProcessRecordMembersAndDefaults(Batch, Detected);
	}

	// Global UFUNCTIONs -> synthetic Module_<Ident>Statics class
	for (const FGlobalFunctionEntry& GlobalFn : Batch.GlobalFunctions)
	{
		if (GlobalFn.Function == nullptr
			|| GlobalFn.FunctionAttr == nullptr
			|| Batch.Units[GlobalFn.UnitIndex].bHasError)
		{
			continue;
		}
		TSharedRef<FAngelscriptClassDesc> StaticsClass = GetOrCreateStaticsClass(Batch, GlobalFn.UnitIndex);
		FString UnusedSyntheticMembers;
		ProcessFunctionDecl(
			Batch,
			GlobalFn.UnitIndex,
			/*OwnerRecord=*/nullptr,
			StaticsClass,
			*GlobalFn.Function,
			*GlobalFn.FunctionAttr,
			/*bIsGlobalFunction=*/true,
			UnusedSyntheticMembers);
	}

	// Pass 5: Emit per-unit synthetic companion sources (__StaticType_*, StaticClass, Spawn, Get, Subsystem::Get)
	for (int32 UnitIndex = 0; UnitIndex < Batch.Units.Num(); ++UnitIndex)
	{
		FUnitState& UnitState = Batch.Units[UnitIndex];
		if (!UnitState.bHasError && !UnitState.SyntheticCompanionCode.IsEmpty())
		{
			const FString LogicalKey = TEXT("/Angelscript/Generated/") + UnitState.Unit->Module->ModuleName + TEXT(".__generated.as");
			if (!UnitState.Session->AppendSyntheticSource(LogicalKey, UnitState.SyntheticCompanionCode))
			{
				Batch.EmitDiagnostic(
					UnitIndex,
					asCSourceLocation(),
					FString::Printf(TEXT("Failed to emit synthetic companion source for module %s."), *UnitState.Unit->Module->ModuleName));
			}
		}
	}

	if (FAngelscriptCompilationEvents::HasListeners())
	{
		FAngelscriptCompilationEvent Event;
		Event.Type = EAngelscriptCompilationEventType::PreprocessPostProcessCode;
		Event.Phase = TEXT("Preprocess.PostProcessCode");
		Event.bSucceeded = !Batch.bHasError;
		Event.bFailed = Batch.bHasError;
		Event.PreprocessorSummary.Stage = EAngelscriptPreprocessorSummaryStage::PostProcessCode;
		Event.PreprocessorSummary.bSucceeded = !Batch.bHasError;
		Event.PreprocessorSummary.bHasError = Batch.bHasError;
		Event.PreprocessorSummary.FileCount = Batch.Units.Num();
		for (const FUnitState& UnitState : Batch.Units)
		{
			if (UnitState.Unit == nullptr || UnitState.Unit->Module == nullptr)
			{
				continue;
			}
			const FAngelscriptModuleDesc& Mod = *UnitState.Unit->Module;
			FAngelscriptPreprocessorFileSummary& FileSummary = Event.PreprocessorSummary.Files.AddDefaulted_GetRef();
			FileSummary.ModuleName = Mod.ModuleName;
			FileSummary.RelativeFilename = UnitState.Unit->RelativeFilename;
			FileSummary.AbsoluteFilename = UnitState.Unit->AbsoluteFilename;
			if (!Mod.Code.IsEmpty())
			{
				FileSummary.VirtualPath = Mod.Code[0].VirtualPath;
				if (Mod.Code[0].PrebuiltUtf8Source.IsValid())
				{
					FileSummary.ProcessedCodeCharacterCount = Mod.Code[0].PrebuiltUtf8Source->GetSourceText().Len();
					FileSummary.RawCodeCharacterCount = FileSummary.ProcessedCodeCharacterCount;
				}
				else
				{
					FileSummary.ProcessedCodeCharacterCount = Mod.Code[0].Code.Len();
					FileSummary.RawCodeCharacterCount = FileSummary.ProcessedCodeCharacterCount;
				}
			}
			Event.PreprocessorSummary.ModuleNames.AddUnique(Mod.ModuleName);
			Event.PreprocessorSummary.ProcessedCodeCharacterCount += FileSummary.ProcessedCodeCharacterCount;
			Event.ModuleNames.AddUnique(Mod.ModuleName);
			if (!FileSummary.AbsoluteFilename.IsEmpty())
			{
				Event.FileNames.AddUnique(FileSummary.AbsoluteFilename);
			}
		}
		Event.PreprocessorSummary.ModuleCount = Event.PreprocessorSummary.ModuleNames.Num();
		Event.ModuleCount = Event.PreprocessorSummary.ModuleCount;
		Event.FileCount = Event.PreprocessorSummary.FileCount;
		FAngelscriptCompilationEvents::Broadcast(Event);
	}

	if (Batch.bHasError)
	{
		OutError = Batch.FirstError;
		if (OutFailureFilename != nullptr)
		{
			*OutFailureFilename = Batch.FirstErrorFilename;
		}
		return false;
	}

	return true;
}
