// Reusable JSON formatting, escaping, and lightweight flat-field reading utilities
// for CodeMode test harnesses and fixtures.

namespace CodeMode
{
	namespace Json
	{
		FString Escape(const FString& Value)
		{
			FString Escaped = Value;
			Escaped = Escaped.Replace("\\", "\\\\", ESearchCase::CaseSensitive);
			Escaped = Escaped.Replace("\"", "\\\"", ESearchCase::CaseSensitive);
			Escaped = Escaped.Replace("\r", "\\r", ESearchCase::CaseSensitive);
			Escaped = Escaped.Replace("\n", "\\n", ESearchCase::CaseSensitive);
			Escaped = Escaped.Replace("\t", "\\t", ESearchCase::CaseSensitive);
			return Escaped;
		}

		FString Unescape(const FString& Value)
		{
			FString Out;
			int32 Len = Value.Len();
			int32 Idx = 0;
			while (Idx < Len)
			{
				FString Ch = Value.Mid(Idx, 1);
				if (Ch.Equals("\\", ESearchCase::CaseSensitive) && (Idx + 1) < Len)
				{
					FString Next = Value.Mid(Idx + 1, 1);
					if (Next.Equals("\"", ESearchCase::CaseSensitive)) { Out += "\""; Idx += 2; continue; }
					if (Next.Equals("\\", ESearchCase::CaseSensitive)) { Out += "\\"; Idx += 2; continue; }
					if (Next.Equals("/", ESearchCase::CaseSensitive)) { Out += "/"; Idx += 2; continue; }
					if (Next.Equals("n", ESearchCase::CaseSensitive)) { Out += "\n"; Idx += 2; continue; }
					if (Next.Equals("r", ESearchCase::CaseSensitive)) { Out += "\r"; Idx += 2; continue; }
					if (Next.Equals("t", ESearchCase::CaseSensitive)) { Out += "\t"; Idx += 2; continue; }
				}
				Out += Ch;
				++Idx;
			}
			return Out;
		}

		FString Quote(const FString& Value)
		{
			return "\"" + Escape(Value) + "\"";
		}

		FString FieldStr(const FString& Key, const FString& Val)
		{
			return Quote(Key) + ":" + Quote(Val);
		}

		FString FieldInt(const FString& Key, int32 Val)
		{
			return Quote(Key) + ":" + f"{Val}";
		}

		FString FieldFloat(const FString& Key, float64 Val)
		{
			return Quote(Key) + ":" + f"{Val}";
		}

		FString FieldBool(const FString& Key, bool Val)
		{
			return Quote(Key) + ":" + (Val ? "true" : "false");
		}

		FString FieldRaw(const FString& Key, const FString& RawJson)
		{
			return Quote(Key) + ":" + RawJson;
		}

		FString StringArray(const TArray<FString>& Items)
		{
			FString Result = "[";
			for (int32 Index = 0; Index < Items.Num(); ++Index)
			{
				if (Index > 0)
				{
					Result += ",";
				}
				Result += Quote(Items[Index]);
			}
			Result += "]";
			return Result;
		}

		int32 FindValueStart(const FString& Json, const FString& Key)
		{
			FString Pattern = "\"" + Key + "\"";
			int32 Pos = Json.Find(Pattern, ESearchCase::CaseSensitive);
			if (Pos < 0)
			{
				return -1;
			}
			int32 ColonPos = Json.Find(":", ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos + Pattern.Len());
			if (ColonPos < 0)
			{
				return -1;
			}
			int32 Idx = ColonPos + 1;
			int32 Len = Json.Len();
			while (Idx < Len)
			{
				FString Ch = Json.Mid(Idx, 1);
				if (!Ch.Equals(" ", ESearchCase::CaseSensitive)
					&& !Ch.Equals("\t", ESearchCase::CaseSensitive)
					&& !Ch.Equals("\r", ESearchCase::CaseSensitive)
					&& !Ch.Equals("\n", ESearchCase::CaseSensitive))
				{
					return Idx;
				}
				++Idx;
			}
			return -1;
		}

