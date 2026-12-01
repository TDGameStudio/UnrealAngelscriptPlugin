/*
   Maintained Unreal AngelScript fork — diagnostic presentation adapters.
*/

#include "frontend/Basic/as_diagnostic_renderer.h"
#include "frontend/Basic/as_diagnostics.h"

#include "Math/UnrealMathUtility.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

BEGIN_AS_NAMESPACE

namespace
	{
		const TCHAR* SeverityName(asEDiagnosticSeverity Severity)
		{
			switch (Severity)
			{
			case asEDiagnosticSeverity::Error: return TEXT("error");
			case asEDiagnosticSeverity::Warning: return TEXT("warning");
			case asEDiagnosticSeverity::Note: return TEXT("note");
			case asEDiagnosticSeverity::Remark: return TEXT("remark");
			default: return TEXT("error");
			}
		}

		FString ExpandTabs(FStringView Text)
		{
			FString Out;
			for (const TCHAR Char : Text)
			{
				if (Char == TEXT('\t'))
				{
					Out += TEXT("    ");
				}
				else
				{
					Out.AppendChar(Char);
				}
			}
			return Out;
		}

		FString DisplayBytes(TConstArrayView<uint8> Bytes)
		{
			FString Out;
			for (int32 Index = 0; Index < Bytes.Num(); )
			{
				const uint8 Byte = Bytes[Index];
				if (Byte == '\t')
				{
					Out += TEXT("    ");
					++Index;
					continue;
				}
				if (Byte == '\r' || Byte == '\n')
				{
					break;
				}
				if (Byte < 0x80)
				{
					Out.AppendChar(static_cast<TCHAR>(Byte));
					++Index;
					continue;
				}
				Out += FString::Printf(TEXT("\\x%02X"), Byte);
				++Index;
			}
			return Out;
		}

		bool LineBounds(TConstArrayView<uint8> FileBytes, asUINT Offset, asUINT& OutBegin, asUINT& OutEnd)
		{
			if (Offset > static_cast<asUINT>(FileBytes.Num()))
			{
				return false;
			}
			asUINT Begin = Offset;
			while (Begin > 0 && FileBytes[Begin - 1] != '\n')
			{
				--Begin;
			}
			asUINT End = Offset;
			while (End < static_cast<asUINT>(FileBytes.Num())
				&& FileBytes[End] != '\n'
				&& FileBytes[End] != '\r')
			{
				++End;
			}
			OutBegin = Begin;
			OutEnd = End;
			return true;
		}

		FString CaretLine(asUINT RangeBegin, asUINT RangeEnd, asUINT LineBegin, asUINT LineEnd)
		{
			const asUINT CaretStart = FMath::Clamp(RangeBegin, LineBegin, LineEnd);
			const asUINT CaretEnd = FMath::Max(CaretStart + 1, FMath::Min(RangeEnd, LineEnd));
			FString Caret;
			for (asUINT Index = LineBegin; Index < CaretStart; ++Index)
			{
				Caret.AppendChar(TEXT(' '));
			}
			Caret.AppendChar(TEXT('^'));
			for (asUINT Index = CaretStart + 1; Index < CaretEnd; ++Index)
			{
				Caret.AppendChar(TEXT('~'));
			}
			return Caret;
		}

		FString FormatRecord(
			const asCDiagnosticResult& Result,
			const asSDiagnosticRecord& Record,
			const TCHAR* KindOverride)
		{
			const asSDiagnosticCatalogDescriptor* Descriptor = asFindDiagnosticCatalog(Record.DiagnosticID);
			const FString Message = asCDiagnosticRenderer::Render(
				Descriptor ? FStringView(Descriptor->Format) : FStringView(TEXT("{0}")),
				Record);
			FString Header;
			if (Record.bHasLocation)
			{
				asSSourceLineColumn LineColumn;
				if (Result.GetSources().TryGetLineColumn(Record.PrimaryRange.Begin, LineColumn))
				{
					Header = FString::Printf(
						TEXT("%s:%u:%u: %s: %s"),
						*Record.StableSourceKey,
						LineColumn.Line,
						LineColumn.Column,
						KindOverride,
						*Message);
				}
				else
				{
					Header = FString::Printf(
						TEXT("%s: %s: %s"),
						*Record.StableSourceKey,
						KindOverride,
						*Message);
				}
			}
			else
			{
				Header = FString::Printf(TEXT("%s: %s"), KindOverride, *Message);
			}

			FString Text = Header;
			if (Record.bHasLocation)
			{
				TConstArrayView<uint8> FileBytes;
				if (Result.GetSources().TryGetBytes(Record.PrimaryRange.Begin.FileID, FileBytes))
				{
					asUINT LineBegin = 0;
					asUINT LineEnd = 0;
					if (LineBounds(FileBytes, Record.PrimaryRange.Begin.ByteOffset, LineBegin, LineEnd))
					{
						Text += TEXT("\n");
						Text += DisplayBytes(FileBytes.Slice(LineBegin, LineEnd - LineBegin));
						Text += TEXT("\n");
						Text += CaretLine(
							Record.PrimaryRange.Begin.ByteOffset,
							Record.PrimaryRange.End.ByteOffset,
							LineBegin,
							LineEnd);
					}
				}
			}
			return Text;
		}

		TSharedRef<FJsonObject> RecordJson(const asSDiagnosticRecord& Record)
		{
			TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
			Object->SetNumberField(TEXT("id"), Record.DiagnosticID);
			if (const asSDiagnosticCatalogDescriptor* Descriptor = asFindDiagnosticCatalog(Record.DiagnosticID))
			{
				Object->SetStringField(TEXT("name"), Descriptor->Name);
			}
			if (const TCHAR* Advice = asFindDiagnosticAdvice(Record.DiagnosticID))
			{
				Object->SetStringField(TEXT("advice"), Advice);
			}
			Object->SetStringField(TEXT("severity"), SeverityName(Record.Severity));
			if (Record.bHasLocation)
			{
				TSharedRef<FJsonObject> Location = MakeShared<FJsonObject>();
				Location->SetStringField(TEXT("file"), Record.StableSourceKey);
				Location->SetNumberField(TEXT("begin"), Record.PrimaryRange.Begin.ByteOffset);
				Location->SetNumberField(TEXT("end"), Record.PrimaryRange.End.ByteOffset);
				Object->SetObjectField(TEXT("location"), Location);
			}
			else
			{
				Object->SetField(TEXT("location"), MakeShared<FJsonValueNull>());
			}
			TArray<TSharedPtr<FJsonValue>> Arguments;
			for (const asSDiagnosticArgument& Argument : Record.Arguments)
			{
				TSharedRef<FJsonObject> ArgumentObject = MakeShared<FJsonObject>();
				ArgumentObject->SetNumberField(TEXT("kind"), static_cast<double>(Argument.Kind));
				ArgumentObject->SetStringField(TEXT("text"), Argument.ToDisplayString());
				if (Argument.Kind == asEDiagnosticArgumentKind::Signed)
				{
					ArgumentObject->SetStringField(
						TEXT("signed"),
						FString::Printf(TEXT("%lld"), static_cast<long long>(Argument.SignedValue)));
				}
				Arguments.Add(MakeShared<FJsonValueObject>(ArgumentObject));
			}
			Object->SetArrayField(TEXT("arguments"), Arguments);
			TArray<TSharedPtr<FJsonValue>> Highlights;
			for (const asCSourceRange& Range : Record.RelatedRanges)
			{
				TSharedRef<FJsonObject> Highlight = MakeShared<FJsonObject>();
				Highlight->SetNumberField(TEXT("begin"), Range.Begin.ByteOffset);
				Highlight->SetNumberField(TEXT("end"), Range.End.ByteOffset);
				Highlights.Add(MakeShared<FJsonValueObject>(Highlight));
			}
			Object->SetArrayField(TEXT("highlights"), Highlights);
			return Object;
		}
	}

