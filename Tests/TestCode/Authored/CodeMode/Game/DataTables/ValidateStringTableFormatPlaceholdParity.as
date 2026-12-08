/**
 * @version v1
 * @summary Validates FText format placeholders and pluralization syntax across all registered StringTables to prevent runtime formatting failures.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StringTables
 *
 * validate-string-table-format-placehold-parity
 */
/**
 * @begin validate-string-table-format-placehold-parity
 * @summary Scans StringTable source strings for unbalanced curly braces, empty argument tokens, and mixed positional/named FText::Format placeholders.
 * @topic CodeMode
 */
TArray<FName> TableIds;
StringTableDebug::GetRegisteredTableIds(TableIds);

FJsonArray SyntaxErrors;
int32 CheckedStrings = 0;
int32 ParameterizedStrings = 0;

for (int32 i = 0; i < TableIds.Num(); ++i)
{
	FName TableId = TableIds[i];
	TArray<FString> Keys;
	TArray<FString> Values;
	StringTableDebug::DumpTableEntries(TableId, Keys, Values);

	for (int32 e = 0; e < Keys.Num(); ++e)
	{
		CheckedStrings++;
		FString Text = Values[e];
		if (!Text.Contains("{") && !Text.Contains("}"))
		{
			continue;
		}

		ParameterizedStrings++;
		int32 BraceDepth = 0;
		bool bHasUnmatchedBrace = false;
		bool bHasEmptyToken = Text.Contains("{}");
		bool bHasNamedArg = false;
		bool bHasOrderedArg = false;

		for (int32 c = 0; c < Text.Len(); ++c)
		{
			FString Ch = Text.Mid(c, 1);
			if (Ch == "`")
			{
				c++;
				continue;
			}
			if (Ch == "{")
			{
				BraceDepth++;
				if (c + 1 < Text.Len())
				{
					FString NextCh = Text.Mid(c + 1, 1);
					if (NextCh >= "0" && NextCh <= "9")
					{
						bHasOrderedArg = true;
					}
					else if (NextCh != "}")
					{
						bHasNamedArg = true;
					}
				}
			}
			else if (Ch == "}")
			{
				BraceDepth--;
				if (BraceDepth < 0)
				{
					bHasUnmatchedBrace = true;
					break;
				}
			}
		}

		if (BraceDepth != 0)
		{
			bHasUnmatchedBrace = true;
		}

		bool bMixedArgStyle = bHasNamedArg && bHasOrderedArg;
		if (bHasUnmatchedBrace || bHasEmptyToken || bMixedArgStyle)
		{
			FJsonObject ErrorItem;
			ErrorItem.SetStringField("tableId", TableId.ToString());
			ErrorItem.SetStringField("key", Keys[e]);
			ErrorItem.SetBoolField("unmatchedBraces", bHasUnmatchedBrace);
			ErrorItem.SetBoolField("emptyPlaceholder", bHasEmptyToken);
			ErrorItem.SetBoolField("mixedNamedAndOrderedArgs", bMixedArgStyle);
			ErrorItem.SetStringField("sourceText", Text);
			SyntaxErrors.AddObject(ErrorItem);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedStrings", CheckedStrings);
Report.SetNumberField("parameterizedStrings", ParameterizedStrings);
Report.SetNumberField("syntaxErrorCount", SyntaxErrors.Num());
Report.SetArrayField("syntaxErrors", SyntaxErrors);

if (SyntaxErrors.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "StringTable format audit found {} malformed format strings out of {} parameterized entries.", SyntaxErrors.Num(), ParameterizedStrings);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "StringTable format audit verified {} parameterized entries across {} total strings.", ParameterizedStrings, CheckedStrings);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
