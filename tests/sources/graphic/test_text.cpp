#include "graphic/test_text.hpp"

#include <algorithm>

using namespace utility::graphic;
using namespace tests::utility::graphic;

namespace
{
	constexpr uint32_t FONT_SIZE		  = 32;
	constexpr uint32_t A_CODE_POINT		  = 0x41;
	constexpr uint32_t ACUTE_A_CODE_POINT = 0x00E9;

	float
		textWidth(const std::shared_ptr<::utility::RessourceProvider> &provider,
				  const std::string &fontPath, const std::string &content)
	{
		Text text(provider, PoseF(), Color32Bit(), content, FONT_SIZE,
				  fontPath);
		return text.getTextDimensions().getWidth();
	}
}	 // namespace

TEST_F(TestText, SingleLineProducesOneQuad)
{
	Text text(_provider, PoseF(), Color32Bit(), "A", FONT_SIZE, _fontPath);

	ASSERT_NE(text.getMesh(), nullptr);
	EXPECT_EQ(text.getMesh()->getVertices().size(), 4u);
	EXPECT_EQ(text.getMesh()->getIndices().size(), 6u);
}

TEST_F(TestText, NewlineResetsPenAndAdvancesBaseline)
{
	Text singleLine(_provider, PoseF(), Color32Bit(), "A", FONT_SIZE,
					_fontPath);
	Text multiLine(_provider, PoseF(), Color32Bit(), "A\nA", FONT_SIZE,
				   _fontPath);

	ASSERT_EQ(singleLine.getMesh()->getVertices().size(), 4u);
	ASSERT_EQ(multiLine.getMesh()->getVertices().size(), 8u);

	const PositionF singleTop =
		singleLine.getMesh()->getVertices().front().getPosition();
	const PositionF firstLineTop =
		multiLine.getMesh()->getVertices()[0].getPosition();
	const PositionF secondLineTop =
		multiLine.getMesh()->getVertices()[4].getPosition();

	EXPECT_FLOAT_EQ(firstLineTop.getX(), singleTop.getX());
	EXPECT_FLOAT_EQ(firstLineTop.getY(), singleTop.getY());
	EXPECT_FLOAT_EQ(secondLineTop.getX(), firstLineTop.getX());
	EXPECT_LT(secondLineTop.getY(), firstLineTop.getY());
}

TEST_F(TestText, CarriageReturnDoesNotAddAGlyphOrOffset)
{
	Text lineFeed(_provider, PoseF(), Color32Bit(), "A\nA", FONT_SIZE,
				  _fontPath);
	Text carriageReturnLineFeed(_provider, PoseF(), Color32Bit(), "A\r\nA",
								FONT_SIZE, _fontPath);

	const auto &lfVertices	 = lineFeed.getMesh()->getVertices();
	const auto &crlfVertices = carriageReturnLineFeed.getMesh()->getVertices();

	ASSERT_EQ(lfVertices.size(), crlfVertices.size());
	for (size_t i = 0; i < lfVertices.size(); ++i) {
		EXPECT_EQ(lfVertices[i], crlfVertices[i]);
	}
}

TEST_F(TestText, MultilineMeasurementUsesWidestLineAndStackedHeight)
{
	Text singleLine(_provider, PoseF(), Color32Bit(), "A", FONT_SIZE,
					_fontPath);
	Text twoLines(_provider, PoseF(), Color32Bit(), "A\nA", FONT_SIZE,
				  _fontPath);
	Text threeLines(_provider, PoseF(), Color32Bit(), "A\nA\nA", FONT_SIZE,
					_fontPath);
	Text wideSecondLine(_provider, PoseF(), Color32Bit(), "A\nBB", FONT_SIZE,
						_fontPath);
	Text wideLine(_provider, PoseF(), Color32Bit(), "BB", FONT_SIZE, _fontPath);

	const SizeF singleDimensions	= singleLine.getTextDimensions();
	const SizeF twoLineDimensions	= twoLines.getTextDimensions();
	const SizeF threeLineDimensions = threeLines.getTextDimensions();
	const SizeF wideLineDimensions	= wideLine.getTextDimensions();
	const SizeF mixedLineDimensions = wideSecondLine.getTextDimensions();

	EXPECT_FLOAT_EQ(twoLineDimensions.getWidth(), singleDimensions.getWidth());
	EXPECT_GT(twoLineDimensions.getHeight(), singleDimensions.getHeight());
	EXPECT_FLOAT_EQ(
		twoLineDimensions.getHeight() - singleDimensions.getHeight(),
		threeLineDimensions.getHeight() - twoLineDimensions.getHeight());
	EXPECT_FLOAT_EQ(
		mixedLineDimensions.getWidth(),
		std::max(singleDimensions.getWidth(), wideLineDimensions.getWidth()));
}

