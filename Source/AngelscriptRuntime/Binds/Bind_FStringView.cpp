#include "AngelscriptBinds.h"
#include "Containers/StringView.h"
#include "Containers/UnrealString.h"
#include "Misc/CString.h"

struct FAngelscriptStringViewBinds
{
	static void ConstructDefault(FStringView* Address)
	{
		new (Address) FStringView();
	}

	static void ConstructCopy(FStringView* Address, const FStringView& Other)
	{
		new (Address) FStringView(Other);
	}

	static void ConstructFromString(FStringView* Address, const FString& Other)
	{
		new (Address) FStringView(Other);
	}

	static int32 Len(const FStringView* Self)
	{
		return Self->Len();
	}

	static bool IsEmpty(const FStringView* Self)
	{
		return Self->IsEmpty();
	}

	static bool Equals(const FStringView* Self, const FStringView& Other, ESearchCase::Type SearchCase)
	{
		return Self->Equals(Other, SearchCase);
	}

	static bool OpEquals(const FStringView* Self, const FStringView& Other)
	{
		return Self->Equals(Other, ESearchCase::CaseSensitive);
	}

	static bool StartsWith(const FStringView* Self, const FStringView& Prefix, ESearchCase::Type SearchCase)
	{
		return Self->StartsWith(Prefix, SearchCase);
	}

	static bool EndsWith(const FStringView* Self, const FStringView& Suffix, ESearchCase::Type SearchCase)
	{
		return Self->EndsWith(Suffix, SearchCase);
	}

	static bool Contains(const FStringView* Self, const FStringView& SubStr, ESearchCase::Type SearchCase)
	{
		if (SubStr.IsEmpty()) return true;
		if (SubStr.Len() > Self->Len()) return false;
		const int32 MaxStart = Self->Len() - SubStr.Len();
		for (int32 i = 0; i <= MaxStart; ++i)
		{
			if (Self->Mid(i, SubStr.Len()).Equals(SubStr, SearchCase))
			{
				return true;
			}
		}
		return false;
	}

	static FStringView Left(const FStringView* Self, int32 Count)
	{
		return Self->Left(Count);
	}

	static FStringView Right(const FStringView* Self, int32 Count)
	{
		return Self->Right(Count);
	}

	static FStringView Mid(const FStringView* Self, int32 Position, int32 Count)
	{
		return Self->Mid(Position, Count);
	}

	static FString ToString(const FStringView* Self)
	{
		return FString(*Self);
	}
};

AS_FORCE_LINK const FAngelscriptBind Bind_FStringView_Type(
	TEXT("FStringView.Type"),
	EAngelscriptBindPhase::TypeDeclarations,
	[](FAngelscriptBinds& Binds)
	{
		FBindFlags Flags;
		Flags.bPOD = true;
		static_assert(sizeof(FStringView) == 16, "FStringView must be a 16-byte stack view");
		Binds.ValueClassForTarget<FStringView>("FStringView", Flags);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_FStringView_Functions(
	TEXT("FStringView.Functions"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		auto View_ = Binds.ExistingClassForTarget("FStringView");

		View_.Constructor("void f()", &FAngelscriptStringViewBinds::ConstructDefault, "FStringView", true).NoDiscard();
		View_.Constructor("void f(const FStringView& Other)", &FAngelscriptStringViewBinds::ConstructCopy, "FStringView", true).NoDiscard();
		View_.ImplicitConstructor("void f(const FString& Other)", &FAngelscriptStringViewBinds::ConstructFromString, "FStringView", true).NoDiscard();

		View_.Method("int32 Len() const no_discard", &FAngelscriptStringViewBinds::Len);
		View_.Method("bool IsEmpty() const no_discard", &FAngelscriptStringViewBinds::IsEmpty);
		View_.Method("bool Equals(const FStringView& Other, ESearchCase SearchCase = ESearchCase::IgnoreCase) const no_discard", &FAngelscriptStringViewBinds::Equals);
		View_.Method("bool Equals(const FString& Other, ESearchCase SearchCase = ESearchCase::IgnoreCase) const no_discard",
			+[](const FStringView* Self, const FString& Other, ESearchCase::Type SearchCase) -> bool { return Self->Equals(FStringView(Other), SearchCase); });
		View_.Method("bool opEquals(const FStringView& Other) const no_discard", &FAngelscriptStringViewBinds::OpEquals);
		View_.Method("bool StartsWith(const FStringView& Prefix, ESearchCase SearchCase = ESearchCase::IgnoreCase) const no_discard", &FAngelscriptStringViewBinds::StartsWith);
		View_.Method("bool StartsWith(const FString& Prefix, ESearchCase SearchCase = ESearchCase::IgnoreCase) const no_discard",
			+[](const FStringView* Self, const FString& Prefix, ESearchCase::Type SearchCase) -> bool { return Self->StartsWith(FStringView(Prefix), SearchCase); });
		View_.Method("bool EndsWith(const FStringView& Suffix, ESearchCase SearchCase = ESearchCase::IgnoreCase) const no_discard", &FAngelscriptStringViewBinds::EndsWith);
		View_.Method("bool EndsWith(const FString& Suffix, ESearchCase SearchCase = ESearchCase::IgnoreCase) const no_discard",
			+[](const FStringView* Self, const FString& Suffix, ESearchCase::Type SearchCase) -> bool { return Self->EndsWith(FStringView(Suffix), SearchCase); });
		View_.Method("bool Contains(const FStringView& SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase) const no_discard", &FAngelscriptStringViewBinds::Contains);
		View_.Method("bool Contains(const FString& SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase) const no_discard",
			+[](const FStringView* Self, const FString& SubStr, ESearchCase::Type SearchCase) -> bool { return FAngelscriptStringViewBinds::Contains(Self, FStringView(SubStr), SearchCase); });
		View_.Method("FStringView Left(int32 Count) const no_discard", &FAngelscriptStringViewBinds::Left);
		View_.Method("FStringView Right(int32 Count) const no_discard", &FAngelscriptStringViewBinds::Right);
		View_.Method("FStringView Mid(int32 Position, int32 Count = 2147483647) const no_discard", &FAngelscriptStringViewBinds::Mid);
		View_.Method("FString ToString() const no_discard", &FAngelscriptStringViewBinds::ToString);

		auto FString_ = Binds.ExistingClassForTarget("FString");
		FString_.Method("FStringView AsView() const no_discard", +[](const FString* Self) -> FStringView { return FStringView(*Self); });
		FString_.Method("FString& AppendView(const FStringView& View) accept_temporary_this", +[](FString* Self, const FStringView& View) -> FString& { Self->Append(View); return *Self; });
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FStringView() { return 1; } }
