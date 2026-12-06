#include "graphic/test_font_sized.hpp"

#include <utility/graphic/text/font.hpp>
#include <utility/graphic/text/font_sized.hpp>
#include <utility/graphic/texture.hpp>
#include <utility/system_io/file.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <ft2build.h>
#include FT_FREETYPE_H

using namespace utility::graphic;
using namespace tests::utility::graphic;

namespace
{
	constexpr uint32_t FONT_SIZE		= 160;
	constexpr uint32_t FIRST_CODE_POINT = '!';
	constexpr uint32_t LAST_CODE_POINT	= '{';

	std::string fontAssetPath()
	{
		return std::string(UTILITY_TEST_ASSETS_DIR)
			+ "/fonts/Roboto-Regular-ASCII.ttf";
	}

	codePointString asciiCodePoints()
	{
		codePointString codePoints;
		codePoints.reserve(LAST_CODE_POINT - FIRST_CODE_POINT + 1);
		for (uint32_t c = FIRST_CODE_POINT; c <= LAST_CODE_POINT; ++c) {
			codePoints.push_back(c);
		}
		return codePoints;
	}

	void expectUvMatchesPixelSize(const Glyph &glyph, uint32_t width,
								  uint32_t height)
	{
		const float uSpan =
			(glyph.uvMax[0] - glyph.uvMin[0]) * static_cast<float>(width);
		const float vSpan =
			(glyph.uvMax[1] - glyph.uvMin[1]) * static_cast<float>(height);

		EXPECT_NEAR(uSpan, glyph.size[0], 0.01f);
		EXPECT_NEAR(vSpan, glyph.size[1], 0.01f);
	}
}	 // namespace

void TestFontSized::SetUp(void)
{
	std::ifstream stream(fontAssetPath(), std::ios::binary);
	ASSERT_TRUE(stream.is_open()) << "Missing test font: " << fontAssetPath();

	_fontData.assign(std::istreambuf_iterator<char>(stream),
					 std::istreambuf_iterator<char>());
	ASSERT_FALSE(_fontData.empty());

	FT_Library library = nullptr;
	ASSERT_EQ(FT_Init_FreeType(&library), 0);
	_library = library;

	FT_Face face = nullptr;
	ASSERT_EQ(FT_New_Memory_Face(
				  library, reinterpret_cast<const FT_Byte *>(_fontData.data()),
				  static_cast<FT_Long>(_fontData.size()), 0, &face),
			  0);
	_face = face;

	_fontSized = std::make_shared<FontSized>(FONT_SIZE, _face);
}

void TestFontSized::TearDown(void)
{
	_fontSized.reset();

	if (_face) {
		FT_Done_Face(static_cast<FT_Face>(_face));
		_face = nullptr;
	}
	if (_library) {
		FT_Done_FreeType(static_cast<FT_Library>(_library));
		_library = nullptr;
	}
}

TEST_F(TestFontSized, AtlasDimensionsStayConsistentAfterGrowth)
{
	auto atlas = _fontSized->getAtlas();
	ASSERT_EQ(atlas->width(), 1024u);
	ASSERT_EQ(atlas->height(), 1024u);

	const uint32_t initialHeight = atlas->height();

	_fontSized->generateGlyphs(asciiCodePoints());

	ASSERT_GT(atlas->height(), initialHeight);
	EXPECT_EQ(atlas->width(), 1024u);
	EXPECT_EQ(atlas->pixels().size(),
			  static_cast<std::size_t>(atlas->width()) * atlas->height());
}

TEST_F(TestFontSized, CachedGlyphUvSpanMatchesPixelHeightAfterGrowth)
{
	const Glyph before = _fontSized->generateGlyph(FIRST_CODE_POINT);

	_fontSized->generateGlyphs(asciiCodePoints());

	auto atlas = _fontSized->getAtlas();
	ASSERT_GT(atlas->height(), 1024u);

	const std::optional<Glyph> after =
		_fontSized->cachedGlyph(FIRST_CODE_POINT);
	ASSERT_TRUE(after.has_value());

	EXPECT_FLOAT_EQ(after->size[0], before.size[0]);
	EXPECT_FLOAT_EQ(after->size[1], before.size[1]);
	expectUvMatchesPixelSize(*after, atlas->width(), atlas->height());
}

TEST_F(TestFontSized, EveryCachedGlyphUvMatchesAtlasAfterGrowth)
{
	_fontSized->generateGlyphs(asciiCodePoints());

	auto atlas = _fontSized->getAtlas();
	ASSERT_GT(atlas->height(), 1024u);

	for (uint32_t c = FIRST_CODE_POINT; c <= LAST_CODE_POINT; ++c) {
		const std::optional<Glyph> glyph = _fontSized->cachedGlyph(c);
		ASSERT_TRUE(glyph.has_value());

		expectUvMatchesPixelSize(*glyph, atlas->width(), atlas->height());
		EXPECT_GE(glyph->uvMin[0], 0.0f);
		EXPECT_LE(glyph->uvMax[0], 1.0f);
		EXPECT_GE(glyph->uvMin[1], 0.0f);
		EXPECT_LE(glyph->uvMax[1], 1.0f);
	}
}

TEST_F(TestFontSized, BatchGenerationRefreshesGlyphsAfterGrowth)
{
	// Cache the first glyph before the batch so it must be refreshed.
	_fontSized->generateGlyph(FIRST_CODE_POINT);

	const codePointString codePoints = asciiCodePoints();
	const std::vector<Glyph> glyphs	 = _fontSized->generateGlyphs(codePoints);

	auto atlas = _fontSized->getAtlas();
	ASSERT_GT(atlas->height(), 1024u);
	ASSERT_EQ(glyphs.size(), codePoints.size());

	expectUvMatchesPixelSize(glyphs.front(), atlas->width(), atlas->height());
	expectUvMatchesPixelSize(glyphs.back(), atlas->width(), atlas->height());
}

TEST_F(TestFontSized, AtlasRevisionAdvancesOnGrowth)
{
	const uint64_t before = _fontSized->atlasRevision();

	_fontSized->generateGlyphs(asciiCodePoints());

	EXPECT_GT(_fontSized->atlasRevision(), before);
}

TEST_F(TestFontSized, FontBatchReturnsUvsMatchingGrownAtlas)
{
	utility::File fontAsset("Roboto-Regular-ASCII.ttf", _fontData);
	Font font(std::vector<utility::File> { fontAsset });

	std::shared_ptr<Texture> atlas;
	font.onNewTextureCreated = [&atlas](std::string,
										std::shared_ptr<Texture> created) {
		atlas = std::move(created);
	};

	const codePointString codePoints = asciiCodePoints();
	const std::vector<Glyph> glyphs =
		font.processCodePoints(FONT_SIZE, codePoints);

	ASSERT_TRUE(atlas);
	ASSERT_GT(atlas->height(), 1024u);
	ASSERT_EQ(glyphs.size(), codePoints.size());
	EXPECT_EQ(atlas->pixels().size(),
			  static_cast<std::size_t>(atlas->width()) * atlas->height());

	expectUvMatchesPixelSize(glyphs.front(), atlas->width(), atlas->height());
	expectUvMatchesPixelSize(glyphs.back(), atlas->width(), atlas->height());
}
