# Shader lighting research

Research from November 2026 into how pixel-art action games light their scenes,
done while the palette lighting in
[ADR-0028](../../book/src/decisions/0028-shader-resolved-palette-lighting.md)
was being prototyped.

- [`report.md`](report.md) is the finished report: how shipped games in the
  genre do lighting, techniques for fires, lit bullets and room moods on a
  restricted palette, and what a full-screen lighting pass is likely to cost on
  Switch-class hardware.
- [`notes/`](notes/) holds the source notes the report was written from, one
  file per question.

It is a snapshot. Statements in the report that carry a link are sourced; the
performance figures are estimates from public hardware numbers, not
measurements. Decisions taken since are in the ADR and the devlog, not here.
