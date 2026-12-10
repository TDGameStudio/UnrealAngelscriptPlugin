/**
 * @summary Foreach over a script iterable using the opFor protocol.
 * @topic Language, ControlFlow, JIT
 */

/**
 * @begin foreach
 * @summary Complete opForBegin/opForEnd/opForNext/opForValue range and a summing foreach.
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

int ForeachSum()
{
	FIntRange Values;
	Values.First = 1;
	Values.Last = 4;
	int Total = 0;
	for (int Value : Values)
	{
		Total += Value;
	}
	return Total;
}
/** @end */

/**
 * @begin foreach-break-continue
 * @summary Foreach that skips the first value and breaks on a negative sentinel.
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

int ForeachBreakContinue()
{
	FIntRange Values;
	Values.First = 1;
	Values.Last = 6;
	int Total = 0;
	int Index = 0;
	for (int Value : Values)
	{
		++Index;
		if (Index == 1)
		{
			continue;
		}
		if (Value == 5)
		{
			break;
		}
		Total += Value;
	}
	return Total;
}
/** @end */

/**
 * @begin foreach-container-mutation
 * @summary Foreach that writes through opForValue references into stored elements.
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

int ForeachMutate()
{
	FMutableRange Values;
	for (int& Value : Values)
	{
		Value *= 2;
	}
	int Total = 0;
	for (int Value : Values)
	{
		Total += Value;
	}
	return Total;
}
/** @end */

/**
 * @begin foreach-value-reference
 * @summary Value, reference, and const-reference foreach variables over one range.
 * @topic RuntimeTest, Deferred
 */
struct FMutableRange
{
	int First = 10;
	int Second = 20;
	int Third = 30;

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

int ForeachByValue(FMutableRange Values)
{
	int Total = 0;
	for (int Value : Values)
	{
		Total += Value;
		Value = 0;
	}
	return Total;
}

int ForeachByReference(FMutableRange Values)
{
	for (int& Value : Values)
	{
		Value += 1;
	}
	int Total = 0;
	for (int Value : Values)
	{
		Total += Value;
	}
	return Total;
}

int ForeachByConstReference(FMutableRange Values)
{
	int Total = 0;
	for (const int& Value : Values)
	{
		Total += Value;
	}
	return Total;
}
/** @end */

/**
 * @begin foreach-empty-range
 * @summary Foreach over an empty opFor range visits nothing.
 * @topic RuntimeTest, Deferred
 */
struct FEmptyRange
{
	int opForBegin() const
	{
		return 0;
	}

	bool opForEnd(int Iterator) const
	{
		return true;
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

int ForeachEmpty()
{
	FEmptyRange Values;
	int Total = 0;
	for (int Value : Values)
	{
		Total += Value;
	}
	return Total;
}
/** @end */

/**
 * @begin foreach-identifier
 * @summary foreach is an ordinary identifier, not a reserved keyword.
 * @topic CoreTest
 */
int ForeachIdentifier()
{
	int foreach = 1;
	foreach += 5;
	return foreach;
}
/** @end */
