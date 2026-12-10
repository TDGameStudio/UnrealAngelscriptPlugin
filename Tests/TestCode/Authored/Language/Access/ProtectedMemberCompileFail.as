/**
 * @summary External caller accessing a protected field is rejected at compile time.
 * @topic Language, Access, CoreTest, CompileFail
 */

/**
 * @begin ProtectedMemberCompileFail
 * @summary External caller accessing a protected field is rejected at compile time.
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
