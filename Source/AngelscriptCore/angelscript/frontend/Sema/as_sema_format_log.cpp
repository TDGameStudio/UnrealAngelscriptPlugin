#include "frontend/Sema/as_sema.h"
#include "frontend/AST/as_ast_cast.h"

BEGIN_AS_NAMESPACE

namespace
{
	struct asSFormatSegment
	{
		bool bIsArg = false;
		FString Literal;
		int32 ArgIndex = -1;
		FString Specifier;
	};

	bool ParseBraceFormat(const FString& Format, int32 ArgCount, TArray<asSFormatSegment>& OutSegments, FString& OutError)
	{
		FString CurrentLiteral;
		int32 NextAutoIndex = 0;
		bool bUsedAuto = false;
		bool bUsedManual = false;
		TSet<int32> UsedArgs;

		auto FlushLiteral = [&]()
		{
			if (!CurrentLiteral.IsEmpty())
			{
				asSFormatSegment Seg;
				Seg.bIsArg = false;
				Seg.Literal = MoveTemp(CurrentLiteral);
				OutSegments.Add(MoveTemp(Seg));
				CurrentLiteral.Reset();
			}
		};

		const int32 Len = Format.Len();
		for (int32 i = 0; i < Len; ++i)
		{
			const TCHAR Ch = Format[i];
			if (Ch == TEXT('{'))
			{
				if (i + 1 < Len && Format[i + 1] == TEXT('{'))
				{
					CurrentLiteral.AppendChar(TEXT('{'));
					++i;
					continue;
				}
				const int32 Close = Format.Find(TEXT("}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, i + 1);
				if (Close == INDEX_NONE)
				{
					OutError = TEXT("format-unclosed-brace");
					return false;
				}
				FlushLiteral();
				const FString Inner = Format.Mid(i + 1, Close - (i + 1));
				FString IndexStr = Inner;
				FString SpecStr;
				int32 Colon = INDEX_NONE;
				if (Inner.FindChar(TEXT(':'), Colon))
				{
					IndexStr = Inner.Left(Colon);
					SpecStr = Inner.Mid(Colon + 1);
				}
				IndexStr.TrimStartAndEndInline();
				int32 ArgIdx = -1;
				if (IndexStr.IsEmpty())
				{
					if (bUsedManual)
					{
						OutError = TEXT("format-mixed-auto-and-manual-index");
						return false;
					}
					bUsedAuto = true;
					ArgIdx = NextAutoIndex++;
				}
				else
				{
					if (bUsedAuto)
					{
						OutError = TEXT("format-mixed-auto-and-manual-index");
						return false;
					}
					for (TCHAR Digit : IndexStr)
					{
						if (!FChar::IsDigit(Digit))
						{
							OutError = TEXT("format-invalid-placeholder-index");
							return false;
						}
					}
					bUsedManual = true;
					ArgIdx = FCString::Atoi(*IndexStr);
				}
				if (ArgIdx < 0 || ArgIdx >= ArgCount)
				{
					OutError = TEXT("format-argument-index-out-of-range");
					return false;
				}
				UsedArgs.Add(ArgIdx);
				asSFormatSegment Seg;
				Seg.bIsArg = true;
				Seg.ArgIndex = ArgIdx;
				Seg.Specifier = MoveTemp(SpecStr);
				OutSegments.Add(MoveTemp(Seg));
				i = Close;
			}
			else if (Ch == TEXT('}'))
			{
				if (i + 1 < Len && Format[i + 1] == TEXT('}'))
				{
					CurrentLiteral.AppendChar(TEXT('}'));
					++i;
					continue;
				}
				OutError = TEXT("format-unmatched-close-brace");
				return false;
			}
			else
			{
				CurrentLiteral.AppendChar(Ch);
			}
		}
		FlushLiteral();

		if (bUsedAuto && NextAutoIndex != ArgCount)
		{
			OutError = TEXT("format-argument-count-mismatch");
			return false;
		}
		if (!bUsedAuto && !bUsedManual && ArgCount > 0)
		{
			OutError = TEXT("format-argument-count-mismatch");
			return false;
		}
		return true;
	}

	bool ParsePrintfFormat(const FString& Format, int32 ArgCount, TArray<asSFormatSegment>& OutSegments, FString& OutError)
	{
		FString CurrentLiteral;
		int32 NextArgIndex = 0;

		auto FlushLiteral = [&]()
		{
			if (!CurrentLiteral.IsEmpty())
			{
				asSFormatSegment Seg;
				Seg.bIsArg = false;
				Seg.Literal = MoveTemp(CurrentLiteral);
				OutSegments.Add(MoveTemp(Seg));
				CurrentLiteral.Reset();
			}
		};

		const int32 Len = Format.Len();
		for (int32 i = 0; i < Len; ++i)
		{
			const TCHAR Ch = Format[i];
			if (Ch != TEXT('%'))
			{
				CurrentLiteral.AppendChar(Ch);
				continue;
			}
			if (i + 1 >= Len)
			{
				OutError = TEXT("format-trailing-percent");
				return false;
			}
			if (Format[i + 1] == TEXT('%'))
			{
				CurrentLiteral.AppendChar(TEXT('%'));
				++i;
				continue;
			}
			FlushLiteral();
			int32 j = i + 1;
			// Skip optional flags, width, precision, length modifiers
			while (j < Len && (Format[j] == TEXT('-') || Format[j] == TEXT('+') || Format[j] == TEXT(' ') || Format[j] == TEXT('#') || Format[j] == TEXT('0'))) ++j;
			FString PrecisionSpec;
			while (j < Len && FChar::IsDigit(Format[j])) ++j;
			if (j < Len && Format[j] == TEXT('.'))
			{
				const int32 DotPos = j++;
				while (j < Len && FChar::IsDigit(Format[j])) ++j;
				PrecisionSpec = Format.Mid(DotPos, j - DotPos);
			}
			while (j < Len && (Format[j] == TEXT('l') || Format[j] == TEXT('h') || Format[j] == TEXT('z'))) ++j;
			if (j >= Len)
			{
				OutError = TEXT("format-incomplete-printf-specifier");
				return false;
			}
			const TCHAR Conv = Format[j];
			if (Conv != TEXT('s') && Conv != TEXT('d') && Conv != TEXT('i') && Conv != TEXT('u')
				&& Conv != TEXT('f') && Conv != TEXT('F') && Conv != TEXT('g') && Conv != TEXT('G')
				&& Conv != TEXT('e') && Conv != TEXT('E') && Conv != TEXT('x') && Conv != TEXT('X')
				&& Conv != TEXT('c') && Conv != TEXT('p'))
			{
				OutError = TEXT("format-invalid-printf-specifier");
				return false;
			}
			if (NextArgIndex >= ArgCount)
			{
				OutError = TEXT("format-argument-count-mismatch");
				return false;
			}
			asSFormatSegment Seg;
			Seg.bIsArg = true;
			Seg.ArgIndex = NextArgIndex++;
			if ((Conv == TEXT('f') || Conv == TEXT('F')) && !PrecisionSpec.IsEmpty())
			{
				Seg.Specifier = PrecisionSpec + TEXT("f");
			}
			else if (Conv == TEXT('x') || Conv == TEXT('X'))
			{
				Seg.Specifier = FString::Chr(Conv);
			}
			OutSegments.Add(MoveTemp(Seg));
			i = j;
		}
		FlushLiteral();

		if (NextArgIndex != ArgCount)
		{
			OutError = TEXT("format-argument-count-mismatch");
			return false;
		}
		return true;
	}

	int32 ResolveVerbosityLevel(const FString& VerbosityName)
	{
		if (VerbosityName == TEXT("Fatal")) return 1;
		if (VerbosityName == TEXT("Error")) return 2;
		if (VerbosityName == TEXT("Warning")) return 3;
		if (VerbosityName == TEXT("Display")) return 4;
		if (VerbosityName == TEXT("Log")) return 5;
		if (VerbosityName == TEXT("Verbose")) return 6;
		if (VerbosityName == TEXT("VeryVerbose")) return 7;
		return 0;
	}
}

asCExpr* asCSema::MakeFoldedStringLiteral(const FString& Value, asCSourceRange Range)
{
	asCStringLiteral* Literal = Context.Create<asCStringLiteral>(Value, Range);
	if (BodyTypeLookup)
	{
		if (asCType* StringType = BodyTypeLookup(Context.GetTypeContext()->GetOptions().StringLiteralTypeName))
		{
			asCQualType StrQual; if (asCQualType::TryCreate(StringType, asETypeQualifiers::None, StrQual)) Literal->SetExpressionQualType(StrQual, asEValueCategory::PRValue);
		}
	}
	return Literal;
}

asCExpr* asCSema::AppendFormatArgumentToBuilder(asCExpr* BuilderChain, asCExpr* Arg, const FString& Specifier, asCSourceRange Range)
{
	if (!BuilderChain || BuilderChain->IsInvalid() || !Arg || Arg->IsInvalid())
	{
		return nullptr;
	}

	auto AppendStringExpr = [&](asCExpr* StrExpr) -> asCExpr*
	{
		if (!StrExpr || StrExpr->IsInvalid()) return nullptr;
		TArray<asSParsedCallArgument> CallArgs;
		CallArgs.Add({ StrExpr, {}, Range });
		return ActOnMemberCall(BuilderChain, TEXT("Append"), MoveTemp(CallArgs), Range, Range);
	};

	if (!Specifier.IsEmpty())
	{
		TArray<asSParsedCallArgument> ApplyArgs;
		ApplyArgs.Add({ Arg, {}, Range });
		ApplyArgs.Add({ MakeFoldedStringLiteral(Specifier, Range), {}, Range });
		asCExpr* Formatted = ActOnCallWithArguments(TEXT("FString::ApplyFormat"), MoveTemp(ApplyArgs), Range);
		if (!Formatted || Formatted->IsInvalid()) return nullptr;
		return AppendStringExpr(Formatted);
	}

	asCType* ArgType = Arg->GetExpressionType();
	if (!ArgType) return nullptr;

	if (const auto* Builtin = dyn_cast<asCBuiltinType>(ArgType))
	{
		const TCHAR* MethodName = nullptr;
		switch (Builtin->GetPrimitive())
		{
		case asEPrimitiveType::Bool: MethodName = TEXT("AppendBool"); break;
		case asEPrimitiveType::Int8:
		case asEPrimitiveType::Int16:
		case asEPrimitiveType::Int32: MethodName = TEXT("AppendInt32"); break;
		case asEPrimitiveType::Int64: MethodName = TEXT("AppendInt64"); break;
		case asEPrimitiveType::UInt8:
		case asEPrimitiveType::UInt16:
		case asEPrimitiveType::UInt32: MethodName = TEXT("AppendUInt32"); break;
		case asEPrimitiveType::UInt64: MethodName = TEXT("AppendUInt64"); break;
		case asEPrimitiveType::Float32: MethodName = TEXT("AppendFloat"); break;
		case asEPrimitiveType::Float64: MethodName = TEXT("AppendDouble"); break;
		default: return nullptr;
		}
		TArray<asSParsedCallArgument> CallArgs;
		CallArgs.Add({ Arg, {}, Range });
		return ActOnMemberCall(BuilderChain, MethodName, MoveTemp(CallArgs), Range, Range);
	}

	if (const auto* Nominal = dyn_cast<asCNominalType>(ArgType))
	{
		asSNominalTypeDescriptor Desc;
		if (Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(Nominal->GetDeclarationIdentity(), Desc) == asETypeIdentityStatus::Succeeded)
		{
			if (Desc.NamespacePath.IsEmpty() && Desc.Name == TEXT("FString"))
			{
				return AppendStringExpr(Arg);
			}
			if (Desc.NamespacePath.IsEmpty() && Desc.Name == TEXT("FStringView"))
			{
				TArray<asSParsedCallArgument> CallArgs;
				CallArgs.Add({ Arg, {}, Range });
				return ActOnMemberCall(BuilderChain, TEXT("AppendView"), MoveTemp(CallArgs), Range, Range);
			}
			if (Desc.NamespacePath.IsEmpty() && Desc.Name == TEXT("FName"))
			{
				TArray<asSParsedCallArgument> CallArgs;
				CallArgs.Add({ Arg, {}, Range });
				return ActOnMemberCall(BuilderChain, TEXT("AppendName"), MoveTemp(CallArgs), Range, Range);
			}
			if (Desc.Kind == asETypeDeclKind::Enum)
			{
				asCQualType IntType; asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Int32), asETypeQualifiers::None, IntType);
				if (asCExpr* AsInt = ConvertTo(Arg, IntType))
				{
					TArray<asSParsedCallArgument> CallArgs;
					CallArgs.Add({ AsInt, {}, Range });
					return ActOnMemberCall(BuilderChain, TEXT("AppendInt32"), MoveTemp(CallArgs), Range, Range);
				}
			}
		}
	}

