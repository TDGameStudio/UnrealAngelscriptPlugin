/* Maintained Unreal AngelScript fork — defaults owned by frozen native metadata. */
#pragma once

#include "as_definitions.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/Basic/as_string_literal_text.h"
#include "as_namespace.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "Containers/Set.h"
#include "String/LexFromString.h"
#include "Math/UnrealMathUtility.h"
#include <charconv>

BEGIN_AS_NAMESPACE

enum class asENativeDefaultKind : asBYTE { Scalar, NullHandle, Global, StringLiteral };
struct asSNativeDefaultArgument
{
	asENativeDefaultKind Kind = asENativeDefaultKind::Scalar;
	uint64 Bits = 0;
	asCGlobalProperty* Global = nullptr;
	FString Text;
};

// Only side-effect-free literals and typed, immutable native globals are admitted.
// More complex authored defaults keep the existing unsupported-default diagnostic.
inline bool asResolveNativeDefaultArgument(const asCScriptFunction& Function, int32 Index, asSNativeDefaultArgument& Out)
{
	Out = {};
	const asCDefinitions* Owner = Function.GetDefinitions();
	if (!Owner || !Owner->IsFrozen() || Function.funcType != asFUNC_SYSTEM
		|| Index < 0 || Index >= static_cast<int32>(Function.parameterTypes.GetLength())
		|| Index >= static_cast<int32>(Function.defaultArgs.GetLength()) || !Function.defaultArgs[Index]) return false;
	if (Index < static_cast<int32>(Function.inOutFlags.GetLength())
		&& Function.inOutFlags[Index] != asTM_NONE && Function.inOutFlags[Index] != asTM_INREF) return false;
	const FString Spelling = FString(UTF8_TO_TCHAR(Function.defaultArgs[Index]->AddressOf())).TrimStartAndEnd();
	if (Spelling.IsEmpty()) return false;
	asCDataType Type = Function.parameterTypes[Index]; Type.MakeReference(false); Type.MakeReadOnly(false);
	if (Type.IsObjectHandle() && (Spelling == TEXT("nullptr") || Spelling == TEXT("null")))
	{ Out.Kind = asENativeDefaultKind::NullHandle; return true; }
	if (!Type.GetTypeInfo())
	{
		const auto Token = Type.GetTokenType();
		if (Token == ttBool && (Spelling == TEXT("true") || Spelling == TEXT("false")))
		{ Out.Bits = Spelling == TEXT("true") ? 1 : 0; return true; }
		if (Token == ttFloat32 || Token == ttFloat64 || Token == ttFloat || Token == ttDouble)
		{
			FString NumberSpelling = Spelling;
			const bool FloatLiteral = NumberSpelling.EndsWith(TEXT("f"), ESearchCase::IgnoreCase);
			if (FloatLiteral) NumberSpelling.LeftChopInline(1);
			if (NumberSpelling.StartsWith(TEXT("+"))) NumberSpelling.RightChopInline(1);
			const FTCHARToUTF8 Bytes(*NumberSpelling);
			double Number = 0;
			const auto Parsed = std::from_chars(Bytes.Get(), Bytes.Get() + Bytes.Length(), Number);
			if (Parsed.ec == std::errc() && Parsed.ptr == Bytes.Get() + Bytes.Length() && FMath::IsFinite(Number))
			{
				// A float-suffixed literal rounds before conversion to a wider formal.
				if (FloatLiteral) { Number = static_cast<float>(Number); if (!FMath::IsFinite(Number)) return false; }
				if (Type.GetSizeInMemoryBytes() == static_cast<int32>(sizeof(float)))
				{
					const float Value = static_cast<float>(Number);
					if (!FMath::IsFinite(Value)) return false;
					uint32 Bits = 0; FMemory::Memcpy(&Bits, &Value, sizeof(Bits)); Out.Bits = Bits;
				}
				else FMemory::Memcpy(&Out.Bits, &Number, sizeof(Number));
				return true;
			}
		}
		const bool bSigned = Token == ttInt8 || Token == ttInt16 || Token == ttInt || Token == ttInt64;
		const bool bUnsigned = Token == ttUInt8 || Token == ttUInt16 || Token == ttUInt || Token == ttUInt64;
		if (bSigned || bUnsigned)
		{
			int64 Signed = 0; uint64 Unsigned = 0;
			const int32 Width = Type.GetSizeInMemoryBytes() * 8;
			if (bSigned && LexTryParseString(Signed, *Spelling)
				&& (Width == 64 || (Signed >= -(int64(1) << (Width - 1)) && Signed < (int64(1) << (Width - 1)))))
			{ Out.Bits = static_cast<uint64>(Signed); return true; }
			if (bUnsigned && !Spelling.StartsWith(TEXT("-")) && LexTryParseString(Unsigned, *Spelling)
				&& (Width == 64 || Unsigned < (uint64(1) << Width)))
			{ Out.Bits = Unsigned; return true; }
		}
	}
	if (asCTypeInfo* String = Type.GetTypeInfo(); String && !Type.IsObjectHandle()
		&& String->GetTypeInfoKind() == asETypeInfoKind::HostProcess && (String->flags & asOBJ_VALUE)
		&& (!Function.parameterTypes[Index].IsReference() || Function.parameterTypes[Index].IsReadOnly()))
	{
		const auto Context = Owner->GetIdentityContext();
		const FString Namespace = String->nameSpace ? UTF8_TO_TCHAR(String->nameSpace->name.AddressOf()) : TEXT("");
		const FString Qualified = Namespace.IsEmpty() ? UTF8_TO_TCHAR(String->GetName())
			: Namespace + TEXT("::") + UTF8_TO_TCHAR(String->GetName());
		FString LiteralTypeName = Context ? Context->GetOptions().StringLiteralTypeName : FString();
		LiteralTypeName.RemoveFromStart(TEXT("::"));
		const bool bTriple = Spelling.Len() >= 6 && Spelling[0] == Spelling[1] && Spelling[1] == Spelling[2];
		const bool bCharacter = Context && Context->GetOptions().UseCharacterLiterals && !bTriple && Spelling[0] == TEXT('\'');
		if (Qualified == LiteralTypeName && !bCharacter
			&& (Spelling[0] == TEXT('"') || Spelling[0] == TEXT('\'')))
		{
			if (asDecodeStringLiteralText(Spelling, Out.Text)) return false;
			Out.Kind = asENativeDefaultKind::StringLiteral;
			return true;
		}
	}
	const FString Scope = Function.nameSpace ? UTF8_TO_TCHAR(Function.nameSpace->name.AddressOf()) : TEXT("");
	FString Name = Spelling; const bool bAbsoluteName = Name.RemoveFromStart(TEXT("::"));
	if (asCEnumType* Enum = CastToEnumType(Type.GetTypeInfo()))
	{
		// Bind the spelling to the formal enum identity, never to a same-valued peer.
		const asCDefinitions* EnumOwner = Enum->GetDefinitions();
		if (!EnumOwner || !EnumOwner->IsFrozen()) return false;
		const FString EnumScope = Enum->nameSpace ? UTF8_TO_TCHAR(Enum->nameSpace->name.AddressOf()) : TEXT("");
		const FString EnumName = EnumScope.IsEmpty() ? UTF8_TO_TCHAR(Enum->name.AddressOf())
			: EnumScope + TEXT("::") + UTF8_TO_TCHAR(Enum->name.AddressOf());
		for (asUINT ValueIndex = 0; ValueIndex < Enum->GetEnumValueCount(); ++ValueIndex)
		{
			int Value = 0; const char* ValueName = Enum->GetEnumValueByIndex(ValueIndex, &Value);
			if (!ValueName) continue;
			const FString Qualified = EnumName + TEXT("::") + UTF8_TO_TCHAR(ValueName);
			if (Qualified == Name || (!bAbsoluteName && !Scope.IsEmpty() && Qualified == Scope + TEXT("::") + Name))
			{ Out.Bits = static_cast<uint64>(static_cast<int64>(Value)); return true; }
		}
	}
	TArray<const asCDefinitions*> Pending{Owner}; TSet<const asCDefinitions*> Seen;
	for (int32 Position = 0; Position < Pending.Num(); ++Position)
	{
		const asCDefinitions* Set = Pending[Position];
		if (!Set || Seen.Contains(Set)) continue;
		Seen.Add(Set);
		for (asCDefinitions* Dependency : Set->GetDependencies()) Pending.Add(Dependency);
		for (asCGlobalProperty* Global : Set->GetGlobals())
		{
			if (!Global || !Global->IsNativeDeclaration() || !Global->type.IsReadOnly()) continue;
			const FString Namespace = Global->nameSpace ? UTF8_TO_TCHAR(Global->nameSpace->name.AddressOf()) : TEXT("");
			const FString Qualified = Namespace.IsEmpty() ? UTF8_TO_TCHAR(Global->name.AddressOf())
				: Namespace + TEXT("::") + UTF8_TO_TCHAR(Global->name.AddressOf());
			if (Qualified != Name && (Scope.IsEmpty() || Qualified != Scope + TEXT("::") + Name)) continue;
			asCDataType GlobalType = Global->type; GlobalType.MakeReadOnly(false); GlobalType.MakeReference(false);
			if (GlobalType != Type) continue;
			if (Out.Global && Out.Global != Global) return false;
			Out.Kind = asENativeDefaultKind::Global; Out.Global = Global;
		}
	}
	return Out.Global != nullptr;
}

END_AS_NAMESPACE
