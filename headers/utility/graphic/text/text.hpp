/*
 Copyright (c) 2026 ETIB Corporation

 Permission is hereby granted, free of charge, to any person obtaining a copy of
 this software and associated documentation files (the "Software"), to deal in
 the Software without restriction, including without limitation the rights to
 use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 of the Software, and to permit persons to whom the Software is furnished to do
 so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
 */

/**
 * @file text.hpp
 * @brief Text rendering properties and storage.
 *
 * Declares `graphic::Text`, which encapsulates text content and
 * rendering properties such as font path, font size, and styling options.
 */

#pragma once

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include <utility/graphic/renderable.hpp>

#include <utility/graphic/color.hpp>
#include <utility/graphic/pose.hpp>

#include <utility/graphic/mesh.hpp>

#include <utility/graphic/text/font.hpp>

#include <utility/graphic/color.hpp>
#include <utility/graphic/size.hpp>
#include <utility/math/vector.hpp>

#include <utility/system_io/file.hpp>
#include <utility/ressource_provider.hpp>

#include <utility/graphic/text/code_point.hpp>

#include <utility/logging/loggable.hpp>
#include <utility/logging/default_logger.hpp>

/**
 * @brief Default font color (white).
 */
#define DEFAULT_FONT_COLOR \
	utility::graphic::Color<std::uint8_t>(255, 255, 255, 255)

namespace utility::graphic
{

