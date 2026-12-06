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

#include "utility/event/text_input_request.hpp"

namespace utility::event
{

	TextInputRequest::TextInputRequest(const std::string &text,
									   int selectionStart, int selectionLength,
									   InputType inputType)
		: _text(text)
		, _selectionStart(selectionStart)
		, _selectionLength(selectionLength)
		, _inputType(inputType)
	{
	}

	TextInputRequest &TextInputRequest::setText(const std::string &text)
	{
		_text = text;
		return *this;
	}

	const std::string &TextInputRequest::getText(void) const
	{
		return _text;
	}

	TextInputRequest &TextInputRequest::setSelection(int start, int length)
	{
		_selectionStart	 = start;
		_selectionLength = length;
		return *this;
	}

	int TextInputRequest::getSelectionStart(void) const noexcept
	{
		return _selectionStart;
	}

	int TextInputRequest::getSelectionLength(void) const noexcept
	{
		return _selectionLength;
	}

	TextInputRequest &
		TextInputRequest::setInputType(InputType inputType) noexcept
	{
		_inputType = inputType;
		return *this;
	}

	TextInputRequest::InputType
		TextInputRequest::getInputType(void) const noexcept
	{
		return _inputType;
	}

}	 // namespace utility::event
