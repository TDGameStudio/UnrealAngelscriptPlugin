/**
 * @summary Auto infers loop locals in for initializers and foreach variables.
 * @topic Language, Auto, JIT
 */

/**
 * @begin infer-for-initializer
 * @summary for (auto Index = 0; ...) infers the loop index from its initializer.
 * @topic CoreTest
 */
int ForInitializer()
{
	int Total = 0;
	for (auto Index = 0; Index < 3; ++Index)
	{
		Total += 1;
	}
	return Total;
}
/** @end */

/**
 * @begin infer-for-increment-use
 * @summary An inferred for-index is used in the increment and the body.
 * @topic CoreTest
 */
int ForIncrementUse()
{
	int Total = 0;
	for (auto Index = 0; Index < 3; ++Index)
	{
		Total += Index;
	}
	return Total;
}
/** @end */

/**
 * @begin infer-foreach-value
 * @summary for (auto Value : Values) infers the opForValue type.
 * @topic RuntimeTest, Deferred
 */
struct FIntRange
{
	int First;
	int Last;

	int opForBegin() const
	{
		return First;
	}

	bool opForEnd(int Iterator) const
	{
		return Iterator >= Last;
	}

	void opForNext(int& Iterator) const
	{
		++Iterator;
	}

	int opForValue(int Iterator) const
	{
		return Iterator;
	}
}

int ForeachValue()
{
	FIntRange Values;
	Values.First = 1;
	Values.Last = 4;
	int Total = 0;
	for (auto Value : Values)
	{
		Total += Value;
	}
	return Total;
}
/** @end */

/**
 * @begin infer-foreach-reference
 * @summary for (auto& Value : Values) infers a reference to each element.
 * @topic RuntimeTest, Deferred
 */
struct FMutableRange
{
	int First = 1;
	int Second = 2;
	int Third = 3;

	int opForBegin() const
	{
		return 0;
	}

	bool opForEnd(int Iterator) const
	{
		return Iterator >= 3;
	}

	void opForNext(int& Iterator) const
	{
		++Iterator;
	}

	int& opForValue(int Iterator)
	{
		if (Iterator == 0)
		{
			return First;
		}
		if (Iterator == 1)
		{
			return Second;
		}
		return Third;
	}
}

int ForeachReference()
{
	FMutableRange Values;
	for (auto& Value : Values)
	{
		Value *= 2;
	}
	int Total = 0;
	for (auto Value : Values)
	{
		Total += Value;
	}
	return Total;
}
/** @end */