	/**
	 * @brief Storage for text content and rendering properties.
	 *
	 * Encapsulates all properties needed to render text, including content,
	 * font information and size.
	 */
	class Text:
		public Renderable,
		protected logging::Loggable<Text, logging::DefaultLogger>
	{
		public:
		/**
		 * @brief A supported code point placed by the layout.
		 */
		struct GlyphPlacement {
			std::size_t codePointIndex = 0;	   ///< Index in the decoded content
			math::Vector2F position;	///< Measured top-left (local space)
			math::Vector2F size;		///< Measured ink size
		};

		/**
		 * @brief One laid-out line of text.
		 *
		 * Offsets are code point indices. Line feeds are not part of a line;
		 * they sit between one line's endOffset and the next line's
		 * startOffset.
		 */
		struct Line {
			std::size_t startOffset = 0;	   ///< First code point offset
			std::size_t endOffset	= 0;	   ///< One past the last code point
			float width				= 0.0f;	   ///< Advance width in pixels
			float height			= 0.0f;	   ///< Ink height in pixels
			double baseline			= 0.0;	   ///< Local y of the line baseline
			std::vector<double> caretStops;	   ///< x for [start, end] offsets
			std::vector<GlyphPlacement>
				glyphs;	   ///< Supported code points only
		};

		/**
		 * @brief Caret box in Text-local space (positive y is up).
		 */
		struct CaretPosition {
			math::Vector2F position;	///< Top-left corner of the caret box
			float height = 0.0f;		///< Box height, extending towards -y
		};

		/**
		 * @brief Layout shared by measurement, rendering and editing.
		 *
		 * Offsets count decoded Unicode code points. Unsupported code points do
		 * not render but still occupy a zero-width caret stop.
		 */
		struct Layout {
			std::vector<Line> lines;				 ///< Visual lines, in order
			graphic::SizeF bounds { 0.0f, 0.0f };	 ///< Measured bounds
			float lineHeight = 0.0f;	///< Space between baselines
			float descent	 = 0.0f;	///< Positive font descent

			/**
			 * @brief Get the caret box for a code point offset.
			 * @param codePointOffset Offset into the decoded code points.
			 * @return The caret box, clamped to the content.
			 */
			CaretPosition getCaretPosition(std::size_t codePointOffset) const;

			/**
			 * @brief Find the code point offset nearest to a local point.
			 * @param position Point in Text-local space.
			 * @return The nearest code point offset.
			 */
			std::size_t getOffsetAt(const math::Vector2F &position) const;
		};

		private:
		std::string _content;	   ///< Text content to display
		std::string _fontPath;	   ///< Path to the font file
		float _fontSize;		   ///< Font size in points
		float _maxWidth = 0.0f;	   ///< Wrap width in pixels; <= 0 disables

		/**
		 * @brief Compute the layout for a decoded code point string.
		 * @param codePoints The decoded content.
		 * @return The layout used for measurement and rendering.
		 */
		Layout computeLayout(const codePointString &codePoints) const;

		protected:
		std::shared_ptr<Font>
			_font;	  ///< Shared pointer to the font used for rendering

		/**
		 * @brief Updates the mesh for rendering the text based on the current
		 * content, font, and font size.
		 *
		 * This method regenerates the mesh geometry for the text whenever the
		 * content, font, or font size changes. It uses the Font class to
		 * retrieve the necessary glyph information and constructs a new Mesh
		 * object that represents the geometry of the text for rendering.
		 *
		 * Line feeds split the content into lines. Each line starts at the
		 * left edge of the text and is placed one line height below the
		 * previous line. Carriage returns are ignored so CRLF content is
		 * treated as a single line break.
		 */
		void updateMesh(void);

		/**
		 * @brief Converts a UTF-8 encoded string to a string of Unicode code
		 * points.
		 *
		 * This method takes a UTF-8 encoded string as input and converts it to
		 * a string of Unicode code points, which can be used for rendering text
		 * with the appropriate glyphs. It processes the UTF-8 encoding to
		 * extract the individual Unicode code points and returns them in a
		 * codePointString format, which is a vector of uint32_t values
		 * representing the Unicode code
		 *
		 * @param str The UTF-8 encoded string to convert.
		 *
		 * @return A codePointString containing the Unicode code points
		 * extracted from the input UTF-8 string.
		 */
		codePointString utf8ToCodepoints(const std::string &str)
			const;	  //< Convert UTF-8 string to Unicode code points

		public:
		/**
		 * @brief Constructor.
		 *
		 * This constructor initializes a Text object with the specified
		 * content, font size, and font path. It also takes references to a
		 * RessourceProvider and an SystemIO, which are used to load the
		 * necessary font resources for rendering the text.
		 *
		 * @param ressourceProvider A reference to the RessourceProvider
		 * instance used to load font resources.
		 * @param pose The initial position and orientation for the text.
		 * @param color The initial color of the text.
		 * @param content The text content to be displayed.
		 * @param fontSize The font size in points for rendering the text.
		 * @param font The file path to the font resource to be used for
		 * rendering the text.
		 */
		Text(std::shared_ptr<RessourceProvider> ressourceProvider,
			 const PoseF &pose, const Color32Bit &color,
			 const std::string &content, uint32_t fontSize,
			 const std::string &font);

		/**
		 * @brief Copy constructor.
		 * @param other The Text object to copy from.
		 */
		Text(const Text &other) = delete;

		/**
		 * @brief Move constructor.
		 * @param other The Text object to move from.
		 */
		Text(Text &&other) noexcept = default;

		/**
		 * @brief Get the mesh for rendering the text.
		 *
		 * This method returns a shared pointer to the Mesh object that
		 * represents the geometry of the text for rendering. The mesh is
		 * generated based on the current text content, font, and font size, and
		 * it is updated whenever the text properties change (e.g., when the
		 * content or font size is modified).
		 *
		 * @return A shared pointer to the Mesh object for rendering the text.
		 */
		std::shared_ptr<Mesh> getMesh() const;

		/**
		 * @brief Get the font family (path) used for rendering the text.
		 *
		 * This method returns the path to the font file that is currently being
		 * used to render the text. The font family is determined by the font
		 * file specified during the construction of the Text object or when the
		 * font is changed. It can be used to identify the font being used for
		 * rendering or to retrieve additional font information if needed.
		 *
		 * @return A const reference to the string containing the path to the
		 * font file used for rendering the text.
		 */
		const std::string &getFontFamily(void) const;

		/**
		 * @brief Copy assignment operator.
		 * @param other The Text object to copy from.
		 * @return A reference to this Text object.
		 */
		Text &operator=(const Text &other) = delete;

		/**
		 * @brief Move assignment operator.
		 * @param other The Text object to move from.
		 * @return A reference to this Text object.
		 */
		Text &operator=(Text &&other) noexcept = default;

		/**
		 * @brief Get the text content.
		 * @return Reference to the text content string.
		 */
		const std::string &getContent(void) const;

		/**
		 * @brief Set the text content.
		 * @param content The new text content.
		 * @return Reference to this Text instance for chaining.
		 */
		Text &setContent(const std::string &content);

		/**
		 * @brief Get the font size.
		 * @return Font size in points.
		 */
		uint32_t getFontSize(void) const;

		/**
		 * @brief Get the dimensions of the rendered text.
		 *
		 * This method calculates and returns the dimensions of the rendered
		 * text based on the current content, font, and font size. It uses the
		 * Font class to retrieve the glyph information for the text content and
		 * computes the overall width and height of the text as it would be
		 * rendered, which can be useful for layout and positioning purposes.
		 *
		 * The width is the width of the widest line. The height covers all
		 * lines, including the spacing between them, so it matches the
		 * multiline layout produced by updateMesh().
		 *
		 * @return A SizeF containing the width and height of the rendered
		 * text.
		 */
		graphic::SizeF getTextDimensions(void) const;

		/**
		 * @brief Compute the layout for the current content.
		 *
		 * The layout owns line breaks, measured bounds, glyph placement and
		 * caret positions. It is recomputed from the current state on every
		 * call and does not rasterize glyphs.
		 *
		 * @return The layout of the current content.
		 */
		Layout getLayout(void) const;

		/**
		 * @brief Get the wrap width.
		 * @return The max width in pixels; 0 or less means no wrapping.
		 */
		float getMaxWidth(void) const noexcept;

		/**
		 * @brief Set the wrap width and rebuild the mesh.
		 * @param maxWidth Wrap width in pixels; 0 or less disables wrapping.
		 * @return Reference to this Text instance for chaining.
		 */
		Text &setMaxWidth(float maxWidth);

		/**
		 * @brief Set the font size.
		 * @param fontSize Font size in points.
		 * @return Reference to this Text instance for chaining.
		 */
		Text &setFontSize(uint32_t fontSize);

		/**
		 * @brief Get the RenderableType of this object.
		 * @return RenderableType::Text
		 */
		RenderableType getRenderableType(void) const override;

		/**
		 * @brief Get the material name.
		 * @return The name of the material used for rendering the text.
		 */
		std::string getMaterialName() const override;

		/**
		 * @brief Check if text content is empty.
		 * @return True if content has no characters.
		 */
		bool empty(void) const noexcept
		{
			return _content.empty();
		}

		/**
		 * @brief Check if font path is set.
		 * @return True if a non-empty font path is configured.
		 */
		bool hasFontPath(void) const noexcept
		{
			return !_fontPath.empty();
		}

		/**
		 * @brief Clear text content.
		 * @return Reference to this Text instance for chaining.
		 */
		Text &clearContent(void)
		{
			_content.clear();
			return *this;
		}

		/**
		 * @brief Equality comparison.
		 * @param other Text object to compare with.
		 * @return True when the visible text state is equal.
		 */
		bool operator==(const Text &other) const
		{
			return _content == other._content && _fontPath == other._fontPath
				&& _fontSize == other._fontSize && _maxWidth == other._maxWidth
				&& _color == other._color && _pose == other._pose;
		}

		/**
		 * @brief Inequality comparison.
		 * @param other Text object to compare with.
		 * @return True when any property differs.
		 */
		bool operator!=(const Text &other) const
		{
			return !(*this == other);
		}
	};

}	 // namespace utility::graphic