		int32 FindStringEnd(const FString& Json, int32 OpenQuotePos)
		{
			int32 Len = Json.Len();
			int32 Idx = OpenQuotePos + 1;
			while (Idx < Len)
			{
				FString Ch = Json.Mid(Idx, 1);
				if (Ch.Equals("\\", ESearchCase::CaseSensitive))
				{
					Idx += 2;
					continue;
				}
				if (Ch.Equals("\"", ESearchCase::CaseSensitive))
				{
					return Idx;
				}
				++Idx;
			}
			return -1;
		}

		FString GetString(const FString& Json, const FString& Key, const FString& DefaultValue = "")
		{
			int32 Start = FindValueStart(Json, Key);
			if (Start < 0 || !Json.Mid(Start, 1).Equals("\"", ESearchCase::CaseSensitive))
			{
				return DefaultValue;
			}
			int32 End = FindStringEnd(Json, Start);
			if (End < 0)
			{
				return DefaultValue;
			}
			return Unescape(Json.Mid(Start + 1, End - Start - 1));
		}

		bool GetBool(const FString& Json, const FString& Key, bool DefaultValue = false)
		{
			int32 Start = FindValueStart(Json, Key);
			if (Start < 0)
			{
				return DefaultValue;
			}
			if (Json.Mid(Start, 4).Equals("true", ESearchCase::CaseSensitive))
			{
				return true;
			}
			if (Json.Mid(Start, 5).Equals("false", ESearchCase::CaseSensitive))
			{
				return false;
			}
			return DefaultValue;
		}

		FString ReadScalarToken(const FString& Json, int32 Start)
		{
			int32 Len = Json.Len();
			int32 End = Start;
			while (End < Len)
			{
				FString Ch = Json.Mid(End, 1);
				if (Ch.Equals(",", ESearchCase::CaseSensitive)
					|| Ch.Equals("}", ESearchCase::CaseSensitive)
					|| Ch.Equals("]", ESearchCase::CaseSensitive)
					|| Ch.Equals(" ", ESearchCase::CaseSensitive)
					|| Ch.Equals("\t", ESearchCase::CaseSensitive)
					|| Ch.Equals("\r", ESearchCase::CaseSensitive)
					|| Ch.Equals("\n", ESearchCase::CaseSensitive))
				{
					break;
				}
				++End;
			}
			return Json.Mid(Start, End - Start);
		}

		int32 ParseIntToken(const FString& Token, int32 DefaultValue)
		{
			if (Token.IsEmpty())
			{
				return DefaultValue;
			}
			int32 Idx = 0;
			int32 Sign = 1;
			if (Token.Mid(0, 1).Equals("-", ESearchCase::CaseSensitive))
			{
				Sign = -1;
				Idx = 1;
			}
			else if (Token.Mid(0, 1).Equals("+", ESearchCase::CaseSensitive))
			{
				Idx = 1;
			}
			int32 Value = 0;
			bool bAnyDigit = false;
			for (; Idx < Token.Len(); ++Idx)
			{
				FString Ch = Token.Mid(Idx, 1);
				int32 Digit = -1;
				if (Ch.Equals("0")) Digit = 0;
				else if (Ch.Equals("1")) Digit = 1;
				else if (Ch.Equals("2")) Digit = 2;
				else if (Ch.Equals("3")) Digit = 3;
				else if (Ch.Equals("4")) Digit = 4;
				else if (Ch.Equals("5")) Digit = 5;
				else if (Ch.Equals("6")) Digit = 6;
				else if (Ch.Equals("7")) Digit = 7;
				else if (Ch.Equals("8")) Digit = 8;
				else if (Ch.Equals("9")) Digit = 9;
				else break;
				Value = Value * 10 + Digit;
				bAnyDigit = true;
			}
			return bAnyDigit ? (Value * Sign) : DefaultValue;
		}

