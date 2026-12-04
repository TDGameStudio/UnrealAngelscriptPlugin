/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_CompletionNamespaceColon.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_CompletionNamespaceColon.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_22_Nav_Completion_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 22;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_CompletionNamespaceColon.
 * @topic EditorNavigation
 */
namespace NS_NAV_22_Nav_Completion
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 22; }
}
bool Use_NAV_22_Nav_Completion() { return NS_NAV_22_Nav_Completion::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 29; }
/** @end */