FString asCDiagnosticRenderer::Render(FStringView Format, const asSDiagnosticRecord& Record)
{
	FString Result(Format);
	for (int32 Index = 0; Index < Record.Arguments.Num(); ++Index)
	{
		const FString Placeholder = FString::Printf(TEXT("{%d}"), Index);
		const FString Value = Record.Arguments[Index].ToDisplayString();
		Result.ReplaceInline(*Placeholder, *Value, ESearchCase::CaseSensitive);
	}
	return Result;
}

FString asCDiagnosticRenderer::SerializeStable(TConstArrayView<asSDiagnosticRecord> Records)
{
	FString Result;
	for (const asSDiagnosticRecord& Record : Records)
	{
		Result += FString::Printf(
			TEXT("%s|%u|%u|%u|%u|%s|%u"),
			*Record.StableSourceKey,
			Record.PrimaryRange.Begin.ByteOffset,
			Record.PrimaryRange.End.ByteOffset,
			static_cast<asUINT>(Record.Severity),
			Record.DiagnosticID,
			*Record.StableFragmentKey,
			Record.LocalSequence);
		for (const asSDiagnosticArgument& Argument : Record.Arguments)
		{
			Result += TEXT("|");
			Result += FString::Printf(TEXT("%u:"), static_cast<asUINT>(Argument.Kind));
			Result += Argument.ToDisplayString();
		}
		Result += TEXT("\n");
	}
		return Result;
	}

	FString asCDiagnosticRenderer::Format(const asCDiagnosticResult& Result, int32 GroupIndex) const
	{
		if (!Result.GetGroups().IsValidIndex(GroupIndex))
		{
			return {};
		}
		const asSDiagnosticGroup& Group = Result.GetGroups()[GroupIndex];
		FString Text = FormatRecord(Result, Group.Primary, SeverityName(Group.Primary.Severity));
		for (const asSDiagnosticRecord& Note : Group.Notes)
		{
			Text += TEXT("\n");
			Text += FormatRecord(Result, Note, TEXT("note"));
		}
		return Text;
	}

