#include "test_ressource_provider.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <map>
#include <type_traits>
#include <vector>

#include "utility/ressource_provider.hpp"
#include "utility/system_io/default_system_io.hpp"

#include <utility/system_io/file.hpp>

using namespace utility;

// The accessors must hand out a reference to the provider's own container,
// never a by-value copy (see docs/PERFORMANCE_AUDIT_UTILITY.md, Finding 2).
static_assert(
	std::is_same_v<
		decltype(std::declval<const RessourceProvider &>().getMaterials()),
		const std::map<uint32_t, std::shared_ptr<graphic::Material>> &>,
	"getMaterials() must return a const reference");
static_assert(
	std::is_same_v<
		decltype(std::declval<const RessourceProvider &>().getTextures()),
		const std::map<uint32_t, std::shared_ptr<graphic::Texture>> &>,
	"getTextures() must return a const reference");
static_assert(
	std::is_same_v<
		decltype(std::declval<const RessourceProvider &>().getModels()),
		const std::map<uint32_t, std::shared_ptr<graphic::Model>> &>,
	"getModels() must return a const reference");
static_assert(
	std::is_same_v<
		decltype(std::declval<const RessourceProvider &>().getShaders()),
		const std::map<uint32_t, std::shared_ptr<graphic::Shader>> &>,
	"getShaders() must return a const reference");
static_assert(
	std::is_same_v<
		decltype(std::declval<const RessourceProvider &>().getCodePoints()),
		const std::map<uint32_t, std::shared_ptr<graphic::CodePoints>> &>,
	"getCodePoints() must return a const reference");

static_assert(std::is_same_v<
				  decltype(std::declval<const RessourceProvider &>().version()),
				  uint64_t>,
			  "version() must return a 64-bit change counter");

namespace tests::utility
{
	namespace
	{
		std::shared_ptr<File> shaderFile(const std::string &path)
		{
			return std::make_shared<File>(path, std::string("AAAA"));
		}

		// Exposes the protected mutation hook so the version counter can be
		// exercised without a real font asset: FreeType rejects synthetic font
		// data and the repository ships no font fixture.
		class ExposedRessourceProvider: public ::utility::RessourceProvider
		{
			public:
			using ::utility::RessourceProvider::onFontAtlasCreated;
			using ::utility::RessourceProvider::RessourceProvider;

			uint32_t lookupID(const std::string &key) const
			{
				const auto it = _elementsIDs.find(key);

				return it == _elementsIDs.end() ? 0 : it->second;
			}

			// Registers an empty material under `key` so model loading can be
			// exercised without a default texture asset on disk.
			uint32_t registerBareMaterial(const std::string &key)
			{
				const uint32_t id = getNextID();

				_materials[id] =
					std::make_shared<::utility::graphic::Material>();
				_elementsIDs[key] = id;

				return id;
			}
		};
	}	 // namespace

	TEST_F(TestRessourceProvider, ExactPathAndShortNameAgree)
	{
		auto shader = _provider.loadShaderFromAssets(shaderFile("text.vs"),
													 shaderFile("text.fs"));
		ASSERT_NE(shader, nullptr);

		const uint32_t byShort = _provider.getShaderID("text");
		const uint32_t byPath  = _provider.getShaderID("text.vs_with_text.fs");

		EXPECT_NE(byShort, 0u);
		EXPECT_EQ(byShort, byPath);
	}

	TEST_F(TestRessourceProvider, UnknownNameReturnsZero)
	{
		_provider.loadShaderFromAssets(shaderFile("text.vs"),
									   shaderFile("text.fs"));
		EXPECT_EQ(_provider.getShaderID("missing"), 0u);
	}

	TEST_F(TestRessourceProvider, AmbiguousPrefixIsDeterministic)
	{
		auto first	= _provider.loadShaderFromAssets(shaderFile("alpha.vs"),
													 shaderFile("alpha.fs"));
		auto second = _provider.loadShaderFromAssets(shaderFile("alpha.vs"),
													 shaderFile("beta.fs"));
		ASSERT_NE(first, nullptr);
		ASSERT_NE(second, nullptr);

		const uint32_t firstId = _provider.getShaderID("alpha");
		EXPECT_NE(firstId, 0u);
		EXPECT_NE(firstId, _provider.getShaderID("alpha.vs_with_beta.fs"));

		// "alpha.vs_with" matches both shaders; the first registered (lowest
		// id) must win, independently of the container's iteration order.
		for (int i = 0; i < 100; ++i) {
			EXPECT_EQ(_provider.getShaderID("alpha.vs_with"), firstId);
		}
	}

