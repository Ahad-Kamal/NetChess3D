#pragma once
#include <vector>
#include "Game/Gameplay/Entity.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
class Texture;
struct Vertex;
struct EulerAngles;

//-----------------------------------------------------------------------------------------------
class Prop : public Entity
{
public:
	Prop( Vec3 const& startingPosition, EulerAngles orientation );
	~Prop();

	void Update( float deltaSeconds ) override;
	void Render() const override;

public:
	VertexList			m_vertexes;
	IndexList			m_indices;
	Rgba8				m_color = Rgba8::WHITE;
	Texture*			m_texture = nullptr;
};