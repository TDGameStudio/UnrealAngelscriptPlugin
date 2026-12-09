"""Offline generator for UmgWidgetMatrix (G3, GeneratedUE).

Covers Slate layout/style struct properties (`FMargin`, `FLinearColor`) on `UObject` widget
hosts, including `EditAnywhere`/`BlueprintReadWrite` round-trips and layout helper methods.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_umg_group() -> PositiveGroup:
    helpers = """\
UCLASS()
class UGenTestWidget : UObject
{
\tUPROPERTY(EditAnywhere, BlueprintReadWrite)
\tFMargin Padding = FMargin(4.0f, 8.0f, 4.0f, 8.0f);

\tUPROPERTY(EditAnywhere, BlueprintReadWrite)
\tFLinearColor Tint = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

\tUFUNCTION()
\tint32 ComputeLayoutScore() const
\t{
\t\treturn Cast<int>(Padding.GetTotalSpaceAlongHorizontal() + Padding.GetTotalSpaceAlongVertical());
\t}
}"""

    cases = (
        PositiveCase(
            "UmgMarginRoundTrip",
            """\
int UmgMarginRoundTrip()
{
\tUGenTestWidget W = Cast<UGenTestWidget>(NewObject(nullptr, UGenTestWidget::StaticClass()));
\tW.Padding = FMargin(10.0f, 11.0f, 10.0f, 11.0f);
\treturn W.ComputeLayoutScore();
}""",
            "42",
        ),
        PositiveCase(
            "UmgSlateColorAndMargin",
            """\
int UmgSlateColorAndMargin()
{
\tFMargin M(2.0f, 4.0f, 6.0f, 8.0f);
\tFLinearColor C(0.5f, 0.25f, 0.25f, 1.0f);
\treturn Cast<int>(M.GetTotalSpaceAlongHorizontal() + M.GetTotalSpaceAlongVertical()) + Cast<int>(C.A * 22.0f);
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="umg-widget-layout-and-slate-styles",
        summary="UMG widget property round-trip with FMargin and FLinearColor Slate style structs.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("UMG", "Slate"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UmgWidgetMatrix",
        summary="Slate layout/style struct (FMargin, FLinearColor) property round-trip matrix on UObject hosts.",
        positive_groups=[_build_umg_group()],
        domain_topic="GeneratedUE",
    )
