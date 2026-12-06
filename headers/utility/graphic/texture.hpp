/*
** ETIB PROJECT, 2026
** utility
** File description:
** texture
*/

#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace utility::graphic
{
	/**
	 * @brief The Texture class represents a texture resource that can be used
	 * for rendering in a graphics application.
	 *
	 * The Texture class manages pixel data for a texture, including its width
	 * and height. It provides functionality to store and retrieve pixel data,
	 * which can be used for rendering operations in conjunction with shaders
	 * and materials.
	 */
	class Texture
	{
		public:
		/**
		 * @brief Describes the type of texture, such as albedo, normal,
		 * roughness, or font atlas.
		 */
		enum class TextureType {
			Albedo,		  ///< Represents the albedo (diffuse) texture, which
						  ///< defines the base color of a material.
			Normal,		  ///< Represents the normal map texture, which encodes
						  ///< surface normals for detailed lighting effects.
			Roughness,	  ///< Represents the roughness texture, which defines
						  ///< the surface roughness for specular reflections.
			FontAtlas	  ///< Represents the font atlas texture, which contains
						  ///< pre-rendered glyphs for text rendering.
		};

		/**
		 * @brief Constructs a Texture object with the specified width and
		 * height.
		 *
		 * This constructor initializes a Texture object with the given width
		 * and height, and it sets up the internal pixel data storage for the
		 * texture. The pixel data is stored as a vector of bytes in RGBA
		 * format, allowing for efficient management of texture data for
		 * rendering purposes.
		 *
		 * @param width The width of the texture in pixels.
		 * @param height The height of the texture in pixels.
		 * @param type The type of the texture.
		 */
		Texture(uint32_t width, uint32_t height,
				TextureType type = TextureType::Albedo);

		/**
		 * @brief Destructs the Texture object.
		 */
		~Texture() = default;

		/**
		 * @brief Retrieves the width of the texture.
		 *
		 * This method returns the width of the texture in pixels, which is
		 * stored as a member variable in the Texture class. The width is an
		 * important property of the texture that is used for rendering
		 * operations and managing texture data.
		 *
		 * @return The width of the texture in pixels.
		 */
		[[nodiscard]] uint32_t width() const
		{
			return _width;
		}

		/**
		 * @brief Retrieves the height of the texture.
		 *
		 * This method returns the height of the texture in pixels, which is
		 * stored as a member variable in the Texture class. The height is an
		 * important property of the texture that is used for rendering
		 * operations and managing texture data.
		 *
		 * @return The height of the texture in pixels.
		 */
		[[nodiscard]] uint32_t height() const
		{
			return _height;
		}

		/**
		 * @brief Retrieve the pixel data.
		 * @return Read-only reference to the pixel buffer (RGBA unless this is
		 * a FontAtlas).
		 */
		[[nodiscard]] const std::vector<uint8_t> &pixels() const noexcept
		{
			return _pixels;
		}

		/**
		 * @brief Retrieve the pixel data for mutation.
		 * @return Reference to the pixel buffer. Resizing it is discouraged as
		 * it may break the width*height invariant.
		 */
		[[nodiscard]] std::vector<uint8_t> &pixels() noexcept
		{
			return _pixels;
		}

		/**
		 * @brief Retrieve the type of the texture.
		 * @return The texture type.
		 */
		[[nodiscard]] TextureType type() const noexcept
		{
			return _type;
		}

		/**
		 * @brief Resize the texture to the given dimensions.
		 *
		 * The overlapping top-left region keeps its pixel data while any new
		 * area is zero-filled. For font atlases each pixel is one grayscale
		 * byte; other texture types use four bytes per pixel (RGBA).
		 *
		 * The width and height are updated together with the pixel buffer so
		 * the `width() * height()` invariant always holds.
		 *
		 * @param width The new width in pixels.
		 * @param height The new height in pixels.
		 */
		void resize(uint32_t width, uint32_t height);

		protected:
		/**
		 * @brief The corresponding pixel data for this texture, stored as a
		 * vector of bytes (RGBA format).
		 */
		std::vector<uint8_t> _pixels;

		/**
		 * @brief The type of the texture.
		 */
		TextureType _type;

		/**
		 * @brief The width of the texture in pixels.
		 */
		uint32_t _width;

		/**
		 * @brief The height of the texture in pixels.
		 */
		uint32_t _height;
	};
}	 // namespace utility::graphic