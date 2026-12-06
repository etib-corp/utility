/*
** ETIB PROJECT, 2026
** utility
** File description:
** texture
*/

#include <utility/graphic/texture.hpp>

#include <algorithm>
#include <cstddef>

namespace utility::graphic
{
	namespace
	{
		std::size_t bytesPerPixel(Texture::TextureType type)
		{
			return type == Texture::TextureType::FontAtlas ? 1u : 4u;
		}
	}	 // namespace

	Texture::Texture(uint32_t width, uint32_t height, TextureType type)
		: _type(type)
		, _width(width)
		, _height(height)
	{
		if (type == TextureType::FontAtlas) {
			_pixels.resize(
				width * height,
				0);	   // Initialize pixel data with zeros (grayscale)
		} else {
			_pixels.resize(width * height * 4, 0);
		}
	}

	void Texture::resize(uint32_t width, uint32_t height)
	{
		if (width == _width && height == _height) {
			return;
		}

		const std::size_t bpp = bytesPerPixel(_type);
		const std::size_t newCapacity =
			static_cast<std::size_t>(width) * height * bpp;

		std::vector<uint8_t> resized(newCapacity, 0);

		const uint32_t copiedWidth	= std::min(_width, width);
		const uint32_t copiedHeight = std::min(_height, height);

		for (uint32_t y = 0; y < copiedHeight; ++y) {
			const std::size_t srcRowStart =
				static_cast<std::size_t>(y) * _width * bpp;
			const std::size_t dstRowStart =
				static_cast<std::size_t>(y) * width * bpp;

			std::copy_n(
				_pixels.begin() + static_cast<std::ptrdiff_t>(srcRowStart),
				static_cast<std::ptrdiff_t>(copiedWidth * bpp),
				resized.begin() + static_cast<std::ptrdiff_t>(dstRowStart));
		}

		_pixels.swap(resized);
		_width	= width;
		_height = height;
	}
}	 // namespace utility::graphic
