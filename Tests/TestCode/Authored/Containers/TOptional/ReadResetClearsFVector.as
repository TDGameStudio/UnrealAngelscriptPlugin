/**
 * @version v1
 * @summary A const& TOptional<FVector> still reports set before Reset.
 * @topic Containers
 *
 * ReadResetClearsFVector
 */
/**
 * @begin ReadResetClearsFVector
 * @summary A const& TOptional<FVector> still reports set before Reset.
 * @topic Containers
 */
bool ReadResetClearsFVector(const TOptional<FVector>& Value)
{
	return Value.IsSet() && Value.GetValue().Equals(FVector(1.0f, 0.0f, 0.0f));
}
/** @end */
