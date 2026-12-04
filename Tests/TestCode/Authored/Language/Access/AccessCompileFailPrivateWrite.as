/**
 * @version v1
 * @summary Compile-fail verification for Access AccessCompileFailPrivateWrite (int32 Locked = 4;).
 * @topic Language
 * @topic Access
 * @topic CompileFail
 *
 * primary-reject // Primary compile-fail check for AccessCompileFailPrivateWrite.
 * secondary-reject // Secondary compile-fail check for AccessCompileFailPrivateWrite.
 */
/**
 * @begin primary-reject
 * @summary Primary compile-fail check for AccessCompileFailPrivateWrite.
 * @topic Language
 */
class FT1_Access_AccessCompileFailPrivateWrite_14
{
	private int32 Secret = 14;
}
int32 Run_T1_Access_AccessCompileFailPrivateWrite_14()
{
	FT1_Access_AccessCompileFailPrivateWrite_14 Obj;
	Obj.Secret = 15;
	return 0;
}
/** @end */
/**
 * @begin secondary-reject
 * @summary Secondary compile-fail check for AccessCompileFailPrivateWrite.
 * @topic Language
 */
class FT1_Access_AccessCompileFailPrivateWrite_14B
{
	private void Lock() {}
}
void Run_T1_Access_AccessCompileFailPrivateWrite_14_B()
{
	FT1_Access_AccessCompileFailPrivateWrite_14B Obj;
	Obj.Lock();
}
/** @end */
