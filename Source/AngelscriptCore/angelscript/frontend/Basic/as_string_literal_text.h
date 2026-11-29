/* Maintained Unreal AngelScript fork — shared authored string literal decoding. */
#pragma once
#include "frontend/Basic/as_basic_types.h"
#include "Containers/UnrealString.h"
#include "Misc/Optional.h"

BEGIN_AS_NAMESPACE

// Returns the existing frontend diagnostic reason, or nullptr on success.
inline const TCHAR* asDecodeStringLiteralText(const FString& Spelling, FString& Value,
	TOptional<uint32>* FirstCharacter = nullptr)
{
	Value.Reset();
	if (FirstCharacter) FirstCharacter->Reset();
	if (Spelling.Len() < 2 || (Spelling[0] != TEXT('"') && Spelling[0] != TEXT('\'')))
		return TEXT("unterminated-string-literal");
	const TCHAR Quote = Spelling[0];
	const bool bTriple = Spelling.Len() >= 6 && Spelling[0] == Spelling[1] && Spelling[1] == Spelling[2];
	const int32 Delimiter = bTriple ? 3 : 1;
	for (int32 Index = 0; Index < Delimiter; ++Index)
		if (Spelling[Spelling.Len() - 1 - Index] != Quote) return TEXT("unterminated-string-literal");
	auto AppendCodeUnit = [&](TCHAR Code)
	{
		// FString drops NUL on append, so retain the first decoded unit separately.
		if (FirstCharacter && !FirstCharacter->IsSet()) *FirstCharacter = static_cast<uint32>(Code);
		Value.AppendChar(Code);
	};
	auto AppendCodePoint = [&](uint32 Code)
	{
		if (Code > 0x10FFFF || (Code >= 0xD800 && Code <= 0xDFFF)) return false;
		if (FirstCharacter && !FirstCharacter->IsSet()) *FirstCharacter = Code;
		if (Code <= 0xFFFF) Value.AppendChar(static_cast<TCHAR>(Code));
		else
		{
			Code -= 0x10000;
			Value.AppendChar(static_cast<TCHAR>(0xD800 + (Code >> 10)));
			Value.AppendChar(static_cast<TCHAR>(0xDC00 + (Code & 0x3FF)));
		}
		return true;
	};
	for (int32 Index = Delimiter; Index < Spelling.Len() - Delimiter; ++Index)
	{
		TCHAR Character = Spelling[Index];
		if ((!bTriple && Character == Quote)
			|| (bTriple && Index + 2 < Spelling.Len() - Delimiter && Character == Quote
				&& Spelling[Index + 1] == Quote && Spelling[Index + 2] == Quote))
			return TEXT("unterminated-string-literal");
		if (bTriple || Character != TEXT('\\')) { AppendCodeUnit(Character); continue; }
		if (++Index >= Spelling.Len() - Delimiter) return TEXT("incomplete-string-escape");
		Character = Spelling[Index];
		switch (Character)
		{
		case TEXT('n'): AppendCodeUnit(TEXT('\n')); break;
		case TEXT('r'): AppendCodeUnit(TEXT('\r')); break;
		case TEXT('t'): AppendCodeUnit(TEXT('\t')); break;
		case TEXT('0'): AppendCodeUnit(TCHAR(0)); break;
		case TEXT('b'): AppendCodeUnit(TEXT('\b')); break;
		case TEXT('f'): AppendCodeUnit(TEXT('\f')); break;
		case TEXT('v'): AppendCodeUnit(TEXT('\v')); break;
		case TEXT('a'): AppendCodeUnit(TCHAR(7)); break;
		case TEXT('\\'): case TEXT('"'): case TEXT('\''): AppendCodeUnit(Character); break;
		case TEXT('x'): case TEXT('u'): case TEXT('U'):
		{
			const int32 Digits = Character == TEXT('x') ? 2 : Character == TEXT('u') ? 4 : 8;
			uint32 Code = 0;
			for (int32 DigitIndex = 0; DigitIndex < Digits; ++DigitIndex)
			{
				if (++Index >= Spelling.Len() - Delimiter) return TEXT("incomplete-string-escape");
				const TCHAR Hex = Spelling[Index];
				const int32 Digit = Hex >= TEXT('0') && Hex <= TEXT('9') ? Hex - TEXT('0')
					: Hex >= TEXT('a') && Hex <= TEXT('f') ? Hex - TEXT('a') + 10
					: Hex >= TEXT('A') && Hex <= TEXT('F') ? Hex - TEXT('A') + 10 : -1;
				if (Digit < 0) return TEXT("invalid-string-escape");
				Code = (Code << 4) | static_cast<uint32>(Digit);
			}
			if (!AppendCodePoint(Code)) return TEXT("invalid-string-codepoint");
			break;
		}
		default: return TEXT("unknown-string-escape");
		}
	}
	return nullptr;
}

END_AS_NAMESPACE
