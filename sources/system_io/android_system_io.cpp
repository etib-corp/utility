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

#include "utility/system_io/android_system_io.hpp"

#ifdef __ANDROID__

	#include <filesystem>
	#include <memory>
	#include <string>
	#include <vector>

	#include "utility/logging/default_logger.hpp"

utility::AndroidSystemIO::AndroidSystemIO(
	AAssetManager *systemInterface, const std::filesystem::path &writableRoot)
	: _assetManager(systemInterface)
	, _writableRoot(writableRoot)
	, _logger(
		  std::make_unique<utility::logging::DefaultLogger>("AndroidSystemIO"))
{
}

utility::AndroidSystemIO::~AndroidSystemIO() = default;

std::filesystem::path utility::AndroidSystemIO::resolvePath(
	const std::filesystem::path &path) const
{
	if (_writableRoot.empty() || path.is_absolute()) {
		return path;
	}

	return _writableRoot / path;
}

bool utility::AndroidSystemIO::isWithinWritableRoot(
	const std::filesystem::path &path) const
{
	if (_writableRoot.empty()) {
		return false;
	}

	std::error_code error;
	const std::filesystem::path root =
		std::filesystem::weakly_canonical(_writableRoot, error);
	if (error) {
		return false;
	}

	const std::filesystem::path target =
		std::filesystem::weakly_canonical(path, error);
	if (error) {
		return false;
	}

	auto rootIt	  = root.begin();
	auto targetIt = target.begin();

	for (; targetIt != target.end() && rootIt != root.end();
		 ++targetIt, ++rootIt) {
		if (*rootIt != *targetIt) {
			return false;
		}
	}

	return rootIt == root.end();
}

const std::filesystem::path &utility::AndroidSystemIO::getWritableRoot() const
{
	return _writableRoot;
}

utility::logging::Logger &utility::AndroidSystemIO::getLogger(void)
{
	return *_logger;
}

utility::logging::Logger &utility::AndroidSystemIO::getLogger(void) const
{
	return *_logger;
}

bool utility::AndroidSystemIO::loadDirectory(const std::string &directory)
{
	AAssetDir *assetDir =
		AAssetManager_openDir(_assetManager, directory.c_str());
	if (assetDir == nullptr) {
		getLogger().warning()
			<< "Failed to open asset directory: " << directory;
		return false;
	}

	const char *fileName = nullptr;
	while ((fileName = AAssetDir_getNextFileName(assetDir)) != nullptr) {
		std::string assetPath = directory + "/" + fileName;
		if (!this->add(assetPath)) {
			getLogger().warning() << "Failed to load asset: " << assetPath;
		}
	}
	AAssetDir_close(assetDir);
	return true;
}

std::shared_ptr<utility::File>
	utility::AndroidSystemIO::add(const std::string &path)
{
	const std::string key = normalizePath(path);
	if (this->exists(key)) {
		return this->open(key);
	}

	AAsset *file =
		AAssetManager_open(_assetManager, key.c_str(), AASSET_MODE_UNKNOWN);
	if (file == nullptr) {
		return nullptr;
	}

	off_t fileLength = AAsset_getLength(file);
	if (fileLength < 0) {
		AAsset_close(file);
		return nullptr;
	}

	std::string content(static_cast<size_t>(fileLength), '\0');
	if (!content.empty()) {
		const int bytesRead =
			AAsset_read(file, content.data(), static_cast<size_t>(fileLength));
		if (bytesRead < 0 || static_cast<off_t>(bytesRead) != fileLength) {
			AAsset_close(file);
			return nullptr;
		}
	}
	AAsset_close(file);

	auto asset	 = std::make_shared<utility::File>(path, content);
	_assets[key] = asset;
	_apkAssetPaths.insert(key);
	return asset;
}

std::shared_ptr<utility::File>
	utility::AndroidSystemIO::create(const std::string &path,
									 const std::vector<std::byte> &content)
{
	if (path.empty() || content.empty()) {
		getLogger().warning()
			<< "Cannot create a file from an empty path or empty content";
		return nullptr;
	}

	const std::string key = normalizePath(path);
	if (_apkAssetPaths.contains(key)) {
		getLogger().warning() << "Cannot create over an APK asset: " << key;
		return nullptr;
	}

	const std::filesystem::path targetPath = resolvePath(key);
	if (!isWithinWritableRoot(targetPath)) {
		getLogger().warning()
			<< "Refusing to create a file outside the writable root: "
			<< targetPath.string();
		return nullptr;
	}

	if (!writeFileAtomically(targetPath, content)) {
		getLogger().warning()
			<< "Failed to create file: " << targetPath.string();
		return nullptr;
	}

	auto asset = std::make_shared<utility::File>(targetPath.string(), content);
	_assets[key] = asset;
	return asset;
}

void utility::AndroidSystemIO::remove(const std::string &path, bool save)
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

bool utility::AndroidSystemIO::save(const std::string &path,
									const std::string &newPath)
{
	const std::string key = normalizePath(path);
	auto it				  = _assets.find(key);
	if (it == _assets.end()) {
		getLogger().warning() << "Asset not found: " << key;
		return false;
	}
	const std::string savePath = newPath.empty() ? key : normalizePath(newPath);

	// The original path of an APK asset is read-only; only files created
	// through create() live under the writable root.
	if (newPath.empty() && _apkAssetPaths.contains(key)) {
		getLogger().warning()
			<< "Cannot save APK asset to its original path. Provide a newPath "
			   "inside the writable root.";
		return false;
	}

	const std::filesystem::path targetPath = resolvePath(savePath);
	if (!isWithinWritableRoot(targetPath)) {
		getLogger().warning()
			<< "Refusing to save a file outside the writable root: "
			<< targetPath.string();
		return false;
	}

	if (!writeFileAtomically(targetPath, it->second->data())) {
		getLogger().warning() << "Failed to save file: " << targetPath.string();
		return false;
	}

	return true;
}

#endif	  // __ANDROID__
