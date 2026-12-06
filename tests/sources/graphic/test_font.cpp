#include "graphic/test_font.hpp"

#include <vector>

using namespace tests::utility::graphic;

namespace
{
	// The fixture font maps U+0041 ("A") and U+0042 ("B").
	const codePointString TEST_CODE_POINTS { 'A', 'B' };

	// The fixture declares 800/-200 units of ascent/descent and 1000 units per
	// em, so a 16px request scales to 12.8/3.2. FreeType grid-fits metrics to
	// whole pixels, hence the one-pixel tolerance.
	constexpr float ASCENDER_AT_16	  = 12.8f;
	constexpr float DESCENDER_AT_16	  = 3.2f;
	constexpr float LINE_HEIGHT_AT_16 = 16.0f;
	constexpr float METRIC_TOLERANCE  = 1.0f;
}	 // namespace

// Regression: metrics used to be looked up under an empty face name, so a Font
// built from a named asset always reported 0 for every metric.
TEST_F(TestFont, ReportsLineMetricsForNamedAsset)
{
	::utility::graphic::Font font({ *_fontAsset });

	font.processCodePoints(FONT_SIZE, TEST_CODE_POINTS);

	const float ascender   = font.getAscender(FONT_SIZE);
	const float descender  = font.getDescender(FONT_SIZE);
	const float lineHeight = font.getLineHeight(FONT_SIZE);

	EXPECT_NEAR(ascender, ASCENDER_AT_16, METRIC_TOLERANCE);
	EXPECT_NEAR(descender, DESCENDER_AT_16, METRIC_TOLERANCE)
		<< "descenders are reported as positive depths";
	EXPECT_NEAR(lineHeight, LINE_HEIGHT_AT_16, METRIC_TOLERANCE);
	EXPECT_GE(lineHeight, ascender);
}

TEST_F(TestFont, MetricsDoNotDependOnProcessedCodePoints)
{
	::utility::graphic::Font font({ *_fontAsset });

	const float ascender   = font.getAscender(FONT_SIZE);
	const float descender  = font.getDescender(FONT_SIZE);
	const float lineHeight = font.getLineHeight(FONT_SIZE);

	EXPECT_GT(ascender, 0.0f)
		<< "layout metrics must be available before rasterizing glyphs";

	font.processCodePoints(FONT_SIZE, TEST_CODE_POINTS);

	EXPECT_FLOAT_EQ(font.getAscender(FONT_SIZE), ascender);
	EXPECT_FLOAT_EQ(font.getDescender(FONT_SIZE), descender);
	EXPECT_FLOAT_EQ(font.getLineHeight(FONT_SIZE), lineHeight);
}

TEST_F(TestFont, MetricsScaleWithFontSize)
{
	::utility::graphic::Font font({ *_fontAsset });

	const float ascender   = font.getAscender(FONT_SIZE);
	const float lineHeight = font.getLineHeight(FONT_SIZE);

	EXPECT_NEAR(font.getAscender(FONT_SIZE * 2), ascender * 2.0f,
				METRIC_TOLERANCE);
	EXPECT_NEAR(font.getLineHeight(FONT_SIZE * 2), lineHeight * 2.0f,
				METRIC_TOLERANCE);
}

TEST_F(TestFont, FallbackAssetsDoNotChangeMetrics)
{
	const ::utility::File fallback("fallback.ttf", _fontAsset->content());
	::utility::graphic::Font primaryOnly({ *_fontAsset });
	::utility::graphic::Font withFallback({ *_fontAsset, fallback });

	ASSERT_EQ(withFallback.getFontPaths().size(), 2u);

	EXPECT_FLOAT_EQ(withFallback.getAscender(FONT_SIZE),
					primaryOnly.getAscender(FONT_SIZE));
	EXPECT_FLOAT_EQ(withFallback.getDescender(FONT_SIZE),
					primaryOnly.getDescender(FONT_SIZE));
	EXPECT_FLOAT_EQ(withFallback.getLineHeight(FONT_SIZE),
					primaryOnly.getLineHeight(FONT_SIZE));

	EXPECT_EQ(
		withFallback.processCodePoints(FONT_SIZE, TEST_CODE_POINTS).size(),
		TEST_CODE_POINTS.size());
}
