#include "Game/Gameplay/Entities/Prop.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Math/EulerAngles.hpp"


//-----------------------------------------------------------------------------------------------
Prop::Prop( Vec3 const& startingPosition, EulerAngles orientation )
	:	Entity( g_game, startingPosition )
{
	m_orientation = orientation;
}

//-----------------------------------------------------------------------------------------------
Prop::~Prop()
{

}

//-----------------------------------------------------------------------------------------------
void Prop::Update( [[maybe_unused]] float deltaSeconds )
{
	
}

//-----------------------------------------------------------------------------------------------
void Prop::Render() const
{
	/*g_engine->m_render->SetModelConstants( GetModelToWorldTransform(), m_color );
	g_engine->m_render->SetBlendMode( BlendMode::OPAQUE );
	g_engine->m_render->SetBlendStateIfChanged();
	g_engine->m_render->BindTexture( m_texture );*/
	g_engine->m_render->RenderSetup( m_texture, BlendMode::OPAQUE, GetModelToWorldTransform(), m_color );
	Texture* fullEmissive = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/FullEmissive.png" );
	g_engine->m_render->BindTexture( fullEmissive, 2 );
	g_engine->m_render->BindTexture( nullptr, 3 );
	g_engine->m_render->BindTexture( nullptr, 4 );
	g_engine->m_render->BindTexture( nullptr, 5 );
	g_engine->m_render->DrawVertexArray( m_vertexes, m_indices );
}