	TEST_F(TestRessourceProvider, NonShaderEntriesAreNotReturned)
	{
		_provider.loadCodePointsFromAsset(
			std::make_shared<File>("text_extra.codepoints", std::string()));
		EXPECT_EQ(_provider.getShaderID("text"), 0u);
	}

	TEST_F(TestRessourceProvider, AccessorsReturnReferenceToInternalMap)
	{
		DefaultSystemIO systemIO;
		RessourceProvider provider(systemIO);

		// Two calls on a by-value accessor would return distinct addresses;
		// identical addresses prove the internal container is returned.
		EXPECT_EQ(&provider.getMaterials(), &provider.getMaterials());
		EXPECT_EQ(&provider.getTextures(), &provider.getTextures());
		EXPECT_EQ(&provider.getModels(), &provider.getModels());
		EXPECT_EQ(&provider.getShaders(), &provider.getShaders());
		EXPECT_EQ(&provider.getCodePoints(), &provider.getCodePoints());
	}

	TEST_F(TestRessourceProvider, AccessorsAreUsableOnConstInstance)
	{
		DefaultSystemIO systemIO;
		const RessourceProvider provider(systemIO);

		EXPECT_TRUE(provider.getMaterials().empty());
		EXPECT_TRUE(provider.getTextures().empty());
		EXPECT_TRUE(provider.getModels().empty());
		EXPECT_TRUE(provider.getShaders().empty());
		EXPECT_TRUE(provider.getCodePoints().empty());
	}

	TEST_F(TestRessourceProvider, VersionIsStableWhenProviderIsUnchanged)
	{
		const uint64_t initial = _provider.version();

		EXPECT_TRUE(_provider.getShaders().empty());
		EXPECT_TRUE(_provider.getMaterials().empty());
		EXPECT_TRUE(_provider.getTextures().empty());
		EXPECT_TRUE(_provider.getModels().empty());
		EXPECT_TRUE(_provider.getCodePoints().empty());
		EXPECT_EQ(_provider.getShaderID("missing"), 0u);

		EXPECT_EQ(_provider.version(), initial);
	}

	TEST_F(TestRessourceProvider, VersionBumpsOnEveryNewResource)
	{
		uint64_t previous = _provider.version();

		ASSERT_NE(_provider.loadShaderFromAssets(shaderFile("mesh.vs"),
												 shaderFile("mesh.fs")),
				  nullptr);
		EXPECT_GT(_provider.version(), previous);

		previous = _provider.version();

		ASSERT_NE(_provider.loadCodePointsFromAsset(std::make_shared<File>(
					  "glyphs.codepoints", std::string("A 0041\n"))),
				  nullptr);
		EXPECT_GT(_provider.version(), previous);
	}

	TEST_F(TestRessourceProvider, VersionBumpsOnFontAtlasContentUpdate)
	{
		ExposedRessourceProvider provider(_systemIO);
		auto atlas = std::make_shared<::utility::graphic::Texture>(4, 4);

		const uint64_t initial = provider.version();

		provider.onFontAtlasCreated("DejaVuSans_16", atlas);
		EXPECT_GT(provider.version(), initial);

		// A second atlas for the same face and size reuses the material id and
		// only updates its contents in place, yet the version must still move
		// so that consumers re-run their synchronization.
		const uint32_t materialID = provider.lookupID("DejaVuSans_16_material");

		EXPECT_NE(materialID, 0u);

		const uint64_t afterFirst = provider.version();

		provider.onFontAtlasCreated("DejaVuSans_16", atlas);
		EXPECT_EQ(provider.lookupID("DejaVuSans_16_material"), materialID);
		EXPECT_GT(provider.version(), afterFirst);
	}

	namespace
	{
		constexpr const char *minimalObj = "v 0 0 0\n"
										   "v 1 0 0\n"
										   "v 0 1 0\n"
										   "f 1 2 3\n";

