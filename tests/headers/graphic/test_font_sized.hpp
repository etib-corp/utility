#pragma once

#include <gtest/gtest.h>

#include <memory>
#include <string>

namespace utility::graphic
{
	class FontSized;
}

namespace tests::utility::graphic
{
	/**
	 * @brief Fixture providing a FreeType face and a FontSized instance backed
	 * by the bundled ASCII test font.
	 */
	class TestFontSized: public ::testing::Test
	{
		protected:
		void SetUp(void) override;
		void TearDown(void) override;

		std::string _fontData;
		void *_library = nullptr;
		void *_face	   = nullptr;
		std::shared_ptr<::utility::graphic::FontSized> _fontSized;
	};
}	 // namespace tests::utility::graphic
