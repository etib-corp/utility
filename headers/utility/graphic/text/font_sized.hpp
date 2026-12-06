/*
** ETIB PROJECT, 2026
** utility
** File description:
** font_sized
*/

#pragma once

#include <map>
#include <memory>
#include <optional>

#include <utility/graphic/texture.hpp>

// Types & structs
#include <utility/graphic/text/code_point.hpp>
#include <utility/graphic/text/glyph.hpp>

namespace utility::graphic
{
	/**
	 * @brief The FontSized class represents a specific size of a font face,
	 * managing the glyphs and texture atlas for that size.
	 *
	 * The FontSized class is responsible for generating glyphs for a specific
	 * font size and managing the texture atlas that contains the rendered
	 * glyphs. It uses the FreeType library to load and render the glyphs, and
	 * it provides functionality to retrieve the generated texture atlas and
	 * glyph information for rendering text.
	 */
	class FontSized
	{
		public:
		/**
		 * @brief Line metrics of a face at a specific font size.
		 *
		 * Values are expressed in pixels. The descender is reported as a
		 * positive distance below the baseline, matching the value returned by
		 * Font::getDescender.
		 */
		struct Metrics {
			/**
			 * @brief Distance from the baseline to the top of the line.
			 */
			float ascender = 0.0f;

			/**
			 * @brief Positive distance from the baseline to the bottom of the
			 * line.
			 */
			float descender = 0.0f;

			/**
			 * @brief Vertical distance between two consecutive baselines.
			 */
			float lineHeight = 0.0f;
		};

		/**
		 * @brief Constructs a FontSized object for a specific font size and
		 * corresponding FreeType face.
		 *
		 * This constructor initializes the FontSized object with the specified
		 * font size and the corresponding FreeType face. It sets up the
		 * necessary data structures for managing glyphs and the texture atlas
		 * for rendering text at the specified size.
		 *
		 * @param fontSize The font size in points for this FontSized object.
		 * @param face The corresponding FreeType face associated with this
		 * FontSized object (opaque handle).
		 */
		FontSized(uint32_t fontSize, void *face);

		/**
		 * @brief Destructs the FontSized object, releasing any allocated
		 * resources.
		 */
		~FontSized() = default;

		/**
		 * @brief Retrieves the texture atlas containing the rendered glyphs for
		 * this font size.
		 *
		 * This method returns a shared pointer to the Texture object that
		 * contains the rendered glyphs for this font size. The texture atlas is
		 * generated based on the glyphs that have been created for this font
		 * size, and it can be used for rendering text with the associated
		 * shader.
		 *
		 * @param shouldRegenerate A boolean flag indicating whether to
		 * regenerate the texture atlas. If true, the atlas will be regenerated
		 * based on the current glyphs; if false, the existing atlas will be
		 * returned.
		 *
		 * @return A shared pointer to the Texture object containing the
		 * rendered glyphs for this font size.
		 */
		std::shared_ptr<Texture> getAtlas(bool shouldRegenerate = false);

		/**
		 * @brief Checks whether a glyph has already been generated for this
		 * font size.
		 *
		 * @param codePoint The Unicode code point to look up.
		 * @return true if the glyph exists in the atlas cache, false otherwise.
		 */
		bool hasGlyph(uint32_t codePoint) const;

		/**
		 * @brief Generates a glyph for a specific Unicode code point and adds
		 * it to the texture atlas.
		 *
		 * This method generates a glyph for the specified Unicode code point
		 * using the FreeType library. It renders the glyph and adds it to the
		 * texture atlas managed by this FontSized object. The generated glyph
		 * information is stored in a map for later retrieval when rendering
		 * text.
		 *
		 * @param codePoint The Unicode code point for which to generate the
		 * glyph.
		 *
		 * @return A Glyph object containing the information about the generated
		 * glyph, including its size, bearing, advance, and texture coordinates
		 * in the atlas.
		 */
		Glyph generateGlyph(uint32_t codePoint);

