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
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace utility::graphic
{
	namespace
	{
		constexpr uint32_t LINE_FEED	   = 0x0A;
		constexpr uint32_t CARRIAGE_RETURN = 0x0D;
		constexpr uint32_t SPACE		   = 0x20;

		/**
		 * @brief Code point range of one explicit paragraph.
		 */
		struct Paragraph {
			std::size_t begin = 0;
			std::size_t end	  = 0;	  ///< One past the last code point
		};

		/**
		 * @brief Code point range of one visual line.
		 */
		struct LineRange {
			std::size_t begin = 0;
			std::size_t end	  = 0;	  ///< One past the last code point
		};

		/**
		 * @brief Layout metrics for one code point.
		 *
		 * Control characters and code points without a glyph have zero
		 * advance and no ink.
		 */
		struct CodePointMetrics {
			bool supported	= false;
			double advance	= 0.0;
			double bearingX = 0.0;
			double bearingY = 0.0;
			double width	= 0.0;
			double height	= 0.0;
		};

		CodePointMetrics getMetrics(const std::optional<Glyph> &glyph,
									uint32_t codePoint)
		{
			CodePointMetrics metrics;

			if (codePoint == LINE_FEED || codePoint == CARRIAGE_RETURN
				|| !glyph) {
				return metrics;
			}

			metrics.supported = true;
			metrics.advance	  = glyph->advance;
			metrics.bearingX  = glyph->bearing[VEC_X];
			metrics.bearingY  = glyph->bearing[VEC_Y];
			metrics.width	  = glyph->size[VEC_X];
			metrics.height	  = glyph->size[VEC_Y];

			return metrics;
		}

		/**
		 * @brief Splits code points into paragraphs on line feeds.
		 *
		 * An empty trailing paragraph is preserved so content ending with a
		 * newline reserves its final line.
		 */
		std::vector<Paragraph>
			splitParagraphs(const codePointString &codePoints)
		{
			std::vector<Paragraph> paragraphs;
			std::size_t begin = 0;

			for (std::size_t i = 0; i < codePoints.size(); ++i) {
				if (codePoints[i] == LINE_FEED) {
					paragraphs.push_back({ begin, i });
					begin = i + 1;
				}
			}

			paragraphs.push_back({ begin, codePoints.size() });

			return paragraphs;
		}

		/**
		 * @brief Splits a paragraph into visual lines for a pixel width.
		 *
		 * Words wrap at spaces; a word wider than the width is broken between
		 * glyphs. A non-positive width disables wrapping.
		 */
		std::vector<LineRange>
			wrapParagraph(const codePointString &codePoints,
						  const std::vector<std::optional<Glyph>> &metrics,
						  const Paragraph &paragraph, float maxWidth)
		{
			std::vector<LineRange> lines;

			if (!(maxWidth > 0.0f)) {
				lines.push_back({ paragraph.begin, paragraph.end });
				return lines;
			}

			std::size_t lineStart = paragraph.begin;

			while (lineStart < paragraph.end) {
				std::size_t fit		  = lineStart;
				std::size_t lastBreak = lineStart;
				double width		  = 0.0;

				while (fit < paragraph.end) {
					const bool isSpace = (codePoints[fit] == SPACE);
					const double advance =
						getMetrics(metrics[fit], codePoints[fit]).advance;

					// Spaces may overhang the width; only a glyph that would
					// overflow forces a break, backing up to the last space.
					if (fit > lineStart && !isSpace && advance > 0.0
						&& width + advance > static_cast<double>(maxWidth)) {
						break;
					}

					width += advance;
					++fit;
					if (isSpace) {
						lastBreak = fit;
					}
				}

				if (fit >= paragraph.end) {
					lines.push_back({ lineStart, paragraph.end });
					break;
				}

				const std::size_t lineEnd =
					(lastBreak > lineStart && lastBreak < fit) ? lastBreak
															   : fit;
				lines.push_back({ lineStart, lineEnd });
				lineStart = lineEnd;
			}

			if (lines.empty()) {
				lines.push_back({ paragraph.begin, paragraph.end });
			}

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
		const Layout layout				= getLayout();
		const graphic::SizeF dimensions = layout.bounds;

		getLogger().debug() << "Calculated text dimensions for content '"
							<< _content << "' with font size " << _fontSize
							<< ": width = " << dimensions.getWidth()
							<< ", height = " << dimensions.getHeight();

		return dimensions;
	}

	Text::Layout Text::getLayout(void) const
	{
		return computeLayout(utf8ToCodepoints(_content));
	}

	float Text::getMaxWidth(void) const noexcept
	{
		return _maxWidth;
	}

	Text &Text::setMaxWidth(float maxWidth)
	{
		_maxWidth = maxWidth;
		updateMesh();
		return *this;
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

		const codePointString codePoints = utf8ToCodepoints(_content);

		// Rasterize once so the atlas callback fires at most once per face, and
		// so the layout can reuse the cached FontSized instances.
		codePointString renderable;
		renderable.reserve(codePoints.size());
		for (const uint32_t codePoint: codePoints) {
			if (codePoint != LINE_FEED && codePoint != CARRIAGE_RETURN) {
				renderable.push_back(codePoint);
			}
		}
		const std::vector<Glyph> glyphs =
			_font->processCodePoints(_fontSize, renderable);

		const Layout layout = computeLayout(codePoints);

		uint32_t indexOffset   = 0;
		std::size_t glyphIndex = 0;

		for (const auto &line: layout.lines) {
			for (const auto &placement: line.glyphs) {
				const Glyph &g = glyphs.at(glyphIndex++);

				const float xpos = static_cast<float>(std::round(
					line.caretStops[placement.codePointIndex - line.startOffset]
					+ g.bearing[VEC_X]));
				const float ypos = static_cast<float>(
					std::round(line.baseline + g.bearing[VEC_Y]));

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
			}
		}
	}

	/////////////////////
	// Private Methods //
	/////////////////////

	Text::Layout Text::computeLayout(const codePointString &codePoints) const
	{
		Layout layout;

		layout.lineHeight = _font->getLineHeight(_fontSize);
		layout.descent	  = _font->getDescender(_fontSize);

		const std::vector<std::optional<Glyph>> metrics =
			_font->measureCodePoints(_fontSize, codePoints);

		std::vector<LineRange> ranges;
		for (const auto &paragraph: splitParagraphs(codePoints)) {
			const std::vector<LineRange> paragraphLines =
				wrapParagraph(codePoints, metrics, paragraph, _maxWidth);
			ranges.insert(ranges.end(), paragraphLines.begin(),
						  paragraphLines.end());
		}

		double baseline =
			-static_cast<double>(std::round(_font->getAscender(_fontSize)));
		double widest	  = 0.0;
		double tallestInk = 0.0;

		for (const auto &range: ranges) {
			Line line;

			line.startOffset = range.begin;
			line.endOffset	 = range.end;
			line.baseline	 = baseline;
			line.caretStops.reserve(range.end - range.begin + 1);

			double penX		 = 0.0;
			double maxTop	 = 0.0;
			double maxBottom = 0.0;

			for (std::size_t i = range.begin; i < range.end; ++i) {
				line.caretStops.push_back(penX);

				const CodePointMetrics metricsForPoint =
					getMetrics(metrics[i], codePoints[i]);

				if (metricsForPoint.supported) {
					GlyphPlacement placement;

					placement.codePointIndex = i;
					placement.position		 = math::Vector2F {
						static_cast<float>(penX + metricsForPoint.bearingX),
						static_cast<float>(line.baseline
										   + metricsForPoint.bearingY)
					};
					placement.size = math::Vector2F {
						static_cast<float>(metricsForPoint.width),
						static_cast<float>(metricsForPoint.height)
					};

					maxTop	  = std::max(maxTop, metricsForPoint.bearingY);
					maxBottom = std::max(maxBottom,
										 metricsForPoint.height
											 - metricsForPoint.bearingY);
					line.glyphs.push_back(placement);
				}

				penX += metricsForPoint.advance;
			}

			line.caretStops.push_back(penX);

			// Trailing spaces hang past the wrap width without widening the
			// measured line, but they keep their caret stops.
			double width = penX;
			if (_maxWidth > 0.0f) {
				for (std::size_t i = range.end; i > range.begin; --i) {
					if (codePoints[i - 1] != SPACE) {
						break;
					}
					width -=
						getMetrics(metrics[i - 1], codePoints[i - 1]).advance;
				}
			}

			line.width	= static_cast<float>(width);
			line.height = static_cast<float>(maxTop + maxBottom);

			widest	   = std::max(widest, width);
			tallestInk = std::max(tallestInk, static_cast<double>(line.height));

			layout.lines.push_back(std::move(line));
			baseline -= layout.lineHeight;
		}

		const double lineCount = layout.lines.empty()
			? 0.0
			: static_cast<double>(layout.lines.size() - 1);
		const double height	   = tallestInk + layout.lineHeight * lineCount;

		layout.bounds.setWidth(static_cast<float>(widest));
		layout.bounds.setHeight(static_cast<float>(height));

		return layout;
	}

	Text::CaretPosition
		Text::Layout::getCaretPosition(std::size_t codePointOffset) const
	{
		CaretPosition caret;

		if (lines.empty()) {
			return caret;
		}

		const Line *line = &lines.front();
		for (const auto &candidate: lines) {
			if (candidate.startOffset <= codePointOffset) {
				line = &candidate;
			} else {
				break;
			}
		}

		const std::size_t offset = std::min(codePointOffset, line->endOffset);
		const std::size_t index	 = offset - line->startOffset;

		caret.position = math::Vector2F {
			static_cast<float>(line->caretStops[index]),
			static_cast<float>(line->baseline + lineHeight - descent)
		};
		caret.height = lineHeight;

		return caret;
	}

	std::size_t Text::Layout::getOffsetAt(const math::Vector2F &position) const
	{
		if (lines.empty()) {
			return 0;
		}

		const double y	 = static_cast<double>(position[VEC_Y]);
		const Line *line = nullptr;

		if (lineHeight > 0.0f) {
			for (const auto &candidate: lines) {
				const double bottom = candidate.baseline - descent;
				const double top	= candidate.baseline + lineHeight - descent;

				if (y > bottom && y <= top) {
					line = &candidate;
					break;
				}
			}

			if (!line) {
				line = (y > lines.front().baseline + lineHeight - descent)
					? &lines.front()
					: &lines.back();
			}
		} else {
			line = &lines.front();
		}

		std::size_t best	= 0;
		double bestDistance = std::abs(static_cast<double>(position[VEC_X])
									   - line->caretStops.front());

		for (std::size_t i = 1; i < line->caretStops.size(); ++i) {
			const double distance = std::abs(
				static_cast<double>(position[VEC_X]) - line->caretStops[i]);
			if (distance < bestDistance) {
				bestDistance = distance;
				best		 = i;
			}
		}

		return line->startOffset + best;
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
