// Corpus file @topic metadata parser and @begin/@end active snippet body extractor.

namespace CodeMode
{
	namespace Topics
	{
		struct FTopicInfo
		{
			FString Status;
			FString Fixture;
			FString Access;
			FString ExpectedOutcome;
			FString FirstBlockName;
			bool bIsNegative = false;
			bool bIsEditor = false;
			bool bIsGame = false;
			TArray<FString> CapTags;
			TArray<FString> AllTopics;
		};

		FString StripCommentPrefix(const FString& RawLine)
		{
			FString Trimmed = RawLine.TrimStartAndEnd();
			if (Trimmed.StartsWith("/**"))
			{
				Trimmed = Trimmed.Mid(3).TrimStartAndEnd();
			}
			else if (Trimmed.StartsWith("/*"))
			{
				Trimmed = Trimmed.Mid(2).TrimStartAndEnd();
			}
			if (Trimmed.EndsWith("*/"))
			{
				Trimmed = Trimmed.LeftChop(2).TrimStartAndEnd();
			}
			if (Trimmed.StartsWith("*"))
			{
				Trimmed = Trimmed.Mid(1).TrimStartAndEnd();
			}
			return Trimmed;
		}

		FTopicInfo ParseHeader(const FString& RawSource)
		{
			FTopicInfo Info;
			if (RawSource.IsEmpty())
			{
				return Info;
			}

			FString Normalized = RawSource.Replace("\r\n", "\n", ESearchCase::CaseSensitive);
			FString Remaining = Normalized;
			bool bReachedFirstBegin = false;

			while (!Remaining.IsEmpty())
			{
				FString Line;
				FString Rest;
				if (Remaining.Split("\n", Line, Rest, ESearchCase::CaseSensitive))
				{
					Remaining = Rest;
				}
				else
				{
					Line = Remaining;
					Remaining = "";
				}

				FString Clean = StripCommentPrefix(Line);
				if (Clean.StartsWith("@begin ", ESearchCase::CaseSensitive))
				{
					if (Info.FirstBlockName.IsEmpty())
					{
						Info.FirstBlockName = Clean.Mid(7).TrimStartAndEnd();
					}
					bReachedFirstBegin = true;
					break;
				}

				if (!bReachedFirstBegin && Clean.StartsWith("@topic ", ESearchCase::CaseSensitive))
				{
					FString RawTopics = Clean.Mid(7).TrimStartAndEnd();
					TArray<FString> Parts;
					RawTopics.ParseIntoArray(Parts, ",", true);
					for (int32 PartIdx = 0; PartIdx < Parts.Num(); ++PartIdx)
					{
						FString Tag = Parts[PartIdx].TrimStartAndEnd();
						if (Tag.IsEmpty())
						{
							continue;
						}

						Info.AllTopics.Add(Tag);

						if (Tag.StartsWith("Status:", ESearchCase::CaseSensitive))
						{
							Info.Status = Tag.Mid(7).TrimStartAndEnd();
						}
						else if (Tag.StartsWith("Fixture:", ESearchCase::CaseSensitive))
						{
							Info.Fixture = Tag.Mid(8).TrimStartAndEnd();
						}
						else if (Tag.StartsWith("Access:", ESearchCase::CaseSensitive))
						{
							Info.Access = Tag.Mid(7).TrimStartAndEnd();
						}
						else if (Tag.StartsWith("ExpectedOutcome:", ESearchCase::CaseSensitive))
						{
							Info.ExpectedOutcome = Tag.Mid(16).TrimStartAndEnd();
						}
						else if (Tag.StartsWith("Cap:", ESearchCase::CaseSensitive))
						{
							Info.CapTags.Add(Tag.Mid(4).TrimStartAndEnd());
						}
						else if (Tag.Equals("CodeModeNegative", ESearchCase::CaseSensitive))
						{
							Info.bIsNegative = true;
						}
						else if (Tag.Equals("CodeModeEditor", ESearchCase::CaseSensitive))
						{
							Info.bIsEditor = true;
						}
						else if (Tag.Equals("CodeModeGame", ESearchCase::CaseSensitive))
						{
							Info.bIsGame = true;
						}
					}
				}
			}

			return Info;
		}

