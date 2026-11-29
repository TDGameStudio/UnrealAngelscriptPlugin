#pragma once

#include "Containers/Array.h"
#include "Containers/Map.h"
#include "Containers/StringConv.h"
#include "Containers/StringView.h"
#include "Containers/UnrealString.h"
#include "Containers/Utf8String.h"
#include "Templates/SharedPointer.h"

#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_identifier_table.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/Lexer/as_frontend_options.h"
#include "frontend/Lexer/as_preprocessor.h"
#include "frontend/Lexer/as_tokenizer.h"
#include "unreal/AngelscriptSource.h"

#include <initializer_list>

namespace AngelscriptCoreLexerTest
{
	struct FPreprocessorRun
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> SharedSources;
		AS_NAMESPACE_QUALIFIER asCSourceManager SourceManager;
		AS_NAMESPACE_QUALIFIER asCIdentifierTable IdentifierTable;
		AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics;
		AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
		TArray<AS_NAMESPACE_QUALIFIER asCToken> RawTokens;
		AS_NAMESPACE_QUALIFIER asSDirectiveProcessResult Result;
		TArray<AS_NAMESPACE_QUALIFIER asSDiagnosticRecord> DiagnosticRecords;

		static TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> MakeSourceList(
			FStringView VirtualPath,
			FStringView SourceText)
		{
			const FTCHARToUTF8 Converted(SourceText.GetData(), SourceText.Len());
			FUtf8String Body;
			if (Converted.Length() > 0)
			{
				Body.AppendChars(reinterpret_cast<const UTF8CHAR*>(Converted.Get()), Converted.Length());
			}
			TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
			Sources.Add(MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(FString(VirtualPath), MoveTemp(Body)));
			return Sources;
		}

		FPreprocessorRun(FStringView SourceText, TMap<FString, bool> Flags)
			: SharedSources(MakeSourceList(TEXTVIEW("/Angelscript/Game/Preprocessor.as"), SourceText))
			, SourceManager(SharedSources)
			, Diagnostics(SourceManager)
			, FileID(AS_NAMESPACE_QUALIFIER asCSourceFileID(1))
		{
			const FTCHARToUTF8 Converted(SourceText.GetData(), SourceText.Len());
			AS_NAMESPACE_QUALIFIER asCTokenizer Tokenizer(
				SourceManager,
				SourceManager.MakeRange(FileID, 0, static_cast<asUINT>(Converted.Length())),
				AS_NAMESPACE_QUALIFIER asSLexOptions(
					AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
					AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia),
				IdentifierTable,
				Diagnostics);
			for (;;)
			{
				AS_NAMESPACE_QUALIFIER asCToken Token;
				if (!Tokenizer.Lex(Token))
				{
					break;
				}
				RawTokens.Add(Token);
				if (Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile)
				{
					break;
				}
			}
			Tokenizer.FlushDiagnostics();

			const AS_NAMESPACE_QUALIFIER asCPreprocessorConfiguration Configuration(MoveTemp(Flags));
			AS_NAMESPACE_QUALIFIER asCPreprocessor Preprocessor(SourceManager, Configuration, Diagnostics);
			Result = Preprocessor.Process(MakeArrayView(RawTokens));

			AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Consumer;
			Diagnostics.EmitTo(Consumer);
			DiagnosticRecords.Append(Consumer.GetRecords());
		}

		FString GetActiveTokenProjection() const
		{
			FString Projection;
			for (const AS_NAMESPACE_QUALIFIER asCToken& Token : Result.ActiveTokens)
			{
				if (Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile
					|| AS_NAMESPACE_QUALIFIER asIsTrivia(Token.Kind))
				{
					continue;
				}
				TConstArrayView<uint8> Bytes;
				if (!SourceManager.TryGetBytes(Token.Range, Bytes))
				{
					return TEXT("<invalid-range>");
				}
				const FUTF8ToTCHAR Converted(
					reinterpret_cast<const ANSICHAR*>(Bytes.GetData()),
					Bytes.Num());
				if (!Projection.IsEmpty())
				{
					Projection += TEXT("|");
				}
				Projection.AppendChars(Converted.Get(), Converted.Length());
			}
			return Projection;
		}
	};

	inline TMap<FString, bool> MakeFlags(std::initializer_list<TPair<const TCHAR*, bool>> Values)
	{
		TMap<FString, bool> Result;
		for (const TPair<const TCHAR*, bool>& Value : Values)
		{
			Result.Add(Value.Key, Value.Value);
		}
		return Result;
	}
}
