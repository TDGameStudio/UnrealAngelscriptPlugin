/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_EnumEntryLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_EnumEntryLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_6_Nav_EnumEntryL_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 6;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_EnumEntryLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_6_Nav_EnumEntryL
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 6; }
}
bool Use_NAV_6_Nav_EnumEntryL() { return NS_NAV_6_Nav_EnumEntryL::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 13; }
/** @end */
