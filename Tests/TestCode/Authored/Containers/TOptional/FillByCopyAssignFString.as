/**
 * @version v1
 * @summary An & TOptional<FString> is filled by copy assignment.
 * @topic Containers
 *
 * FillByCopyAssignFString
 */
/**
 * @begin FillByCopyAssignFString
 * @summary An & TOptional<FString> is filled by copy assignment.
 * @topic Containers
 */
void FillByCopyAssignFString(TOptional<FString>& Result)
{
	TOptional<FString> Source;
	Source.Set("alpha");
	Result = Source;
}
/** @end */
