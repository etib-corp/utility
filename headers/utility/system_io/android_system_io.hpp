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

#ifdef __ANDROID__

	#include <android/asset_manager.h>
	#include <android/asset_manager_jni.h>

	#include <cstddef>
	#include <filesystem>
	#include <memory>
	#include <set>
	#include <string>
	#include <vector>

	#include "utility/system_io/system_io.hpp"

namespace utility::logging
{
	class Logger;
}

namespace utility
{

	/**
	 * @class AndroidSystemIO
	 * @brief The AndroidSystemIO class is an implementation of SystemIO
	 * that uses the Android NDK's AAssetManager to load assets from the APK.
	 */
	class AndroidSystemIO: public SystemIO
	{
		private:
		AAssetManager
			*_assetManager; /**< Pointer to the Android asset manager */
		std::filesystem::path _writableRoot;
		std::set<std::string> _apkAssetPaths;
		std::unique_ptr<utility::logging::Logger> _logger;

		/**
		 * @brief Resolves a path against the writable root when it is
		 * relative.
		 * @param path The path to resolve.
		 * @return The resolved path.
		 */
		std::filesystem::path
			resolvePath(const std::filesystem::path &path) const;

		/**
		 * @brief Checks whether a path is inside the writable root.
		 * @param path The path to check.
		 * @return True when the path is inside the writable root.
		 */
		bool isWithinWritableRoot(const std::filesystem::path &path) const;

		protected:
		/**
		 * @brief Get the internal logger.
		 * @return Reference to the internal Logger instance.
		 */
		utility::logging::Logger &getLogger(void);

		/**
		 * @brief Get the internal logger.
		 * @return Reference to the internal Logger instance.
		 */
		utility::logging::Logger &getLogger(void) const;

		public:
		/**
		 * @brief Constructs an AndroidSystemIO with the given
		 * AAssetManager.
		 * @param systemInterface The AAssetManager to use for loading assets.
		 * @param writableRoot The directory writable files are restricted to
		 * (typically the app's filesDir or cacheDir). When empty, no file can
		 * be created or saved.
		 */
		explicit AndroidSystemIO(
			AAssetManager *systemInterface,
			const std::filesystem::path &writableRoot = {});

		/**
		 * @brief Default destructor for AndroidSystemIO.
		 */
		~AndroidSystemIO() override;

		using SystemIO::add;
		using SystemIO::create;
		using SystemIO::loadDirectory;
		using SystemIO::remove;
		using SystemIO::save;

		/**
		 * @brief Returns the configured writable root.
		 * @return The writable root, or an empty path when unset.
		 */
		[[nodiscard]] const std::filesystem::path &
			getWritableRoot() const override;

		/**
		 * @brief Creates or replaces a file under the writable root.
		 * @param path The path to the file to create.
		 * @param content The bytes to write.
		 * @return A shared pointer to the created File, or nullptr when the
		 * path is not inside the writable root or refers to an APK asset.
		 */
		std::shared_ptr<utility::File>
			create(const std::string &path,
				   const std::vector<std::byte> &content) override;

		/**
		 * @brief Loads assets from a directory in the APK.
		 * @param directory The path to the directory in the APK containing the
		 * assets.
		 * @return True if the assets were loaded successfully, false otherwise.
		 */
		bool loadDirectory(const std::string &directory) override;

		/**
		 * @brief Loads an asset from the APK.
		 * @param path The path to the asset in the APK.
		 * @return A shared pointer to the loaded File, or nullptr if
		 * loading failed.
		 */
		std::shared_ptr<utility::File> add(const std::string &path) override;

		/**
		 * @brief Removes an asset from the manager.
		 * @param path The path to the asset to remove.
		 * @param save Whether to save the asset before removing it (not
		 * applicable for Android assets).
		 */
		void remove(const std::string &path, bool save = true) override;

		/**
		 * @brief Saves an asset under the writable root.
		 * @param path The path to the asset to save.
		 * @param newPath The target path. It must be inside the writable
		 * root; omit it to rewrite a file created through create().
		 * @return True when the file was written, false otherwise.
		 *
		 * Saving to the original path of an APK asset is refused because the
		 * APK is read-only. Writes are atomic and follow the same
		 * temporary-file-then-rename strategy as create().
		 */
		bool save(const std::string &path,
				  const std::string &newPath = "") override;
	};
}	 // namespace utility

#endif	  // __ANDROID__