	// Check for a strongly-typed ToString() member on UE structs/objects or script records (FText, FVector, FRotator, UObject, etc.).
	bool bHasToStringMember = false;
	if (asCRecordDecl* Record = ResolveRecord(ArgType))
	{
		TArray<asCDecl*> Members;
		LookupMembers(Record, TEXT("ToString"), Members);
		bHasToStringMember = !Members.IsEmpty();
	}
	else if (const auto* Nominal = dyn_cast<asCNominalType>(ArgType); Nominal && ExternalMemberCallableLookup)
	{
		bHasToStringMember = !ExternalMemberCallableLookup(Nominal->GetDeclarationIdentity(), TEXT("ToString")).IsEmpty();
	}
	if (bHasToStringMember)
	{
		asCExpr* ToStrCall = ActOnMemberCall(Arg, TEXT("ToString"), {}, Range, Range);
		if (ToStrCall && !ToStrCall->IsInvalid() && !isa<asCRecoveryExpr>(ToStrCall))
		{
			return AppendStringExpr(ToStrCall);
		}
	}

	// Fallback: try FString(Arg) constructor (strongly typed, non-generic)
	asSTypeSyntax FStringSyntax;
	FStringSyntax.NameParts.Add(TEXT("FString"));
	FStringSyntax.ComponentRanges.Add(Range);
	FStringSyntax.Range = Range;
	TArray<asSParsedCallArgument> CtorArgs;
	CtorArgs.Add({ Arg, {}, Range });
	asCExpr* AsString = ActOnConstruct(MoveTemp(FStringSyntax), MoveTemp(CtorArgs), Range);
	if (AsString && !AsString->IsInvalid() && !isa<asCRecoveryExpr>(AsString))
	{
		return AppendStringExpr(AsString);
	}

