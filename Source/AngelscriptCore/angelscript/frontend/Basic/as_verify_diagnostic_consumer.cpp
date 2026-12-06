/*
   Maintained Unreal AngelScript fork — Clang-style inline diagnostic verifier consumer.
*/

#include "frontend/Basic/as_verify_diagnostic_consumer.h"

#include "Containers/StringConv.h"

BEGIN_AS_NAMESPACE

namespace VerifyDiagnosticPrivate
{
	static const TCHAR* SeverityLabel(asEDiagnosticSeverity Severity)
	{
		switch (Severity)
		{
		case asEDiagnosticSeverity::Error:
			return TEXT("error");
		case asEDiagnosticSeverity::Warning:
			return TEXT("warning");
		case asEDiagnosticSeverity::Note:
			return TEXT("note");
		case asEDiagnosticSeverity::Remark:
			return TEXT("remark");
		default:
			return TEXT("error");
		}
	}

	static bool TryParseSeverity(FStringView Token, asEDiagnosticSeverity& OutSeverity)
	{
		if (Token.Equals(TEXT("error"), ESearchCase::CaseSensitive))
		{
			OutSeverity = asEDiagnosticSeverity::Error;
			return true;
		}
		if (Token.Equals(TEXT("warning"), ESearchCase::CaseSensitive))
		{
			OutSeverity = asEDiagnosticSeverity::Warning;
			return true;
		}
		if (Token.Equals(TEXT("note"), ESearchCase::CaseSensitive))
		{
			OutSeverity = asEDiagnosticSeverity::Note;
			return true;
		}
		if (Token.Equals(TEXT("remark"), ESearchCase::CaseSensitive))
		{
			OutSeverity = asEDiagnosticSeverity::Remark;
			return true;
		}
		return false;
	}

	static int32 FindLineCommentStart(const FString& LineText)
	{
		bool bInDoubleQuote = false;
		bool bInSingleQuote = false;
		for (int32 i = 0; i + 1 < LineText.Len(); ++i)
		{
			const TCHAR Ch = LineText[i];
			if ((bInDoubleQuote || bInSingleQuote) && Ch == TEXT('\\'))
			{
				++i;
				continue;
			}
			if (!bInSingleQuote && Ch == TEXT('"'))
			{
				bInDoubleQuote = !bInDoubleQuote;
				continue;
			}
			if (!bInDoubleQuote && Ch == TEXT('\''))
			{
				bInSingleQuote = !bInSingleQuote;
				continue;
			}
			if (!bInDoubleQuote && !bInSingleQuote && Ch == TEXT('/') && LineText[i + 1] == TEXT('/'))
			{
				return i;
			}
		}
		return INDEX_NONE;
	}

