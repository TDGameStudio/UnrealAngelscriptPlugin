#include "frontend/Unreal/AngelscriptUnrealSugarLowering.h"

#include "StartAngelscriptHeaders.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_identifier_table.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/Lexer/as_tokenizer.h"
#include "EndAngelscriptHeaders.h"

namespace UE::Angelscript::Frontend
{
	namespace
	{
		struct FTCharToken
		{
			asETokenKind Kind = asETokenKind::Invalid;
			int32 Start = 0;
			int32 End = 0;
			bool bStartOfLine = false;
		};

		TArray<int32> BuildByteToTChar(const FString& Text, TArray<uint8>& OutBytes)
		{
			const FTCHARToUTF8 Converted(*Text, Text.Len());
			OutBytes.SetNumUninitialized(Converted.Length());
			if (Converted.Length() > 0)
			{
				FMemory::Memcpy(OutBytes.GetData(), Converted.Get(), Converted.Length());
			}
			TArray<int32> Map;
			Map.SetNumUninitialized(OutBytes.Num() + 1);
			int32 ByteIdx = 0;
			const int32 Len = Text.Len();
			for (int32 i = 0; i < Len; ++i)
			{
				const uint32 CU = static_cast<uint32>(Text[i]);
				if (CU < 0x80u)
				{
					if (ByteIdx < OutBytes.Num()) Map[ByteIdx++] = i;
				}
				else if (CU < 0x800u)
				{
					for (int32 k = 0; k < 2 && ByteIdx < OutBytes.Num(); ++k) Map[ByteIdx++] = i;
				}
				else if (CU >= 0xD800u && CU <= 0xDBFFu && i + 1 < Len)
				{
					for (int32 k = 0; k < 4 && ByteIdx < OutBytes.Num(); ++k) Map[ByteIdx++] = i;
					++i;
				}
				else
				{
					for (int32 k = 0; k < 3 && ByteIdx < OutBytes.Num(); ++k) Map[ByteIdx++] = i;
				}
			}
			while (ByteIdx <= OutBytes.Num()) Map[ByteIdx++] = Len;
			return Map;
		}

		TArray<FTCharToken> TokenizeActiveCode(const FString& Code)
		{
			TArray<FTCharToken> OutTokens;
			if (Code.IsEmpty())
			{
				return OutTokens;
			}

			TArray<uint8> Utf8Bytes;
			const TArray<int32> ByteToTChar = BuildByteToTChar(Code, Utf8Bytes);

			FUtf8String Utf8Text;
			if (Utf8Bytes.Num() > 0)
			{
				Utf8Text = FUtf8String::ConstructFromPtrSize(reinterpret_cast<const UTF8CHAR*>(Utf8Bytes.GetData()), Utf8Bytes.Num());
			}
			const TSharedRef<FAngelscriptSource, ESPMode::ThreadSafe> SourceObj =
				MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(TEXT("/Angelscript/Memory/SugarLowering/Source.as"), MoveTemp(Utf8Text));
			TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
			Sources.Add(SourceObj);

			asCSourceManager SourceManager(Sources);
			const asCSourceFileID FileID(1);
			TConstArrayView<uint8> ManagedBytes;
			if (!SourceManager.IsReady() || !SourceManager.TryGetBytes(FileID, ManagedBytes))
			{
				return OutTokens;
			}

			asCDiagnosticsEngine Diagnostics(SourceManager);
			asCIdentifierTable Identifiers;
			asCTokenizer Tokenizer(
				SourceManager,
				SourceManager.MakeRange(FileID, 0, static_cast<asUINT>(ManagedBytes.Num())),
				asSLexOptions(asEUnicodeIdentifierPolicy::AsciiOnly, asETriviaMode::SkipTrivia),
				Identifiers,
				Diagnostics);

			for (;;)
			{
				asCToken Tok;
				if (!Tokenizer.Lex(Tok))
				{
					break;
				}
				if (Tok.Kind == asETokenKind::EndOfFile)
				{
					break;
				}
				FTCharToken& Entry = OutTokens.AddDefaulted_GetRef();
				Entry.Kind = Tok.Kind;
				Entry.Start = ByteToTChar[FMath::Clamp(static_cast<int32>(Tok.Range.Begin.ByteOffset), 0, ByteToTChar.Num() - 1)];
				Entry.End = ByteToTChar[FMath::Clamp(static_cast<int32>(Tok.Range.End.ByteOffset), 0, ByteToTChar.Num() - 1)];
				Entry.bStartOfLine = EnumHasAnyFlags(Tok.Flags, asETokenFlags::StartOfLine);
			}
			return OutTokens;
		}

