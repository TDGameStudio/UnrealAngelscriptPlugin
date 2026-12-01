#include "frontend/Unreal/AngelscriptUnrealDirectivePass.h"

#include "StartAngelscriptHeaders.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_identifier_table.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/Lexer/as_preprocessor.h"
#include "frontend/Lexer/as_tokenizer.h"
#include "EndAngelscriptHeaders.h"

namespace UE::Angelscript::Frontend
{
	namespace
	{
		TArray<int32> BuildUtf8ByteToTCharMap(const FString& Text, TArray<uint8>& OutUtf8Bytes)
		{
			const FTCHARToUTF8 Converted(*Text, Text.Len());
			OutUtf8Bytes.SetNumUninitialized(Converted.Length());
			if (Converted.Length() > 0)
			{
				FMemory::Memcpy(OutUtf8Bytes.GetData(), Converted.Get(), Converted.Length());
			}

			TArray<int32> ByteToTChar;
			ByteToTChar.SetNumUninitialized(OutUtf8Bytes.Num() + 1);

			int32 ByteIdx = 0;
			const int32 CharCount = Text.Len();
			for (int32 CharIdx = 0; CharIdx < CharCount; ++CharIdx)
			{
				const uint32 CodeUnit = static_cast<uint32>(Text[CharIdx]);
				int32 Utf8Len = 1;
				if (CodeUnit < 0x80u)
				{
					Utf8Len = 1;
				}
				else if (CodeUnit < 0x800u)
				{
					Utf8Len = 2;
				}
				else if (CodeUnit >= 0xD800u && CodeUnit <= 0xDBFFu && CharIdx + 1 < CharCount)
				{
					// Surrogate pair encodes as 4 UTF-8 bytes across 2 UTF-16 code units.
					for (int32 k = 0; k < 4 && ByteIdx < OutUtf8Bytes.Num(); ++k)
					{
						ByteToTChar[ByteIdx++] = CharIdx;
					}
					++CharIdx;
					continue;
				}
				else
				{
					Utf8Len = 3;
				}

				for (int32 k = 0; k < Utf8Len && ByteIdx < OutUtf8Bytes.Num(); ++k)
				{
					ByteToTChar[ByteIdx++] = CharIdx;
				}
			}
			while (ByteIdx <= OutUtf8Bytes.Num())
			{
				ByteToTChar[ByteIdx++] = CharCount;
			}
			return ByteToTChar;
		}

		void BlankRangePreservingNewlines(FString& Text, int32 StartTChar, int32 EndTChar)
		{
			const int32 ClampedStart = FMath::Clamp(StartTChar, 0, Text.Len());
			const int32 ClampedEnd = FMath::Clamp(EndTChar, ClampedStart, Text.Len());
			for (int32 i = ClampedStart; i < ClampedEnd; ++i)
			{
				if (Text[i] != TEXT('\n') && Text[i] != TEXT('\r'))
				{
					Text[i] = TEXT(' ');
				}
			}
		}

		bool IsEditorOnlyConditionText(const FString& ConditionText)
		{
			const FString Trimmed = ConditionText.TrimStartAndEnd();
			return Trimmed.Equals(TEXT("EDITOR"), ESearchCase::CaseSensitive)
				|| Trimmed.Equals(TEXT("EDITORONLY_DATA"), ESearchCase::CaseSensitive);
		}

		FString FormatPreprocessorDiagnostic(const asSDiagnosticRecord& Record)
		{
			switch (static_cast<asEPreprocessorDiagnosticID>(Record.DiagnosticID))
			{
			case asEPreprocessorDiagnosticID::UnknownFlag:
				return Record.Arguments.Num() > 0
					? FString::Printf(TEXT("Invalid preprocessor condition: %s"), *Record.Arguments[0].TextValue)
					: TEXT("Invalid preprocessor condition.");
			case asEPreprocessorDiagnosticID::MalformedCondition:
				return TEXT("Invalid preprocessor condition.");
			case asEPreprocessorDiagnosticID::UnexpectedElif:
			case asEPreprocessorDiagnosticID::ElifAfterElse:
				return TEXT("Invalid #elif, no matching #if found.");
			case asEPreprocessorDiagnosticID::UnexpectedElse:
			case asEPreprocessorDiagnosticID::DuplicateElse:
				return TEXT("Invalid #else, no matching #if found.");
			case asEPreprocessorDiagnosticID::UnexpectedEndif:
				return TEXT("Invalid #endif, no matching #if found.");
			case asEPreprocessorDiagnosticID::MissingEndif:
				return TEXT("Preceding preprocessor #if/#ifdef/#else was not closed, missing #endif.");
			case asEPreprocessorDiagnosticID::UnsupportedInclude:
				return TEXT("Unsupported preprocessor directive '#include'. Use import or automatic imports instead.");
			case asEPreprocessorDiagnosticID::InvalidRestrictionOperation:
			case asEPreprocessorDiagnosticID::InvalidRestrictionPolicy:
			case asEPreprocessorDiagnosticID::MissingRestrictionPattern:
			case asEPreprocessorDiagnosticID::ExtraRestrictionArgument:
				return TEXT("Invalid #restrict usage directive.");
			default:
				if (Record.Arguments.Num() > 0 && !Record.Arguments[0].TextValue.IsEmpty())
				{
					return Record.Arguments[0].TextValue;
				}
				return FString::Printf(TEXT("Preprocessor error (id=%u)."), Record.DiagnosticID);
			}
		}
	}

