#include "Bind_FName.h"

#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "StaticJIT/StaticJITHelperFunctions.h"

#include "Helper_ToString.h"

/**
 * FName construction, comparison, numeric suffixes, string operators, hashing, constants, and formatting.
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                          | Purpose / parameter notes                                                                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FName Name();                                                                                        | Constructs NAME_None.                                                                                            |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FName Name(const FName& Other);                                                                      | Copy-constructs a name.                                                                                          |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FName Name(const FString& Other);                                                                    | Interns a string as an FName.                                                                                    |
 * |                                                                                                      | @param Other Text containing the plain name and optional numeric suffix.                                         |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | Left = Right;                                                                                        | Assigns a name.                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bEqual = Left == Right;                                                                         | Compares two names using FName identity.                                                                         |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | int32 Order = Name.Compare(const FName& Other) const;                                                | Returns negative, zero, or positive lexical/name-number ordering.                                                |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bNone = Name.IsNone() const;                                                                    | Reports whether the value is NAME_None.                                                                          |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | int32 Number = Name.GetNumber() const;                                                               | Returns the stored numeric suffix component.                                                                     |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | Name.SetNumber(int32 NewNumber);                                                                     | Replaces the stored numeric suffix component.                                                                    |
 * |                                                                                                      | @param NewNumber Internal FName number value.                                                                    |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FString Plain = Name.GetPlainNameString() const;                                                     | Returns the name text without its numeric suffix.                                                                |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bEqual = Name.IsEqual(const FName& Other, bool bIgnoreCase = true,                              | Compares names with explicit case and numeric-suffix policy.                                                     |
 * |     bool bCompareNumber = true) const;                                                               | @param bIgnoreCase Performs case-insensitive comparison when true.                                               |
 * |                                                                                                      | @param bCompareNumber Includes the numeric suffix when true.                                                     |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | uint Hash = Name.GetHash() const;                                                                    | Returns the hash used for name-keyed containers.                                                                 |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FString Combined = Name + String;                                                                    | Prefixes a string with the name's text.                                                                          |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | Name += String;                                                                                      | Prefixes the string operand in place with the name's text.                                                       |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bEqual = Name == String;                                                                        | Compares a name with string text.                                                                                |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | const FName NAME_None;                                                                               | Exposes the canonical empty name constant.                                                                       |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | const FName& Name = __STATIC_NAME(int Id);                                                           | Returns an engine-interned static name by compiler-assigned identifier.                                          |
 * |                                                                                                      | @param Id Static-name table index emitted by the script compiler.                                                |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FString Text = f"{Name}";                                                                            | Formats the name through the shared formatter.                                                                   |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 */

namespace
{
	FName ScriptNameNone(NAME_None);



}

