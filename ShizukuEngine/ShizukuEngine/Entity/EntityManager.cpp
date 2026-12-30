#include "EntityManager.h"
#include <algorithm>

using json = nlohmann::json;

Entity* EntityManager::CreateEntity(const std::string& pathName) {

	auto entity = std::make_unique<Entity>();
	entity->SetName(pathName);
	entity->SetDisplayName(pathName);

	Entity* ptr = entity.get();
	mEntities.push_back(std::move(entity));
	return ptr;
}

Entity* EntityManager::CloneToRuntime(const Entity& entity) {

	auto runtimeEntity = std::make_unique<Entity>();
	runtimeEntity->SetName(entity.GetName());
	runtimeEntity->SetDisplayName(entity.GetDisplayName());
	runtimeEntity->transform = entity.transform;
	runtimeEntity->SetModelIndex(entity.GetModelIndex());


	Entity* result = runtimeEntity.get();
	mRuntimeEntities.push_back(std::move(runtimeEntity));
	return result;
}

void EntityManager::DestoryEntity(Entity* entity) {

	auto it = std::find_if(mEntities.begin(), mEntities.end(),
		[entity](const auto& e) {return e.get() == entity; });
	if (it != mEntities.end()) {
		mEntities.erase(it);
	}
}


void EntityManager::SaveToEntityFile(const std::string& sceneName) {

	//リクエストがない場合は早期リターン

	json data;
	data["objectsData"] = json::array();

	for (auto& entity : GetEntities()) {
		json object;
		object["modelPath"] = entity->GetName();
		object["displayName"] = entity->GetDisplayName();
		object["position"] = {
			entity->transform.translate.x,
			entity->transform.translate.y,
			entity->transform.translate.z
		};
		object["rotation"] = {
			entity->transform.rotate.x,
			entity->transform.rotate.y,
			entity->transform.rotate.z
		};
		object["scale"] = {
			entity->transform.scale.x,
			entity->transform.scale.y,
			entity->transform.scale.z
		};

		data["objectsData"].push_back(object);
	}
	std::ofstream file("resources/sceneData/" + sceneName + "_objectsData.json");
	file << data.dump(4);
}


void EntityManager::LoadToEntityFile(const std::string& sceneName) {

	mSceneName = sceneName;
	mEntities.clear();

	std::ifstream file("resources/sceneData/" + sceneName + "_objectsData.json");
	if (file.is_open()) {

		json modelData = json::parse(file, nullptr, false);
		//壊れたファイル検知
		if (modelData.is_discarded() || !modelData.contains("objectsData")) {
			return;
		}

		for (const auto& object : modelData["objectsData"]) {
			std::string modelPath = object["modelPath"];
			std::string displayName = object["displayName"];

			Vector3 pos = { object["position"][0], object["position"][1], object["position"][2] };
			Vector3 rot = { object["rotation"][0], object["rotation"][1], object["rotation"][2] };
			Vector3 scale = { object["scale"][0], object["scale"][1], object["scale"][2] };

			Entity* entity = CreateEntity(modelPath);
			entity->SetDisplayName(displayName);
			entity->transform.translate = pos;
			entity->transform.rotate = rot;
			entity->transform.scale = scale;
		}
	}
}



void EntityManager::UpdateAll(float dt)
{

	if (mPlayState != PlayState::playing) {
		return;
	}

	//コンポーネントは使わないので、実行中の更新はゲーム側のコードで行う
	(void)dt;

}



void EntityManager::StartPlay() {

	if (mPlayState != PlayState::editing)return;

	mRuntimeEntities.clear();
	for (const auto& editorEntity : mEntities) {
		CloneToRuntime(*editorEntity);
	}

	mPlayState = PlayState::playing;

}

void EntityManager::StopPlay() {
	if (mPlayState == PlayState::editing)return;

	mRuntimeEntities.clear();
	mPlayState = PlayState::editing;
}

void EntityManager::PausePlay() {
	if (mPlayState == PlayState::playing)
		mPlayState = PlayState::paused;
}

void EntityManager::ResumePlay() {
	if (mPlayState == PlayState::paused)
		mPlayState = PlayState::playing;
}
