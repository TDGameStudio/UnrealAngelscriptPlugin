/**
 * @summary GetValue on an unset optional throws GetValue() called on Optional when not set! Check the optional with IsSet() first.
 * @topic Containers, TOptional, GameTest, RuntimeFail
 */

/**
 * @begin GetValueUnset
 * @summary GetValue on an unset optional throws GetValue() called on Optional when not set! Check the optional with IsSet() first.
 */
void GetValueUnset()
{
	TOptional<int32> Optional;
	Optional.GetValue();
}
/** @end */