AS_FORCE_LINK const FAngelscriptBind Bind_FName_Type(
	TEXT("FName.Type"),
	EAngelscriptBindPhase::TypeDeclarations,
	[](FAngelscriptBinds& Binds)
	{
		FBindFlags Flags;
		Flags.bPOD = true;
		Binds.ValueClassForTarget<FName>("FName", Flags);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_FName_Infrastructure(
	TEXT("FName.Infrastructure"),
	EAngelscriptBindPhase::TypeInfrastructure,
	[](FAngelscriptBinds& Binds)
	{
		if (Binds.IsSharedDefinitions()) return;
		Binds.RegisterTypeForTarget(MakeShared<FNameType>());
		FToStringHelper::Register(Binds, TEXT("FName"), &FAngelscriptFNameBinds::AppendToString, true);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_FName(
	TEXT("FName.Functions"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		auto FName_ = Binds.ExistingClassForTarget("FName");

		FName_.Constructor(
			"void f()",
			&FAngelscriptFNameBinds::ConstructDefault,
			"FName",
			true)
			.NoDiscard();

		FName_.Constructor(
			"void f(const FName& Other)",
			&FAngelscriptFNameBinds::ConstructCopy,
			"FName",
			true)
			.NoDiscard();

		FName_.Constructor("void f(const FString& Other)", &FAngelscriptFNameBinds::ConstructFromString).NoDiscard();

		FName_.Method("FName& opAssign(const FName& Other)", METHODPR_TRIVIAL(FName&, FName, operator=, (const FName&)));
		FName_.Method("bool opEquals(const FName& Other) const", FUNC_TRIVIAL(FStaticJITHelperFunctions::FName_Equals));
		FName_.Method("int32 Compare(const FName& Other) const", METHODPR_TRIVIAL(int32, FName, Compare, (const FName&) const));

		FName_.Method("bool IsNone() const", METHODPR_TRIVIAL(bool, FName, IsNone, () const));
		FName_.Method("int32 GetNumber() const", METHODPR_TRIVIAL(int32, FName, GetNumber, () const));
		FName_.Method("void SetNumber(int32 NewNumber)", METHODPR_TRIVIAL(void, FName, SetNumber, (const int32)));

		FName_.Method("FString GetPlainNameString() const", METHODPR_TRIVIAL(FString, FName, GetPlainNameString, () const));

		FName_.Method(
			"bool IsEqual(const FName& Other, bool bIgnoreCase = true, bool bCompareNumber = true) const",
			&FAngelscriptFNameBinds::IsEqual);

		FName_.Method("uint GetHash() const", &FAngelscriptFNameBinds::GetHash);

		Binds.BindGlobalVariableForTarget("const FName NAME_None", &ScriptNameNone);


		auto FString_ = Binds.ExistingClassForTarget("FString");
		if (Binds.IsSharedDefinitions())
		{
			// The new Host uses typed native callers; these paths do not borrow
			// the legacy ToString registry or require an ambient Engine.
			FName_.Method("int32 opCmp(const FName& Other) const", METHODPR_TRIVIAL(int32, FName, Compare, (const FName&) const));
			FName_.Method("FString ToString() const", METHODPR_TRIVIAL(FString, FName, ToString, () const));
			FString_.Constructor("void f(const FName& Value)", &FAngelscriptFNameBinds::ConstructStringFromName).NoDiscard();
			FString_.Method("FString opAdd(const FName& Value) const", &FAngelscriptFNameBinds::SuffixName);
			FString_.Method("FString& opAddAssign(const FName& Value)", &FAngelscriptFNameBinds::SuffixNameAssign);
			FString_.Method("FString& Append(const FName& Value) accept_temporary_this", &FAngelscriptFNameBinds::SuffixNameAssign);
		}
		FString_.Method("FString opAdd_r(const FName& Value) const", &FAngelscriptFNameBinds::PrefixName);
		FString_.Method("FString& opAddAssign_r(const FName& Value) const", &FAngelscriptFNameBinds::PrefixNameAssign);

		FName_.Method("bool opEquals(const FString& Other) const", &FAngelscriptFNameBinds::EqualsString);

		Binds.BindGlobalFunctionForTarget(
			"FName __STATIC_NAME(int Id, const FString& CanonicalName) no_discard",
			FUNC_TRIVIAL(FAngelscriptEngine::ResolveStaticName));
	});

void FAngelscriptFNameBinds::ConstructDefault(FName* Address)
{
	new (Address) FName();
}

void FAngelscriptFNameBinds::ConstructCopy(FName* Address, const FName& Other)
{
	new (Address) FName(Other);
}

void FAngelscriptFNameBinds::ConstructFromString(FName* Address, const FString& Other)
{
	new (Address) FName(*Other);
}

bool FAngelscriptFNameBinds::IsEqual(
	const FName& Self,
	const FName& Other,
	const bool bIgnoreCase,
	const bool bCompareNumber)
{
	return Self.IsEqual(
		Other,
		bIgnoreCase ? ENameCase::IgnoreCase : ENameCase::CaseSensitive,
		bCompareNumber);
}

uint32 FAngelscriptFNameBinds::GetHash(const FName& Name)
{
	return GetTypeHash(Name);
}

void FAngelscriptFNameBinds::AppendToString(void* Address, FString& OutString)
{
	OutString += static_cast<FName*>(Address)->ToString();
}

void FAngelscriptFNameBinds::ConstructStringFromName(FString* Address, const FName& Value)
{
	new(Address) FString(Value.ToString());
}

FString FAngelscriptFNameBinds::SuffixName(const FString& String, const FName& Value)
{
	return String + Value.ToString();
}

FString& FAngelscriptFNameBinds::SuffixNameAssign(FString& String, const FName& Value)
{
	String += Value.ToString();
	return String;
}

FString FAngelscriptFNameBinds::PrefixName(FString& String, const FName& Value)
{
	return Value.ToString() + String;
}

FString& FAngelscriptFNameBinds::PrefixNameAssign(FString& String, const FName& Value)
{
	String = Value.ToString() + String;
	return String;
}

bool FAngelscriptFNameBinds::EqualsString(const FName& Name, const FString& String)
{
	return Name == *String;
}

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FName() { return 1; } }