		FStringView TokenSlice(const FString& Code, const FTCharToken& Tok)
		{
			return FStringView(*Code + Tok.Start, FMath::Max(0, Tok.End - Tok.Start));
		}
	}

	void AddGeneratedProvenanceRange(
		TArray<FAngelscriptProcessedSourceProvenanceRange>& Ranges,
		int32 ProcessedOffset,
		int32 ProcessedLength,
		EAngelscriptGeneratedSourceKind Kind,
		const FString& GeneratorName,
		const FAngelscriptSourceProvenanceAnchor* AuthoredAnchor)
	{
		if (ProcessedLength <= 0)
		{
			return;
		}

		FAngelscriptProcessedSourceProvenanceRange& Range = Ranges.Emplace_GetRef();
		Range.ProcessedCodeUnitOffset = ProcessedOffset;
		Range.ProcessedCodeUnitLength = ProcessedLength;
		Range.bHasGeneratedOrigin = true;
		Range.GeneratedKind = Kind;
		Range.GeneratorName = GeneratorName;
		if (AuthoredAnchor != nullptr && AuthoredAnchor->SourceLength > 0 && !AuthoredAnchor->Section.IsEmpty())
		{
			Range.bHasGeneratedAuthoredAnchor = true;
			Range.GeneratedAuthoredAnchor = *AuthoredAnchor;
		}
	}

	void RemapProvenanceRanges(
		TArray<FAngelscriptProcessedSourceProvenanceRange>& Ranges,
		const TArray<FProcessedSourceEdit>& Edits)
	{
		if (Ranges.IsEmpty() || Edits.IsEmpty())
		{
			return;
		}

		auto MapOffset = [&Edits](int32 Offset, bool bEnd) -> int32
		{
			int32 Delta = 0;
			for (const FProcessedSourceEdit& Edit : Edits)
			{
				if (Offset < Edit.OldStart || (!bEnd && Offset < Edit.OldEnd))
				{
					if (Offset >= Edit.OldStart && Offset < Edit.OldEnd)
					{
						return Edit.NewStart;
					}
					return Offset + Delta;
				}
				if (bEnd && Offset <= Edit.OldEnd)
				{
					return Edit.NewEnd;
				}
				Delta += (Edit.NewEnd - Edit.NewStart) - (Edit.OldEnd - Edit.OldStart);
			}
			return Offset + Delta;
		};

		for (int32 Index = Ranges.Num() - 1; Index >= 0; --Index)
		{
			FAngelscriptProcessedSourceProvenanceRange& Range = Ranges[Index];
			const int32 OldStart = Range.ProcessedCodeUnitOffset;
			const int32 OldEnd = OldStart + Range.ProcessedCodeUnitLength;
			const int32 NewStart = MapOffset(OldStart, false);
			const int32 NewEnd = MapOffset(OldEnd, true);
			if (NewEnd <= NewStart)
			{
				Ranges.RemoveAt(Index);
				continue;
			}
			Range.ProcessedCodeUnitOffset = NewStart;
			Range.ProcessedCodeUnitLength = NewEnd - NewStart;
		}
	}

