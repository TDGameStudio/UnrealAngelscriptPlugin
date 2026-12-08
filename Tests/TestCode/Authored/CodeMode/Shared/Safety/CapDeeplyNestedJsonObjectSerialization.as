/**
 * @version v1
 * @summary Exercises JSON nesting depth limits by constructing a 40-level nested FJsonObject hierarchy and serializing it as the result payload.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:OutputTruncation
 *
 * cap-deeply-nested-json-object-serialization
 */
/**
 * @begin cap-deeply-nested-json-object-serialization
 * @summary Builds a 40-level nested FJsonObject chain iteratively and emits the serialized payload via CodeMode::SetResultJson to test depth guardrails.
 * @topic CodeMode
 */
FJsonObject BuildNestedNode(int32 Level, int32 MaxDepth)
{
	FJsonObject Node;
	Node.SetNumberField("level", Level);
	if (Level >= MaxDepth)
	{
		Node.SetStringField("marker", "deepest-node");
		return Node;
	}
	Node.SetObjectField("child", BuildNestedNode(Level + 1, MaxDepth));
	return Node;
}

void Main()
{
	int32 TargetDepth = 40;
	FJsonObject RootNode = BuildNestedNode(0, TargetDepth);
	FString Serialized = RootNode.SaveToString(false);
	UE_LOGFMT(LogAngelscript, Log, "Serialized {}-level nested JSON object ({} chars).", TargetDepth, Serialized.Len());
	CodeMode::SetResultJson(Serialized);
}
/** @end */
