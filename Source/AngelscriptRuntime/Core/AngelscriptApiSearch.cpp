#include "Core/AngelscriptApiSearch.h"

#include "Core/AngelscriptEngine.h"

#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "EndAngelscriptHeaders.h"

namespace AngelscriptApiSearch_Private
{
	static bool MatchesQuery(const FString& Candidate, const FString& Query)
	{
		if (Query.IsEmpty())
		{
			return true;
		}
		return Candidate.Contains(Query, ESearchCase::IgnoreCase);
	}

	static const TCHAR* KindLabel(EAngelscriptApiSearchKind Kind)
	{
		switch (Kind)
		{
			case EAngelscriptApiSearchKind::Class: return TEXT("class");
			case EAngelscriptApiSearchKind::Method: return TEXT("method");
			case EAngelscriptApiSearchKind::Property: return TEXT("property");
			case EAngelscriptApiSearchKind::GlobalFunction: return TEXT("function");
			case EAngelscriptApiSearchKind::Enum: return TEXT("enum");
			default: return TEXT("symbol");
		}
	}
}

FAngelscriptApiSearchResult FAngelscriptApiSearch::Search(
	FAngelscriptEngine& Engine,
	const FAngelscriptApiSearchRequest& Request)
{
	using namespace AngelscriptApiSearch_Private;

	FAngelscriptApiSearchResult Result;
	asIScriptEngine* const ScriptEngine = Engine.GetScriptEngine();
	if (ScriptEngine == nullptr)
	{
		return Result;
	}

	const int32 Limit = FMath::Clamp(Request.Limit, 1, 500);
	const int32 Offset = FMath::Max(0, Request.Offset);
	const int32 MaxChars = FMath::Clamp(Request.MaxOutputChars, 256, 262144);
	int32 AccumulatedChars = 0;
	TSet<FString> SeenKeys;

	auto TryAdd = [&](FAngelscriptApiSearchEntry&& Entry)
	{
		const FString DedupKey = FString::Printf(
			TEXT("%d|%s|%s"),
			static_cast<int32>(Entry.Kind),
			*Entry.Namespace,
			*Entry.Declaration);
		if (SeenKeys.Contains(DedupKey))
		{
			return;
		}
		SeenKeys.Add(DedupKey);

		const int32 MatchIdx = Result.TotalMatches++;
		if (MatchIdx < Offset)
		{
			return;
		}
		if (Result.Entries.Num() >= Limit)
		{
			Result.bTruncated = true;
			return;
		}
		const int32 EntryChars = Entry.Declaration.Len() + Entry.Owner.Len() + 16;
		if (AccumulatedChars + EntryChars > MaxChars && !Result.Entries.IsEmpty())
		{
			Result.bTruncated = true;
			return;
		}
		AccumulatedChars += EntryChars;
		Result.Entries.Add(MoveTemp(Entry));
	};

	const bool bWantClasses = Request.Kind == EAngelscriptApiSearchKind::All || Request.Kind == EAngelscriptApiSearchKind::Class;
	const bool bWantMethods = Request.Kind == EAngelscriptApiSearchKind::All || Request.Kind == EAngelscriptApiSearchKind::Method;
	const bool bWantProps = Request.Kind == EAngelscriptApiSearchKind::All || Request.Kind == EAngelscriptApiSearchKind::Property;
	const bool bWantGlobals = (Request.Kind == EAngelscriptApiSearchKind::All || Request.Kind == EAngelscriptApiSearchKind::GlobalFunction)
		&& Request.OwnerType.IsEmpty();
	const bool bWantEnums = (Request.Kind == EAngelscriptApiSearchKind::All || Request.Kind == EAngelscriptApiSearchKind::Enum)
		&& Request.OwnerType.IsEmpty();

	if (bWantClasses || bWantMethods || bWantProps)
	{
		const asUINT TypeCount = ScriptEngine->GetObjectTypeCount();
		for (asUINT i = 0; i < TypeCount; ++i)
		{
			asITypeInfo* const TypeInfo = ScriptEngine->GetObjectTypeByIndex(i);
			if (TypeInfo == nullptr)
			{
				continue;
			}
			const FString TypeName = UTF8_TO_TCHAR(TypeInfo->GetName());
			const FString TypeNs = TypeInfo->GetNamespace() != nullptr ? UTF8_TO_TCHAR(TypeInfo->GetNamespace()) : FString();
			if (!Request.OwnerType.IsEmpty() && !TypeName.Equals(Request.OwnerType, ESearchCase::IgnoreCase))
			{
				continue;
			}

			if (bWantClasses && MatchesQuery(TypeName, Request.Query))
			{
				FAngelscriptApiSearchEntry Entry;
				Entry.Kind = EAngelscriptApiSearchKind::Class;
				Entry.Namespace = TypeNs;
				Entry.Name = TypeName;
				Entry.Declaration = TypeNs.IsEmpty()
					? FString::Printf(TEXT("type %s"), *TypeName)
					: FString::Printf(TEXT("type %s::%s"), *TypeNs, *TypeName);
				TryAdd(MoveTemp(Entry));
			}

			if (bWantMethods)
			{
				const asUINT MethodCount = TypeInfo->GetMethodCount();
				for (asUINT m = 0; m < MethodCount; ++m)
				{
					asIScriptFunction* const Fn = TypeInfo->GetMethodByIndex(m);
					if (Fn == nullptr)
					{
						continue;
					}
					const FString FnName = UTF8_TO_TCHAR(Fn->GetName());
					const FString Decl = UTF8_TO_TCHAR(Fn->GetDeclaration(true, true, true));
					if (MatchesQuery(FnName, Request.Query) || MatchesQuery(Decl, Request.Query))
					{
						FAngelscriptApiSearchEntry Entry;
						Entry.Kind = EAngelscriptApiSearchKind::Method;
						Entry.Owner = TypeName;
						Entry.Namespace = TypeNs;
						Entry.Name = FnName;
						Entry.Declaration = Decl;
						TryAdd(MoveTemp(Entry));
					}
				}
			}

			if (bWantProps)
			{
				const asUINT PropCount = TypeInfo->GetPropertyCount();
				for (asUINT p = 0; p < PropCount; ++p)
				{
					const char* PropNameRaw = nullptr;
					if (TypeInfo->GetProperty(p, &PropNameRaw) < 0 || PropNameRaw == nullptr)
					{
						continue;
					}
					const FString PropName = UTF8_TO_TCHAR(PropNameRaw);
					const FString Decl = UTF8_TO_TCHAR(TypeInfo->GetPropertyDeclaration(p, true));
					if (MatchesQuery(PropName, Request.Query) || MatchesQuery(Decl, Request.Query))
					{
						FAngelscriptApiSearchEntry Entry;
						Entry.Kind = EAngelscriptApiSearchKind::Property;
						Entry.Owner = TypeName;
						Entry.Namespace = TypeNs;
						Entry.Name = PropName;
						Entry.Declaration = FString::Printf(TEXT("%s::%s"), *TypeName, *Decl);
						TryAdd(MoveTemp(Entry));
					}
				}
			}
		}
	}

	if (bWantGlobals)
	{
		const asUINT FnCount = ScriptEngine->GetGlobalFunctionCount();
		for (asUINT i = 0; i < FnCount; ++i)
		{
			asIScriptFunction* const Fn = ScriptEngine->GetGlobalFunctionByIndex(i);
			if (Fn == nullptr)
			{
				continue;
			}
			const FString FnName = UTF8_TO_TCHAR(Fn->GetName());
			const FString FnNs = Fn->GetNamespace() != nullptr ? UTF8_TO_TCHAR(Fn->GetNamespace()) : FString();
			const FString Decl = UTF8_TO_TCHAR(Fn->GetDeclaration(true, true, true));
			if (MatchesQuery(FnName, Request.Query) || MatchesQuery(Decl, Request.Query))
			{
				FAngelscriptApiSearchEntry Entry;
				Entry.Kind = EAngelscriptApiSearchKind::GlobalFunction;
				Entry.Namespace = FnNs;
				Entry.Name = FnName;
				Entry.Declaration = Decl;
				TryAdd(MoveTemp(Entry));
			}
		}
	}

	if (bWantEnums)
	{
		const asUINT EnumCount = ScriptEngine->GetEnumCount();
		for (asUINT i = 0; i < EnumCount; ++i)
		{
			asITypeInfo* const EnumType = ScriptEngine->GetEnumByIndex(i);
			if (EnumType == nullptr)
			{
				continue;
			}
			const FString EnumName = UTF8_TO_TCHAR(EnumType->GetName());
			const FString EnumNs = EnumType->GetNamespace() != nullptr ? UTF8_TO_TCHAR(EnumType->GetNamespace()) : FString();
			if (MatchesQuery(EnumName, Request.Query))
			{
				FAngelscriptApiSearchEntry Entry;
				Entry.Kind = EAngelscriptApiSearchKind::Enum;
				Entry.Namespace = EnumNs;
				Entry.Name = EnumName;
				Entry.Declaration = EnumNs.IsEmpty()
					? FString::Printf(TEXT("enum %s"), *EnumName)
					: FString::Printf(TEXT("enum %s::%s"), *EnumNs, *EnumName);
				TryAdd(MoveTemp(Entry));
			}
		}
	}

	// Also scan loaded AngelScript modules (excluding transient Immediate snippet modules) so AS-extended namespaces are discoverable
	const asUINT ModuleCount = ScriptEngine->GetModuleCount();
	for (asUINT m = 0; m < ModuleCount; ++m)
	{
		asIScriptModule* const Mod = ScriptEngine->GetModuleByIndex(m);
		if (Mod == nullptr || Mod->GetName() == nullptr)
		{
			continue;
		}

		const FString ModName = UTF8_TO_TCHAR(Mod->GetName());
		if (ModName.StartsWith(TEXT("Immediate.")) || ModName.StartsWith(TEXT("Immediate/"))
			|| ModName.Contains(TEXT(".Immediate.")) || ModName.Contains(TEXT("/Immediate/")))
		{
			continue;
		}

		if (bWantGlobals)
		{
			const asUINT ModFnCount = Mod->GetFunctionCount();
			for (asUINT f = 0; f < ModFnCount; ++f)
			{
				asIScriptFunction* const Fn = Mod->GetFunctionByIndex(f);
				if (Fn == nullptr || Fn->GetObjectType() != nullptr)
				{
					continue;
				}
				const FString FnName = UTF8_TO_TCHAR(Fn->GetName());
				const FString FnNs = Fn->GetNamespace() != nullptr ? UTF8_TO_TCHAR(Fn->GetNamespace()) : FString();
				const FString Decl = UTF8_TO_TCHAR(Fn->GetDeclaration(true, true, true));
				if (MatchesQuery(FnName, Request.Query) || MatchesQuery(Decl, Request.Query))
				{
					FAngelscriptApiSearchEntry Entry;
					Entry.Kind = EAngelscriptApiSearchKind::GlobalFunction;
					Entry.Namespace = FnNs;
					Entry.Name = FnName;
					Entry.Declaration = Decl;
					TryAdd(MoveTemp(Entry));
				}
			}
		}

		if (bWantClasses || bWantMethods || bWantProps)
		{
			const asUINT ModTypeCount = Mod->GetObjectTypeCount();
			for (asUINT t = 0; t < ModTypeCount; ++t)
			{
				asITypeInfo* const TypeInfo = Mod->GetObjectTypeByIndex(t);
				if (TypeInfo == nullptr)
				{
					continue;
				}
				const FString TypeName = UTF8_TO_TCHAR(TypeInfo->GetName());
				const FString TypeNs = TypeInfo->GetNamespace() != nullptr ? UTF8_TO_TCHAR(TypeInfo->GetNamespace()) : FString();
				if (!Request.OwnerType.IsEmpty() && !TypeName.Equals(Request.OwnerType, ESearchCase::IgnoreCase))
				{
					continue;
				}
				if (bWantClasses && MatchesQuery(TypeName, Request.Query))
				{
					FAngelscriptApiSearchEntry Entry;
					Entry.Kind = EAngelscriptApiSearchKind::Class;
					Entry.Namespace = TypeNs;
					Entry.Name = TypeName;
					Entry.Declaration = TypeNs.IsEmpty()
						? FString::Printf(TEXT("type %s"), *TypeName)
						: FString::Printf(TEXT("type %s::%s"), *TypeNs, *TypeName);
					TryAdd(MoveTemp(Entry));
				}
			}
		}

		if (bWantEnums)
		{
			const asUINT ModEnumCount = Mod->GetEnumCount();
			for (asUINT e = 0; e < ModEnumCount; ++e)
			{
				asITypeInfo* const EnumType = Mod->GetEnumByIndex(e);
				if (EnumType == nullptr)
				{
					continue;
				}
				const FString EnumName = UTF8_TO_TCHAR(EnumType->GetName());
				const FString EnumNs = EnumType->GetNamespace() != nullptr ? UTF8_TO_TCHAR(EnumType->GetNamespace()) : FString();
				if (MatchesQuery(EnumName, Request.Query))
				{
					FAngelscriptApiSearchEntry Entry;
					Entry.Kind = EAngelscriptApiSearchKind::Enum;
					Entry.Namespace = EnumNs;
					Entry.Name = EnumName;
					Entry.Declaration = EnumNs.IsEmpty()
						? FString::Printf(TEXT("enum %s"), *EnumName)
						: FString::Printf(TEXT("enum %s::%s"), *EnumNs, *EnumName);
					TryAdd(MoveTemp(Entry));
				}
			}
		}
	}

	return Result;
}

FString FAngelscriptApiSearch::FormatResultText(const FAngelscriptApiSearchResult& Result)
{
	using namespace AngelscriptApiSearch_Private;

	FString Out;
	Out.Reserve(1024);
	Out += FString::Printf(TEXT("Matches: %d (showing %d%s)\n"),
		Result.TotalMatches,
		Result.Entries.Num(),
		Result.bTruncated ? TEXT(", truncated") : TEXT(""));
	for (const FAngelscriptApiSearchEntry& Entry : Result.Entries)
	{
		Out += FString::Printf(TEXT("[%s] %s\n"), KindLabel(Entry.Kind), *Entry.Declaration);
	}
	return Out;
}