	void RemapProvenanceAfterProcessedCodeRewrite(
		const FString& OldProcessedCode,
		const FString& NewProcessedCode,
		TArray<FAngelscriptProcessedSourceProvenanceRange>& Ranges)
	{
		if (OldProcessedCode == NewProcessedCode)
		{
			return;
		}

		const int32 OldLen = OldProcessedCode.Len();
		const int32 NewLen = NewProcessedCode.Len();
		int32 Prefix = 0;
		const int32 MinLen = FMath::Min(OldLen, NewLen);
		while (Prefix < MinLen && OldProcessedCode[Prefix] == NewProcessedCode[Prefix])
		{
			++Prefix;
		}

		int32 Suffix = 0;
		while (Suffix < (OldLen - Prefix) && Suffix < (NewLen - Prefix)
			&& OldProcessedCode[OldLen - 1 - Suffix] == NewProcessedCode[NewLen - 1 - Suffix])
		{
			++Suffix;
		}

		TArray<FProcessedSourceEdit> Edits;
		Edits.Add({ Prefix, OldLen - Suffix, Prefix, NewLen - Suffix });
		RemapProvenanceRanges(Ranges, Edits);
	}

	void LowerRangeBasedForTokens(
		FString& ProcessedCode,
		TArray<FAngelscriptProcessedSourceProvenanceRange>& ProcessedSourceProvenance)
	{
		const TArray<FTCharToken> Tokens = TokenizeActiveCode(ProcessedCode);
		if (Tokens.Num() < 6)
		{
			return;
		}

		FString NewCode;
		int32 PrevPosition = 0;
		TArray<FProcessedSourceEdit> ProvenanceEdits;
		TArray<FAngelscriptProcessedSourceProvenanceRange> NewGeneratedRanges;

		for (int32 i = 0; i + 4 < Tokens.Num(); ++i)
		{
			if (Tokens[i].Kind != asETokenKind::KwFor || Tokens[i + 1].Kind != asETokenKind::LeftParen)
			{
				continue;
			}

			// Find matching ')' and check for a single top-level ':' with no top-level ';'.
			int32 ParenDepth = 0;
			int32 ColonIndex = INDEX_NONE;
			int32 RParenIndex = INDEX_NONE;
			bool bHasSemicolon = false;
			bool bHasBrace = false;

			for (int32 j = i + 1; j < Tokens.Num(); ++j)
			{
				const asETokenKind K = Tokens[j].Kind;
				if (K == asETokenKind::LeftParen)
				{
					++ParenDepth;
				}
				else if (K == asETokenKind::RightParen)
				{
					--ParenDepth;
					if (ParenDepth == 0)
					{
						RParenIndex = j;
						break;
					}
				}
				else if (ParenDepth == 1)
				{
					if (K == asETokenKind::Semicolon)
					{
						bHasSemicolon = true;
						break;
					}
					if (K == asETokenKind::LeftBrace)
					{
						bHasBrace = true;
						break;
					}
					if (K == asETokenKind::Colon && ColonIndex == INDEX_NONE)
					{
						ColonIndex = j;
					}
				}
			}

			if (RParenIndex == INDEX_NONE || ColonIndex == INDEX_NONE || bHasSemicolon || bHasBrace)
			{
				continue;
			}
			if (ColonIndex <= i + 2 || ColonIndex + 1 >= RParenIndex)
			{
				continue;
			}
			if (RParenIndex + 1 >= Tokens.Num())
			{
				continue;
			}

			// Determine loop body start/end (either '{' or single-statement ending at ';').
			const int32 BodyStartToken = RParenIndex + 1;
			const bool bBlockBody = (Tokens[BodyStartToken].Kind == asETokenKind::LeftBrace);
			int32 MatchEnd = INDEX_NONE;
			FString FinalGroup;

			if (bBlockBody)
			{
				MatchEnd = Tokens[BodyStartToken].End;
				FinalGroup = TEXT("{");
			}
			else
			{
				// Find the terminating ';' of the single statement (respecting parens/brackets).
				int32 Depth = 0;
				int32 SemiIdx = INDEX_NONE;
				for (int32 j = BodyStartToken; j < Tokens.Num(); ++j)
				{
					const asETokenKind K = Tokens[j].Kind;
					if (K == asETokenKind::LeftParen || K == asETokenKind::LeftBracket || K == asETokenKind::LeftBrace)
					{
						++Depth;
					}
					else if (K == asETokenKind::RightParen || K == asETokenKind::RightBracket || K == asETokenKind::RightBrace)
					{
						if (Depth == 0) break;
						--Depth;
					}
					else if (K == asETokenKind::Semicolon && Depth == 0)
					{
						SemiIdx = j;
						break;
					}
				}
				if (SemiIdx == INDEX_NONE)
				{
					continue;
				}
				MatchEnd = Tokens[SemiIdx].End;
				FinalGroup = ProcessedCode.Mid(Tokens[BodyStartToken].Start, MatchEnd - Tokens[BodyStartToken].Start);
			}

			const int32 ForStart = Tokens[i].Start;
			const FString BetweenForAndLParen = ProcessedCode.Mid(Tokens[i].End, Tokens[i + 1].Start - Tokens[i].End);
			const FString BetweenRParenAndBody = ProcessedCode.Mid(Tokens[RParenIndex].End, Tokens[BodyStartToken].Start - Tokens[RParenIndex].End);
			FString StoreType = ProcessedCode.Mid(Tokens[i + 1].End, Tokens[ColonIndex].Start - Tokens[i + 1].End);
			StoreType.TrimStartAndEndInline();
			const FString ContainerExpr = ProcessedCode.Mid(Tokens[ColonIndex].End, Tokens[RParenIndex].Start - Tokens[ColonIndex].End);

			// Insert __auto_constref_type right before the variable identifier.
			int32 StartOfName = StoreType.Len() - 1;
			while (StartOfName >= 0)
			{
				const TCHAR Ch = StoreType[StartOfName];
				if ((Ch >= TEXT('a') && Ch <= TEXT('z'))
					|| (Ch >= TEXT('A') && Ch <= TEXT('Z'))
					|| (Ch >= TEXT('0') && Ch <= TEXT('9'))
					|| Ch == TEXT('_'))
				{
					--StartOfName;
				}
				else
				{
					break;
				}
			}
			const int32 SplitPos = FMath::Max(0, StartOfName);
			StoreType = StoreType.Mid(0, SplitPos) + TEXT(" __auto_constref_type") + StoreType.Mid(SplitPos);

			if (ForStart > PrevPosition)
			{
				NewCode.Reserve(ProcessedCode.Len() + 500);
				NewCode += ProcessedCode.Mid(PrevPosition, ForStart - PrevPosition);
			}

			const bool bSingleLine = !bBlockBody;
			FString SuffixGroup;
			if (!bSingleLine)
			{
				SuffixGroup = BetweenRParenAndBody;
			}
			else if (FinalGroup == TEXT(";"))
			{
				SuffixGroup = TEXT(";");
			}

			const bool bInsideExistingGeneratedRange =
				ProcessedSourceProvenance.ContainsByPredicate(
					[ForStart, MatchEnd](const FAngelscriptProcessedSourceProvenanceRange& Range)
					{
						const int32 RangeEnd = Range.ProcessedCodeUnitOffset + Range.ProcessedCodeUnitLength;
						return Range.bHasGeneratedOrigin
							&& ForStart >= Range.ProcessedCodeUnitOffset
							&& MatchEnd <= RangeEnd;
					});

			const int32 GeneratedStart = NewCode.Len();
			NewCode += FString::Printf(
				TEXT("for%s(auto _Iterator = %s.Iterator();_Iterator.CanProceed; )%s{ %s = _Iterator.Proceed();"),
				*BetweenForAndLParen,
				*ContainerExpr,
				*SuffixGroup,
				*StoreType);

			if (bSingleLine)
			{
				NewCode += BetweenRParenAndBody;
				NewCode += FinalGroup;
				NewCode += TEXT("}");
			}

			const int32 GeneratedEnd = NewCode.Len();
			ProvenanceEdits.Add({ ForStart, MatchEnd, GeneratedStart, GeneratedEnd });
			if (!bInsideExistingGeneratedRange)
			{
				AddGeneratedProvenanceRange(
					NewGeneratedRanges,
					GeneratedStart,
					GeneratedEnd - GeneratedStart,
					EAngelscriptGeneratedSourceKind::RangeBasedFor,
					TEXT("RangeBasedFor:LowerRangeBasedForTokens"));
			}

			PrevPosition = MatchEnd;
			// Advance i past the rewritten span so nested tokens inside the header aren't re-scanned.
			while (i + 1 < Tokens.Num() && Tokens[i + 1].Start < MatchEnd)
			{
				++i;
			}
		}

		if (PrevPosition == 0)
		{
			return;
		}

		if (PrevPosition < ProcessedCode.Len())
		{
			NewCode += ProcessedCode.Mid(PrevPosition);
		}
		RemapProvenanceRanges(ProcessedSourceProvenance, ProvenanceEdits);
		ProcessedSourceProvenance.Append(MoveTemp(NewGeneratedRanges));
		ProcessedSourceProvenance.Sort([](
			const FAngelscriptProcessedSourceProvenanceRange& Left,
			const FAngelscriptProcessedSourceProvenanceRange& Right)
		{
			return Left.ProcessedCodeUnitOffset < Right.ProcessedCodeUnitOffset;
		});
		ProcessedCode = MoveTemp(NewCode);
	}

