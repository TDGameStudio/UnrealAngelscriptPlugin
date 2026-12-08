#include "AngelscriptBinds.h"
#include "Containers/StringView.h"
#include "Containers/UnrealString.h"
#include "Logging/LogMacros.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/StringBuilder.h"
#include "UObject/NameTypes.h"

struct FAngelscriptStringBuilder
{
	TStringBuilder<512> Builder;

	static void ConstructDefault(FAngelscriptStringBuilder* Address)
	{
		new (Address) FAngelscriptStringBuilder();
	}

	static void Destruct(FAngelscriptStringBuilder* Address)
	{
		Address->~FAngelscriptStringBuilder();
	}

	static FAngelscriptStringBuilder& AppendString(FAngelscriptStringBuilder* Self, const FString& Text)
	{
		Self->Builder.Append(Text);
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendView(FAngelscriptStringBuilder* Self, const FStringView& View)
	{
		Self->Builder.Append(View);
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendLine(FAngelscriptStringBuilder* Self, const FString& Text)
	{
		Self->Builder.Append(Text);
		Self->Builder.AppendChar(TEXT('\n'));
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendInt32(FAngelscriptStringBuilder* Self, int32 Value)
	{
		Self->Builder.Appendf(TEXT("%d"), Value);
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendInt64(FAngelscriptStringBuilder* Self, int64 Value)
	{
		Self->Builder.Appendf(TEXT("%lld"), Value);
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendUInt32(FAngelscriptStringBuilder* Self, uint32 Value)
	{
		Self->Builder.Appendf(TEXT("%u"), Value);
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendUInt64(FAngelscriptStringBuilder* Self, uint64 Value)
	{
		Self->Builder.Appendf(TEXT("%llu"), Value);
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendFloat(FAngelscriptStringBuilder* Self, float Value)
	{
		Self->Builder.Appendf(TEXT("%g"), static_cast<double>(Value));
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendDouble(FAngelscriptStringBuilder* Self, double Value)
	{
		Self->Builder.Appendf(TEXT("%g"), Value);
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendBool(FAngelscriptStringBuilder* Self, bool Value)
	{
		Self->Builder.Append(Value ? TEXTVIEW("true") : TEXTVIEW("false"));
		return *Self;
	}

	static FAngelscriptStringBuilder& AppendName(FAngelscriptStringBuilder* Self, const FName& Value)
	{
		Value.AppendString(Self->Builder);
		return *Self;
	}

	static void Reset(FAngelscriptStringBuilder* Self)
	{
		Self->Builder.Reset();
	}

	static int32 Len(const FAngelscriptStringBuilder* Self)
	{
		return Self->Builder.Len();
	}

	static bool IsEmpty(const FAngelscriptStringBuilder* Self)
	{
		return Self->Builder.Len() == 0;
	}

	static FString ToString(const FAngelscriptStringBuilder* Self)
	{
		return FString(Self->Builder.ToView());
	}

	static FStringView ToView(const FAngelscriptStringBuilder* Self)
	{
		return Self->Builder.ToView();
	}

	static void FlushLog(const FAngelscriptStringBuilder* Self, const FName& Category, int32 Verbosity)
	{
#if !NO_LOGGING
		if (GLog)
		{
			const ELogVerbosity::Type Verb = static_cast<ELogVerbosity::Type>(Verbosity);
			GLog->CategorizedLogf(Category, Verb, TEXT("%.*s"), Self->Builder.Len(), Self->Builder.GetData());
		}
#endif
	}
};

AS_FORCE_LINK const FAngelscriptBind Bind_FStringBuilder_Type(
	TEXT("FStringBuilder.Type"),
	EAngelscriptBindPhase::TypeDeclarations,
	[](FAngelscriptBinds& Binds)
	{
		FBindFlags Flags;
		Flags.bPOD = false;
		Binds.ValueClassForTarget<FAngelscriptStringBuilder>("FStringBuilder", Flags);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_FStringBuilder_Functions(
	TEXT("FStringBuilder.Functions"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		auto Builder_ = Binds.ExistingClassForTarget("FStringBuilder");

		Builder_.Constructor("void f()", &FAngelscriptStringBuilder::ConstructDefault, "FStringBuilder", true).NoDiscard();
		Builder_.Destructor("void f()", &FAngelscriptStringBuilder::Destruct, "FStringBuilder", true);

		Builder_.Method("FStringBuilder& Append(const FString& Text) accept_temporary_this", &FAngelscriptStringBuilder::AppendString);
		Builder_.Method("FStringBuilder& AppendView(const FStringView& View) accept_temporary_this", &FAngelscriptStringBuilder::AppendView);
		Builder_.Method("FStringBuilder& AppendLine(const FString& Text) accept_temporary_this", &FAngelscriptStringBuilder::AppendLine);
		Builder_.Method("FStringBuilder& AppendInt32(int32 Value) accept_temporary_this", &FAngelscriptStringBuilder::AppendInt32);
		Builder_.Method("FStringBuilder& AppendInt64(int64 Value) accept_temporary_this", &FAngelscriptStringBuilder::AppendInt64);
		Builder_.Method("FStringBuilder& AppendUInt32(uint32 Value) accept_temporary_this", &FAngelscriptStringBuilder::AppendUInt32);
		Builder_.Method("FStringBuilder& AppendUInt64(uint64 Value) accept_temporary_this", &FAngelscriptStringBuilder::AppendUInt64);
		Builder_.Method("FStringBuilder& AppendFloat(float32 Value) accept_temporary_this", &FAngelscriptStringBuilder::AppendFloat);
		Builder_.Method("FStringBuilder& AppendDouble(float64 Value) accept_temporary_this", &FAngelscriptStringBuilder::AppendDouble);
		Builder_.Method("FStringBuilder& AppendBool(bool Value) accept_temporary_this", &FAngelscriptStringBuilder::AppendBool);
		Builder_.Method("FStringBuilder& AppendName(const FName& Value) accept_temporary_this", &FAngelscriptStringBuilder::AppendName);
		Builder_.Method("void Reset()", &FAngelscriptStringBuilder::Reset);
		Builder_.Method("int32 Len() const no_discard", &FAngelscriptStringBuilder::Len);
		Builder_.Method("bool IsEmpty() const no_discard", &FAngelscriptStringBuilder::IsEmpty);
		Builder_.Method("FString ToString() const no_discard accept_temporary_this", &FAngelscriptStringBuilder::ToString);
		Builder_.Method("FStringView ToView() const no_discard", &FAngelscriptStringBuilder::ToView);
		Builder_.Method("void FlushLog(const FName& Category, int32 Verbosity) const accept_temporary_this", &FAngelscriptStringBuilder::FlushLog);
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FStringBuilder() { return 1; } }
