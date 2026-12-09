/**
 * @summary FLinearColor instantiations that must not compile.
 * @topic Unreal, CoreStructs, GameHost, CompileFail
 */

/**
 * @begin desaturate-unsupported
 * @summary FLinearColor.Desaturate is not bound, so this program is rejected.
 */
// The isolated failing program: Desaturate has no script-facing signature.
FLinearColor TryDesaturate()
{
	FLinearColor Color = FLinearColor::Red;
	return Color.Desaturate(0.5);
}
/** @end */