namespace DiagnosticClangFormatPrivate
{
	static int32 DecodeUtf8CodePoint(TConstArrayView<uint8> Bytes, int32 Index, uint32& OutCodePoint)
	{
		const uint8 B0 = Bytes[Index];
		if (B0 < 0x80)
		{
			OutCodePoint = B0;
			return 1;
		}
		if ((B0 & 0xE0) == 0xC0 && Index + 1 < Bytes.Num() && (Bytes[Index + 1] & 0xC0) == 0x80)
		{
			const uint32 Cp = ((uint32(B0 & 0x1F) << 6) | uint32(Bytes[Index + 1] & 0x3F));
			if (Cp >= 0x80)
			{
				OutCodePoint = Cp;
				return 2;
			}
		}
		if ((B0 & 0xF0) == 0xE0 && Index + 2 < Bytes.Num()
			&& (Bytes[Index + 1] & 0xC0) == 0x80 && (Bytes[Index + 2] & 0xC0) == 0x80)
		{
			const uint32 Cp = ((uint32(B0 & 0x0F) << 12)
				| (uint32(Bytes[Index + 1] & 0x3F) << 6)
				| uint32(Bytes[Index + 2] & 0x3F));
			if (Cp >= 0x800 && !(Cp >= 0xD800 && Cp <= 0xDFFF))
			{
				OutCodePoint = Cp;
				return 3;
			}
		}
		if ((B0 & 0xF8) == 0xF0 && Index + 3 < Bytes.Num()
			&& (Bytes[Index + 1] & 0xC0) == 0x80
			&& (Bytes[Index + 2] & 0xC0) == 0x80
			&& (Bytes[Index + 3] & 0xC0) == 0x80)
		{
			const uint32 Cp = ((uint32(B0 & 0x07) << 18)
				| (uint32(Bytes[Index + 1] & 0x3F) << 12)
				| (uint32(Bytes[Index + 2] & 0x3F) << 6)
				| uint32(Bytes[Index + 3] & 0x3F));
			if (Cp >= 0x10000 && Cp <= 0x10FFFF)
			{
				OutCodePoint = Cp;
				return 4;
			}
		}
		OutCodePoint = 0;
		return 0;
	}

