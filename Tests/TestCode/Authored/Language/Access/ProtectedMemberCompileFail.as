/**
 * @version v1
 * @summary External caller accessing a protected field is rejected at compile time.
 * @topic Language
 * @topic Access
 * @topic CompileFail
 *
 * ProtectedMemberCompileFail // External caller accessing a protected field is rejected at compile time.
 * ProtectedMemberCompileFail_variant // Variant check: External caller accessing a protected field is rejected at compile time.
 */
/**
 * @begin ProtectedMemberCompileFail
 * @summary External caller accessing a protected field is rejected at compile time.
 * @topic Language
 */
class FProtectedHost
{
	protected int32 Secret = 7;
}
int32 ReadProtected()
{
	FProtectedHost H;
	return H.Secret;
}
/** @end */
/**
 * @begin ProtectedMemberCompileFail_variant
 * @summary Variant check: External caller accessing a protected field is rejected at compile time.
 * @topic Language
 */
// Variant for ProtectedMemberCompileFail
class FProtectedHost
{
	protected int32 Secret = 7;
}
int32 ReadProtected()
{
	FProtectedHost H;
	return H.Secret;
}
/** @end */
