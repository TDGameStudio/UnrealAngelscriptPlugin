/**
 * @version v1
 * @summary StaticJIT D4: Namespaces, script struct methods, UObject inheritance, virtual override, Super, Cast.
 * @topic StaticJIT
 *
 * D4_OOP // StaticJIT D4: Namespaces, script struct methods, UObject inheritance, virtual override, Super, Cast.
 */
/**
 * @begin D4_OOP
 * @summary StaticJIT D4: Namespaces, script struct methods, UObject inheritance, virtual override, Super, Cast.
 * @topic StaticJIT
 */
namespace D4NS
{
	int32 NSAdd(int32 A, int32 B)
	{
		return A + B + 1;
	}
}

struct FD4Point
{
	int32 X = 0;
	int32 Y = 0;

	int32 Dot(int32 A, int32 B) const
	{
		return X * A + Y * B;
	}
}

class UD4Base : UObject
{
	int32 BaseValue = 10;

	int32 Compute(int32 Factor) const
	{
		return BaseValue * Factor;
	}
}

class UD4Derived : UD4Base
{
	int32 Bonus = 5;

	int32 Compute(int32 Factor) const override
	{
		return Super::Compute(Factor) + Bonus;
	}
}

int32 D4_PolymorphismAndCast(int32 Val, int32 Bonus, int32 Factor)
{
	FD4Point Pt;
	Pt.X = Val;
	Pt.Y = Bonus;
	int32 StructRes = Pt.Dot(2, 3);

	UD4Derived DerObj = Cast<UD4Derived>(NewObject(nullptr, UD4Derived::StaticClass()));
	DerObj.BaseValue = Val;
	DerObj.Bonus = Bonus;
	UD4Base BaseRef = DerObj;
	int32 PolyRes = BaseRef.Compute(Factor);
	UD4Derived CastBack = Cast<UD4Derived>(BaseRef);
	int32 CastBonus = CastBack != nullptr ? CastBack.Bonus : -1000;

	return StructRes + PolyRes + CastBonus + D4NS::NSAdd(Val, Bonus);
}
/** @end */
