/**
 * @summary Assigning UObject::StaticClass() to TSoftClassPtr<AActor> throws Provided class is does not inherit from TSoftClassPtr subtype.
 * @topic Containers, TSoftObjectPtr, GameHost, RuntimeFail
 */

/**
 * @begin AssignClassNotSubtype
 * @summary Assigning UObject::StaticClass() to TSoftClassPtr<AActor> throws Provided class is does not inherit from TSoftClassPtr subtype.
 */
void AssignClassNotSubtype()
{
	TSoftClassPtr<AActor> ClassRef;
	ClassRef = UObject::StaticClass();
}
/** @end */
