#include "pch.h"
#include "Engine.h"
#include "Core/Factory.h"
#include "Renderer/Renderer.h"
#include "Renderer/Light.h"
#include "Components/CameraComponent.h"
#include "Components/LightComponent.h"

namespace gl
{
	void Scene::AddActor(std::unique_ptr<Actor> actor)
	{
		actor->m_scene = this;
		m_pendingActors.push_back(std::move(actor));
	}

	void Scene::RemoveAllActors(bool force)
	{
		std::erase_if(m_actors, [force](auto& actor) { return !actor->GetPersistent() || force; });
	}

	bool Scene::Load(const std::string& sceneName)
	{
		json::document_t document;
		if (json::Load(sceneName, document))
		{
			JSON_READ_NAME(document, "ambient", m_ambient);

			if (JSON_HAS_NAME(document, "actors"))
			{
				for (auto& actorValue : JSON_GET_NAME(document, "actors").GetArray())
				{
					std::string typeName;
					JSON_READ_NAME(actorValue, "type", typeName);

					auto actor = Factory::Instance().Create<Actor>(typeName);
					actor->Read(actorValue);

					bool prototype = false;
					JSON_READ(actorValue, prototype);

					if (prototype)
					{
						std::string name;
						JSON_READ(actorValue, name);
						Factory::Instance().RegisterPrototype<Actor>(name, std::move(actor));
					}
					else
					{
						AddActor(std::move(actor));
					}
				}
			}
		}

		return true;
	}

	void Scene::UpdateGui()
	{
		glm::vec3 clearColor = Engine::Get().GetRenderer().GetClearColor();
		ImGui::ColorEdit3("Clear Color", glm::value_ptr(clearColor));
		Engine::Get().GetRenderer().SetClearColor(clearColor);

		ImGui::ColorEdit3("Ambient Light", glm::value_ptr(m_ambient));
	}

	void Scene::Update(float dt)
	{
		for (auto& actor : m_actors) {
			actor->Update(dt);
		}

		//UpdateCollisions();

		for (auto& actor : m_actors) {
			if (actor->GetDestroyed())
			{
				actor->OnDestroy();
			}
		}
		std::erase_if(m_actors, [](auto& actor) { return actor->m_destroyed; });

		for (auto& actor : m_pendingActors)
		{
			actor->Start();
			m_actors.push_back(std::move(actor));
		}

		//m_actors.insert(m_actors.end(), m_pendingActors.begin(), m_pendingActors.end());
		m_pendingActors.clear();
	}

	void Scene::Draw(const Renderer& renderer)
	{
		FrameUniform frameUniform{};

		frameUniform.time = Engine::Get().GetTime().GetTime();

		auto cameras = GetActorsByTag("Camera");
		for (Actor* camera : cameras)
		{
			if (!camera->IsActive()) continue;

			auto cameraComponent = camera->GetComponent<CameraComponent>();
			if (cameraComponent)
			{
				frameUniform.cameraPosition = camera->GetTransform().position;
				frameUniform.view = cameraComponent->GetView();
				frameUniform.projection = cameraComponent->GetProjection();
				frameUniform.viewProjection = frameUniform.projection * frameUniform.view;

				renderer.SetVertexUniform(UniformSlot::Frame, &frameUniform, sizeof(frameUniform));
				renderer.SetFragmentUniform(UniformSlot::Frame, &frameUniform, sizeof(frameUniform));
			}

			break;
		}

		LightUniform lightUniform{};
		lightUniform.ambient = m_ambient;

		auto lights = GetActorsByTag("Light");
		for (auto light : lights)
		{
			if (!light->IsActive()) continue;

			auto lightComponent = light->GetComponent<LightComponent>();
			if (lightComponent && lightComponent->IsActive())
			{
				lightUniform.lights[lightUniform.count++] = lightComponent->GetLightData();
			}
		}

		renderer.SetVertexUniform(UniformSlot::Light, &lightUniform, sizeof(lightUniform));
		renderer.SetFragmentUniform(UniformSlot::Light, &lightUniform, sizeof(lightUniform));

		for (auto& actor : m_actors)
		{
			if (actor && actor->IsActive()) actor->Draw(renderer);
		}
	}

	//void Scene::UpdateCollisions()
	//{
	//	for (auto& actorA : m_actors)
	//	{
	//		for (auto& actorB : m_actors)
	//		{
	//			if (actorA == actorB || actorA->m_destroyed || actorB->m_destroyed) continue;

	//			auto colliderA = actorA->GetComponent<ColliderComponent>();
	//			auto colliderB = actorB->GetComponent<ColliderComponent>();

	//			if (!colliderA || !colliderB) continue;

	//			if (colliderA->CheckCollision(*colliderB))
	//			{
	//				actorA->OnCollision(actorB.get());
	//				actorB->OnCollision(actorA.get());
	//			}
	//		}
	//	}
	//}
}