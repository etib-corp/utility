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

#include <utility/graphic/text/text.hpp>
#include <utility/graphic/size.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

namespace utility::graphic
{
	namespace
	{
		constexpr uint32_t LINE_FEED	   = 0x0A;
		constexpr uint32_t CARRIAGE_RETURN = 0x0D;

		/**
		 * @brief Splits code points into lines on line feeds.
		 *
		 * Carriage returns are dropped so CRLF content does not emit a glyph
		 * for the control character. An empty trailing line is preserved so
		 * measurement accounts for content ending with a newline.
		 */
		std::vector<codePointString>
			splitLines(const codePointString &codePoints)
		{
			std::vector<codePointString> lines;
			codePointString currentLine;

			for (const uint32_t codePoint: codePoints) {
				if (codePoint == LINE_FEED) {
					lines.push_back(std::move(currentLine));
					currentLine.clear();
					continue;
				}
				if (codePoint == CARRIAGE_RETURN) {
					continue;
				}
				currentLine.push_back(codePoint);
			}

			lines.push_back(std::move(currentLine));

			return lines;
		}
	}	 // namespace
	Text::Text(std::shared_ptr<RessourceProvider> ressourceProvider,
			   const PoseF &pose, const Color32Bit &color,
			   const std::string &content, uint32_t fontSize,
			   const std::string &font)
		: Renderable(pose, color)
		, logging::Loggable<Text, logging::DefaultLogger>()
		, _content(content)
		, _fontPath(font)
		, _fontSize(fontSize)
	{
		_font	= ressourceProvider->loadFont(_fontPath);
		_meshes = { std::make_shared<Mesh>(std::vector<VertexF> {},
										   std::vector<uint32_t> {}) };
		updateMesh();
	}

	std::shared_ptr<Mesh> Text::getMesh() const
	{
		return _meshes.front();
	}

	const std::string &Text::getFontFamily(void) const
	{
		return _fontPath;
	}

	const std::string &Text::getContent(void) const
	{
		return _content;
	}

	Text &Text::setContent(const std::string &content)
	{
		_content = content;
		updateMesh();
		return *this;
	}

	uint32_t Text::getFontSize(void) const
	{
		return _fontSize;
	}

	Text &Text::setFontSize(uint32_t fontSize)
	{
		_fontSize = fontSize;

		updateMesh();

		return *this;
	}

	Renderable::RenderableType Text::getRenderableType(void) const
	{
		return RenderableType::Text;
	}

	std::string Text::getMaterialName() const
	{
		return this->getFontFamily() + "_" + std::to_string(this->getFontSize())
			+ "_material";
	}

	graphic::SizeF Text::getTextDimensions(void) const
	{
		graphic::SizeF dimensions({ 0.0, 0.0 });

		const std::vector<codePointString> lines =
			splitLines(utf8ToCodepoints(_content));

		double width			 = 0.0;
		double lineContentHeight = 0.0;

		for (const auto &line: lines) {
			const math::Vector2F measured = _font->measureText(_fontSize, line);

			width = std::max(width, static_cast<double>(measured[0]));
			lineContentHeight =
				std::max(lineContentHeight, static_cast<double>(measured[1]));
		}

		double height = lineContentHeight;
		if (lines.size() > 1) {
			height += static_cast<double>(lines.size() - 1)
				* static_cast<double>(_font->getLineHeight(_fontSize));
		}

		dimensions.setWidth(static_cast<float>(width));
		dimensions.setHeight(static_cast<float>(height));

		getLogger().debug() << "Calculated text dimensions for content '"
							<< _content << "' with font size " << _fontSize
							<< ": width = " << dimensions.getWidth()
							<< ", height = " << dimensions.getHeight();

		return dimensions;
	}

	///////////////////////
	// Protected Methods //
	///////////////////////

