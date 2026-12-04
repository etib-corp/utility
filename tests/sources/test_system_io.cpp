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

#include "test_system_io.hpp"

#include <cstddef>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "utility/system_io/default_system_io.hpp"

#ifdef __ANDROID__
	#include "utility/system_io/android_system_io.hpp"
#endif

using namespace utility;

namespace tests::utility
{
	namespace
	{
		std::vector<std::byte> toBytes(const std::string &text)
		{
			std::vector<std::byte> bytes(text.size());
			if (!text.empty()) {
				std::memcpy(bytes.data(), text.data(), text.size());
			}
			return bytes;
		}

		std::string readFile(const std::filesystem::path &path)
		{
			std::ifstream file(path, std::ios::binary);
			std::ostringstream content;
			content << file.rdbuf();
			return content.str();
		}

		std::vector<std::string>
			directoryEntries(const std::filesystem::path &directory)
		{
			std::vector<std::string> entries;
			for (const auto &entry:
				 std::filesystem::directory_iterator(directory)) {
				entries.push_back(entry.path().filename().string());
			}
			return entries;
		}
	}	 // namespace

	TEST_F(TestSystemIO, CreateWritesExactBytes)
	{
		DefaultSystemIO io;
		const std::filesystem::path path = _root / "bytes.bin";
		const std::string text("a\0b", 3);

		auto created = io.create(path, toBytes(text));

		ASSERT_NE(created, nullptr);
		EXPECT_EQ(created->content(), text);
		EXPECT_TRUE(std::filesystem::exists(path));

		io.remove(path, false);
		auto reloaded = io.add(path);
		ASSERT_NE(reloaded, nullptr);
		EXPECT_EQ(reloaded->content(), text);
	}

	TEST_F(TestSystemIO, CreateReplacesExistingFile)
	{
		DefaultSystemIO io;
		const std::filesystem::path path = _root / "replace.bin";

		ASSERT_NE(io.create(path, toBytes("first")), nullptr);
		ASSERT_NE(io.create(path, toBytes("second")), nullptr);

		EXPECT_EQ(readFile(path), "second");
		auto asset = io.open(path);
		ASSERT_NE(asset, nullptr);
		EXPECT_EQ(asset->content(), "second");
	}

	TEST_F(TestSystemIO, CreateCreatesParentDirectories)
	{
		DefaultSystemIO io;
		const std::filesystem::path path =
			_root / "a" / "b" / "c" / "nested.bin";

		ASSERT_NE(io.create(path, toBytes("nested")), nullptr);

		EXPECT_TRUE(std::filesystem::is_regular_file(path));
		EXPECT_EQ(readFile(path), "nested");
	}

	TEST_F(TestSystemIO, CreateRejectsEmptyContent)
	{
		DefaultSystemIO io;
		const std::filesystem::path existing = _root / "keep.bin";
		const std::filesystem::path missing	 = _root / "missing.bin";

		ASSERT_NE(io.create(existing, toBytes("keep")), nullptr);

		EXPECT_EQ(io.create(existing, {}), nullptr);
		EXPECT_EQ(io.create(missing, {}), nullptr);

		EXPECT_EQ(readFile(existing), "keep");
		EXPECT_FALSE(std::filesystem::exists(missing));
	}

	TEST_F(TestSystemIO, CreateRejectsEmptyPath)
	{
		DefaultSystemIO io;

		EXPECT_EQ(io.create(std::string(), toBytes("content")), nullptr);
		EXPECT_EQ(io.create(std::filesystem::path(), toBytes("content")),
				  nullptr);
	}

	TEST_F(TestSystemIO, CreateLeavesNoTemporaryFile)
	{
		DefaultSystemIO io;
		const std::filesystem::path path = _root / "only.bin";

		ASSERT_NE(io.create(path, toBytes("first")), nullptr);
		ASSERT_NE(io.create(path, toBytes("second")), nullptr);

		const auto entries = directoryEntries(_root);
		ASSERT_EQ(entries.size(), 1);
		EXPECT_EQ(entries.front(), "only.bin");
	}

	TEST_F(TestSystemIO, CreateUpdatesAssetMap)
	{
		DefaultSystemIO io;
		const std::filesystem::path path = _root / "tracked.bin";
		const std::string text("tracked");

		ASSERT_NE(io.create(path, toBytes(text)), nullptr);

		EXPECT_TRUE(io.exists(path));
		auto asset = io.open(path);
		ASSERT_NE(asset, nullptr);
		EXPECT_EQ(asset->content(), text);
	}

	TEST_F(TestSystemIO, SaveIsAtomic)
	{
		DefaultSystemIO io;
		const std::filesystem::path target = _root / "target.bin";
		const std::filesystem::path source = _root / "source.bin";

		ASSERT_NE(io.create(target, toBytes("old")), nullptr);
		ASSERT_NE(io.create(source, toBytes("new")), nullptr);

		// Occupy the temporary path so the write fails before touching the
		// destination: the old content must survive.
		const std::filesystem::path temporary = _root / "target.bin.tmp";
		ASSERT_TRUE(std::filesystem::create_directories(temporary));

		EXPECT_FALSE(io.save(source.string(), target.string()));
		EXPECT_EQ(readFile(target), "old");

		ASSERT_TRUE(std::filesystem::remove(temporary));

		ASSERT_TRUE(io.save(source.string(), target.string()));
		EXPECT_EQ(readFile(target), "new");
		EXPECT_FALSE(std::filesystem::exists(temporary));
	}

	TEST_F(TestSystemIO, DefaultRootResolvesRelativePaths)
	{
		DefaultSystemIO io(_root);
		const std::filesystem::path expected = _root / "sub" / "nested.bin";

		const std::string relative = "sub/nested.bin";
		auto created			   = io.create(relative, toBytes("rooted"));

		ASSERT_NE(created, nullptr);
		EXPECT_EQ(io.getWritableRoot(), _root);
		EXPECT_TRUE(std::filesystem::exists(expected));
		EXPECT_TRUE(io.exists(relative));
		EXPECT_EQ(readFile(expected), "rooted");
		EXPECT_TRUE(io.save(relative));
		EXPECT_EQ(readFile(expected), "rooted");
	}

	TEST_F(TestSystemIO, DefaultWritableRootIsEmpty)
	{
		EXPECT_TRUE(DefaultSystemIO().getWritableRoot().empty());
	}

#ifdef __ANDROID__
	TEST_F(TestSystemIO, AndroidCreateWritesUnderRoot)
	{
		AndroidSystemIO io(nullptr, _root);
		const std::filesystem::path expected = _root / "cache" / "pipeline.bin";

		ASSERT_NE(
			io.create(std::string("cache/pipeline.bin"), toBytes("pipeline")),
			nullptr);

		EXPECT_TRUE(std::filesystem::exists(expected));
		EXPECT_EQ(readFile(expected), "pipeline");
	}

	TEST_F(TestSystemIO, AndroidCreateRefusesApkPath)
	{
		AndroidSystemIO io(nullptr, _root);

		EXPECT_EQ(io.create(std::string("/data/local/tmp/apk-asset.bin"),
							toBytes("pipeline")),
				  nullptr);
	}
#endif
}	 // namespace tests::utility