		std::shared_ptr<File> modelAsset(const std::string &path)
		{
			return std::make_shared<File>(path, std::string(minimalObj));
		}

		std::string testModelPath(const std::string &name)
		{
			return std::string(UTILITY_TEST_ASSETS_DIR) + "/models/" + name;
		}
	}	 // namespace

	// Models used to be inserted into _models without recording their path in
	// _elementsIDs, so every call reparsed the asset and registered another
	// entry. Repeated loads must now reuse the cached model instead.
	TEST_F(TestRessourceProvider, RepeatedLoadModelReusesCachedModel)
	{
		ExposedRessourceProvider provider(_systemIO);
		provider.registerBareMaterial("model_material");

		const std::string path		 = testModelPath("teddy.obj");
		const uint64_t versionBefore = provider.version();

		auto first = provider.loadModel(path, ::utility::graphic::PoseF(),
										"model_material");
		ASSERT_NE(first, nullptr);
		ASSERT_EQ(provider.getModels().size(), 1u);
		EXPECT_GT(provider.version(), versionBefore);

		const uint64_t versionAfterLoad = provider.version();

		for (int i = 0; i < 3; ++i) {
			EXPECT_EQ(provider.loadModel(path, ::utility::graphic::PoseF(),
										 "model_material"),
					  first);
		}

		EXPECT_EQ(provider.getModels().size(), 1u);
		EXPECT_EQ(provider.version(), versionAfterLoad);
	}

	TEST_F(TestRessourceProvider, RepeatedLoadModelFromAssetReusesCachedModel)
	{
		ExposedRessourceProvider provider(_systemIO);
		provider.registerBareMaterial("model_material");

		auto asset = modelAsset("cached.obj");

		auto first = provider.loadModelFromAsset(
			asset, ::utility::graphic::PoseF(), "model_material");
		ASSERT_NE(first, nullptr);
		ASSERT_EQ(provider.getModels().size(), 1u);

		EXPECT_EQ(provider.loadModelFromAsset(
					  asset, ::utility::graphic::PoseF(), "model_material"),
				  first);
		EXPECT_EQ(provider.getModels().size(), 1u);

		// The typed overload must share the same cache entry for a path.
		auto typedAsset = modelAsset("typed.obj");
		auto typed		= provider.loadModelFromAsset(
			 typedAsset, ::utility::graphic::Model::ModelType::OBJ,
			 ::utility::graphic::PoseF(), "model_material");

		ASSERT_NE(typed, nullptr);
		ASSERT_EQ(provider.getModels().size(), 2u);
		EXPECT_EQ(provider.loadModelFromAsset(typedAsset,
											  ::utility::graphic::PoseF(),
											  "model_material"),
				  typed);
		EXPECT_EQ(provider.getModels().size(), 2u);
	}

	TEST_F(TestRessourceProvider, RepeatedLoadObjReusesCachedModel)
	{
		ExposedRessourceProvider provider(_systemIO);
		provider.registerBareMaterial("model_material");

		const std::string path = testModelPath("teddy.obj");

		auto first = provider.loadObj(path, ::utility::graphic::PoseF(),
									  "model_material");
		ASSERT_NE(first, nullptr);
		ASSERT_EQ(provider.getModels().size(), 1u);

		EXPECT_EQ(provider.loadObj(path, ::utility::graphic::PoseF(),
								   "model_material"),
				  first);
		EXPECT_EQ(provider.getModels().size(), 1u);
	}

	TEST_F(TestRessourceProvider, RepeatedLoadObjFromAssetReusesCachedModel)
	{
		ExposedRessourceProvider provider(_systemIO);
		provider.registerBareMaterial("model_material");

		auto asset = modelAsset("cached.obj");

		auto first = provider.loadObjFromAsset(
			asset, ::utility::graphic::PoseF(), "model_material");
		ASSERT_NE(first, nullptr);
		ASSERT_EQ(provider.getModels().size(), 1u);

		EXPECT_EQ(provider.loadObjFromAsset(asset, ::utility::graphic::PoseF(),
											"model_material"),
				  first);
		EXPECT_EQ(provider.getModels().size(), 1u);
	}

