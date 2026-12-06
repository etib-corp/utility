#pragma once

#include <gtest/gtest.h>

#include <memory>
#include <string>

#include <utility/graphic/text/text.hpp>
#include <utility/ressource_provider.hpp>
#include <utility/system_io/default_system_io.hpp>

namespace tests::utility::graphic
{
	class TestText: public ::testing::Test
	{
		protected:
		::utility::DefaultSystemIO _systemIO;
		std::shared_ptr<::utility::RessourceProvider> _provider;
		std::string _fontPath;

		void SetUp(void) override
		{
			_provider =
				std::make_shared<::utility::RessourceProvider>(_systemIO);
			_fontPath = std::string(UTILITY_TEST_ASSETS_DIR)
				+ "/fonts/utility_test.ttf";
		}

		void TearDown(void) override
		{
		}
	};
}	 // namespace tests::utility::graphic
