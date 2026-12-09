/**
 * @summary Writing [] for a missing key throws Could not find key in map for index operator.
 * @topic Containers, TMap, GameHost, RuntimeFail
 */

/**
 * @begin IndexMissingKeyWrite
 * @summary Writing [] for a missing key throws Could not find key in map for index operator.
 */
void IndexMissingKeyWrite()
{
	TMap<int, int> Values;
	Values.Add(10, 100);
	Values[99] = 1;
}
/** @end */