		float64 ParseFloatToken(const FString& Token, float64 DefaultValue)
		{
			if (Token.IsEmpty())
			{
				return DefaultValue;
			}
			int32 Idx = 0;
			float64 Sign = 1.0;
			if (Token.Mid(0, 1).Equals("-", ESearchCase::CaseSensitive))
			{
				Sign = -1.0;
				Idx = 1;
			}
			else if (Token.Mid(0, 1).Equals("+", ESearchCase::CaseSensitive))
			{
				Idx = 1;
			}
			float64 Value = 0.0;
			float64 FracScale = 0.1;
			bool bInFrac = false;
			bool bAnyDigit = false;
			for (; Idx < Token.Len(); ++Idx)
			{
				FString Ch = Token.Mid(Idx, 1);
				if (Ch.Equals(".") && !bInFrac)
				{
					bInFrac = true;
					continue;
				}
				int32 Digit = -1;
				if (Ch.Equals("0")) Digit = 0;
				else if (Ch.Equals("1")) Digit = 1;
				else if (Ch.Equals("2")) Digit = 2;
				else if (Ch.Equals("3")) Digit = 3;
				else if (Ch.Equals("4")) Digit = 4;
				else if (Ch.Equals("5")) Digit = 5;
				else if (Ch.Equals("6")) Digit = 6;
				else if (Ch.Equals("7")) Digit = 7;
				else if (Ch.Equals("8")) Digit = 8;
				else if (Ch.Equals("9")) Digit = 9;
				else break;
				if (bInFrac)
				{
					Value += float64(Digit) * FracScale;
					FracScale *= 0.1;
				}
				else
				{
					Value = Value * 10.0 + float64(Digit);
				}
				bAnyDigit = true;
			}
			return bAnyDigit ? (Value * Sign) : DefaultValue;
		}

		int32 GetInt(const FString& Json, const FString& Key, int32 DefaultValue = 0)
		{
			int32 Start = FindValueStart(Json, Key);
			if (Start < 0)
			{
				return DefaultValue;
			}
			FString Token = ReadScalarToken(Json, Start);
			return ParseIntToken(Token, DefaultValue);
		}

		float64 GetFloat(const FString& Json, const FString& Key, float64 DefaultValue = 0.0)
		{
			int32 Start = FindValueStart(Json, Key);
			if (Start < 0)
			{
				return DefaultValue;
			}
			FString Token = ReadScalarToken(Json, Start);
			return ParseFloatToken(Token, DefaultValue);
		}

		TArray<FString> GetStringArray(const FString& Json, const FString& Key)
		{
			TArray<FString> Out;
			int32 Start = FindValueStart(Json, Key);
			if (Start < 0 || !Json.Mid(Start, 1).Equals("[", ESearchCase::CaseSensitive))
			{
				return Out;
			}
			int32 Len = Json.Len();
			int32 Idx = Start + 1;
			while (Idx < Len)
			{
				FString Ch = Json.Mid(Idx, 1);
				if (Ch.Equals("]", ESearchCase::CaseSensitive))
				{
					break;
				}
				if (Ch.Equals("\"", ESearchCase::CaseSensitive))
				{
					int32 End = FindStringEnd(Json, Idx);
					if (End < 0)
					{
						break;
					}
					Out.Add(Unescape(Json.Mid(Idx + 1, End - Idx - 1)));
					Idx = End + 1;
					continue;
				}
				++Idx;
			}
			return Out;
		}

		bool HasNonEmptyArray(const FString& Json, const FString& Key)
		{
			int32 Start = FindValueStart(Json, Key);
			if (Start < 0 || !Json.Mid(Start, 1).Equals("[", ESearchCase::CaseSensitive))
			{
				return false;
			}
			int32 Len = Json.Len();
			int32 Idx = Start + 1;
			while (Idx < Len)
			{
				FString Ch = Json.Mid(Idx, 1);
				if (Ch.Equals("]", ESearchCase::CaseSensitive))
				{
					return false;
				}
				if (!Ch.Equals(" ", ESearchCase::CaseSensitive)
					&& !Ch.Equals("\t", ESearchCase::CaseSensitive)
					&& !Ch.Equals("\r", ESearchCase::CaseSensitive)
					&& !Ch.Equals("\n", ESearchCase::CaseSensitive))
				{
					return true;
				}
				++Idx;
			}
			return false;
		}
	}
}