		TArray<FString> ExtractAllBodies(const FString& RawSource)
		{
			TArray<FString> Bodies;
			if (RawSource.IsEmpty())
			{
				return Bodies;
			}

			FString Normalized = RawSource.Replace("\r\n", "\n", ESearchCase::CaseSensitive);
			int32 SearchPos = 0;

			while (SearchPos < Normalized.Len())
			{
				int32 BeginTagPos = Normalized.Find("@begin", ESearchCase::CaseSensitive, ESearchDir::FromStart, SearchPos);
				if (BeginTagPos < 0)
				{
					break;
				}

				int32 CommentClosePos = Normalized.Find("*/", ESearchCase::CaseSensitive, ESearchDir::FromStart, BeginTagPos);
				if (CommentClosePos < 0)
				{
					break;
				}

				int32 BodyStart = CommentClosePos + 2;
				while (BodyStart < Normalized.Len() && (Normalized.Mid(BodyStart, 1) == "\n" || Normalized.Mid(BodyStart, 1) == "\r"))
				{
					BodyStart += 1;
				}

				int32 EndTagPos = Normalized.Find("@end", ESearchCase::CaseSensitive, ESearchDir::FromStart, BodyStart);
				if (EndTagPos < 0)
				{
					FString TailBody = Normalized.Mid(BodyStart).TrimEnd();
					if (!TailBody.IsEmpty())
					{
						Bodies.Add(TailBody);
					}
					break;
				}

				int32 BodyEnd = EndTagPos;
				int32 CommentOpenBeforeEnd = Normalized.Find("/*", ESearchCase::CaseSensitive, ESearchDir::FromEnd, EndTagPos);
				if (CommentOpenBeforeEnd >= BodyStart)
				{
					BodyEnd = CommentOpenBeforeEnd;
				}

				FString Body = Normalized.Mid(BodyStart, BodyEnd - BodyStart).TrimEnd();
				Bodies.Add(Body);

				int32 EndCommentClose = Normalized.Find("*/", ESearchCase::CaseSensitive, ESearchDir::FromStart, EndTagPos);
				SearchPos = EndCommentClose >= 0 ? (EndCommentClose + 2) : (EndTagPos + 4);
			}

			return Bodies;
		}

		FString ExtractActiveBody(const FString& RawSource, int32 BlockIndex = 0)
		{
			TArray<FString> Bodies = ExtractAllBodies(RawSource);
			if (BlockIndex >= 0 && BlockIndex < Bodies.Num())
			{
				return Bodies[BlockIndex];
			}
			return "";
		}

		int32 CountBlocks(const FString& RawSource)
		{
			return ExtractAllBodies(RawSource).Num();
		}

		FString ToJson(const FTopicInfo& Info)
		{
			FString Json = "{";
			Json += CodeMode::Json::FieldStr("status", Info.Status) + ",";
			Json += CodeMode::Json::FieldStr("fixture", Info.Fixture) + ",";
			Json += CodeMode::Json::FieldStr("access", Info.Access) + ",";
			Json += CodeMode::Json::FieldStr("expectedOutcome", Info.ExpectedOutcome) + ",";
			Json += CodeMode::Json::FieldStr("firstBlockName", Info.FirstBlockName) + ",";
			Json += CodeMode::Json::FieldBool("isNegative", Info.bIsNegative) + ",";
			Json += CodeMode::Json::FieldBool("isEditor", Info.bIsEditor) + ",";
			Json += CodeMode::Json::FieldBool("isGame", Info.bIsGame) + ",";
			Json += CodeMode::Json::FieldRaw("capTags", CodeMode::Json::StringArray(Info.CapTags)) + ",";
			Json += CodeMode::Json::FieldRaw("allTopics", CodeMode::Json::StringArray(Info.AllTopics));
			Json += "}";
			return Json;
		}
	}
}