	TArray<int32> FindRetiredLiteralAssetLines(const FString& ProcessedCode)
	{
		TArray<int32> Lines;
		const TArray<FTCharToken> Tokens = TokenizeActiveCode(ProcessedCode);
		if (Tokens.Num() < 4)
		{
			return Lines;
		}

		TArray<bool> ScopeIsNamespace;
		int32 NonNamespaceScopeDepth = 0;
		bool bPendingNamespace = false;

		for (int32 i = 0; i < Tokens.Num(); ++i)
		{
			const asETokenKind Kind = Tokens[i].Kind;
			if (Kind == asETokenKind::KwNamespace)
			{
				bPendingNamespace = true;
				continue;
			}
			if (Kind == asETokenKind::LeftBrace)
			{
				ScopeIsNamespace.Add(bPendingNamespace);
				if (!bPendingNamespace)
				{
					++NonNamespaceScopeDepth;
				}
				bPendingNamespace = false;
				continue;
			}
			if (Kind == asETokenKind::RightBrace)
			{
				if (!ScopeIsNamespace.IsEmpty())
				{
					const bool bWasNamespace = ScopeIsNamespace.Pop();
					if (!bWasNamespace && NonNamespaceScopeDepth > 0)
					{
						--NonNamespaceScopeDepth;
					}
				}
				bPendingNamespace = false;
				continue;
			}
			if (Kind == asETokenKind::Semicolon)
			{
				bPendingNamespace = false;
				continue;
			}

			if (NonNamespaceScopeDepth != 0 || i + 3 >= Tokens.Num())
			{
				continue;
			}

			if (Kind != asETokenKind::Identifier
				|| !TokenSlice(ProcessedCode, Tokens[i]).Equals(TEXT("asset"), ESearchCase::CaseSensitive)
				|| Tokens[i + 1].Kind != asETokenKind::Identifier
				|| Tokens[i + 2].Kind != asETokenKind::Identifier
				|| !TokenSlice(ProcessedCode, Tokens[i + 2]).Equals(TEXT("of"), ESearchCase::CaseSensitive)
				|| Tokens[i + 3].Kind != asETokenKind::Identifier)
			{
				continue;
			}

			// Accept either an opening brace directly after `<Class>` (e.g. `asset Foo of UObject {}`)
			// or end-of-line/EOF after `<Class>` (e.g. `asset Foo of UObject\n{`).
			bool bValidFollower = (i + 4 < Tokens.Num() && Tokens[i + 4].Kind == asETokenKind::LeftBrace);
			if (!bValidFollower)
			{
				int32 Pos = Tokens[i + 3].End;
				while (Pos < ProcessedCode.Len()
					&& (ProcessedCode[Pos] == TEXT(' ') || ProcessedCode[Pos] == TEXT('\t')))
				{
					++Pos;
				}
				bValidFollower = (Pos >= ProcessedCode.Len()
					|| ProcessedCode[Pos] == TEXT('\n')
					|| ProcessedCode[Pos] == TEXT('\r'));
			}
			if (!bValidFollower)
			{
				continue;
			}

			int32 LineNumber = 1;
			for (int32 Pos = 0; Pos < Tokens[i].Start && Pos < ProcessedCode.Len(); ++Pos)
			{
				if (ProcessedCode[Pos] == TEXT('\n'))
				{
					++LineNumber;
				}
			}
			Lines.Add(LineNumber);
			i += 3;
		}

		return Lines;
	}
}