TEST_F(TestText, EmptyLinesReserveVerticalSpace)
{
	Text singleLine(_provider, PoseF(), Color32Bit(), "A", FONT_SIZE,
					_fontPath);
	Text twoLines(_provider, PoseF(), Color32Bit(), "A\nA", FONT_SIZE,
				  _fontPath);
	Text blankLine(_provider, PoseF(), Color32Bit(), "A\n\nA", FONT_SIZE,
				   _fontPath);

	const SizeF singleDimensions	= singleLine.getTextDimensions();
	const SizeF twoLineDimensions	= twoLines.getTextDimensions();
	const SizeF blankLineDimensions = blankLine.getTextDimensions();

	EXPECT_FLOAT_EQ(
		blankLineDimensions.getHeight() - singleDimensions.getHeight(),
		2.0f * (twoLineDimensions.getHeight() - singleDimensions.getHeight()));
}

TEST_F(TestText, FontMeasureCodePointsIsIndexAligned)
{
	std::shared_ptr<Font> font = _provider->loadFont(_fontPath);

	ASSERT_TRUE(font->hasGlyph(A_CODE_POINT));
	ASSERT_TRUE(font->hasGlyph(ACUTE_A_CODE_POINT));

	const auto metrics = font->measureCodePoints(
		FONT_SIZE, { A_CODE_POINT, 0x5A, ACUTE_A_CODE_POINT });

	ASSERT_EQ(metrics.size(), 3u);
	ASSERT_TRUE(metrics[0].has_value());
	EXPECT_FALSE(metrics[1].has_value());
	ASSERT_TRUE(metrics[2].has_value());
	EXPECT_FLOAT_EQ(metrics[2]->advance, metrics[0]->advance);
}

TEST_F(TestText, LayoutBoundsMatchGetTextDimensions)
{
	Text text(_provider, PoseF(), Color32Bit(), "A A", FONT_SIZE, _fontPath);

	const Text::Layout layout = text.getLayout();
	const SizeF dimensions	  = text.getTextDimensions();
	EXPECT_FLOAT_EQ(layout.bounds.getWidth(), dimensions.getWidth());
	EXPECT_FLOAT_EQ(layout.bounds.getHeight(), dimensions.getHeight());

	text.setMaxWidth(textWidth(_provider, _fontPath, "A") + 1.0f);
	const Text::Layout wrappedLayout = text.getLayout();
	const SizeF wrappedDimensions	 = text.getTextDimensions();
	EXPECT_FLOAT_EQ(wrappedLayout.bounds.getWidth(),
					wrappedDimensions.getWidth());
	EXPECT_FLOAT_EQ(wrappedLayout.bounds.getHeight(),
					wrappedDimensions.getHeight());
}

TEST_F(TestText, SoftWrapBreaksAfterSpace)
{
	const float singleWidth = textWidth(_provider, _fontPath, "A");
	Text text(_provider, PoseF(), Color32Bit(), "A A", FONT_SIZE, _fontPath);
	text.setMaxWidth(singleWidth + 1.0f);

	const Text::Layout layout = text.getLayout();

	ASSERT_EQ(layout.lines.size(), 2u);
	EXPECT_EQ(layout.lines[0].startOffset, 0u);
	EXPECT_EQ(layout.lines[0].endOffset, 2u);
	EXPECT_EQ(layout.lines[1].startOffset, 2u);
	EXPECT_EQ(layout.lines[1].endOffset, 3u);
	EXPECT_FLOAT_EQ(layout.lines[0].width, singleWidth);
	EXPECT_FLOAT_EQ(layout.bounds.getWidth(), singleWidth);

	ASSERT_FALSE(layout.lines[1].caretStops.empty());
	EXPECT_FLOAT_EQ(layout.lines[1].caretStops.front(), 0.0f);
	EXPECT_LT(layout.lines[1].baseline, layout.lines[0].baseline);

	// The space still renders as a (degenerate) quad.
	EXPECT_EQ(text.getMesh()->getVertices().size(), 12u);
}