	return nullptr;
}

asCExpr* asCSema::TryActOnFormatCall(const FString& Name, TArray<asSParsedCallArgument>& Arguments, asCSourceRange Range)
{
	// Compatibility helper: strip UE C++ TEXT("literal") to a plain string literal.
	if (Name == TEXT("TEXT") && Arguments.Num() == 1 && Arguments[0].Name.IsEmpty() && Arguments[0].Value)
	{
		if (isa<asCStringLiteral>(Arguments[0].Value))
		{
			return Arguments[0].Value;
		}
	}

	if (Name != TEXT("FString::Format") || Arguments.IsEmpty() || !Arguments[0].Name.IsEmpty() || !Arguments[0].Value)
	{
		return nullptr;
	}

	const auto* FormatLiteral = dyn_cast<asCStringLiteral>(Arguments[0].Value);
	if (!FormatLiteral)
	{
		// Dynamic format string (e.g. FString::Format(Fmt, TArray<FStringFormatArg>)) falls through to normal overload resolution.
		return nullptr;
	}

	// Check all format arguments are positional and valid.
	TArray<asCExpr*> FormatArgs;
	FormatArgs.Reserve(Arguments.Num() - 1);
	for (int32 i = 1; i < Arguments.Num(); ++i)
	{
		if (!Arguments[i].Name.IsEmpty() || !Arguments[i].Value || Arguments[i].Value->IsInvalid())
		{
			return ActOnRecoveryExpression(Range, TEXT("format-invalid-argument"));
		}
		FormatArgs.Add(Arguments[i].Value);
	}

	TArray<asSFormatSegment> Segments;
	FString ParseError;
	if (!ParseBraceFormat(FormatLiteral->GetValue(), FormatArgs.Num(), Segments, ParseError))
	{
		return ActOnRecoveryExpression(Range, MoveTemp(ParseError));
	}

	// Constant folding: if all referenced arguments are compile-time string/int/bool literals with no specifier, fold to a single string literal.
	bool bCanFoldAll = true;
	for (const asSFormatSegment& Seg : Segments)
	{
		if (!Seg.bIsArg) continue;
		if (!Seg.Specifier.IsEmpty()) { bCanFoldAll = false; break; }
		const asCExpr* Arg = FormatArgs[Seg.ArgIndex];
		if (!isa<asCStringLiteral>(Arg) && !isa<asCIntegerLiteral>(Arg) && !isa<asCBooleanLiteral>(Arg))
		{
			bCanFoldAll = false;
			break;
		}
	}
	if (bCanFoldAll)
	{
		FString Folded;
		for (const asSFormatSegment& Seg : Segments)
		{
			if (!Seg.bIsArg)
			{
				Folded += Seg.Literal;
			}
			else
			{
				const asCExpr* Arg = FormatArgs[Seg.ArgIndex];
				if (const auto* StrLit = dyn_cast<asCStringLiteral>(Arg)) Folded += StrLit->GetValue();
				else if (const auto* IntLit = dyn_cast<asCIntegerLiteral>(Arg)) Folded += FString::Printf(TEXT("%lld"), IntLit->GetValue());
				else if (const auto* BoolLit = dyn_cast<asCBooleanLiteral>(Arg)) Folded += BoolLit->GetValue() ? TEXT("true") : TEXT("false");
			}
		}
		return MakeFoldedStringLiteral(Folded, Range);
	}

	// Lower to stack-buffered FStringBuilder chain (0 asCALL_GENERIC, 0 intermediate FString allocs).
	asSTypeSyntax BuilderSyntax;
	BuilderSyntax.NameParts.Add(TEXT("FStringBuilder"));
	BuilderSyntax.ComponentRanges.Add(Range);
	BuilderSyntax.Range = Range;
	asCExpr* Chain = ActOnConstruct(MoveTemp(BuilderSyntax), {}, Range);
	if (!Chain || Chain->IsInvalid())
	{
		return ActOnRecoveryExpression(Range, TEXT("format-builder-unavailable"));
	}

	for (const asSFormatSegment& Seg : Segments)
	{
		if (!Seg.bIsArg)
		{
			TArray<asSParsedCallArgument> AppendArgs;
			AppendArgs.Add({ MakeFoldedStringLiteral(Seg.Literal, Range), {}, Range });
			Chain = ActOnMemberCall(Chain, TEXT("Append"), MoveTemp(AppendArgs), Range, Range);
		}
		else
		{
			Chain = AppendFormatArgumentToBuilder(Chain, FormatArgs[Seg.ArgIndex], Seg.Specifier, Range);
		}
		if (!Chain || Chain->IsInvalid())
		{
			return ActOnRecoveryExpression(Range, TEXT("format-unsupported-argument-type"));
		}
	}

	return ActOnMemberCall(Chain, TEXT("ToString"), {}, Range, Range);
}