	FAngelscriptUnrealDirectivePassResult RunUnrealDirectivePass(
		const FString& RawCode,
		const FString& LogicalSourceKey,
		const TMap<FString, bool>& PreprocessorFlags)
	{
		FAngelscriptUnrealDirectivePassResult Result;
		Result.ActiveCode = RawCode;
		if (RawCode.IsEmpty())
		{
			return Result;
		}

		TArray<uint8> Utf8Bytes;
		const TArray<int32> ByteToTChar = BuildUtf8ByteToTCharMap(RawCode, Utf8Bytes);

		const FString SafeKey = LogicalSourceKey.IsEmpty() ? TEXT("/Angelscript/Memory/DirectivePass/Source.as") : LogicalSourceKey;
		FUtf8String Utf8Text;
		if (Utf8Bytes.Num() > 0)
		{
			Utf8Text = FUtf8String::ConstructFromPtrSize(reinterpret_cast<const UTF8CHAR*>(Utf8Bytes.GetData()), Utf8Bytes.Num());
		}
		const TSharedRef<FAngelscriptSource, ESPMode::ThreadSafe> SourceObj =
			MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(SafeKey, MoveTemp(Utf8Text));
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> SourceList;
		SourceList.Add(SourceObj);

		asCSourceManager SourceManager(SourceList);
		if (!SourceManager.IsReady() || SourceManager.GetFileCount() == 0)
		{
			return Result;
		}

		const asCSourceFileID FileID(1);
		TConstArrayView<uint8> ManagedBytes;
		if (!SourceManager.TryGetBytes(FileID, ManagedBytes))
		{
			return Result;
		}

		asCDiagnosticsEngine Diagnostics(SourceManager);
		asCIdentifierTable Identifiers;
		asCTokenizer Tokenizer(
			SourceManager,
			SourceManager.MakeRange(FileID, 0, static_cast<asUINT>(ManagedBytes.Num())),
			asSLexOptions(asEUnicodeIdentifierPolicy::AsciiOnly, asETriviaMode::RetainTrivia),
			Identifiers,
			Diagnostics);

		TArray<asCToken> RawTokens;
		for (;;)
		{
			asCToken Token;
			if (!Tokenizer.Lex(Token))
			{
				break;
			}
			RawTokens.Add(Token);
			if (Token.Kind == asETokenKind::EndOfFile)
			{
				break;
			}
		}
		Tokenizer.FlushDiagnostics();

		asCPreprocessorConfiguration Config(PreprocessorFlags, /*bInIfdefRequiresEnabled=*/ true);
		asCPreprocessor Preprocessor(SourceManager, Config, Diagnostics);
		const asSDirectiveProcessResult Preprocessed = Preprocessor.Process(RawTokens);

		// Collect preprocessor diagnostics (ignore pure lexer errors here so later parser/compiler
		// stages report language-level syntax errors with their canonical diagnostics).
		asCCollectingDiagnosticConsumer Consumer;
		Diagnostics.EmitTo(Consumer);
		for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
		{
			if (Record.DiagnosticID >= 2001u && Record.DiagnosticID <= 2999u)
			{
				asSSourceLineColumn LineCol;
				int32 LineNum = 1;
				if (SourceManager.TryGetLineColumn(Record.PrimaryRange.Begin, LineCol))
				{
					LineNum = static_cast<int32>(LineCol.Line);
				}
				FAngelscriptUnrealDirectiveDiagnostic& OutDiag = Result.Diagnostics.AddDefaulted_GetRef();
				OutDiag.LineNumber = LineNum;
				OutDiag.Message = FormatPreprocessorDiagnostic(Record);
				OutDiag.bIsError = (Record.Severity == asEDiagnosticSeverity::Error);
				if (OutDiag.bIsError)
				{
					Result.bSucceeded = false;
				}
			}
		}

		const auto ByteOffsetToTChar = [&ByteToTChar](asUINT Offset) -> int32
		{
			const int32 Clamped = FMath::Clamp(static_cast<int32>(Offset), 0, ByteToTChar.Num() - 1);
			return ByteToTChar[Clamped];
		};

		// 1. Blank all directive lines (#if, #ifdef, #ifndef, #elif, #else, #endif, #restrict, #include).
		for (const asSDirectiveRecord& Dir : Preprocessed.DirectiveTree.GetDirectiveRecords())
		{
			BlankRangePreservingNewlines(
				Result.ActiveCode,
				ByteOffsetToTChar(Dir.DirectiveRange.Begin.ByteOffset),
				ByteOffsetToTChar(Dir.DirectiveRange.End.ByteOffset));
		}

		// 2. Blank all skipped (inactive) conditional ranges while preserving newlines.
		for (const asSSkippedSourceRange& Skipped : Preprocessed.DirectiveTree.GetSkippedRanges())
		{
			BlankRangePreservingNewlines(
				Result.ActiveCode,
				ByteOffsetToTChar(Skipped.Range.Begin.ByteOffset),
				ByteOffsetToTChar(Skipped.Range.End.ByteOffset));
		}

		// 3. Project active #restrict usage directives.
		for (const asSRestrictionDirective& Restriction : Preprocessed.DirectiveTree.GetRestrictions())
		{
			if (!Restriction.bActive)
			{
				continue;
			}
			FAngelscriptUnrealUsageRestriction& Out = Result.UsageRestrictions.AddDefaulted_GetRef();
			Out.bIsAllow = (Restriction.Policy == asERestrictionPolicy::Allow);
			Out.Pattern = Restriction.Pattern;
		}

		// 4. Record active conditional spans, validate UE single-condition #if/#elif contract,
		// and record EditorOnlyBlockLines for taken #if branches.
		for (const asSConditionalBranch& Branch : Preprocessed.DirectiveTree.GetBranches())
		{
			FString CondText;
			TConstArrayView<uint8> CondBytes;
			if (SourceManager.TryGetBytes(Branch.ConditionRange, CondBytes) && !CondBytes.IsEmpty())
			{
				FUTF8ToTCHAR Converted(reinterpret_cast<const ANSICHAR*>(CondBytes.GetData()), CondBytes.Num());
				CondText = FString(Converted.Length(), Converted.Get());
			}
			const FString TrimmedCond = CondText.TrimStartAndEnd();

			if ((Branch.IntroducerKind == asEDirectiveKind::If || Branch.IntroducerKind == asEDirectiveKind::Elif)
				&& Branch.Evaluation != asEConditionEvaluation::NotEvaluated
				&& (TrimmedCond.Contains(TEXT("&&")) || TrimmedCond.Contains(TEXT("||"))))
			{
				asSSourceLineColumn CondLC;
				int32 LineNum = 1;
				if (SourceManager.TryGetLineColumn(Branch.DirectiveRange.Begin, CondLC))
				{
					LineNum = static_cast<int32>(CondLC.Line);
				}
				FAngelscriptUnrealDirectiveDiagnostic& OutDiag = Result.Diagnostics.AddDefaulted_GetRef();
				OutDiag.LineNumber = LineNum;
				OutDiag.Message = FString::Printf(TEXT("Invalid preprocessor condition: %s"), *TrimmedCond);
				OutDiag.bIsError = true;
				Result.bSucceeded = false;
			}

			if (!Branch.bTaken)
			{
				continue;
			}

			const int32 BodyStart = ByteOffsetToTChar(Branch.BodyRange.Begin.ByteOffset);
			const int32 BodyEnd = ByteOffsetToTChar(Branch.BodyRange.End.ByteOffset);
			if (BodyStart >= BodyEnd)
			{
				continue;
			}

			const bool bIsPositiveDirective = (Branch.IntroducerKind == asEDirectiveKind::If
				|| Branch.IntroducerKind == asEDirectiveKind::Ifdef
				|| Branch.IntroducerKind == asEDirectiveKind::Elif);
			const bool bEditorOnly = bIsPositiveDirective && IsEditorOnlyConditionText(TrimmedCond);
			const bool bDeclaredEnabled = bIsPositiveDirective
				&& PreprocessorFlags.Contains(TrimmedCond)
				&& PreprocessorFlags[TrimmedCond];

			FAngelscriptUnrealConditionalSpan& Span = Result.ActiveConditionalSpans.AddDefaulted_GetRef();
			Span.StartTChar = BodyStart;
			Span.EndTChar = BodyEnd;
			Span.bIsEditorOnly = bEditorOnly;
			Span.bIsDeclaredEnabledFlag = bDeclaredEnabled;

			if (bEditorOnly)
			{
				asSSourceLineColumn StartLC;
				asSSourceLineColumn EndLC;
				if (SourceManager.TryGetLineColumn(Branch.BodyRange.Begin, StartLC)
					&& SourceManager.TryGetLineColumn(Branch.BodyRange.End, EndLC))
				{
					Result.EditorOnlyBlockLines.Emplace(static_cast<int32>(StartLC.Line), static_cast<int32>(EndLC.Line));
				}
			}
		}

		return Result;
	}
}
