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

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "utility/logging/default_logger.hpp"

#include "utility/system_io/default_system_io.hpp"

utility::DefaultSystemIO::DefaultSystemIO(
	const std::filesystem::path &writableRoot)
	: _writableRoot(writableRoot)
	, _logger(
		  std::make_unique<utility::logging::DefaultLogger>("DefaultSystemIO"))
{
}

std::filesystem::path utility::DefaultSystemIO::resolvePath(
	const std::filesystem::path &path) const
{
	if (_writableRoot.empty() || path.is_absolute()) {
		return path;
	}

	return _writableRoot / path;
}

const std::filesystem::path &utility::DefaultSystemIO::getWritableRoot() const
{
	return _writableRoot;
}

utility::DefaultSystemIO::~DefaultSystemIO() = default;

utility::logging::Logger &utility::DefaultSystemIO::getLogger(void)
{
	return *_logger;
}

utility::logging::Logger &utility::DefaultSystemIO::getLogger(void) const
{
	return *_logger;
}

bool utility::DefaultSystemIO::loadDirectory(const std::string &directory)
{
	std::error_code error;
	const std::filesystem::path directoryPath(directory);
	if (!std::filesystem::exists(directoryPath, error)
		|| !std::filesystem::is_directory(directoryPath, error)) {
		getLogger().warning()
			<< "Asset directory does not exist or is invalid: " << directory;
		return false;
	}

	bool success = true;
	for (const auto &entry:
		 std::filesystem::directory_iterator(directoryPath, error)) {
		if (error) {
			getLogger().warning()
				<< "Failed to iterate asset directory: " << directory;
			return false;
		}

		if (entry.is_regular_file(error) && !error) {
			const std::string path = entry.path().string();
			if (this->add(path) == nullptr) {
				getLogger().warning() << "Failed to load asset: " << path;
				success = false;
			}
		}
	}

	return success;
}

std::shared_ptr<utility::File>
	utility::DefaultSystemIO::add(const std::string &path)
{
	const std::string key = normalizePath(path);
	if (this->exists(key)) {
		return this->open(key);
	}

	std::ifstream file(key, std::ios::binary | std::ios::ate);

	if (!file.is_open()) {
		getLogger().warning() << "Failed to open file: " << key;
		return nullptr;
	}

	const std::streamsize fileSize = file.tellg();
	if (fileSize < 0) {
		getLogger().warning() << "Failed to read file size: " << key;
		return nullptr;
	}

	std::string content;
	content.resize(static_cast<size_t>(fileSize));
	file.seekg(0, std::ios::beg);
	if (!content.empty()) {
		file.read(content.data(), static_cast<std::streamsize>(content.size()));
		if (!file) {
			getLogger().warning() << "Failed to read file content: " << key;
			return nullptr;
		}
	}
	file.close();

	auto asset = std::make_shared<utility::File>(path, content);
	if (!asset) {
		getLogger().warning() << "Failed to create File for: " << key;
		return nullptr;
	}

	_assets[key] = asset;
	return asset;
}

std::shared_ptr<utility::File>
	utility::DefaultSystemIO::create(const std::string &path,
									 const std::vector<std::byte> &content)
{
	if (path.empty() || content.empty()) {
		getLogger().warning()
			<< "Cannot create a file from an empty path or empty content";
		return nullptr;
	}

	const std::string key				   = normalizePath(path);
	const std::filesystem::path targetPath = resolvePath(key);

	if (!writeFileAtomically(targetPath, content)) {
		getLogger().warning()
			<< "Failed to create file: " << targetPath.string();
		return nullptr;
	}

	auto asset = std::make_shared<utility::File>(targetPath.string(), content);
	_assets[key] = asset;
	return asset;
}

void utility::DefaultSystemIO::remove(const std::string &path, bool save)
{
	const std::string key = normalizePath(path);
	auto it				  = _assets.find(key);
	if (it != _assets.end()) {
		if (save) {
			this->save(key);
		}
		_assets.erase(it);
	} else {
		getLogger().warning() << "Asset not found: " << key;
	}
}

bool utility::DefaultSystemIO::save(const std::string &path,
									const std::string &newPath)
{
	const std::string key = normalizePath(path);
	auto it				  = _assets.find(key);
	if (it == _assets.end()) {
		getLogger().warning() << "Asset not found: " << key;
		return false;
	}

	const std::string savePath = newPath.empty() ? key : normalizePath(newPath);
	const std::filesystem::path targetPath = resolvePath(savePath);

	if (!writeFileAtomically(targetPath, it->second->data())) {
		getLogger().warning() << "Failed to save file: " << targetPath.string();
		return false;
	}

	return true;
}
