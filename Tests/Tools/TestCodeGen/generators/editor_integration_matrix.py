"""Offline generator for EditorIntegrationMatrix (G6, GeneratedUE).

Covers Editor integration metadata surfaces:
- CallInEditor UFUNCTIONs
- Category / ToolTip / ShortTooltip / DisplayName / EditCondition metadata
- Blueprintable editor actor / component inspection classes
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_editor_matrix_group() -> PositiveGroup:
    helpers = """\
UCLASS(Blueprintable, Meta = (DisplayName = "GenEditorTool", ShortTooltip = "Editor matrix probe"))
class UGenEditorToolHost : UObject
{
\tUPROPERTY(EditAnywhere, Category = "Editor|General")
\tbool bEnableOverride = true;

\tUPROPERTY(EditAnywhere, Category = "Editor|General", Meta = (EditCondition = "bEnableOverride", ClampMin = "0", ClampMax = "100"))
\tint32 OverrideValue = 42;

\tUFUNCTION(CallInEditor, Category = "Editor|Actions")
\tint32 RunEditorAction() const
\t{
\t\treturn bEnableOverride ? OverrideValue : 0;
\t}
}"""

    cases = (
        PositiveCase(
            "EditorToolActionRoundTrip",
            """\
int EditorToolActionRoundTrip()
{
\tUGenEditorToolHost Tool = Cast<UGenEditorToolHost>(NewObject(nullptr, UGenEditorToolHost::StaticClass()));
\treturn Tool.RunEditorAction();
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="editor-callineditor-and-metadata-matrix",
        summary="CallInEditor, EditCondition, ClampMin/Max, and DisplayName editor integration metadata.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("EditorIntegration", "Metadata"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="EditorIntegrationMatrix",
        summary="Editor integration CallInEditor, EditCondition, and reflection metadata matrix.",
        positive_groups=[_build_editor_matrix_group()],
        domain_topic="GeneratedUE",
    )
