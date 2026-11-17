#pragma once

#include "UObject/Class.h"

/** Metadata is absent in targets built with WITH_METADATA=0. Runtime reflection
 * flags remain available; callers must not require editor metadata APIs. */
struct FAngelscriptReflectionMetadata
{
	static const FString* Find(const UField* Field, const TCHAR* Key)
	{
#if WITH_METADATA
		return Field->FindMetaData(Key);
#else
		return nullptr;
#endif
	}

	static bool Has(const UField* Field, const TCHAR* Key)
	{
		return Find(Field, Key) != nullptr;
	}

	static FString Get(const UField* Field, const TCHAR* Key)
	{
		const FString* Value = Find(Field, Key);
		return Value ? *Value : FString();
	}

	static bool GetBool(const UField* Field, const TCHAR* Key)
	{
		const FString* Value = Find(Field, Key);
		return Value && Value->Equals(TEXT("true"), ESearchCase::IgnoreCase);
	}
};