TEST_F(TestText, HardBreakSplitsOverlongWord)
{
	const float singleWidth = textWidth(_provider, _fontPath, "A");
	Text text(_provider, PoseF(), Color32Bit(), "AA", FONT_SIZE, _fontPath);
	text.setMaxWidth(singleWidth + 1.0f);

	const Text::Layout layout = text.getLayout();

	ASSERT_EQ(layout.lines.size(), 2u);
	EXPECT_EQ(layout.lines[0].startOffset, 0u);
	EXPECT_EQ(layout.lines[0].endOffset, 1u);
	EXPECT_EQ(layout.lines[1].startOffset, 1u);
	EXPECT_EQ(layout.lines[1].endOffset, 2u);

	for (const auto &line: layout.lines) {
		EXPECT_LE(line.width, text.getMaxWidth());
	}
	EXPECT_EQ(text.getMesh()->getVertices().size(), 8u);
}

TEST_F(TestText, SoftWrappedHeightMatchesExplicitMultiline)
{
	const float singleWidth = textWidth(_provider, _fontPath, "A");

	Text wrapped(_provider, PoseF(), Color32Bit(), "A A", FONT_SIZE, _fontPath);
	wrapped.setMaxWidth(singleWidth + 1.0f);

	Text explicitLines(_provider, PoseF(), Color32Bit(), "A\nA", FONT_SIZE,
					   _fontPath);

	EXPECT_FLOAT_EQ(wrapped.getTextDimensions().getHeight(),
					explicitLines.getTextDimensions().getHeight());
}

TEST_F(TestText, ZeroOrNegativeMaxWidthDisablesWrapping)
{
	Text text(_provider, PoseF(), Color32Bit(), "A A", FONT_SIZE, _fontPath);

	const Text::Layout defaultLayout = text.getLayout();
	text.setMaxWidth(-1.0f);
	const Text::Layout negativeLayout = text.getLayout();

	ASSERT_EQ(defaultLayout.lines.size(), 1u);
	ASSERT_EQ(negativeLayout.lines.size(), 1u);
	EXPECT_FLOAT_EQ(defaultLayout.bounds.getWidth(),
					negativeLayout.bounds.getWidth());
	EXPECT_FLOAT_EQ(defaultLayout.bounds.getHeight(),
					negativeLayout.bounds.getHeight());

	text.setMaxWidth(0.0f);
	EXPECT_FLOAT_EQ(text.getMaxWidth(), 0.0f);
	EXPECT_EQ(text.getLayout().lines.size(), 1u);
}

TEST_F(TestText, CaretMapsOffsetsOnWrappedLines)
{
	const float singleWidth = textWidth(_provider, _fontPath, "A");
	Text text(_provider, PoseF(), Color32Bit(), "A A", FONT_SIZE, _fontPath);
	text.setMaxWidth(singleWidth + 1.0f);

	const Text::Layout layout = text.getLayout();
	ASSERT_EQ(layout.lines.size(), 2u);

	const Text::CaretPosition endOfFirst = layout.getCaretPosition(1);
	EXPECT_FLOAT_EQ(endOfFirst.position[VEC_X], singleWidth);
	EXPECT_FLOAT_EQ(endOfFirst.height, layout.lineHeight);

	const Text::CaretPosition startOfSecond =
		layout.getCaretPosition(layout.lines[1].startOffset);
	EXPECT_FLOAT_EQ(startOfSecond.position[VEC_X], 0.0f);
	EXPECT_LT(startOfSecond.position[VEC_Y], endOfFirst.position[VEC_Y]);

	EXPECT_EQ(layout.getOffsetAt(endOfFirst.position), 1u);
	EXPECT_EQ(layout.getOffsetAt(startOfSecond.position), 2u);

	const Text::CaretPosition endOfContent = layout.getCaretPosition(3);
	EXPECT_FLOAT_EQ(endOfContent.position[VEC_X], singleWidth);

	const Text::CaretPosition clamped = layout.getCaretPosition(99);
	EXPECT_FLOAT_EQ(clamped.position[VEC_X], singleWidth);
}