	static int32 CodePointDisplayWidth(uint32 Cp)
	{
		if ((Cp >= 0x1100 && Cp <= 0x115F)
			|| (Cp >= 0x2E80 && Cp <= 0x9FFF)
			|| (Cp >= 0xAC00 && Cp <= 0xD7A3)
			|| (Cp >= 0xF900 && Cp <= 0xFAFF)
			|| (Cp >= 0xFE10 && Cp <= 0xFE6F)
			|| (Cp >= 0xFF00 && Cp <= 0xFF60)
			|| (Cp >= 0xFFE0 && Cp <= 0xFFE6)
			|| (Cp >= 0x1F300 && Cp <= 0x1FAFF))
		{
			return 2;
		}
		return 1;
	}

	static void AppendCodePoint(FString& Out, uint32 Cp)
	{
		if (Cp <= 0xFFFF)
		{
			Out.AppendChar(static_cast<TCHAR>(Cp));
			return;
		}
		const uint32 Adj = Cp - 0x10000;
		Out.AppendChar(static_cast<TCHAR>(0xD800 + (Adj >> 10)));
		Out.AppendChar(static_cast<TCHAR>(0xDC00 + (Adj & 0x3FF)));
	}

	struct FRenderedLine
	{
		FString DisplayText;
		TArray<int32> ByteToColumn;
		int32 TotalColumns = 0;
	};

	static FRenderedLine BuildRenderedLine(TConstArrayView<uint8> LineBytes, int32 TabWidth)
	{
		FRenderedLine Out;
		const int32 EffectiveTab = FMath::Max(1, TabWidth);
		Out.ByteToColumn.SetNum(LineBytes.Num() + 1);
		int32 Col = 0;

		for (int32 Index = 0; Index < LineBytes.Num(); )
		{
			const uint8 Byte = LineBytes[Index];
			if (Byte == '\t')
			{
				Out.ByteToColumn[Index] = Col;
				const int32 Spaces = EffectiveTab - (Col % EffectiveTab);
				for (int32 S = 0; S < Spaces; ++S)
				{
					Out.DisplayText.AppendChar(TEXT(' '));
				}
				Col += Spaces;
				++Index;
				continue;
			}
			if (Byte < 0x20 || Byte == 0x7F)
			{
				Out.ByteToColumn[Index] = Col;
				Out.DisplayText += FString::Printf(TEXT("\\x%02X"), Byte);
				Col += 4;
				++Index;
				continue;
			}

			uint32 Cp = 0;
			const int32 Len = DecodeUtf8CodePoint(LineBytes, Index, Cp);
			if (Len > 0)
			{
				for (int32 K = 0; K < Len; ++K)
				{
					Out.ByteToColumn[Index + K] = Col;
				}
				AppendCodePoint(Out.DisplayText, Cp);
				Col += CodePointDisplayWidth(Cp);
				Index += Len;
				continue;
			}

			Out.ByteToColumn[Index] = Col;
			Out.DisplayText += FString::Printf(TEXT("\\x%02X"), Byte);
			Col += 4;
			++Index;
		}

		Out.ByteToColumn[LineBytes.Num()] = Col;
		Out.TotalColumns = Col;
		return Out;
	}

	static FString Utf8BytesToString(TConstArrayView<uint8> Bytes)
	{
		if (Bytes.IsEmpty())
		{
			return {};
		}
		FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString(Conv.Length(), Conv.Get());
	}