	static void ParseLineExpectations(
		const FString& FileKey,
		asUINT LineNumber,
		const FString& LineText,
		const FString& Prefix,
		TArray<asSExpectedDiagnostic>& OutExpectations,
		bool& OutNoDiagnostics)
	{
		const int32 CommentIndex = FindLineCommentStart(LineText);
		if (CommentIndex == INDEX_NONE)
		{
			return;
		}

		const FString Comment = LineText.Mid(CommentIndex + 2);
		const FString NoDiagMarker = Prefix + TEXT("-no-diagnostics");
		if (Comment.Contains(NoDiagMarker, ESearchCase::CaseSensitive))
		{
			OutNoDiagnostics = true;
			return;
		}

		const FString DirectivePrefix = Prefix + TEXT("-");
		int32 SearchPos = 0;
		while (true)
		{
			const int32 Marker = Comment.Find(DirectivePrefix, ESearchCase::CaseSensitive, ESearchDir::FromStart, SearchPos);
			if (Marker == INDEX_NONE)
			{
				break;
			}

			int32 Cursor = Marker + DirectivePrefix.Len();
			int32 SevEnd = Cursor;
			while (SevEnd < Comment.Len() && FChar::IsAlpha(Comment[SevEnd]))
			{
				++SevEnd;
			}

			asEDiagnosticSeverity Severity = asEDiagnosticSeverity::Error;
			if (!TryParseSeverity(FStringView(*Comment + Cursor, SevEnd - Cursor), Severity))
			{
				SearchPos = SevEnd;
				continue;
			}
			Cursor = SevEnd;

			asUINT ExpectedID = 0;
			if (Cursor < Comment.Len() && Comment[Cursor] == TEXT('['))
			{
				const int32 CloseBracket = Comment.Find(TEXT("]"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Cursor + 1);
				if (CloseBracket != INDEX_NONE)
				{
					FString IdToken = Comment.Mid(Cursor + 1, CloseBracket - Cursor - 1).TrimStartAndEnd();
					if (IdToken.StartsWith(TEXT("AS"), ESearchCase::IgnoreCase))
					{
						IdToken.RightChopInline(2);
					}
					ExpectedID = static_cast<asUINT>(FCString::Atoi(*IdToken));
					Cursor = CloseBracket + 1;
				}
			}

			int32 TargetLine = static_cast<int32>(LineNumber);
			if (Cursor < Comment.Len() && Comment[Cursor] == TEXT('@'))
			{
				++Cursor;
				if (Cursor < Comment.Len() && (Comment[Cursor] == TEXT('+') || Comment[Cursor] == TEXT('-')))
				{
					const int32 Sign = Comment[Cursor] == TEXT('-') ? -1 : 1;
					++Cursor;
					int32 NumEnd = Cursor;
					while (NumEnd < Comment.Len() && FChar::IsDigit(Comment[NumEnd]))
					{
						++NumEnd;
					}
					const int32 Delta = FCString::Atoi(*Comment.Mid(Cursor, NumEnd - Cursor));
					TargetLine += Sign * Delta;
					Cursor = NumEnd;
				}
			}

			int32 RepeatCount = 1;
			{
				int32 CountCursor = Cursor;
				while (CountCursor < Comment.Len() && FChar::IsWhitespace(Comment[CountCursor]))
				{
					++CountCursor;
				}
				int32 CountEnd = CountCursor;
				while (CountEnd < Comment.Len() && FChar::IsDigit(Comment[CountEnd]))
				{
					++CountEnd;
				}
				if (CountEnd > CountCursor)
				{
					RepeatCount = FMath::Clamp(FCString::Atoi(*Comment.Mid(CountCursor, CountEnd - CountCursor)), 1, 64);
					Cursor = CountEnd;
				}
			}

			const int32 OpenBrace = Comment.Find(TEXT("{{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Cursor);
			if (OpenBrace == INDEX_NONE)
			{
				SearchPos = Cursor;
				continue;
			}
			const int32 CloseBrace = Comment.Find(TEXT("}}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, OpenBrace + 2);
			if (CloseBrace == INDEX_NONE)
			{
				break;
			}

			for (int32 RepeatIdx = 0; RepeatIdx < RepeatCount; ++RepeatIdx)
			{
				asSExpectedDiagnostic Expected;
				Expected.FileKey = FileKey;
				Expected.Line = static_cast<asUINT>(FMath::Max(1, TargetLine));
				Expected.Severity = Severity;
				Expected.ExpectedID = ExpectedID;
				Expected.MessageSubstring = Comment.Mid(OpenBrace + 2, CloseBrace - OpenBrace - 2);
				OutExpectations.Add(MoveTemp(Expected));
			}

			SearchPos = CloseBrace + 2;
		}
	}
}

void asCVerifyDiagnosticConsumer::Reset()
{
	Expectations.Reset();
	Mismatches.Reset();
	bExpectNoDiagnostics = false;
}

void asCVerifyDiagnosticConsumer::ParseExpectations(const asCSourceManager& Sources)
{
	const asUINT FileCount = Sources.GetFileCount();
	for (asUINT Index = 0; Index < FileCount; ++Index)
	{
		const asCSourceFileID FileID(Index + 1);
		FStringView FileKeyView;
		TConstArrayView<uint8> Bytes;
		if (!Sources.TryGetLogicalSourceKey(FileID, FileKeyView) || !Sources.TryGetBytes(FileID, Bytes))
		{
			continue;
		}

		const FString FileKey(FileKeyView);
		const FUTF8ToTCHAR Converted(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		const FString Content(Converted.Length(), Converted.Get());

		TArray<FString> Lines;
		Content.ParseIntoArrayLines(Lines, false);
		for (int32 LineIdx = 0; LineIdx < Lines.Num(); ++LineIdx)
		{
			VerifyDiagnosticPrivate::ParseLineExpectations(
				FileKey,
				static_cast<asUINT>(LineIdx + 1),
				Lines[LineIdx],
				Prefix,
				Expectations,
				bExpectNoDiagnostics);
		}
	}
}

void asCVerifyDiagnosticConsumer::HandleDiagnosticResult(const asCDiagnosticResult& Result)
{
	Reset();
	ParseExpectations(Result.GetSources());
	if (bRequireDirectives && !bExpectNoDiagnostics && Expectations.IsEmpty())
	{
		Mismatches.Add(FString::Printf(
			TEXT("no '%s-*' verification directives found in source"),
			*Prefix));
		return;
	}

	TArray<asSDiagnosticRecord> Observed;
	for (const asSDiagnosticGroup& Group : Result.GetVisibleGroups())
	{
		Observed.Add(Group.Primary);
		for (const asSDiagnosticRecord& Note : Group.Notes)
		{
			Observed.Add(Note);
		}
	}

	if (bExpectNoDiagnostics)
	{
		if (!Expectations.IsEmpty())
		{
			Mismatches.Add(TEXT("expected-no-diagnostics cannot be combined with expected-* directives"));
		}
		for (const asSDiagnosticRecord& Rec : Observed)
		{
			const asSDiagnosticCatalogDescriptor* Desc = asFindDiagnosticCatalog(Rec.DiagnosticID);
			const FString Msg = asCDiagnosticRenderer::Render(
				Desc ? FStringView(Desc->Format) : FStringView(TEXT("{0}")),
				Rec);
			Mismatches.Add(FString::Printf(
				TEXT("unexpected %s[AS%u]: %s"),
				VerifyDiagnosticPrivate::SeverityLabel(Rec.Severity),
				Rec.DiagnosticID,
				*Msg));
		}
		return;
	}

	for (const asSDiagnosticRecord& Rec : Observed)
	{
		const asSDiagnosticCatalogDescriptor* Desc = asFindDiagnosticCatalog(Rec.DiagnosticID);
		const FString Msg = asCDiagnosticRenderer::Render(
			Desc ? FStringView(Desc->Format) : FStringView(TEXT("{0}")),
			Rec);

		asSSourceLineColumn LineCol;
		const bool bHasLine = Rec.bHasLocation && Result.GetSources().TryGetLineColumn(Rec.PrimaryRange.Begin, LineCol);
		const asUINT ObservedLine = bHasLine ? LineCol.Line : 0;

		bool bMatched = false;
		for (asSExpectedDiagnostic& Exp : Expectations)
		{
			if (Exp.bMatched)
			{
				continue;
			}
			if (Exp.Severity != Rec.Severity)
			{
				continue;
			}
			if (Exp.ExpectedID != 0 && Exp.ExpectedID != Rec.DiagnosticID)
			{
				continue;
			}
			if (!Exp.FileKey.IsEmpty() && !Rec.StableSourceKey.IsEmpty()
				&& !Exp.FileKey.Equals(Rec.StableSourceKey, ESearchCase::CaseSensitive))
			{
				continue;
			}
			if (ObservedLine != Exp.Line)
			{
				continue;
			}
			if (!Exp.MessageSubstring.IsEmpty() && !Msg.Contains(Exp.MessageSubstring, ESearchCase::CaseSensitive))
			{
				continue;
			}

			Exp.bMatched = true;
			bMatched = true;
			break;
		}

		if (!bMatched)
		{
			Mismatches.Add(FString::Printf(
				TEXT("unexpected %s[AS%u] at %s:%u: %s"),
				VerifyDiagnosticPrivate::SeverityLabel(Rec.Severity),
				Rec.DiagnosticID,
				*Rec.StableSourceKey,
				ObservedLine,
				*Msg));
		}
	}

	for (const asSExpectedDiagnostic& Exp : Expectations)
	{
		if (!Exp.bMatched)
		{
			Mismatches.Add(FString::Printf(
				TEXT("missing expected %s%s at %s:%u: {{%s}}"),
				VerifyDiagnosticPrivate::SeverityLabel(Exp.Severity),
				Exp.ExpectedID != 0 ? *FString::Printf(TEXT("[AS%u]"), Exp.ExpectedID) : TEXT(""),
				*Exp.FileKey,
				Exp.Line,
				*Exp.MessageSubstring));
		}
	}
}

FString asCVerifyDiagnosticConsumer::FormatReport() const
{
	return FString::Join(Mismatches, TEXT("\n"));
}

END_AS_NAMESPACE
