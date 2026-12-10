/**
 * @summary Reading [] for a missing key throws Could not find key in map for index operator.
 * @topic Containers, TMap, GameTest, RuntimeFail
 */

/**
 * @begin IndexMissingKey
 * @summary Reading [] for a missing key throws Could not find key in map for index operator.
 */
void IndexMissingKey()
{
	TMap<int, int> Values;
	Values.Add(10, 100);
	int Missing = Values[99];
}
/** @end */
