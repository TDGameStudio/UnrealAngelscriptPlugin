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
		void BlankUtf8RangePreservingNewlines(TArray<uint8>& Bytes, int32 StartByte, int32 EndByte)
		{
			const int32 ClampedStart = FMath::Clamp(StartByte, 0, Bytes.Num());
			const int32 ClampedEnd = FMath::Clamp(EndByte, ClampedStart, Bytes.Num());
			for (int32 i = ClampedStart; i < ClampedEnd; ++i)
			{
				if (Bytes[i] != '\n' && Bytes[i] != '\r')
				{
					Bytes[i] = ' ';
				}
			}
		}

		int32 CountUtf16CodeUnitsInUtf8Slice(const uint8* Data, int32 ByteLen)
		{
			int32 CodeUnits = 0;
			int32 i = 0;
			while (i < ByteLen)
			{
				const uint8 Lead = Data[i];
				if (Lead < 0x80u)
				{
					++CodeUnits;
					i += 1;
				}
				else if ((Lead & 0xE0u) == 0xC0u)
				{
					++CodeUnits;
					i += 2;
				}
				else if ((Lead & 0xF0u) == 0xE0u)
				{
					++CodeUnits;
					i += 3;
				}
				else if ((Lead & 0xF8u) == 0xF0u)
				{
					CodeUnits += 2; // UTF-16 surrogate pair
					i += 4;
				}
				else
				{
					++CodeUnits;
					i += 1;
				}
			}
			return CodeUnits;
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

	FAngelscriptUnrealDirectivePassResult RunUnrealDirectivePassUtf8(
		FUtf8String&& RawCodeUtf8,
		const FString& LogicalSourceKey,
		const TMap<FString, bool>& PreprocessorFlags)
	{
		FAngelscriptUnrealDirectivePassResult Result;
		if (RawCodeUtf8.IsEmpty())
		{
			return Result;
		}

		const int32 ByteLen = RawCodeUtf8.Len();
		const uint8* RawPtr = reinterpret_cast<const uint8*>(RawCodeUtf8.GetCharArray().GetData());

		// Fast path: if no '#' byte exists anywhere in the file, skip tokenizer + directive tree completely.
		bool bHasHashByte = false;
		for (int32 i = 0; i < ByteLen; ++i)
		{
			if (RawPtr[i] == '#')
			{
				bHasHashByte = true;
				break;
			}
		}
		if (!bHasHashByte)
		{
			FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(RawPtr), ByteLen);
			Result.ActiveCode = FString::ConstructFromPtrSize(Conv.Get(), Conv.Length());
			return Result;
		}

		const FString SafeKey = LogicalSourceKey.IsEmpty() ? TEXT("/Angelscript/Memory/DirectivePass/Source.as") : LogicalSourceKey;
		const TSharedRef<FAngelscriptSource, ESPMode::ThreadSafe> SourceObj =
			MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(SafeKey, MoveTemp(RawCodeUtf8));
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

		// Blank directive lines and inactive conditional ranges directly on UTF-8 bytes.
		TArray<uint8> ActiveUtf8Bytes;
		ActiveUtf8Bytes.SetNumUninitialized(ManagedBytes.Num());
		if (ManagedBytes.Num() > 0)
		{
			FMemory::Memcpy(ActiveUtf8Bytes.GetData(), ManagedBytes.GetData(), ManagedBytes.Num());
		}

		// 1. Blank all directive lines (#if, #ifdef, #ifndef, #elif, #else, #endif, #restrict, #include).
		for (const asSDirectiveRecord& Dir : Preprocessed.DirectiveTree.GetDirectiveRecords())
		{
			BlankUtf8RangePreservingNewlines(
				ActiveUtf8Bytes,
				static_cast<int32>(Dir.DirectiveRange.Begin.ByteOffset),
				static_cast<int32>(Dir.DirectiveRange.End.ByteOffset));
		}

		// 2. Blank all skipped (inactive) conditional ranges while preserving newlines.
		for (const asSSkippedSourceRange& Skipped : Preprocessed.DirectiveTree.GetSkippedRanges())
		{
			BlankUtf8RangePreservingNewlines(
				ActiveUtf8Bytes,
				static_cast<int32>(Skipped.Range.Begin.ByteOffset),
				static_cast<int32>(Skipped.Range.End.ByteOffset));
		}

		if (ActiveUtf8Bytes.Num() > 0)
		{
			FUTF8ToTCHAR ActiveConv(reinterpret_cast<const ANSICHAR*>(ActiveUtf8Bytes.GetData()), ActiveUtf8Bytes.Num());
			Result.ActiveCode = FString::ConstructFromPtrSize(ActiveConv.Get(), ActiveConv.Length());
		}

		const auto ByteOffsetToTChar = [&ActiveUtf8Bytes](asUINT Offset) -> int32
		{
			const int32 Clamped = FMath::Clamp(static_cast<int32>(Offset), 0, ActiveUtf8Bytes.Num());
			return CountUtf16CodeUnitsInUtf8Slice(ActiveUtf8Bytes.GetData(), Clamped);
		};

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

	FAngelscriptUnrealDirectivePassResult RunUnrealDirectivePass(
		const FString& RawCode,
		const FString& LogicalSourceKey,
		const TMap<FString, bool>& PreprocessorFlags)
	{
		if (RawCode.IsEmpty())
		{
			return FAngelscriptUnrealDirectivePassResult();
		}
		const FTCHARToUTF8 Converted(*RawCode, RawCode.Len());
		FUtf8String Utf8 = Converted.Length() > 0
			? FUtf8String::ConstructFromPtrSize(reinterpret_cast<const UTF8CHAR*>(Converted.Get()), Converted.Length())
			: FUtf8String();
		return RunUnrealDirectivePassUtf8(MoveTemp(Utf8), LogicalSourceKey, PreprocessorFlags);
	}
}