TEST_F(TestText, CaretAtExplicitNewlineBelongsToPreviousLine)
{
	const float singleWidth = textWidth(_provider, _fontPath, "A");
	Text text(_provider, PoseF(), Color32Bit(), "A\nA", FONT_SIZE, _fontPath);

	const Text::Layout layout = text.getLayout();
	ASSERT_EQ(layout.lines.size(), 2u);

	const Text::CaretPosition beforeNewline = layout.getCaretPosition(1);
	const Text::CaretPosition afterNewline	= layout.getCaretPosition(2);

	EXPECT_FLOAT_EQ(beforeNewline.position[VEC_X], singleWidth);
	EXPECT_FLOAT_EQ(afterNewline.position[VEC_X], 0.0f);
	EXPECT_LT(afterNewline.position[VEC_Y], beforeNewline.position[VEC_Y]);
}

TEST_F(TestText, CarriageReturnOffsetsStayOnSameLine)
{
	const float singleWidth = textWidth(_provider, _fontPath, "A");
	Text text(_provider, PoseF(), Color32Bit(), "A\r\nA", FONT_SIZE, _fontPath);

	const Text::Layout layout = text.getLayout();
	ASSERT_EQ(layout.lines.size(), 2u);

	EXPECT_FLOAT_EQ(layout.getCaretPosition(1).position[VEC_X], singleWidth);
	EXPECT_FLOAT_EQ(layout.getCaretPosition(2).position[VEC_X], singleWidth);
	EXPECT_FLOAT_EQ(layout.getCaretPosition(3).position[VEC_X], 0.0f);
	EXPECT_LT(layout.getCaretPosition(3).position[VEC_Y],
			  layout.getCaretPosition(2).position[VEC_Y]);
}

TEST_F(TestText, EmptyLineCaretAndBounds)
{
	Text text(_provider, PoseF(), Color32Bit(), "A\n\nA", FONT_SIZE, _fontPath);

	const Text::Layout layout = text.getLayout();
	ASSERT_EQ(layout.lines.size(), 3u);
	EXPECT_EQ(layout.lines[1].startOffset, 2u);
	EXPECT_EQ(layout.lines[1].endOffset, 2u);
	ASSERT_EQ(layout.lines[1].caretStops.size(), 1u);
	EXPECT_FLOAT_EQ(layout.lines[1].caretStops.front(), 0.0f);

	const Text::CaretPosition middleCaret = layout.getCaretPosition(2);
	EXPECT_FLOAT_EQ(middleCaret.position[VEC_X], 0.0f);
	EXPECT_LT(middleCaret.position[VEC_Y],
			  layout.getCaretPosition(1).position[VEC_Y]);
	EXPECT_GT(middleCaret.position[VEC_Y],
			  layout.getCaretPosition(3).position[VEC_Y]);
}

