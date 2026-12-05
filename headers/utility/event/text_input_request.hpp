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

#pragma once

#include <string>

namespace utility::event
{

	/**
	 * @brief Description of a text field handed to the host keyboard.
	 *
	 * A request is a snapshot of the focused field. It is passed to
	 * utility::Engine::requestTextInput() so the host can seed its on-screen
	 * keyboard with the current content, selection and preferred layout.
	 *
	 * The text is UTF-8. Selection offsets are byte offsets into that UTF-8
	 * text and are expected to satisfy `0 <= selectionStart` and
	 * `selectionStart + selectionLength <= text.size()`; hosts clamp values
	 * that fall outside the text. Hosts whose keyboard API uses a different
	 * unit (for example UTF-16 code units) convert the offsets themselves.
	 */
	class TextInputRequest
	{
		public:
		/**
		 * @brief Preferred keyboard layout for the field.
		 */
		enum class InputType {
			Text,	   /**< Free-form single-line text. */
			Number,	   /**< Numeric input. */
			Multiline, /**< Free-form multi-line text. */
		};

		private:
		std::string _text {};		   ///< Current UTF-8 field content.
		int _selectionStart { 0 };	   ///< Selection start, in bytes.
		int _selectionLength { 0 };	   ///< Selection length, in bytes.
		InputType _inputType { InputType::Text };	 ///< Keyboard hint.

		public:
		/**
		 * @brief Construct a request.
		 *
		 * @param text Current UTF-8 field content.
		 * @param selectionStart Selection start, in bytes.
		 * @param selectionLength Selection length, in bytes.
		 * @param inputType Preferred keyboard layout.
		 */
		explicit TextInputRequest(const std::string &text = {},
								  int selectionStart	  = 0,
								  int selectionLength	  = 0,
								  InputType inputType	  = InputType::Text);

		/**
		 * @brief Default destructor.
		 */
		~TextInputRequest(void) = default;

		/**
		 * @brief Set the current UTF-8 field content.
		 * @param text The field content.
		 * @return Reference to this request for method chaining.
		 */
		TextInputRequest &setText(const std::string &text);

		/**
		 * @brief Get the current UTF-8 field content.
		 * @return Reference to the field content.
		 */
		const std::string &getText(void) const;

		/**
		 * @brief Set the selection, in bytes of the UTF-8 text.
		 * @param start Selection start, in bytes.
		 * @param length Selection length, in bytes.
		 * @return Reference to this request for method chaining.
		 */
		TextInputRequest &setSelection(int start, int length);

		/**
		 * @brief Get the selection start, in bytes.
		 * @return Selection start.
		 */
		int getSelectionStart(void) const noexcept;

		/**
		 * @brief Get the selection length, in bytes.
		 * @return Selection length.
		 */
		int getSelectionLength(void) const noexcept;

		/**
		 * @brief Set the preferred keyboard layout.
		 * @param inputType The keyboard layout hint.
		 * @return Reference to this request for method chaining.
		 */
		TextInputRequest &setInputType(InputType inputType) noexcept;

		/**
		 * @brief Get the preferred keyboard layout.
		 * @return The keyboard layout hint.
		 */
		InputType getInputType(void) const noexcept;
	};

}	 // namespace utility::event
