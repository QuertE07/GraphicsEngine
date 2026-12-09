#include "pch.h"
#include "CameraComponent.h"
#include "Core/Factory.h"
#include "Framework/Actor.h"
#include "Engine.h"

namespace gl
{
	FACTORY_REGISTER(CameraComponent)

	void CameraComponent::Start()
	{
		if (!m_aspectRatio) m_aspectRatio = (float)Engine::Get().GetRenderer().GetWidth() / Engine::Get().GetRenderer().GetHeight();
	}

	void CameraComponent::Update(float dt)
	{
		glm::vec3 forward = m_owner->GetTransform().Forward();

		m_view = glm::lookAtRH(m_owner->GetTransform().position, m_owner->GetTransform().position + forward, glm::vec3{0, 1, 0});
		
		if (m_projectionType == ProjectionType::Perspective)
		{
			m_projection = glm::perspectiveRH_ZO(glm::radians(m_fov), m_aspectRatio, m_nearPlane, m_farPlane);
		}
		else if (m_projectionType == ProjectionType::Orthographic)
		{
			float halfHeight = m_size * 0.5f;
			float halfWidth = halfHeight * m_aspectRatio;

			m_projection = glm::orthoRH_ZO(-halfWidth, halfWidth, -halfHeight, halfHeight, m_nearPlane, m_farPlane);
		}
	}

	void CameraComponent::Read(const json::value_t& value)
	{
		Component::Read(value);

		JSON_READ_NAME(value, "fov", m_fov);
		JSON_READ_NAME(value, "near_plane", m_nearPlane);
		JSON_READ_NAME(value, "far_plane", m_farPlane);
		JSON_READ_NAME(value, "aspect_ratio", m_aspectRatio);
	}

	void CameraComponent::UpdateGui()
	{
		ImGui::Combo("Projection", (int*)&m_projectionType, "Perspective\0Orthographic\0");

		if (m_projectionType == ProjectionType::Perspective)
		{
			ImGui::DragFloat("FOV", &m_fov, 0.1f);
		}
		if (m_projectionType == ProjectionType::Orthographic)
		{
			ImGui::DragFloat("Size", &m_size, 0.1f);
		}

		ImGui::DragFloat("Near Plane", &m_nearPlane, 0.1f, 0.1f, m_farPlane);
		ImGui::DragFloat("Far Plane", &m_farPlane, 0.1f, m_nearPlane, 5000.0f);
		ImGui::DragFloat("Aspect Ratio", &m_aspectRatio, 0.1f, 0.1f, 10.0f);
	}
}