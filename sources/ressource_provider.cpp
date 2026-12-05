/*
** ETIB PROJECT, 2026
** utility
** File description:
** ressource_provider
*/

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

#include <utility/ressource_provider.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace utility
{
	namespace
	{
		std::string pureFileName(const std::string &path)
		{
			return path.substr(path.find_last_of("/\\") + 1);
		}

		std::string shaderShortName(const std::string &vertexPath)
		{
			std::string name = pureFileName(vertexPath);
			auto dot		 = name.find('.');

			if (dot != std::string::npos) {
				name.resize(dot);
			}
			return name;
		}
	}	 // namespace

	RessourceProvider::RessourceProvider(SystemIO &systemInterface,
										 const std::string &basePath)
		: _systemInterface(systemInterface)
		, _basePath(basePath)
	{
		getLogger().info() << "RessourceProvider initialized with base path: "
						   << basePath;
	}

	/////////////
	// Getters //
	/////////////

	const std::map<uint32_t, std::shared_ptr<graphic::Material>> &
		RessourceProvider::getMaterials() const
	{
		return _materials;
	}

	const std::map<uint32_t, std::shared_ptr<graphic::Texture>> &
		RessourceProvider::getTextures() const
	{
		return _textures;
	}

	const std::map<uint32_t, std::shared_ptr<graphic::Model>> &
		RessourceProvider::getModels() const
	{
		return _models;
	}

	const std::map<uint32_t, std::shared_ptr<graphic::Shader>> &
		RessourceProvider::getShaders() const
	{
		return _shaders;
	}

	const std::map<uint32_t, std::shared_ptr<graphic::CodePoints>> &
		RessourceProvider::getCodePoints() const
	{
		return _codePoints;
	}

	uint64_t RessourceProvider::version() const noexcept
	{
		return _version;
	}

	SystemIO &RessourceProvider::getSystemInterface() const noexcept
	{
		return _systemInterface;
	}

	const std::string &RessourceProvider::getBasePath() const noexcept
	{
		return _basePath;
	}

	std::string
		RessourceProvider::resolveCachePath(const std::string &name) const
	{
		const std::filesystem::path &writableRoot =
			_systemInterface.getWritableRoot();

		if (writableRoot.empty() || name.empty()) {
			return {};
		}

		const std::filesystem::path relativeName(name);

		// has_root_path() also rejects root-relative paths such as
		// "/absolute.bin" on Windows, where is_absolute() is false without a
		// drive letter.
		if (relativeName.has_root_path()) {
			return {};
		}

		for (const auto &component: relativeName) {
			if (component == "..") {
				return {};
			}
		}

		return (writableRoot / "evan" / relativeName)
			.lexically_normal()
			.generic_string();
	}

	std::shared_ptr<File>
		RessourceProvider::createCacheFile(const std::string &name,
										   const std::vector<std::byte> &bytes)
	{
		if (name.empty() || bytes.empty()) {
			return nullptr;
		}

		const std::string path = resolveCachePath(name);

		if (path.empty()) {
			return nullptr;
		}

		return _systemInterface.create(path, bytes);
	}

	bool RessourceProvider::readCacheFile(const std::string &name,
										  std::vector<std::byte> &out)
	{
		const std::string path = resolveCachePath(name);

		if (path.empty()) {
			return false;
		}

		// Cache files live on the machine filesystem, so they are read
		// directly instead of through add(): on Android, add() only reads
		// APK assets, and a direct read also keeps the blob out of the asset
		// map.
		std::ifstream file(path, std::ios::binary | std::ios::ate);

		if (!file.is_open()) {
			return false;
		}

		const std::streamsize fileSize = file.tellg();

		if (fileSize < 0) {
			return false;
		}

		out.resize(static_cast<size_t>(fileSize));
		file.seekg(0, std::ios::beg);

		if (!out.empty()) {
			file.read(reinterpret_cast<char *>(out.data()), fileSize);

			if (!file) {
				out.clear();
				return false;
			}
		}

		return true;
	}

	uint32_t RessourceProvider::getShaderID(const std::string &shaderName) const
	{
		// Exact match: full shader path or canonical short name — O(1) average.
		const auto exact = _shaderIDs.find(shaderName);

		if (exact != _shaderIDs.end()) {
			return exact->second;
		}

		// Deterministic prefix fallback over the shader-only index: the
		// matching shader with the lowest id (first registered) wins, so the
		// result does not depend on the container's iteration order.
		uint32_t best = 0;

		for (const auto &[name, id]: _shaderIDs) {
			if (name.starts_with(shaderName) && (best == 0 || id < best)) {
				best = id;
			}
		}
		return best;
	}

	uint32_t RessourceProvider::getMaterialID(const std::string &materialName)
	{
		auto it = _elementsIDs.find(resolvePath(materialName));

		// _elementsIDs indexes every resource kind by name, so an id that
		// belongs to a texture, model, shader or code points must not be
		// reported as a material id.
		if (it != _elementsIDs.end()
			&& _materials.find(it->second) != _materials.end()) {
			return it->second;
		}

		if (materialName == "default_material") {
			return getDefaultMaterialID();
		}

		if (materialName == "mesh_material") {
			return getMeshMaterialID();
		}

		return 0;
	}

	uint32_t RessourceProvider::getDefaultMaterialID()
	{
		auto it = _elementsIDs.find("default_material");

		if (it != _elementsIDs.end()) {
			return it->second;
		}

		// Load the texture before allocating the id: a missing asset throws
		// and must not leave a half-registered material behind.
		auto textureFile = loadDefaultTextureAsset();
		auto id			 = getNextID();

		_materials[id] = std::make_shared<graphic::Material>(
			*this, std::string("default"), std::vector<File> { *textureFile });
		_elementsIDs["default_material"] = id;

		return id;
	}

	uint32_t RessourceProvider::getMeshMaterialID()
	{
		auto it = _elementsIDs.find("mesh_material");

		if (it != _elementsIDs.end()) {
			return it->second;
		}

		// Load the texture before allocating the id: a missing asset throws
		// and must not leave a half-registered material behind.
		auto textureFile = loadDefaultTextureAsset();
		auto id			 = getNextID();

		_materials[id] = std::make_shared<graphic::Material>(
			*this, std::string("mesh"), std::vector<File> { *textureFile });
		_elementsIDs["mesh_material"] = id;

		return id;
	}

	////////////////////
	// Public Methods //
	////////////////////

	std::shared_ptr<graphic::Font>
		RessourceProvider::loadFont(const std::string &path)
	{
		std::string resolvedPath = resolvePath(path);
		auto it					 = _elementsIDs.find(resolvedPath);

		if (it != _elementsIDs.end()) {
			if (_fonts.find(it->second) != _fonts.end()) {
				return _fonts[it->second];
			}
		}

		auto fontAsset = _systemInterface.add(resolvedPath);

		if (!fontAsset) {
			getLogger().warning() << "Failed to load font asset: " << path;
			return nullptr;
		}

		auto font = loadFontFromAsset(fontAsset);

		return font;
	}

	std::shared_ptr<graphic::Font> RessourceProvider::loadFontFromAsset(
		std::shared_ptr<utility::File> fontAsset)
	{
		auto it = _elementsIDs.find(fontAsset->path());

		if (it != _elementsIDs.end()) {
			if (_fonts.find(it->second) != _fonts.end()) {
				return _fonts[it->second];
			}
		}

		auto font = std::make_shared<graphic::Font>(std::vector { *fontAsset });
		auto fontID = getNextID();

		_fonts[fontID]					= font;
		_elementsIDs[fontAsset->path()] = fontID;

		font->onNewTextureCreated =
			[this](std::string name, std::shared_ptr<graphic::Texture> atlas) {
				onFontAtlasCreated(name, std::move(atlas));
			};

		return font;
	}

	std::shared_ptr<graphic::Font> RessourceProvider::loadFontFamilyFromAssets(
		const std::vector<std::shared_ptr<utility::File>> &fontAssets)
	{
		std::vector<File> assets;
		std::string familyName;

		if (!fontAssets.empty()) {
			familyName = fontAssets[0]->path();

			auto lastSlashPos = familyName.find_last_of("/\\");

			if (lastSlashPos != std::string::npos) {
				familyName = familyName.substr(lastSlashPos + 1);
			}

			auto dotPos = familyName.find_last_of(".");

			if (dotPos != std::string::npos) {
				familyName = familyName.substr(0, dotPos);
			}
		}

		for (const auto &asset: fontAssets) {
			assets.push_back(*asset);
		}

		auto it = _elementsIDs.find(familyName);

		if (it != _elementsIDs.end()) {
			if (_fonts.find(it->second) != _fonts.end()) {
				return _fonts[it->second];
			}
		}

		auto font	= std::make_shared<graphic::Font>(assets);
		auto fontID = getNextID();

		_fonts[fontID]			 = font;
		_elementsIDs[familyName] = fontID;

		font->onNewTextureCreated =
			[this](std::string name, std::shared_ptr<graphic::Texture> atlas) {
				onFontAtlasCreated(name, std::move(atlas));
			};

		return font;
	}

	std::shared_ptr<graphic::Material>
		RessourceProvider::loadMaterial(const std::string &path,
										ShaderType shaderType)
	{
		auto it = _elementsIDs.find(resolvePath(path));

		if (it != _elementsIDs.end()) {
			if (_materials.find(it->second) != _materials.end()) {
				return _materials[it->second];
			}
		}

		auto materialAsset = _systemInterface.add(resolvePath(path));

		if (!materialAsset) {
			getLogger().warning() << "Failed to load material asset: " << path;
			return nullptr;
		}

		auto material = loadMaterialFromAsset(shaderType, materialAsset);

		return material;
	}

	std::shared_ptr<graphic::Material> RessourceProvider::loadMaterialFromAsset(
		ShaderType shaderType, std::shared_ptr<utility::File> materialAsset)
	{
		auto it = _elementsIDs.find(materialAsset->path());

		if (it != _elementsIDs.end()) {
			if (_materials.find(it->second) != _materials.end()) {
				return _materials[it->second];
			}
		}

		std::string shaderName =
			(shaderType == ShaderType::TEXT_SHADER) ? "text" : "mesh";
		std::vector<File> textureAssets = { *materialAsset };
		auto material = std::make_shared<graphic::Material>(*this, shaderName,
															textureAssets);
		auto id		  = getNextID();

		// TODO: we should discuss about the format of the material file to be
		// able to load the textures from the material file and store them in
		// the material object
		_materials[id]						= material;
		_elementsIDs[materialAsset->path()] = id;

		return _materials[id];
	}

	std::shared_ptr<graphic::Texture>
		RessourceProvider::loadTexture(const std::string &path)
	{
		std::string resolvedPath = resolvePath(path);
		auto it					 = _elementsIDs.find(resolvedPath);

		if (it != _elementsIDs.end()) {
			if (_textures.find(it->second) != _textures.end()) {
				return _textures[it->second];
			}
		}

		auto textureAsset = _systemInterface.add(resolvedPath);

		if (!textureAsset) {
			getLogger().warning() << "Failed to load texture asset: " << path;
			return nullptr;
		}

		auto texture = loadTextureFromAsset(textureAsset);

		return texture;
	}

	std::shared_ptr<graphic::Texture> RessourceProvider::loadTextureFromAsset(
		std::shared_ptr<utility::File> textureAsset)
	{
		auto it = _elementsIDs.find(textureAsset->path());

		if (it != _elementsIDs.end()) {
			if (_textures.find(it->second) != _textures.end()) {
				return _textures[it->second];
			}
		}

		int texWidth	= 0;
		int texHeight	= 0;
		int texChannels = 0;

		stbi_uc *pixels = stbi_load_from_memory(
			reinterpret_cast<const stbi_uc *>(textureAsset->data().data()),
			textureAsset->size(), &texWidth, &texHeight, &texChannels,
			STBI_rgb_alpha);

		if (!pixels) {
			getLogger().warning()
				<< "Failed to load texture: " << textureAsset->path();
			return nullptr;
		}

		auto id = getNextID();

		_textures[id] = std::make_shared<graphic::Texture>(texWidth, texHeight);
		std::copy(pixels, pixels + (texWidth * texHeight * 4),
				  _textures[id]->pixels().data());
		stbi_image_free(pixels);

		_elementsIDs[textureAsset->path()] = id;
		return _textures[id];
	}

	std::shared_ptr<graphic::Material>
		RessourceProvider::loadImageMaterial(const std::string &path)
	{
		std::string resolvedPath = resolvePath(path);
		std::string materialName = resolvePath("image_" + path);
		auto it					 = _elementsIDs.find(materialName);

		if (it != _elementsIDs.end()) {
			if (_materials.find(it->second) != _materials.end()) {
				return _materials[it->second];
			}
		}

		auto texture = loadTexture(path);

		if (!texture) {
			getLogger().warning() << "Failed to load image texture: " << path;
			return nullptr;
		}

		auto textureAsset = _systemInterface.add(resolvedPath);

		if (!textureAsset) {
			getLogger().warning() << "Failed to load image asset: " << path;
			return nullptr;
		}

		auto material = std::make_shared<graphic::Material>(
			*this, std::string("default"), std::vector<File> { *textureAsset });
		auto id = getNextID();

		_materials[id]			   = material;
		_elementsIDs[materialName] = id;

		return _materials[id];
	}

	std::shared_ptr<graphic::Model>
		RessourceProvider::loadModel(const std::string &path,
									 const utility::graphic::PoseF &pose,
									 const std::string &material)
	{
		std::string resolvedPath = resolvePath(path);
		auto it					 = _elementsIDs.find(resolvedPath);

		if (it != _elementsIDs.end()) {
			if (_models.find(it->second) != _models.end()) {
				return _models[it->second];
			}
		}

		auto modelAsset = _systemInterface.add(resolvedPath);

		if (!modelAsset) {
			getLogger().warning() << "Failed to load model asset: " << path;
			return nullptr;
		}

		auto id = getNextID();

		_models[id] = loadModelFromAsset(modelAsset, pose, material);

		return _models[id];
	}

	std::shared_ptr<graphic::Model> RessourceProvider::loadModelFromAsset(
		std::shared_ptr<utility::File> modelAsset,
		const utility::graphic::PoseF &pose, const std::string &material)
	{
		auto it = _elementsIDs.find(modelAsset->path());

		if (it != _elementsIDs.end()) {
			if (_models.find(it->second) != _models.end()) {
				return _models[it->second];
			}
		}

		auto materialID = getMaterialID(material);

		if (materialID == 0 && !material.empty()) {
			// Textured models are lit by their albedo texture, which the
			// "default" shader samples at binding 1. Load the texture as an
			// image material so the model can carry it.
			loadImageMaterial(material);
			materialID = getMaterialID("image_" + material);
		}

		if (materialID == 0) {
			getLogger().warning()
				<< "Material not found: " << material
				<< ". Using default material for model: " << modelAsset->path();
			materialID = getDefaultMaterialID();
		}

		auto model =
			std::make_shared<graphic::Model>(modelAsset, pose, materialID);
		auto id = getNextID();

		_models[id] = model;

		return _models[id];
	}

	std::shared_ptr<graphic::Model> RessourceProvider::loadModelFromAsset(
		std::shared_ptr<utility::File> modelAsset,
		graphic::Model::ModelType type, const utility::graphic::PoseF &pose,
		const std::string &material)
	{
		auto it = _elementsIDs.find(modelAsset->path());

		if (it != _elementsIDs.end()) {
			if (_models.find(it->second) != _models.end()) {
				return _models[it->second];
			}
		}

		auto materialID = getMaterialID(resolvePath(material));

		if (materialID == 0) {
			getLogger().warning()
				<< "Material not found: " << material
				<< ". Using default material for model: " << modelAsset->path();
			materialID = getDefaultMaterialID();
		}

		auto model = std::make_shared<graphic::Model>(modelAsset, type, pose,
													  materialID);
		auto id	   = getNextID();

		_models[id] = model;

		return _models[id];
	}

	std::shared_ptr<graphic::Model>
		RessourceProvider::loadObj(const std::string &path,
								   const utility::graphic::PoseF &pose,
								   const std::string &material)
	{
		std::string resolvedPath = resolvePath(path);
		auto it					 = _elementsIDs.find(resolvedPath);

		if (it != _elementsIDs.end()) {
			if (_models.find(it->second) != _models.end()) {
				return _models[it->second];
			}
		}

		auto modelAsset = _systemInterface.add(resolvedPath);

		if (!modelAsset) {
			getLogger().warning() << "Failed to load model asset: " << path;
			return nullptr;
		}

		auto materialID = getMaterialID(resolvePath(material));

		if (materialID == 0) {
			getLogger().warning()
				<< "Material not found: " << material
				<< ". Using default material for model: " << modelAsset->path();
			materialID = getDefaultMaterialID();
		}

		auto model = std::make_shared<graphic::Model>(
			modelAsset, graphic::Model::ModelType::OBJ, pose, materialID);
		auto id = getNextID();

		_models[id] = model;

		return _models[id];
	}

	std::shared_ptr<graphic::Model> RessourceProvider::loadObjFromAsset(
		std::shared_ptr<utility::File> modelAsset,
		const utility::graphic::PoseF &pose, const std::string &material)
	{
		auto it = _elementsIDs.find(modelAsset->path());

		if (it != _elementsIDs.end()) {
			if (_models.find(it->second) != _models.end()) {
				return _models[it->second];
			}
		}

		auto materialID = getMaterialID(resolvePath(material));

		if (materialID == 0) {
			getLogger().warning()
				<< "Material not found: " << material
				<< ". Using default material for model: " << modelAsset->path();
			materialID = getDefaultMaterialID();
		}

		auto model = std::make_shared<graphic::Model>(
			modelAsset, graphic::Model::ModelType::OBJ, pose, materialID);
		auto id = getNextID();

		_models[id] = model;

		return _models[id];
	}

	std::shared_ptr<graphic::Shader>
		RessourceProvider::loadShader(const std::string &vertexPath,
									  const std::string &fragmentPath)
	{
		std::string resolvedVertexPath	 = resolvePath(vertexPath);
		std::string resolvedFragmentPath = resolvePath(fragmentPath);
		auto path = buildShaderPath(resolvedVertexPath, resolvedFragmentPath);
		auto it	  = _elementsIDs.find(path);

		if (it != _elementsIDs.end()) {
			if (_shaders.find(it->second) != _shaders.end()) {
				return _shaders[it->second];
			}
		}

		auto vertex	  = _systemInterface.add(resolvedVertexPath);
		auto fragment = _systemInterface.add(resolvedFragmentPath);

		if (!vertex) {
			getLogger().warning()
				<< "Failed to load shader asset: " << vertexPath;
			return nullptr;
		}

		if (!fragment) {
			getLogger().warning()
				<< "Failed to load shader asset: " << fragmentPath;
			return nullptr;
		}

		auto shader = std::make_shared<graphic::Shader>(vertex->content(),
														fragment->content());
		auto id		= getNextID();

		registerShader(id, path, resolvedVertexPath, shader);

		return _shaders[id];
	}

	std::shared_ptr<graphic::Shader> RessourceProvider::loadShaderFromAssets(
		std::shared_ptr<utility::File> vertexAsset,
		std::shared_ptr<utility::File> fragmentAsset)
	{
		auto path = buildShaderPath(vertexAsset->path(), fragmentAsset->path());
		auto it	  = _elementsIDs.find(path);

		if (it != _elementsIDs.end()) {
			if (_shaders.find(it->second) != _shaders.end()) {
				return _shaders[it->second];
			}
		}

		auto shader = std::make_shared<graphic::Shader>(
			vertexAsset->content(), fragmentAsset->content());
		auto id = getNextID();

		registerShader(id, path, vertexAsset->path(), shader);

		return _shaders[id];
	}

	std::shared_ptr<graphic::CodePoints>
		RessourceProvider::loadCodePoints(const std::string &path)
	{
		std::string resolvedPath = resolvePath(path);
		auto it					 = _elementsIDs.find(resolvedPath);

		if (it != _elementsIDs.end()) {
			if (_codePoints.find(it->second) != _codePoints.end()) {
				return _codePoints[it->second];
			}
		}

		auto codePointsAsset = _systemInterface.add(resolvedPath);

		if (!codePointsAsset) {
			getLogger().warning()
				<< "Failed to load codepoints asset: " << path;
			return nullptr;
		}

		auto codePoints = loadCodePointsFromAsset(codePointsAsset);

		return codePoints;
	}

	std::shared_ptr<graphic::CodePoints>
		RessourceProvider::loadCodePointsFromAsset(
			std::shared_ptr<utility::File> codePointsAsset)
	{
		auto it = _elementsIDs.find(codePointsAsset->path());

		if (it != _elementsIDs.end()) {
			if (_codePoints.find(it->second) != _codePoints.end()) {
				return _codePoints[it->second];
			}
		}

		auto codePoints =
			std::make_shared<graphic::CodePoints>(codePointsAsset->content());
		auto id = getNextID();

		_codePoints[id]						  = codePoints;
		_elementsIDs[codePointsAsset->path()] = id;

		return _codePoints[id];
	}

	std::unique_ptr<sound::AudioSource>
		RessourceProvider::loadAudioSource(const std::string &path)
	{
		std::string resolvedPath = resolvePath(path);
		auto it					 = _elementsIDs.find(resolvedPath);

		if (it != _elementsIDs.end()) {
			if (_audioSources.find(it->second) != _audioSources.end()) {
				auto audioBuffer = _audioSources[it->second];
				return _audioManager.createAudioSource(audioBuffer);
			}
		}

		auto audioAsset = _systemInterface.add(resolvedPath);

		if (!audioAsset) {
			getLogger().warning() << "Failed to load audio asset: " << path;
			return nullptr;
		}

		auto audioSource = loadAudioSourceFromAsset(audioAsset);

		return audioSource;
	}

	std::unique_ptr<sound::AudioSource>
		RessourceProvider::loadAudioSourceFromAsset(
			std::shared_ptr<utility::File> audioAsset)
	{
		auto it = _elementsIDs.find(audioAsset->path());

		if (it != _elementsIDs.end()) {
			if (_audioSources.find(it->second) != _audioSources.end()) {
				auto audioBuffer = _audioSources[it->second];
				return _audioManager.createAudioSource(audioBuffer);
			}
		}

		auto audioDecoder =
			sound::DecoderRegistry::getDecoderForFile(audioAsset->path());

		if (!audioDecoder) {
			getLogger().warning() << "Failed to get audio decoder for asset: "
								  << audioAsset->path();
			return nullptr;
		}

		auto audioBuffer = audioDecoder->decode(audioAsset);

		if (!audioBuffer) {
			getLogger().warning()
				<< "Failed to decode audio asset: " << audioAsset->path();
			return nullptr;
		}

		auto id = getNextID();

		_audioSources[id]				 = audioBuffer;
		_elementsIDs[audioAsset->path()] = id;

		return _audioManager.createAudioSource(audioBuffer);
	}

	///////////////////////
	// Protected Methods //
	///////////////////////

	void RessourceProvider::registerShader(
		uint32_t id, const std::string &path, const std::string &vertexPath,
		std::shared_ptr<graphic::Shader> shader)
	{
		_shaders[id]	   = shader;
		_elementsIDs[path] = id;
		_shaderIDs[path]   = id;
		_shaderIDs.emplace(shaderShortName(vertexPath), id);
	}

	std::string RessourceProvider::buildShaderPath(
		const std::string &vertexPath, const std::string &fragmentPath) const
	{
		std::string path =
			pureFileName(vertexPath) + "_with_" + pureFileName(fragmentPath);

		return path;
	}

	void RessourceProvider::onFontAtlasCreated(
		const std::string &name, std::shared_ptr<graphic::Texture> atlas)
	{
		auto textureID	 = getNextID();
		auto materialKey = name + "_material";

		_textures[textureID] = atlas;
		_elementsIDs[name]	 = textureID;

		auto materialKeyIt = _elementsIDs.find(materialKey);

		if (materialKeyIt == _elementsIDs.end()) {
			auto textMaterial = std::make_shared<graphic::TextMaterial>();
			auto materialID	  = getNextID();

			_materials[materialID]	  = textMaterial;
			_elementsIDs[materialKey] = materialID;
			materialKeyIt			  = _elementsIDs.find(materialKey);
		}

		if (materialKeyIt == _elementsIDs.end()) {
			getLogger().warning()
				<< "Missing text material entry for font atlas: " << name;
			return;
		}

		auto materialIt = _materials.find(materialKeyIt->second);

		if (materialIt == _materials.end()) {
			getLogger().warning()
				<< "Missing text material for font atlas: " << name;
			return;
		}

		auto atlasMaterial = std::dynamic_pointer_cast<graphic::TextMaterial>(
			materialIt->second);

		if (!atlasMaterial) {
			getLogger().warning() << "Misconfigured material for font: " << name
								  << " is not a TextMaterial";
			return;
		}

		atlasMaterial->addAtlas(name, atlas);
		touch();
	}

	uint32_t RessourceProvider::getNextID()
	{
		touch();
		return _currentID++;
	}

	void RessourceProvider::touch() noexcept
	{
		++_version;
	}

	///////////////////////
	// Protected Private //
	///////////////////////

	std::string RessourceProvider::resolvePath(const std::string &path) const
	{
		if (_basePath.empty())
			return path;

		if (_basePath.back() == '/' && !path.empty() && path.front() == '/')
			return _basePath + path.substr(1);

		if (_basePath.back() != '/' && !path.empty() && path.front() != '/')
			return _basePath + "/" + path;

		return _basePath + path;
	}

	std::shared_ptr<utility::File> RessourceProvider::loadDefaultTextureAsset()
	{
		const std::string path = resolvePath("textures/default_texture.png");
		auto textureAsset	   = _systemInterface.add(path);

		if (!textureAsset) {
			throw std::runtime_error(
				"Failed to load default texture '" + path
				+ "'. Resource paths resolve relative to the process working "
				  "directory unless a base path is set on the "
				  "RessourceProvider.");
		}

		return textureAsset;
	}
}	 // namespace utility
