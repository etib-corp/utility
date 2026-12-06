
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <utility/system_io/file.hpp>
#include <utility/system_io/system_io.hpp>

#include <utility/graphic/pose.hpp>
#include <utility/graphic/text/font.hpp>
#include <utility/graphic/text/code_points.hpp>
#include <utility/graphic/text/text_material.hpp>
#include <utility/graphic/material.hpp>
#include <utility/graphic/texture.hpp>
#include <utility/graphic/model.hpp>
#include <utility/graphic/shader.hpp>

#include <utility/sound/audio_source.hpp>
#include <utility/sound/decoder/decoder_registry.hpp>
#include <utility/sound/audio_manager.hpp>

#include <utility/logging/loggable.hpp>
#include <utility/logging/default_logger.hpp>

namespace utility
{
	/**
	 * @brief The RessourceProvider class is responsible for managing and
	 * loading various resources such as fonts, materials, and textures in a
	 * graphics application.
	 *
	 * The RessourceProvider provides methods to load resources from file paths
	 * or from asset objects, and it maintains internal maps to store loaded
	 * resources for efficient retrieval. It supports loading fonts, materials,
	 * and textures, and it can handle different shader types for materials.
	 */
	class RessourceProvider:
		protected utility::logging::Loggable<RessourceProvider,
											 utility::logging::DefaultLogger>
	{
		public:
		/**
		 * @brief Enumeration for different shader types that can be associated
		 * with materials.
		 *
		 * This enum defines the types of shaders that can be used when loading
		 * materials. It currently includes `TEXT_SHADER` for text rendering and
		 * `MESH_SHADER` for mesh rendering, allowing for different visual
		 * effects based on the shader type used in the material.
		 */
		enum class ShaderType { TEXT_SHADER, MESH_SHADER };

		/**
		 * @brief Constructs a RessourceProvider object with a reference to a
		 * SystemIO instance.
		 * @param systemInterface A reference to the SystemIO instance used for
		 * loading assets from file paths. The RessourceProvider relies on the
		 * SystemIO interface to load resources from the filesystem, and this
		 * constructor initializes the RessourceProvider with the provided
		 * SystemIO instance for asset loading operations.
		 * @param basePath An optional base path to prepend to resource paths
		 * when loading resources. This can be used to specify a common
		 * directory for all resources, allowing for more flexible resource
		 * management and organization.
		 *
		 * @note Every asset path, including the built-in
		 * `textures/default_texture.png` used by the default and mesh
		 * materials, is resolved through `resolvePath()`. When `basePath` is
		 * empty the path is used as-is and is therefore relative to the process
		 * working directory; set a base path to make asset resolution
		 * independent of the working directory.
		 */
		RessourceProvider(SystemIO &systemInterface,
						  const std::string &basePath = "");

		/**
		 * @brief Destructs the RessourceProvider object.
		 */
		~RessourceProvider() = default;

		/**
		 * @brief Returns the IO instance this provider loads assets through.
		 * @return A reference to the SystemIO instance.
		 */
		[[nodiscard]] SystemIO &getSystemInterface() const noexcept;

		/**
		 * @brief Returns the asset base path.
		 * @return The configured base path, or an empty string when unset.
		 */
		[[nodiscard]] const std::string &getBasePath() const noexcept;

		/**
		 * @brief Resolves a machine-owned file below
		 * `<writableRoot>/evan/`.
		 * @param name The cache file name, relative to the provider's cache
		 * directory.
		 * @return The resolved cache path, or an empty string when the SystemIO
		 * has no writable root or @p name is empty or escapes the cache
		 * directory.
		 */
		[[nodiscard]] std::string
			resolveCachePath(const std::string &name) const;

		/**
		 * @brief Creates or replaces a cache file.
		 * @param name The cache file name, relative to the provider's cache
		 * directory.
		 * @param bytes The bytes to write.
		 * @return A shared pointer to the created File, or nullptr when the
		 * name or the bytes are empty or the write fails.
		 */
		std::shared_ptr<File>
			createCacheFile(const std::string &name,
							const std::vector<std::byte> &bytes);

		/**
		 * @brief Reads a cache file without retaining it in the asset map.
		 * @param name The cache file name, relative to the provider's cache
		 * directory.
		 * @param out Receives the file content on success.
		 * @return True when the file was read, false otherwise.
		 */
		bool readCacheFile(const std::string &name,
						   std::vector<std::byte> &out);

		/**
		 * @brief Retrieves a map of loaded materials.
		 *
		 * @return A const reference to a map where the keys are material IDs
		 * (uint32_t) and the values are shared pointers to the corresponding
		 * Material objects.
		 *
		 * @warning The returned reference is valid only until the next mutating
		 * call on this provider (any load* method).
		 */
		[[nodiscard]] const std::map<uint32_t,
									 std::shared_ptr<graphic::Material>> &
			getMaterials() const;

		/**
		 * @brief Retrieves a map of loaded textures.
		 *
		 * @return A const reference to a map where the keys are texture IDs
		 * (uint32_t) and the values are shared pointers to the corresponding
		 * Texture objects.
		 *
		 * @warning The returned reference is valid only until the next mutating
		 * call on this provider (any load* method).
		 */
		[[nodiscard]] const std::map<uint32_t,
									 std::shared_ptr<graphic::Texture>> &
			getTextures() const;

		/**
		 * @brief Retrieves a map of loaded models.
		 *
		 * @return A const reference to a map where the keys are model IDs
		 * (uint32_t) and the values are shared pointers to the corresponding
		 * Model objects.
		 *
		 * @warning The returned reference is valid only until the next mutating
		 * call on this provider (any load* method).
		 */
		[[nodiscard]] const std::map<uint32_t,
									 std::shared_ptr<graphic::Model>> &
			getModels() const;

		/**
		 * @brief Retrieves a map of loaded shaders.
		 *
		 * @return A const reference to a map where the keys are shader IDs
		 * (uint32_t) and the values are shared pointers to the corresponding
		 * Shader objects.
		 *
		 * @warning The returned reference is valid only until the next mutating
		 * call on this provider (any load* method).
		 */
		[[nodiscard]] const std::map<uint32_t,
									 std::shared_ptr<graphic::Shader>> &
			getShaders() const;

		/**
		 * @brief Retrieves a map of loaded code points resources.
		 *
		 * @return A const reference to a map where the keys are code points IDs
		 * (uint32_t) and the values are shared pointers to the corresponding
		 * CodePoints objects.
		 *
		 * @warning The returned reference is valid only until the next mutating
		 * call on this provider (any load* method).
		 */
		[[nodiscard]] const std::map<uint32_t,
									 std::shared_ptr<graphic::CodePoints>> &
			getCodePoints() const;

		/**
		 * @brief Retrieves a monotonic counter bumped on every mutation of the
		 * provider's resource maps.
		 *
		 * The counter is incremented both when a new resource is registered
		 * (new id) and when an existing resource's contents are updated in
		 * place without allocating a new id (e.g. a font atlas updating an
		 * existing TextMaterial). Consumers can cache the value and skip their
		 * whole synchronization work while it is unchanged.
		 *
		 * @return The current version of the provider's resource maps.
		 */
		[[nodiscard]] uint64_t version() const noexcept;

		/**
		 * @brief Retrieves the unique shader ID associated with a given shader
		 * name.
		 *
		 * This method looks up the shader name in an internal map and returns
		 * the corresponding shader ID if found. If the shader name is not
		 * found, it returns 0, indicating that the shader does not exist in the
		 * resource provider.
		 *
		 * @param shaderName The name of the shader for which to retrieve the
		 * ID.
		 *
		 * @return The unique shader ID associated with the given shader name,
		 * or 0 if the shader name is not found.
		 */
		[[nodiscard]] uint32_t getShaderID(const std::string &shaderName) const;

		/**
		 * @brief Retrieves the unique material ID associated with a given
		 * material name.
		 *
		 * @param materialName The name of the material for which to retrieve
		 * the ID.
		 *
		 * @note `"default_material"` and `"mesh_material"` are created on
		 * demand from `textures/default_texture.png`, so this method can
		 * propagate the `std::runtime_error` thrown by
		 * `getDefaultMaterialID()` / `getMeshMaterialID()` when that asset
		 * cannot be loaded.
		 *
		 * @note Names registered for another resource kind (for example a
		 * texture preloaded with `loadTexture()`) do not resolve here: the id
		 * is only returned when it belongs to a material.
		 *
		 * @return The unique material ID associated with the given material
		 * name, or 0 if the material name is not found.
		 */
		[[nodiscard]] uint32_t getMaterialID(const std::string &materialName);

		/**
		 * @brief Retrieves the unique ID of the default material.
		 *
		 * If the default material is not found,
		 * then it creates a new default material with the default shader and
		 * returns its ID. The default material is used as a fallback when a
		 * specific material is not found for a resource, ensuring that the
		 * application can still render objects even if their intended materials
		 * are missing or misconfigured.
		 *
		 * @throws std::runtime_error if `textures/default_texture.png` cannot
		 * be loaded. The message carries the resolved path and a hint about the
		 * asset root, and no material is registered in that case.
		 *
		 * @return The unique ID of the default material.
		 */
		[[nodiscard]] uint32_t getDefaultMaterialID();

		/**
		 * @brief Retrieves the unique ID of the mesh material.
		 *
		 * The mesh material is built from the same
		 * `textures/default_texture.png` asset as the default material.
		 *
		 * @throws std::runtime_error if `textures/default_texture.png` cannot
		 * be loaded. The message carries the resolved path and a hint about the
		 * asset root, and no material is registered in that case.
		 *
		 * @return The unique ID of the mesh material.
		 */
		[[nodiscard]] uint32_t getMeshMaterialID();

		/**
		 * @brief Loads a font resource from a specified file path.
		 *
		 * @param path The file path to the font resource to be loaded.
		 *
		 * @return A shared pointer to the loaded Font object.
		 */
		std::shared_ptr<graphic::Font> loadFont(const std::string &path);

		/**
		 * @brief Loads a font resource from a specified asset.
		 *
		 * @param fontAsset A shared pointer to the File object containing
		 * the font data to be loaded.
		 *
		 * @return A shared pointer to the loaded Font object.
		 */
		std::shared_ptr<graphic::Font>
			loadFontFromAsset(std::shared_ptr<utility::File> fontAsset);

		// TODO: add loadFontsFromDirectory method to load all fonts from a
		// directory But needs to be implemented in the SystemIO first to
		// load all assets from a directory

		// TODO: add loadFontFamily method to load all fonts from a directory
		// But needs to be implemented in the SystemIO first to load all
		// assets from a directory

		/**
		 * @brief Loads a font family resource from a vector of font assets.
		 *
		 * @param fontAssets A vector of shared pointers to File objects
		 * containing the font data for the font family to be loaded.
		 *
		 * @return A shared pointer to the loaded Font object representing the
		 * font family.
		 */
		std::shared_ptr<graphic::Font> loadFontFamilyFromAssets(
			const std::vector<std::shared_ptr<utility::File>> &fontAssets);

		/**
		 * @brief Loads a material resource from a specified file path.
		 *
		 * @param path The file path to the material resource to be loaded.
		 * @param shaderType The type of shader to be associated with the loaded
		 * material.
		 *
		 * @return A shared pointer to the loaded Material object.
		 */
		std::shared_ptr<graphic::Material> loadMaterial(const std::string &path,
														ShaderType shaderType);

		/**
		 * @brief Loads a material resource from a specified asset.
		 *
		 * @param shaderType The type of shader to be associated with the loaded
		 * material.
		 * @param materialAsset A shared pointer to the File object
		 * containing the material data to be loaded.
		 *
		 * @return A shared pointer to the loaded Material object.
		 */
		std::shared_ptr<graphic::Material>
			loadMaterialFromAsset(ShaderType shaderType,
								  std::shared_ptr<utility::File> materialAsset);

		/**
		 * @brief Loads a texture resource from a specified file path.
		 *
		 * @param path The file path to the texture resource to be loaded.
		 * @return A shared pointer to the loaded Texture object.
		 */
		std::shared_ptr<graphic::Texture> loadTexture(const std::string &path);

		/**
		 * @brief Loads a texture resource from a specified asset.
		 *
		 * @param textureAsset A shared pointer to the File object
		 * containing the texture data to be loaded.
		 *
		 * @return A shared pointer to the loaded Texture object.
		 */
		std::shared_ptr<graphic::Texture>
			loadTextureFromAsset(std::shared_ptr<utility::File> textureAsset);

		// TODO: add loadTexturesFromDirectory method to load all textures from
		// a directory But needs to be implemented in the SystemIO first to
		// load all assets from a directory

		/**
		 * @brief Loads an image texture and wraps it in a material bound to the
		 * default shader.
		 *
		 * This method loads the image at the given path as a texture and
		 * creates a material that uses the `"default"` shader (which samples
		 * the albedo texture at binding 1) with the loaded image texture. The
		 * material is registered under a deterministic name (`image_<path>`) so
		 * that `getMaterialID("image_<path>")` resolves and the material can be
		 * used with `addMesh`.
		 *
		 * @param path The file path to the image resource to be loaded.
		 * @return A shared pointer to the loaded Material object, or nullptr if
		 * the image texture could not be loaded.
		 */
		std::shared_ptr<graphic::Material>
			loadImageMaterial(const std::string &path);

		/**
		 * @brief Loads a model resource from a specified file path.
		 *
		 * @param path The file path to the model resource to be loaded.
		 * @param pose The initial position and orientation for the model.
		 * @param material The name of the material to be associated with the
		 * loaded model. If not specified, the default material will be used.
		 *
		 * @return A shared pointer to the loaded Model object.
		 *
		 * @note Models are cached by asset path. A repeated load for the same
		 * path returns the model created by the first successful load, with
		 * that load's pose and material.
		 */
		std::shared_ptr<graphic::Model> loadModel(
			const std::string &path,
			const utility::graphic::PoseF &pose = utility::graphic::PoseF(),
			const std::string &material			= "default_material");

		/**
		 * @brief Loads a model resource from a specified asset.
		 *
		 * @param modelAsset A shared pointer to the File object containing the
		 * model data to be loaded.
		 * @param pose The initial position and orientation for the model.
		 * @param material The name of the material to be associated with the
		 * loaded model. If not specified, the default material will be used.
		 *
		 * @return A shared pointer to the loaded Model object.
		 *
		 * @note Models are cached by asset path. A repeated load for the same
		 * path returns the model created by the first successful load, with
		 * that load's pose and material.
		 */
		std::shared_ptr<graphic::Model> loadModelFromAsset(
			std::shared_ptr<utility::File> modelAsset,
			const utility::graphic::PoseF &pose = utility::graphic::PoseF(),
			const std::string &material			= "default_material");

		/**
		 * @brief Loads a model resource from a specified file path and model
		 * type.
		 *
		 * @param modelAsset A shared pointer to the File object containing the
		 * model data to be loaded.
		 * @param type The type of the model (e.g., OBJ, FBX, GLTF) to be
		 * loaded.
		 * @param pose The initial position and orientation for the model.
		 * @param material The name of the material to be associated with the
		 * loaded model. If not specified, the default material will be used.
		 *
		 * @return A shared pointer to the loaded Model object.
		 *
		 * @note Models are cached by asset path. A repeated load for the same
		 * path returns the model created by the first successful load, with
		 * that load's pose and material.
		 */
		std::shared_ptr<graphic::Model> loadModelFromAsset(
			std::shared_ptr<utility::File> modelAsset,
			graphic::Model::ModelType type,
			const utility::graphic::PoseF &pose = utility::graphic::PoseF(),
			const std::string &material			= "default_material");

		/**
		 * @brief Loads an OBJ model resource from a specified file path.
		 *
		 * @param path The file path to the OBJ model resource to be loaded.
		 * @param pose The initial position and orientation for the model.
		 * @param material The name of the material to be associated with the
		 * loaded OBJ model. If not specified, the default material will be
		 * used.
		 *
		 * @return A shared pointer to the loaded Model object representing the
		 * OBJ model.
		 *
		 * @note Models are cached by asset path. A repeated load for the same
		 * path returns the model created by the first successful load, with
		 * that load's pose and material.
		 */
		std::shared_ptr<graphic::Model> loadObj(
			const std::string &path,
			const utility::graphic::PoseF &pose = utility::graphic::PoseF(),
			const std::string &material			= "default_material");

		/**
		 * @brief Loads an OBJ model resource from a specified asset.
		 *
		 * @param modelAsset A shared pointer to the File object containing the
		 * OBJ model data to be loaded.
		 * @param pose The initial position and orientation for the model.
		 * @param material The name of the material to be associated with the
		 * loaded OBJ model. If not specified, the default material will be
		 * used.
		 *
		 * @return A shared pointer to the loaded Model object representing the
		 * OBJ model.
		 *
		 * @note Models are cached by asset path. A repeated load for the same
		 * path returns the model created by the first successful load, with
		 * that load's pose and material.
		 */
		std::shared_ptr<graphic::Model> loadObjFromAsset(
			std::shared_ptr<utility::File> modelAsset,
			const utility::graphic::PoseF &pose = utility::graphic::PoseF(),
			const std::string &material			= "default_material");

		/**
		 * @brief Loads a shader resource from specified vertex and fragment
		 * shader file paths.
		 *
		 * @param vertexPath The file path to the vertex shader resource to be
		 * loaded.
		 * @param fragmentPath The file path to the fragment shader resource to
		 * be loaded.
		 *
		 * @return A shared pointer to the loaded Shader object.
		 */
		std::shared_ptr<graphic::Shader>
			loadShader(const std::string &vertexPath,
					   const std::string &fragmentPath);

		/**
		 * @brief Loads a shader resource from specified vertex and fragment
		 * shader assets.
		 *
		 * @param vertexAsset A shared pointer to the File object containing the
		 * vertex shader data to be loaded.
		 * @param fragmentAsset A shared pointer to the File object containing
		 * the fragment shader data to be loaded.
		 *
		 * @return A shared pointer to the loaded Shader object.
		 */
		std::shared_ptr<graphic::Shader>
			loadShaderFromAssets(std::shared_ptr<utility::File> vertexAsset,
								 std::shared_ptr<utility::File> fragmentAsset);

		/**
		 * @brief Loads a code points resource from a specified file path.
		 *
		 * @param path The file path to the `.codepoints` file to be loaded.
		 * @return A shared pointer to the loaded CodePoints object.
		 */
		std::shared_ptr<graphic::CodePoints>
			loadCodePoints(const std::string &path);

		/**
		 * @brief Loads a code points resource from a specified asset.
		 *
		 * @param codePointsAsset A shared pointer to the File object
		 * containing the `.codepoints` data to be loaded.
		 * @return A shared pointer to the loaded CodePoints object.
		 */
		std::shared_ptr<graphic::CodePoints> loadCodePointsFromAsset(
			std::shared_ptr<utility::File> codePointsAsset);

		/**
		 * @brief Loads an audio source resource from a specified file path.
		 *
		 * @param path The file path to the audio source resource to be loaded.
		 *
		 * @return A unique pointer to the loaded AudioSource object.
		 */
		std::unique_ptr<sound::AudioSource>
			loadAudioSource(const std::string &path);

		/**
		 * @brief Loads an audio source resource from a specified asset.
		 *
		 * @param audioAsset A shared pointer to the File object containing the
		 * audio source data to be loaded.
		 *
		 * @return A unique pointer to the loaded AudioSource object.
		 */
		std::unique_ptr<sound::AudioSource>
			loadAudioSourceFromAsset(std::shared_ptr<utility::File> audioAsset);

		protected:
		/**
		 * @brief Builds a unique shader name based on the vertex and fragment
		 * shader file paths.
		 *
		 * This method constructs a unique name for a shader by combining the
		 * vertex and fragment shader file paths. The resulting name can be used
		 * as a key in the internal map to store and retrieve shader resources
		 * efficiently. The method ensures that shaders with the same vertex and
		 * fragment paths will have the same name, allowing for proper caching
		 * and reuse of shader resources.
		 *
		 * @param vertexPath The file path to the vertex shader resource.
		 * @param fragmentPath The file path to the fragment shader resource.
		 *
		 * @return A string representing the unique shader name constructed from
		 * the vertex and fragment shader file paths.
		 */
		std::string buildShaderPath(const std::string &vertexPath,
									const std::string &fragmentPath) const;

		/**
		 * @brief Registers a font texture atlas produced by a Font instance.
		 *
		 * Adds the atlas to the texture map, lazily creates the matching
		 * TextMaterial when it does not exist yet, and records the atlas on
		 * that material. Because the atlas updates the contents of an existing
		 * material without allocating a new id, this method calls touch()
		 * explicitly so that version() reflects the change.
		 *
		 * @param name The font face name suffixed with the font size (e.g.
		 * "DejaVuSans_16").
		 * @param atlas The generated texture atlas.
		 */
		void onFontAtlasCreated(const std::string &name,
								std::shared_ptr<graphic::Texture> atlas);

		/**
		 * @brief Registers a loaded shader in the internal resource maps and
		 * the shader-only lookup index used by getShaderID().
		 *
		 * The shader is stored under its unique id, its full shader path and
		 * its canonical short name (the vertex shader file name without its
		 * extension, e.g. "text" for "text.vs"). The index makes lookups
		 * deterministic regardless of container iteration order.
		 *
		 * @param id The unique id assigned to the shader.
		 * @param path The full shader path built by buildShaderPath().
		 * @param vertexPath The (resolved) vertex shader file path used to
		 * derive the canonical short name.
		 * @param shader The loaded shader to register.
		 */
		void registerShader(uint32_t id, const std::string &path,
							const std::string &vertexPath,
							std::shared_ptr<graphic::Shader> shader);

		/**
		 * @brief Retrieves the next unique ID for a resource.
		 *
		 * This method increments the internal `nextID` counter and returns the
		 * next unique ID for a resource. It is used internally to assign unique
		 * IDs to loaded resources such as fonts, materials, textures, and
		 * models. The returned ID can be used as a key in the internal maps to
		 * store and retrieve resources efficiently.
		 *
		 * @note Do not modify the internal `nextID` variable directly. Use this
		 * method to ensure that unique IDs are generated correctly and
		 * consistently for all resources.
		 *
		 * @return A uint32_t representing the next unique ID for a resource.
		 * Each call to this method will return a different ID, ensuring that
		 * all resources have unique identifiers.
		 */
		uint32_t getNextID();

		/**
		 * @brief Records a mutation of the provider's resource maps.
		 *
		 * Must be called for every change to the resource containers,
		 * including in-place content updates that do not allocate a new id
		 * (e.g. a font atlas updating an existing TextMaterial).
		 */
		void touch() noexcept;

		/**
		 * @brief Internal counter for generating unique IDs for resources
		 *
		 * @note Do not modify this variable directly.
		 * Use the getNextID() method to retrieve the next unique ID for a
		 * resource.
		 */
		uint32_t _currentID = 1;

		/**
		 * @brief Monotonic counter bumped on every mutation of the resource
		 * maps.
		 *
		 * @note Do not modify this variable directly. Use the touch() method to
		 * record a mutation.
		 */
		uint64_t _version = 0;

		/**
		 * @brief Internal maps to store loaded fonts for efficient retrieval.
		 */
		std::map<uint32_t, std::shared_ptr<graphic::Font>> _fonts;

		/**
		 * @brief Internal map to store loaded materials for efficient
		 * retrieval.
		 */
		std::map<uint32_t, std::shared_ptr<graphic::Material>> _materials;

		/**
		 * @brief Internal map to store loaded textures for efficient retrieval.
		 */
		std::map<uint32_t, std::shared_ptr<graphic::Texture>> _textures;

		/**
		 * @brief Internal map to store loaded models for efficient retrieval.
		 */
		std::map<uint32_t, std::shared_ptr<graphic::Model>> _models;

		/**
		 * @brief Internal map to store loaded shaders for efficient retrieval.
		 */
		std::map<uint32_t, std::shared_ptr<graphic::Shader>> _shaders;

		/**
		 * @brief Shader-only index mapping a shader name to its id.
		 *
		 * Keys are the full shader path (e.g. "text.vs_with_text.fs") and the
		 * canonical short name (e.g. "text"). Keeping this index separate from
		 * _elementsIDs makes getShaderID() an O(1) average lookup and keeps
		 * non-shader entries out of shader resolution.
		 */
		std::unordered_map<std::string, uint32_t> _shaderIDs;

		/**
		 * @brief Internal map to store loaded code points resources for
		 * efficient retrieval.
		 */
		std::map<uint32_t, std::shared_ptr<graphic::CodePoints>> _codePoints;

		/**
		 * @brief Internal map to store loaded audio buffers for efficient
		 * retrieval.
		 */
		std::map<uint32_t, std::shared_ptr<sound::AudioBuffer>> _audioSources;

		/**
		 * @brief Internal map to store resource IDs for efficient lookup based
		 * on file paths.
		 */
		std::unordered_map<std::string, uint32_t> _elementsIDs;

		/**
		 * @brief Reference to the SystemIO instance used for loading assets
		 * from file paths.
		 *
		 * The RessourceProvider relies on the SystemIO interface to load
		 * resources from the filesystem, and this member variable holds a
		 * reference to the SystemIO instance that is used for asset loading
		 * operations. It allows the RessourceProvider to access the necessary
		 * functionality of the SystemIO interface to read files and load
		 * resources based on file paths provided in the loading methods.
		 */
		SystemIO &_systemInterface;

		/**
		 * @brief An optional base path to prepend to resource paths when
		 * loading resources.
		 *
		 * This member variable holds a base path that can be used to specify a
		 * common directory for all resources. When loading resources, the
		 * RessourceProvider can prepend this base path to the provided resource
		 * paths, allowing for more flexible resource management and
		 * organization. This is particularly useful when all resources are
		 * stored in a specific directory, as it eliminates the need to provide
		 * the full path for each resource when loading them.
		 */
		std::string _basePath;

		/**
		 * @brief Internal audio manager instance for managing audio operations.
		 *
		 * This member variable holds an instance of the AudioManager that is
		 * used for managing audio playback and related operations. It handles
		 * the creation and management of audio sources loaded through the
		 * resource provider.
		 */
		utility::sound::AudioManager _audioManager;

		private:
		/**
		 * @brief Resolves a resource path by prepending the base path if it is
		 * set.
		 * This method takes a resource path as input and checks if a base path
		 * is set for the RessourceProvider. If a base path is set, it prepends
		 * the base path to the provided resource path to create a full path. If
		 * no base path is set, it returns the original resource path unchanged.
		 * This allows for flexible resource management, as it enables the use
		 * of a common base directory for all resources while still allowing for
		 * individual resource paths to be specified.
		 * @param path The original resource path to be resolved.
		 * @return The resolved resource path with the base path prepended if it
		 * is set, or the original path if no base path is set.
		 */
		std::string resolvePath(const std::string &path) const;

		/**
		 * @brief Loads the texture shared by the default and mesh materials.
		 *
		 * Resolves `textures/default_texture.png` through the configured base
		 * path and asks the SystemIO interface for it. Both fallback materials
		 * are built from this texture, so the lookup and its error reporting
		 * are centralized here.
		 *
		 * @throws std::runtime_error if the texture cannot be loaded; the
		 * message contains the resolved path and a hint about the asset root.
		 *
		 * @return The loaded asset.
		 */
		std::shared_ptr<utility::File> loadDefaultTextureAsset();

		using Loggable::getLogger;
	};
}	 // namespace utility
