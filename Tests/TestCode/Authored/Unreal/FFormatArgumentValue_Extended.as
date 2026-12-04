/**
 * @version v1
 * @summary Extended FFormatArgumentValue host API coverage.
 * @topic Unreal
 * @topic FFormatArgumentValue
 */
/**
 * @begin format-arg-int-and-text
 * @summary Verify FFormatArgumentValue construction from int and FText.
 * @topic Unreal
 */
bool TestFormatArgIntAndText()
{
	FFormatArgumentValue IntArg(42);
	FFormatArgumentValue TextArg(FText::FromString("Score"));
	return IntArg.Type != TextArg.Type;
}
/** @end */
/**
 * @begin format-arg-float
 * @summary Verify FFormatArgumentValue construction from float.
 * @topic Unreal
 */
bool TestFormatArgFloat()
{
	FFormatArgumentValue FloatArg(3.5f);
	FFormatArgumentValue IntArg(3);
	return FloatArg.Type != IntArg.Type;
}
/** @end */