	static FString FormatClangRecord(
		const asCDiagnosticResult& Result,
		const asSDiagnosticRecord& Record,
		const TArray<asSDiagnosticFixAlternative>* GroupFixes,
		const TCHAR* KindOverride,
		const asSDiagnosticRenderOptions& Options)
	{
		const asSDiagnosticCatalogDescriptor* Descriptor = asFindDiagnosticCatalog(Record.DiagnosticID);
		const FString Message = asCDiagnosticRenderer::Render(
			Descriptor ? FStringView(Descriptor->Format) : FStringView(TEXT("{0}")),
			Record);

		FString KindTag(KindOverride);
		if (Options.bShowDiagnosticCode && Record.DiagnosticID != 0)
		{
			KindTag += FString::Printf(TEXT("[AS%u]"), Record.DiagnosticID);
		}
		if (Options.bShowWarningGroup
			&& Descriptor != nullptr
			&& Descriptor->WarningGroup != asEDiagnosticWarningGroup::None
			&& Record.Severity != asEDiagnosticSeverity::Note)
		{
			const TCHAR* GroupName = asDiagnosticWarningGroupName(Descriptor->WarningGroup);
			if (GroupName != nullptr && GroupName[0] != TEXT('\0'))
			{
				KindTag += FString::Printf(TEXT("[-W%s]"), GroupName);
			}
		}

		asSPresumedLocation Presumed;
		const bool bHasPresumed = Record.bHasLocation
			&& Result.GetSources().TryGetPresumedLocation(Record.PrimaryRange.Begin, Presumed);
		const FString DisplayFile = bHasPresumed ? Presumed.FilePath : Record.StableSourceKey;

		FString Header;
		if (Record.bHasLocation)
		{
			if (bHasPresumed && Presumed.Line > 0)
			{
				Header = FString::Printf(
					TEXT("%s:%u:%u: %s: %s"),
					*DisplayFile,
					Presumed.Line,
					Presumed.Column,
					*KindTag,
					*Message);
			}
			else
			{
				Header = FString::Printf(
					TEXT("%s: %s: %s"),
					*DisplayFile,
					*KindTag,
					*Message);
			}
		}
		else
		{
			Header = FString::Printf(TEXT("%s: %s"), *KindTag, *Message);
		}

		if (!Record.bHasLocation)
		{
			return Header;
		}

		TConstArrayView<uint8> FileBytes;
		asUINT LineBegin = 0;
		asUINT LineEnd = 0;
		if (!Result.GetSources().TryGetBytes(Record.PrimaryRange.Begin.FileID, FileBytes)
			|| !LineBounds(FileBytes, Record.PrimaryRange.Begin.ByteOffset, LineBegin, LineEnd))
		{
			return Header;
		}

		const FRenderedLine Rendered = BuildRenderedLine(
			FileBytes.Slice(LineBegin, LineEnd - LineBegin),
			Options.TabWidth);

		const auto ByteToCol = [&Rendered, LineBegin, LineEnd](asUINT ByteOffset) -> int32
		{
			const asUINT Clamped = FMath::Clamp(ByteOffset, LineBegin, LineEnd);
			return Rendered.ByteToColumn[static_cast<int32>(Clamped - LineBegin)];
		};

		const int32 PrimaryStartCol = ByteToCol(Record.PrimaryRange.Begin.ByteOffset);
		int32 PrimaryEndCol = (Record.PrimaryRange.End.FileID == Record.PrimaryRange.Begin.FileID
			&& Record.PrimaryRange.End.ByteOffset > Record.PrimaryRange.Begin.ByteOffset)
			? ByteToCol(FMath::Min(Record.PrimaryRange.End.ByteOffset, LineEnd))
			: (PrimaryStartCol + 1);
		if (PrimaryEndCol <= PrimaryStartCol)
		{
			PrimaryEndCol = PrimaryStartCol + 1;
		}

		int32 MaxMarkerCol = PrimaryEndCol;
		TArray<TPair<int32, int32>> RelatedColRanges;
		if (Options.bShowRelatedRanges)
		{
			for (const asCSourceRange& Rel : Record.RelatedRanges)
			{
				if (Rel.Begin.FileID != Record.PrimaryRange.Begin.FileID)
				{
					continue;
				}
				if (Rel.End.ByteOffset <= LineBegin || Rel.Begin.ByteOffset >= LineEnd)
				{
					continue;
				}
				const int32 RelStart = ByteToCol(Rel.Begin.ByteOffset);
				int32 RelEnd = ByteToCol(Rel.End.ByteOffset);
				if (RelEnd <= RelStart)
				{
					RelEnd = RelStart + 1;
				}
				RelatedColRanges.Add(TPair<int32, int32>(RelStart, RelEnd));
				MaxMarkerCol = FMath::Max(MaxMarkerCol, RelEnd);
			}
		}

		TArray<TCHAR> MarkerBuffer;
		MarkerBuffer.Init(TEXT(' '), MaxMarkerCol);
		for (const TPair<int32, int32>& RelCols : RelatedColRanges)
		{
			for (int32 C = RelCols.Key; C < RelCols.Value; ++C)
			{
				MarkerBuffer[C] = TEXT('~');
			}
		}
		MarkerBuffer[PrimaryStartCol] = TEXT('^');
		for (int32 C = PrimaryStartCol + 1; C < PrimaryEndCol; ++C)
		{
			MarkerBuffer[C] = TEXT('~');
		}

		FString CaretText;
		CaretText.Reserve(MarkerBuffer.Num());
		for (const TCHAR Ch : MarkerBuffer)
		{
			CaretText.AppendChar(Ch);
		}

		FString LinePrefix;
		FString BlankPrefix;
		if (Options.bShowLineNumbers && bHasPresumed && Presumed.Line > 0)
		{
			const FString NumStr = FString::Printf(TEXT("%u"), Presumed.Line);
			const int32 GutterWidth = FMath::Max(4, NumStr.Len());
			LinePrefix = FString::Printf(TEXT("%*s | "), GutterWidth, *NumStr);
			BlankPrefix = FString::Printf(TEXT("%*s | "), GutterWidth, TEXT(""));
		}

		FString Out = Header;
		Out += TEXT("\n");
		Out += LinePrefix;
		Out += Rendered.DisplayText;
		Out += TEXT("\n");
		Out += BlankPrefix;
		Out += CaretText;

		if (Options.bShowFixIts)
		{
			TArray<asSDiagnosticFixIt> LineFixIts;
			for (const asSDiagnosticFixIt& FixIt : Record.FixIts)
			{
				if (FixIt.Range.Begin.FileID == Record.PrimaryRange.Begin.FileID
					&& FixIt.Range.Begin.ByteOffset >= LineBegin
					&& FixIt.Range.Begin.ByteOffset <= LineEnd)
				{
					LineFixIts.Add(FixIt);
				}
			}
			if (LineFixIts.IsEmpty() && GroupFixes != nullptr)
			{
				for (const asSDiagnosticFixAlternative& Alt : *GroupFixes)
				{
					for (const asSDiagnosticFixIt& FixIt : Alt.Edits)
					{
						if (FixIt.Range.Begin.FileID == Record.PrimaryRange.Begin.FileID
							&& FixIt.Range.Begin.ByteOffset >= LineBegin
							&& FixIt.Range.Begin.ByteOffset <= LineEnd)
						{
							LineFixIts.Add(FixIt);
						}
					}
					for (const asSSourceEdit& Edit : Alt.SourceEdits)
					{
						if (Edit.Range.Begin.FileID == Record.PrimaryRange.Begin.FileID
							&& Edit.Range.Begin.ByteOffset >= LineBegin
							&& Edit.Range.Begin.ByteOffset <= LineEnd
							&& !Edit.ReplacementUtf8.IsEmpty())
						{
							asSDiagnosticFixIt Synthetic;
							Synthetic.Range = Edit.Range;
							Synthetic.ReplacementUtf8 = Edit.ReplacementUtf8;
							LineFixIts.Add(MoveTemp(Synthetic));
						}
					}
					if (!LineFixIts.IsEmpty())
					{
						break;
					}
				}
			}

			if (!LineFixIts.IsEmpty())
			{
				const asSDiagnosticFixIt& FirstFix = LineFixIts[0];
				const FString Replacement = Utf8BytesToString(FirstFix.ReplacementUtf8);
				if (!Replacement.IsEmpty() && !Replacement.Contains(TEXT("\n")))
				{
					const int32 FixCol = ByteToCol(FirstFix.Range.Begin.ByteOffset);
					FString FixLine;
					for (int32 C = 0; C < FixCol; ++C)
					{
						FixLine.AppendChar(TEXT(' '));
					}
					FixLine += Replacement;
					Out += TEXT("\n");
					Out += BlankPrefix;
					Out += FixLine;
				}
			}
		}

		if (Options.bShowAdvice && Record.Severity != asEDiagnosticSeverity::Note)
		{
			if (const TCHAR* Advice = asFindDiagnosticAdvice(Record.DiagnosticID))
			{
				Out += TEXT("\n");
				Out += BlankPrefix;
				Out += TEXT("help: ");
				Out += Advice;
			}
		}

		return Out;
	}
}

	FString asCDiagnosticRenderer::FormatClang(
		const asCDiagnosticResult& Result,
		int32 VisibleGroupIndex,
		const asSDiagnosticRenderOptions& Options) const
	{
		const TConstArrayView<asSDiagnosticGroup> Visible = Result.GetVisibleGroups();
		if (!Visible.IsValidIndex(VisibleGroupIndex))
		{
			return {};
		}
		const asSDiagnosticGroup& Group = Visible[VisibleGroupIndex];
		FString Text = DiagnosticClangFormatPrivate::FormatClangRecord(
			Result,
			Group.Primary,
			&Group.Fixes,
			SeverityName(Group.Primary.Severity),
			Options);
		for (const asSDiagnosticRecord& Note : Group.Notes)
		{
			Text += TEXT("\n");
			Text += DiagnosticClangFormatPrivate::FormatClangRecord(
				Result,
				Note,
				nullptr,
				TEXT("note"),
				Options);
		}
		return Text;
	}

	FString asCDiagnosticRenderer::FormatAllClang(
		const asCDiagnosticResult& Result,
		const asSDiagnosticRenderOptions& Options) const
	{
		const TConstArrayView<asSDiagnosticGroup> Visible = Result.GetVisibleGroups();
		FString Out;
		for (int32 Index = 0; Index < Visible.Num(); ++Index)
		{
			if (Index > 0)
			{
				Out += TEXT("\n");
			}
			Out += FormatClang(Result, Index, Options);
		}
		return Out;
	}

	FString asCDiagnosticRenderer::SerializeJson(const asCDiagnosticResult& Result) const
	{
		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetStringField(TEXT("version"), TEXT("diagnostic-v1"));
		Root->SetBoolField(TEXT("languageFailure"), Result.HasLanguageFailure());
		Root->SetBoolField(TEXT("truncated"), Result.IsTruncated());
		TArray<TSharedPtr<FJsonValue>> Groups;
		for (const asSDiagnosticGroup& Group : Result.GetGroups())
		{
			TSharedRef<FJsonObject> GroupObject = RecordJson(Group.Primary);
			TArray<TSharedPtr<FJsonValue>> Notes;
			for (const asSDiagnosticRecord& Note : Group.Notes)
			{
				Notes.Add(MakeShared<FJsonValueObject>(RecordJson(Note)));
			}
			GroupObject->SetArrayField(TEXT("notes"), Notes);
			TArray<TSharedPtr<FJsonValue>> Fixes;
			for (const asSDiagnosticFixAlternative& Fix : Group.Fixes)
			{
				TSharedRef<FJsonObject> FixObject = MakeShared<FJsonObject>();
				FixObject->SetStringField(TEXT("title"), Fix.Title);
				TArray<TSharedPtr<FJsonValue>> Edits;
				for (const asSSourceEdit& Edit : Fix.SourceEdits)
				{
					TSharedRef<FJsonObject> EditObject = MakeShared<FJsonObject>();
					EditObject->SetStringField(TEXT("file"), Edit.LogicalSourceKey);
					EditObject->SetStringField(
						TEXT("revision"),
						FString::Printf(TEXT("%llu"), static_cast<unsigned long long>(Edit.ExpectedRevision)));
					EditObject->SetNumberField(TEXT("begin"), Edit.Range.Begin.ByteOffset);
					EditObject->SetNumberField(TEXT("end"), Edit.Range.End.ByteOffset);
					FString Replacement;
					for (const uint8 Byte : Edit.ReplacementUtf8)
					{
						Replacement += FString::Printf(TEXT("%02X"), Byte);
					}
					EditObject->SetStringField(TEXT("replacement"), Replacement);
					Edits.Add(MakeShared<FJsonValueObject>(EditObject));
				}
				FixObject->SetArrayField(TEXT("edits"), Edits);
				Fixes.Add(MakeShared<FJsonValueObject>(FixObject));
			}
			GroupObject->SetArrayField(TEXT("fixes"), Fixes);
			Groups.Add(MakeShared<FJsonValueObject>(GroupObject));
		}
		Root->SetArrayField(TEXT("groups"), Groups);
		FString Output;
		const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
			TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Output);
		FJsonSerializer::Serialize(Root, Writer);
		return Output;
	}

END_AS_NAMESPACE
