#pragma once

#include "Containers/Map.h"
#include "Containers/Set.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "String/Find.h"

namespace AngelscriptTest::Generate::TestSupport
{
inline FString GoldPath(const TCHAR* Relative)
{
	const FString FromBase = FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPlatformProcess::BaseDir(),
		TEXT("../../../Plugins/Angelscript/Source/AngelscriptTest/FrameworkTests/Gold"),
		Relative));
	if (FPaths::FileExists(FromBase))
	{
		return FromBase;
	}
	return FPaths::Combine(
		FPaths::ProjectPluginsDir(),
		TEXT("Angelscript/Source/AngelscriptTest/FrameworkTests/Gold"),
		Relative);
}

inline FString LoadGold(const TCHAR* Relative)
{
	FString Gold;
	FFileHelper::LoadFileToString(Gold, *GoldPath(Relative));
	// Git checkouts can use CRLF; generated source uses canonical LF.
	Gold.ReplaceInline(TEXT("\r\n"), TEXT("\n"), ESearchCase::CaseSensitive);
	return Gold;
}

inline int32 CountOccurrences(const FString& Haystack, const FString& Needle)
{
	int32 Count = 0;
	for (int32 SearchFrom = 0;
		(SearchFrom = Haystack.Find(Needle, ESearchCase::CaseSensitive, ESearchDir::FromStart, SearchFrom)) != INDEX_NONE;
		++SearchFrom)
	{
		++Count;
	}
	return Count;
}

inline bool HasTrailingWhitespace(const FString& Source)
{
	for (int32 Index = 0; Index < Source.Len(); ++Index)
	{
		if ((Source[Index] == TEXT(' ') || Source[Index] == TEXT('\t'))
			&& Index + 1 < Source.Len()
			&& (Source[Index + 1] == TEXT('\n') || Source[Index + 1] == TEXT('\r')))
		{
			return true;
		}
	}
	return Source.EndsWith(TEXT(" ")) || Source.EndsWith(TEXT("\t"));
}

inline bool ExtractFunction(const FString& Source, const FString& FunctionName, FString& OutBody)
{
	const FString Header = FString::Printf(TEXT("int %s()"), *FunctionName);
	int32 Start = INDEX_NONE;
	if (Source.StartsWith(Header))
	{
		Start = 0;
	}
	else
	{
		const FString Anchored = TEXT("\n") + Header;
		const int32 Found = Source.Find(Anchored, ESearchCase::CaseSensitive);
		if (Found == INDEX_NONE)
		{
			return false;
		}
		Start = Found + 1;
	}

	const int32 Open = Source.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Start);
	if (Open == INDEX_NONE)
	{
		return false;
	}
	int32 Depth = 0;
	int32 Close = INDEX_NONE;
	for (int32 Index = Open; Index < Source.Len(); ++Index)
	{
		if (Source[Index] == TEXT('{'))
		{
			++Depth;
		}
		else if (Source[Index] == TEXT('}'))
		{
			--Depth;
			if (Depth == 0)
			{
				Close = Index;
				break;
			}
		}
	}
	if (Close == INDEX_NONE)
	{
		return false;
	}
	OutBody = Source.Mid(Start, Close + 1 - Start);
	return true;
}

inline TMap<FStringView, FStringView> IndexEntryFunctions(const FString& Source)
{
	TMap<FStringView, FStringView> Index;
	const TCHAR* const Data = *Source;
	const int32 Len = Source.Len();
	int32 Pos = 0;
	while (Pos < Len)
	{
		if (Pos + 6 < Len
			&& Data[Pos] == TEXT('i') && Data[Pos + 1] == TEXT('n') && Data[Pos + 2] == TEXT('t') && Data[Pos + 3] == TEXT(' '))
		{
			const int32 NameStart = Pos + 4;
			int32 Cursor = NameStart;
			while (Cursor < Len && Data[Cursor] != TEXT('(') && Data[Cursor] != TEXT('\n'))
			{
				++Cursor;
			}
			if (Cursor > NameStart && Cursor + 1 < Len && Data[Cursor] == TEXT('(') && Data[Cursor + 1] == TEXT(')'))
			{
				const FStringView Name(Data + NameStart, Cursor - NameStart);
				int32 Open = Cursor + 2;
				while (Open < Len && Data[Open] != TEXT('{'))
				{
					++Open;
				}
				if (Open < Len)
				{
					int32 Depth = 0;
					int32 Close = INDEX_NONE;
					for (int32 I = Open; I < Len; ++I)
					{
						if (Data[I] == TEXT('{')) { ++Depth; }
						else if (Data[I] == TEXT('}'))
						{
							if (--Depth == 0) { Close = I; break; }
						}
					}
					if (Close != INDEX_NONE)
					{
						Index.Emplace(Name, FStringView(Data + Pos, Close + 1 - Pos));
						Pos = Close + 1;
						while (Pos < Len && Data[Pos] != TEXT('\n')) { ++Pos; }
						if (Pos < Len) { ++Pos; }
						continue;
					}
				}
			}
		}
		while (Pos < Len && Data[Pos] != TEXT('\n')) { ++Pos; }
		if (Pos < Len) { ++Pos; }
	}
	return Index;
}

inline TSet<FStringView> IndexDumpCaseComments(const FString& Dump)
{
	TSet<FStringView> CaseIds;
	const TCHAR* const Data = *Dump;
	const int32 Len = Dump.Len();
	constexpr int32 PrefixLen = 9; // "// Case: "
	int32 Pos = 0;
	while (Pos < Len)
	{
		int32 LineEnd = Pos;
		while (LineEnd < Len && Data[LineEnd] != TEXT('\n')) { ++LineEnd; }
		if (LineEnd - Pos > PrefixLen && FCString::Strncmp(Data + Pos, TEXT("// Case: "), PrefixLen) == 0)
		{
			CaseIds.Add(FStringView(Data + Pos + PrefixLen, LineEnd - (Pos + PrefixLen)));
		}
		Pos = LineEnd + 1;
	}
	return CaseIds;
}

inline bool ViewContains(const FStringView Haystack, const FStringView Needle)
{
	return UE::String::FindFirst(Haystack, Needle, ESearchCase::CaseSensitive) != INDEX_NONE;
}
}
