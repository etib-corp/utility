#include "graphic/test_text.hpp"

#include <algorithm>

using namespace utility::graphic;
using namespace tests::utility::graphic;

namespace
{
	constexpr uint32_t FONT_SIZE = 32;
}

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
