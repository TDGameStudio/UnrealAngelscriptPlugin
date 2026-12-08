/**
 * @version v1
 * @summary Mutable GetValue writes through to the stored FName.
 * @topic Containers
 *
 * GetValueReturnsStoredIntFName
 */
/**
 * @begin GetValueReturnsStoredIntFName
 * @summary Mutable GetValue writes through to the stored FName.
 * @topic Containers
 */
bool GetValueReturnsStoredIntFName()
{
	TOptional<FName> Optional;
	Optional.Set(FName("Red"));
	FName& Mutable = Optional.GetValue();
	bool bMutableIsRed = Mutable == FName("Red");
	Mutable = FName("Green");
	const FName& ConstValue = Optional.GetValue();
	return bMutableIsRed && ConstValue == FName("Green");
}
/** @end */
