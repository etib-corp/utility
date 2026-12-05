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

#include "utility/system_io/system_io.hpp"

#include <fstream>

std::string utility::SystemIO::normalizePath(const std::string &path)
{
	return std::filesystem::path(path).lexically_normal().generic_string();
}

bool utility::SystemIO::writeFileAtomically(
	const std::filesystem::path &path, const std::vector<std::byte> &content)
{
	std::error_code error;
	const std::filesystem::path parentPath = path.parent_path();

	if (!parentPath.empty()) {
		std::filesystem::create_directories(parentPath, error);
		if (error) {
			return false;
		}
	}

	std::filesystem::path temporaryPath = path;
	temporaryPath += ".tmp";

	{
		std::ofstream file(temporaryPath, std::ios::binary | std::ios::trunc);

		if (!file.is_open()) {
			return false;
		}

		if (!content.empty()) {
			file.write(reinterpret_cast<const char *>(content.data()),
					   static_cast<std::streamsize>(content.size()));
		}
		file.flush();

		if (!file) {
			file.close();
			std::error_code cleanupError;
			std::filesystem::remove(temporaryPath, cleanupError);
			return false;
		}
	}

	std::filesystem::rename(temporaryPath, path, error);

	if (error) {
		// Windows does not replace an existing file with rename().
		error.clear();
		std::filesystem::remove(path, error);
		error.clear();
		std::filesystem::rename(temporaryPath, path, error);

		if (error) {
			std::error_code cleanupError;
			std::filesystem::remove(temporaryPath, cleanupError);
			return false;
		}
	}

	return true;
}

bool utility::SystemIO::exists(const std::string &path) const
{
	return _assets.find(normalizePath(path)) != _assets.end();
}

std::shared_ptr<utility::File>
	utility::SystemIO::open(const std::string &path) const
{
	const auto it = _assets.find(normalizePath(path));
	if (it == _assets.end()) {
		return nullptr;
	}
	return it->second;
}
