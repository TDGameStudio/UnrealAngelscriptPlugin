#pragma once

#include "CoreMinimal.h"

struct FAngelscriptEngine;

enum class EAngelscriptApiSearchKind : uint8
{
	All,
	Class,
	Method,
	Property,
	GlobalFunction,
	Enum,
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptApiSearchRequest
{
	FString Query;
	EAngelscriptApiSearchKind Kind = EAngelscriptApiSearchKind::All;
	FString OwnerType;
	int32 Limit = 30;
	int32 Offset = 0;
	int32 MaxOutputChars = 16384;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptApiSearchEntry
{
	EAngelscriptApiSearchKind Kind = EAngelscriptApiSearchKind::All;
	FString Owner;
	FString Namespace;
	FString Name;
	FString Declaration;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptApiSearchResult
{
	TArray<FAngelscriptApiSearchEntry> Entries;
	int32 TotalMatches = 0;
	bool bTruncated = false;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptApiSearch
{
	static FAngelscriptApiSearchResult Search(
		FAngelscriptEngine& Engine,
		const FAngelscriptApiSearchRequest& Request);

	static FString FormatResultText(const FAngelscriptApiSearchResult& Result);
};
