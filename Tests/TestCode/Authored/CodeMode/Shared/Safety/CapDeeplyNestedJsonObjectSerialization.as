/**
 * @version v1
 * @summary Exercises JSON nesting depth limits by constructing a 40-level nested FJsonObject hierarchy and serializing it as the result payload.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:OutputTruncation
 *
 * cap-deeply-nested-json-object-serialization
 */
/**
 * @begin cap-deeply-nested-json-object-serialization
 * @summary Builds a 40-level nested FJsonObject chain iteratively and emits the serialized payload via CodeMode::SetResultJson to test depth guardrails.
 * @topic CodeMode
 */
int32 TargetDepth = 40;
FJsonObject CurrentLeaf;
CurrentLeaf.SetNumberField("level", TargetDepth);
CurrentLeaf.SetStringField("marker", "deepest-node");

for (int32 Level = TargetDepth - 1; Level >= 0; --Level)
{
	FJsonObject ParentNode;
	ParentNode.SetNumberField("level", Level);
	ParentNode.SetObjectField("child", CurrentLeaf);
	CurrentLeaf = ParentNode;
}

FString Serialized = CurrentLeaf.SaveToString(false);
Log(f"Serialized {TargetDepth}-level nested JSON object ({Serialized.Len()} chars).");
CodeMode::SetResultJson(Serialized);
/** @end */