asCStmt* asCSema::ActOnUnrealLogStatement(
	bool bConditional,
	asCExpr* CondExpr,
	FString CategoryName,
	asCSourceRange CategoryRange,
	FString VerbosityName,
	asCSourceRange VerbosityRange,
	bool bPrintfStyle,
	asCExpr* FormatExpr,
	TArray<asCExpr*> FormatArgs,
	asCSourceRange Range)
{
	if (bConditional && (!CondExpr || CondExpr->IsInvalid()))
	{
		return ActOnRecoveryStatement(Range, TEXT("log-invalid-condition"));
	}
	if (CategoryName.IsEmpty())
	{
		return ActOnRecoveryStatement(CategoryRange, TEXT("log-invalid-category"));
	}
	const int32 VerbosityInt = ResolveVerbosityLevel(VerbosityName);
	if (VerbosityInt == 0)
	{
		return ActOnRecoveryStatement(VerbosityRange, FString::Printf(TEXT("log-invalid-verbosity:%s"), *VerbosityName));
	}
	const auto* FormatLiteral = FormatExpr ? dyn_cast<asCStringLiteral>(FormatExpr) : nullptr;
	if (!FormatLiteral)
	{
		return ActOnRecoveryStatement(Range, TEXT("log-format-must-be-literal"));
	}
	for (const asCExpr* Arg : FormatArgs)
	{
		if (!Arg || Arg->IsInvalid())
		{
			return ActOnRecoveryStatement(Range, TEXT("log-invalid-argument"));
		}
	}

	TArray<asSFormatSegment> Segments;
	FString ParseError;
	const bool bParsed = bPrintfStyle
		? ParsePrintfFormat(FormatLiteral->GetValue(), FormatArgs.Num(), Segments, ParseError)
		: ParseBraceFormat(FormatLiteral->GetValue(), FormatArgs.Num(), Segments, ParseError);
	if (!bParsed)
	{
		return ActOnRecoveryStatement(Range, MoveTemp(ParseError));
	}

#if NO_LOGGING
	// Shipping / NO_LOGGING: compile out entire log statement (0 bytecode, 0 argument evaluation).
	return ActOnCompound({}, Range);
#else
	auto MakeCategoryExpr = [&]() -> asCExpr*
	{
		asSTypeSyntax FNameSyntax;
		FNameSyntax.NameParts.Add(TEXT("FName"));
		FNameSyntax.ComponentRanges.Add(CategoryRange);
		FNameSyntax.Range = CategoryRange;
		TArray<asSParsedCallArgument> NameArgs;
		NameArgs.Add({ MakeFoldedStringLiteral(CategoryName, CategoryRange), {}, CategoryRange });
		return ActOnConstruct(MoveTemp(FNameSyntax), MoveTemp(NameArgs), CategoryRange);
	};

	// Condition: [CondExpr &&] __LogIsActive(FName(CategoryName), VerbosityInt)
	TArray<asCExpr*> ActiveArgs;
	ActiveArgs.Add(MakeCategoryExpr());
	ActiveArgs.Add(ActOnIntegerLiteral(VerbosityInt, VerbosityRange));
	asCExpr* ActiveCheck = ActOnCall(TEXT("__LogIsActive"), MoveTemp(ActiveArgs), Range);
	if (!ActiveCheck || ActiveCheck->IsInvalid())
	{
		return ActOnRecoveryStatement(Range, TEXT("log-runtime-unavailable"));
	}
	asCExpr* FullCond = ActiveCheck;
	if (bConditional)
	{
		FullCond = ActOnBinary(asEBinaryOperator::LogicalAnd, CondExpr, ActiveCheck, Range, Range);
		if (!FullCond || FullCond->IsInvalid())
		{
			return ActOnRecoveryStatement(Range, TEXT("log-invalid-condition"));
		}
	}

	// Body: { FStringBuilder().Append(...)...FlushLog(FName(CategoryName), VerbosityInt); }
	asSTypeSyntax BuilderSyntax;
	BuilderSyntax.NameParts.Add(TEXT("FStringBuilder"));
	BuilderSyntax.ComponentRanges.Add(Range);
	BuilderSyntax.Range = Range;
	asCExpr* Chain = ActOnConstruct(MoveTemp(BuilderSyntax), {}, Range);
	if (!Chain || Chain->IsInvalid())
	{
		return ActOnRecoveryStatement(Range, TEXT("log-builder-unavailable"));
	}
	for (const asSFormatSegment& Seg : Segments)
	{
		if (!Seg.bIsArg)
		{
			TArray<asSParsedCallArgument> AppendArgs;
			AppendArgs.Add({ MakeFoldedStringLiteral(Seg.Literal, Range), {}, Range });
			Chain = ActOnMemberCall(Chain, TEXT("Append"), MoveTemp(AppendArgs), Range, Range);
		}
		else
		{
			Chain = AppendFormatArgumentToBuilder(Chain, FormatArgs[Seg.ArgIndex], Seg.Specifier, Range);
		}
		if (!Chain || Chain->IsInvalid())
		{
			return ActOnRecoveryStatement(Range, TEXT("log-unsupported-argument-type"));
		}
	}
	TArray<asSParsedCallArgument> FlushArgs;
	FlushArgs.Add({ MakeCategoryExpr(), {}, CategoryRange });
	FlushArgs.Add({ ActOnIntegerLiteral(VerbosityInt, VerbosityRange), {}, VerbosityRange });
	asCExpr* FlushExpr = ActOnMemberCall(Chain, TEXT("FlushLog"), MoveTemp(FlushArgs), Range, Range);
	if (!FlushExpr || FlushExpr->IsInvalid())
	{
		return ActOnRecoveryStatement(Range, TEXT("log-flush-failed"));
	}
	FinishExpressionStatement(FlushExpr);
	TArray<asCStmt*> ThenStmts;
	ThenStmts.Add(FlushExpr);
	asCCompoundStmt* ThenBody = ActOnCompound(MoveTemp(ThenStmts), Range);
	return ActOnIf(FullCond, ThenBody, nullptr, Range);
#endif
}

END_AS_NAMESPACE