	TEST_F(TestRessourceProvider, LogicalShaderNamesAreResolvable)
	{
		const std::vector<std::string> names { "mesh", "text", "default" };

		for (const auto &name: names) {
			ASSERT_NE(_provider.loadShaderFromAssets(shaderFile(name + ".vs"),
													 shaderFile(name + ".fs")),
					  nullptr)
				<< name;
		}

		for (const auto &name: names) {
			const uint32_t byName = _provider.getShaderID(name);
			const uint32_t byPath =
				_provider.getShaderID(name + ".vs_with_" + name + ".fs");

			EXPECT_NE(byName, 0u) << name;
			EXPECT_EQ(byName, byPath) << name;
		}
	}

	// A missing `textures/default_texture.png` used to be dereferenced without
	// a null check (SIGSEGV, see issue #129). Both fallback materials must
	// report the resolved path instead of crashing.
	TEST_F(TestRessourceProvider, MissingDefaultTextureThrowsWithResolvedPath)
	{
		const std::string missingRoot = "/nonexistent-utility-test-assets";
		DefaultSystemIO systemIO;
		ExposedRessourceProvider provider(systemIO, missingRoot);
		std::string message;

		try {
			(void)provider.getDefaultMaterialID();
		} catch (const std::runtime_error &error) {
			message = error.what();
		}

		EXPECT_FALSE(message.empty())
			<< "a missing default texture must throw std::runtime_error";
		EXPECT_NE(message.find(missingRoot + "/textures/default_texture.png"),
				  std::string::npos)
			<< "the error must carry the resolved path, got: " << message;

		// Nothing may be registered on failure, so a later call reports the
		// same error instead of returning a half-initialized material.
		EXPECT_TRUE(provider.getMaterials().empty());
		EXPECT_EQ(provider.lookupID("default_material"), 0u);
	}

	TEST_F(TestRessourceProvider, MissingMeshTextureThrowsWithResolvedPath)
	{
		const std::string missingRoot = "/nonexistent-utility-test-assets";
		DefaultSystemIO systemIO;
		ExposedRessourceProvider provider(systemIO, missingRoot);
		std::string message;

		try {
			(void)provider.getMeshMaterialID();
		} catch (const std::runtime_error &error) {
			message = error.what();
		}

		EXPECT_FALSE(message.empty())
			<< "a missing mesh texture must throw std::runtime_error";
		EXPECT_NE(message.find(missingRoot + "/textures/default_texture.png"),
				  std::string::npos)
			<< "the error must carry the resolved path, got: " << message;

		EXPECT_TRUE(provider.getMaterials().empty());
		EXPECT_EQ(provider.lookupID("mesh_material"), 0u);
	}

	namespace
	{
		std::filesystem::path uniqueTempRoot(void)
		{
			const auto suffix = std::to_string(
				std::chrono::steady_clock::now().time_since_epoch().count());
			const auto root = std::filesystem::temp_directory_path()
				/ ("utility_provider_cache_" + suffix);
			std::filesystem::create_directories(root);
			return root;
		}

		std::vector<std::byte> bytesOf(const std::string &text)
		{
			std::vector<std::byte> bytes(text.size());
			if (!text.empty()) {
				std::memcpy(bytes.data(), text.data(), text.size());
			}
			return bytes;
		}

		// Minimal 1x1 RGBA PNG so stb_image registers a real texture.
		std::vector<std::byte> onePixelPng(void)
		{
			const unsigned char encoded[] = {
				0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00,
				0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x01,
				0x00, 0x00, 0x00, 0x01, 0x08, 0x06, 0x00, 0x00, 0x00, 0x1f,
				0x15, 0xc4, 0x89, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x44, 0x41,
				0x54, 0x78, 0xda, 0x63, 0xfc, 0xcf, 0xc0, 0x50, 0x0f, 0x00,
				0x04, 0x85, 0x01, 0x80, 0x84, 0xa9, 0x8c, 0x21, 0x00, 0x00,
				0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82
			};
			std::vector<std::byte> bytes(sizeof(encoded));

			std::memcpy(bytes.data(), encoded, sizeof(encoded));
			return bytes;
		}
	}	 // namespace

