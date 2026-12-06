#pragma once

#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>

#include <utility/graphic/text/font.hpp>
#include <utility/system_io/file.hpp>

namespace tests::utility::graphic
{
	class TestFont: public ::testing::Test
	{
		protected:
		static constexpr uint32_t FONT_SIZE = 16;

		std::shared_ptr<::utility::File> _fontAsset;

		static std::string assetPath(void)
		{
			return std::string(UTILITY_TEST_ASSETS_DIR)
				+ "/fonts/utility_test.ttf";
		}

		void SetUp(void) override
		{
			std::ifstream stream(assetPath(), std::ios::binary);

			ASSERT_TRUE(stream.is_open())
				<< "Could not open test font " << assetPath();

			const std::string bytes((std::istreambuf_iterator<char>(stream)),
									std::istreambuf_iterator<char>());

			ASSERT_FALSE(bytes.empty()) << "Empty test font " << assetPath();

			_fontAsset = std::make_shared<::utility::File>(assetPath(), bytes);
		}

		void TearDown(void) override
		{
		}
	};
}	 // namespace tests::utility::graphic