	void Text::updateMesh(void)
	{
		_meshes.front() = std::make_shared<Mesh>(std::vector<VertexF> {},
												 std::vector<uint32_t> {});

		// Glyph quads are built in local (object) space: the pose position and
		// orientation are applied later through the model matrix, so they are
		// not baked into positions or normals here.
		const math::Vector3F localNormal { 0.0f, 0.0f, -1.0f };

		uint32_t indexOffset = 0;
		const std::vector<codePointString> lines =
			splitLines(utf8ToCodepoints(_content));

		std::vector<std::vector<Glyph>> lineGlyphs;
		lineGlyphs.reserve(lines.size());

		for (const auto &line: lines) {
			lineGlyphs.push_back(_font->processCodePoints(_fontSize, line));
		}

		double baseline			= std::round(_font->getAscender(_fontSize));
		const double lineHeight = _font->getLineHeight(_fontSize);

		for (const auto &glyphs: lineGlyphs) {
			double penX = 0.0;

			for (const auto &g: glyphs) {
				const float xpos =
					static_cast<float>(std::round(penX + g.bearing[VEC_X]));
				const float ypos = static_cast<float>(
					std::round(-baseline + g.bearing[VEC_Y]));

				const float w = g.size[VEC_X];
				const float h = g.size[VEC_Y];

				VertexF v0(PositionF(xpos, ypos, 0.0f), localNormal,
						   math::Vector2F({ g.uvMin[VEC_X], g.uvMin[VEC_Y] }),
						   _color);

				VertexF v1(PositionF(xpos, ypos - h, 0.0f), localNormal,
						   math::Vector2F({ g.uvMin[VEC_X], g.uvMax[VEC_Y] }),
						   _color);

				VertexF v2(PositionF(xpos + w, ypos - h, 0.0f), localNormal,
						   math::Vector2F({ g.uvMax[VEC_X], g.uvMax[VEC_Y] }),
						   _color);

				VertexF v3(PositionF(xpos + w, ypos, 0.0f), localNormal,
						   math::Vector2F({ g.uvMax[VEC_X], g.uvMin[VEC_Y] }),
						   _color);

				_meshes.front()->addIndex(indexOffset + 0);
				_meshes.front()->addIndex(indexOffset + 1);
				_meshes.front()->addIndex(indexOffset + 2);

				_meshes.front()->addIndex(indexOffset + 0);
				_meshes.front()->addIndex(indexOffset + 2);
				_meshes.front()->addIndex(indexOffset + 3);

				_meshes.front()->addVertex(v0);
				_meshes.front()->addVertex(v1);
				_meshes.front()->addVertex(v2);
				_meshes.front()->addVertex(v3);

				indexOffset += 4;
				penX += g.advance;
			}

			baseline += lineHeight;
		}
	}
	std::vector<uint32_t> Text::utf8ToCodepoints(const std::string &str) const
	{
		std::vector<uint32_t> codepoints;

		size_t i = 0;
		while (i < str.size()) {
			uint8_t c0		   = static_cast<uint8_t>(str[i]);
			uint32_t codepoint = 0;
			size_t bytes	   = 0;

			if (c0 < 0x80) {
				codepoint = c0;
				bytes	  = 1;
			} else if (c0 >= 0xC2 && c0 <= 0xDF) {
				codepoint = c0 & 0x1F;
				bytes	  = 2;
			} else if (c0 >= 0xE0 && c0 <= 0xEF) {
				codepoint = c0 & 0x0F;
				bytes	  = 3;
			} else if (c0 >= 0xF0 && c0 <= 0xF4) {
				codepoint = c0 & 0x07;
				bytes	  = 4;
			} else {
				++i;
				continue;
			}

			if (i + bytes > str.size()) {
				break;
			}

			bool valid = true;
			for (size_t j = 1; j < bytes; ++j) {
				uint8_t cc = static_cast<uint8_t>(str[i + j]);
				if ((cc & 0xC0) != 0x80) {
					valid = false;
					break;
				}
				codepoint = (codepoint << 6) | (cc & 0x3F);
			}

			if (valid) {
				if ((bytes == 2 && codepoint < 0x80)
					|| (bytes == 3
						&& (codepoint < 0x800
							|| (codepoint >= 0xD800 && codepoint <= 0xDFFF)))
					|| (bytes == 4
						&& (codepoint < 0x10000 || codepoint > 0x10FFFF))) {
					valid = false;
				}
			}

			if (valid) {
				codepoints.push_back(codepoint);
				i += bytes;
			} else {
				++i;
			}
		}

		return codepoints;
	}
}	 // namespace utility::graphic