		/**
		 * @brief Generates glyphs for a string of Unicode code points and adds
		 * them to the texture atlas.
		 *
		 * This method takes a string of Unicode code points and generates the
		 * corresponding glyphs for each code point using the FreeType library.
		 * It renders each glyph and adds them to the texture atlas managed by
		 * this FontSized object. The generated glyph information is stored in a
		 * map for later retrieval when rendering text.
		 *
		 * @param codePoints A string of Unicode code points representing the
		 * characters for which to generate glyphs.
		 *
		 * @return A vector of Glyph objects containing the information about
		 * the generated glyphs for each code point, including their size,
		 * bearing, advance, and texture coordinates in the atlas.
		 */
		std::vector<Glyph> generateGlyphs(const codePointString &codePoints);

		/**
		 * @brief Compute the line metrics of a face without allocating an
		 * atlas or rasterizing a glyph.
		 *
		 * The face's pixel size is set to @p fontSize as a side effect, which
		 * is the same setup glyph rasterization performs before loading a
		 * glyph. This makes the metrics available for layout before any code
		 * point is processed.
		 *
		 * @param fontSize The font size in pixels.
		 * @param face The FreeType face handle (kept opaque).
		 * @return The line metrics, or std::nullopt when the face is invalid
		 * or its pixel size cannot be applied.
		 */
		static std::optional<Metrics> measureMetrics(uint32_t fontSize,
													 void *face);

		/**
		 * @brief Compute glyph metrics for a code point without rasterizing or
		 * mutating the texture atlas.
		 * @param codePoint The Unicode code point to measure.
		 * @return A Glyph whose size, bearing, and advance are populated; uv
		 * coordinates are zero-initialized.
		 */
		Glyph measureGlyph(uint32_t codePoint) const;

		/**
		 * @brief The ascender value for the font size, representing the height
		 * of the tallest glyph above the baseline.
		 */
		float _ascender;

		/**
		 * @brief The descender value for the font size, representing the depth
		 * of the lowest glyph below the baseline.
		 */
		float _descender;

		/**
		 * @brief The line height value for the font size, representing the
		 * vertical distance between lines of text.
		 */
		float _lineHeight;

		protected:
		/**
		 * @brief Generates the texture atlas based on the currently generated
		 * glyphs for this font size.
		 *
		 * This method creates a texture atlas by arranging the generated glyphs
		 * in a grid and rendering them into a single Texture object. It updates
		 * the texture coordinates for each glyph based on their position in the
		 * atlas, allowing for efficient rendering of text using the associated
		 * shader.
		 */
		void generateAtlas();

		/**
		 * @brief Grow the atlas to the given new height, preserving existing
		 * glyphs.
		 * @param newHeight The new atlas height in pixels.
		 */
		void resizeAtlas(int newHeight);

		/**
		 * @brief The font size in points for this FontSized object.
		 */
		std::shared_ptr<Texture> _generatedAtlas;

		/**
		 * @brief The font size in points for this FontSized object.
		 */
		uint32_t _fontSize;

		/**
		 * @brief The corresponding FreeType face associated with this FontSized
		 * object.
		 *
		 * Stored as an opaque handle to keep FreeType types out of the public
		 * API.
		 */
		void *_correspondingFace;

		/**
		 * @brief A map storing the generated glyphs for this font size.
		 */
		std::map<uint32_t, Glyph> _generatedGlyphs;

		/**
		 * @brief The width of the texture atlas.
		 */
		int _atlasWidth;

		/**
		 * @brief The height of the texture atlas.
		 */
		int _atlasHeight;

		/**
		 * @brief The x-coordinate of the pen for glyph placement.
		 */
		int _penX;

		/**
		 * @brief The y-coordinate of the pen for glyph placement.
		 */
		int _penY;

		/**
		 * @brief The height of each row in the texture atlas.
		 */
		int _rowHeight;
	};
}	 // namespace utility::graphic