TEST_F(TestText, EmptyContentAndTrailingNewline)
{
	Text empty(_provider, PoseF(), Color32Bit(), "", FONT_SIZE, _fontPath);

	const Text::Layout emptyLayout = empty.getLayout();
	ASSERT_EQ(emptyLayout.lines.size(), 1u);
	EXPECT_EQ(emptyLayout.lines[0].startOffset, 0u);
	EXPECT_EQ(emptyLayout.lines[0].endOffset, 0u);
	EXPECT_FLOAT_EQ(emptyLayout.bounds.getWidth(), 0.0f);
	EXPECT_FLOAT_EQ(emptyLayout.bounds.getHeight(), 0.0f);
	EXPECT_FLOAT_EQ(emptyLayout.getCaretPosition(0).position[VEC_X], 0.0f);
	EXPECT_EQ(emptyLayout.getOffsetAt(utility::math::Vector2F { 0.0f, 0.0f }),
			  0u);

	Text single(_provider, PoseF(), Color32Bit(), "A", FONT_SIZE, _fontPath);
	Text trailing(_provider, PoseF(), Color32Bit(), "A\n", FONT_SIZE,
				  _fontPath);

	const Text::Layout trailingLayout = trailing.getLayout();
	ASSERT_EQ(trailingLayout.lines.size(), 2u);
	EXPECT_EQ(trailingLayout.lines[1].startOffset, 2u);
	EXPECT_FLOAT_EQ(trailing.getTextDimensions().getHeight(),
					single.getTextDimensions().getHeight()
						+ trailingLayout.lineHeight);

	const Text::CaretPosition lastCaret = trailingLayout.getCaretPosition(2);
	EXPECT_FLOAT_EQ(lastCaret.position[VEC_X], 0.0f);
	EXPECT_LT(lastCaret.position[VEC_Y],
			  trailingLayout.getCaretPosition(1).position[VEC_Y]);
}

TEST_F(TestText, AccentedCodePointsAreSingleOffsets)
{
	const std::string acuteA = "\xC3\xA9";

	Text accented(_provider, PoseF(), Color32Bit(), acuteA, FONT_SIZE,
				  _fontPath);
	Text plainA(_provider, PoseF(), Color32Bit(), "A", FONT_SIZE, _fontPath);

	const Text::Layout layout = accented.getLayout();
	ASSERT_EQ(layout.lines.size(), 1u);
	ASSERT_EQ(layout.lines[0].endOffset, 1u);
	ASSERT_EQ(layout.lines[0].glyphs.size(), 1u);

	ASSERT_EQ(accented.getMesh()->getVertices().size(),
			  plainA.getMesh()->getVertices().size());
	for (std::size_t i = 0; i < accented.getMesh()->getVertices().size(); ++i) {
		// The fixture maps U+00E9 and U+0041 to the same outline, but the
		// atlas caches per code point, so only placement is comparable.
		const PositionF accentedPosition =
			accented.getMesh()->getVertices()[i].getPosition();
		const PositionF plainPosition =
			plainA.getMesh()->getVertices()[i].getPosition();
		EXPECT_FLOAT_EQ(accentedPosition.getX(), plainPosition.getX());
		EXPECT_FLOAT_EQ(accentedPosition.getY(), plainPosition.getY());
	}

	EXPECT_FLOAT_EQ(layout.getCaretPosition(1).position[VEC_X],
					textWidth(_provider, _fontPath, "A"));

	Text repeated(_provider, PoseF(), Color32Bit(), acuteA + acuteA, FONT_SIZE,
				  _fontPath);
	repeated.setMaxWidth(textWidth(_provider, _fontPath, "A") + 1.0f);

	const Text::Layout repeatedLayout = repeated.getLayout();
	ASSERT_EQ(repeatedLayout.lines.size(), 2u);
	EXPECT_EQ(repeatedLayout.lines[0].endOffset, 1u);
	EXPECT_EQ(repeatedLayout.lines[1].startOffset, 1u);
	EXPECT_FLOAT_EQ(repeatedLayout.getCaretPosition(1).position[VEC_X], 0.0f);
}

TEST_F(TestText, UnsupportedCodePointKeepsAlignment)
{
	Text text(_provider, PoseF(), Color32Bit(), "AZA", FONT_SIZE, _fontPath);

	const Text::Layout layout = text.getLayout();
	ASSERT_EQ(layout.lines.size(), 1u);
	ASSERT_EQ(layout.lines[0].glyphs.size(), 2u);
	EXPECT_EQ(text.getMesh()->getVertices().size(), 8u);

	ASSERT_EQ(layout.lines[0].caretStops.size(), 4u);
	EXPECT_DOUBLE_EQ(layout.lines[0].caretStops[1],
					 layout.lines[0].caretStops[2]);
	EXPECT_FLOAT_EQ(layout.getCaretPosition(1).position[VEC_X],
					layout.getCaretPosition(2).position[VEC_X]);
}