	// A texture preloaded with loadTexture() registers its path in the shared
	// resource index. getMaterialID() must not report that texture id as a
	// material, otherwise loadModelFromAsset() skips the image material and the
	// model renders without an albedo texture.
	TEST_F(TestRessourceProvider, TextureFirstModelResolvesImageMaterial)
	{
		const auto root	 = uniqueTempRoot();
		const auto bytes = onePixelPng();

		{
			std::ofstream png(root / "texture.png", std::ios::binary);

			ASSERT_TRUE(png.is_open());
			png.write(reinterpret_cast<const char *>(bytes.data()),
					  static_cast<std::streamsize>(bytes.size()));
			ASSERT_TRUE(png.good());
		}

		DefaultSystemIO systemIO;
		RessourceProvider provider(systemIO, root.generic_string());

		ASSERT_NE(provider.loadTexture("texture.png"), nullptr);
		EXPECT_EQ(provider.getMaterialID("texture.png"), 0u)
			<< "a texture id must not be returned as a material id";

		const std::string obj = "v 0 0 0\n"
								"v 1 0 0\n"
								"v 0 1 0\n"
								"f 1 2 3\n";
		auto model			  = provider.loadModelFromAsset(
			   std::make_shared<File>("inline.obj", obj), graphic::PoseF(),
			   "texture.png");

		ASSERT_NE(model, nullptr);

		const uint32_t imageMaterialID =
			provider.getMaterialID("image_texture.png");

		ASSERT_NE(imageMaterialID, 0u);
		EXPECT_EQ(model->getMaterialID(), imageMaterialID);
		EXPECT_EQ(provider.getMaterials().count(model->getMaterialID()), 1u);

		std::filesystem::remove_all(root);
	}

	TEST_F(TestRessourceProvider, CachePathRequiresWritableRoot)
	{
		EXPECT_TRUE(_provider.resolveCachePath("pipeline.bin").empty());
		EXPECT_EQ(
			_provider.createCacheFile("pipeline.bin", bytesOf("pipeline")),
			nullptr);

		std::vector<std::byte> out;
		EXPECT_FALSE(_provider.readCacheFile("pipeline.bin", out));
	}

	TEST_F(TestRessourceProvider, CachePathResolvesBelowEvan)
	{
		const auto root = uniqueTempRoot();
		DefaultSystemIO systemIO(root);
		RessourceProvider provider(systemIO);

		EXPECT_EQ(&provider.getSystemInterface(), &systemIO);
		EXPECT_TRUE(provider.getBasePath().empty());
		EXPECT_EQ(provider.resolveCachePath("pipeline.bin"),
				  (root / "evan" / "pipeline.bin").generic_string());
		EXPECT_TRUE(provider.resolveCachePath("").empty());
		EXPECT_TRUE(provider.resolveCachePath("../escape.bin").empty());
		EXPECT_TRUE(provider.resolveCachePath("/absolute.bin").empty());

		std::filesystem::remove_all(root);
	}

	TEST_F(TestRessourceProvider, CacheFileRoundTrip)
	{
		const auto root = uniqueTempRoot();
		DefaultSystemIO systemIO(root);
		RessourceProvider provider(systemIO);
		const auto bytes = bytesOf("pipeline-cache");

		auto file = provider.createCacheFile("pipeline.bin", bytes);

		ASSERT_NE(file, nullptr);
		const std::filesystem::path cachePath = root / "evan" / "pipeline.bin";
		EXPECT_TRUE(std::filesystem::exists(cachePath));

		// Drop the entry recorded by createCacheFile so the read has to come
		// from disk and must not leave a new entry behind.
		systemIO.remove(cachePath, false);
		ASSERT_FALSE(systemIO.exists(cachePath));

		std::vector<std::byte> out;
		ASSERT_TRUE(provider.readCacheFile("pipeline.bin", out));
		ASSERT_EQ(out.size(), bytes.size());
		EXPECT_EQ(std::memcmp(out.data(), bytes.data(), bytes.size()), 0);
		EXPECT_FALSE(systemIO.exists(cachePath));

		EXPECT_EQ(provider.createCacheFile("", bytes), nullptr);
		EXPECT_EQ(provider.createCacheFile("empty.bin", {}), nullptr);

		std::filesystem::remove_all(root);
	}
}	 // namespace tests::utility
