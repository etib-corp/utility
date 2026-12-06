#include "graphic/test_texture.hpp"

#include "utility/graphic/texture.hpp"

#include <cstddef>

using namespace utility::graphic;
using namespace tests::utility::graphic;

TEST_F(TestTexture, FontAtlasResizeKeepsDimensionsAndPixelData)
{
	Texture texture(4, 4, Texture::TextureType::FontAtlas);
	texture.pixels()[0]			= 7;
	texture.pixels()[3 * 4 + 2] = 9;

	texture.resize(4, 8);

	EXPECT_EQ(texture.width(), 4u);
	EXPECT_EQ(texture.height(), 8u);
	ASSERT_EQ(texture.pixels().size(), std::size_t { 4 * 8 });
	EXPECT_EQ(texture.pixels()[0], 7);
	EXPECT_EQ(texture.pixels()[3 * 4 + 2], 9);
	for (std::size_t i = 4 * 4; i < texture.pixels().size(); ++i) {
		EXPECT_EQ(texture.pixels()[i], 0);
	}
}

TEST_F(TestTexture, ShrinkingResizeKeepsOverlappingRows)
{
	Texture texture(4, 4, Texture::TextureType::FontAtlas);
	texture.pixels()[1] = 3;

	texture.resize(2, 2);

	EXPECT_EQ(texture.width(), 2u);
	EXPECT_EQ(texture.height(), 2u);
	ASSERT_EQ(texture.pixels().size(), std::size_t { 2 * 2 });
	EXPECT_EQ(texture.pixels()[1], 3);
}

TEST_F(TestTexture, RgbaResizeUsesFourBytesPerPixel)
{
	Texture texture(2, 2);

	texture.resize(3, 4);

	EXPECT_EQ(texture.width(), 3u);
	EXPECT_EQ(texture.height(), 4u);
	EXPECT_EQ(texture.pixels().size(), std::size_t { 3 * 4 * 4 });
}
