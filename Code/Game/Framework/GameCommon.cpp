#include "Game/Framework/GameCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Vertex.hpp"


//-----------------------------------------------------------------------------------------------
SoundID audio_music;
SoundID audio_selectSound;
SoundID audio_testSound;

//-----------------------------------------------------------------------------------------------
ConstantBuffer* g_lightCBO = nullptr;

//-----------------------------------------------------------------------------------------------
void SetLightConstants( Vec3 const& sunDirection, Vec4 const& sunColor, std::vector<Light> const& lights )
{
	LightConstants lightConstants;
	lightConstants.c_sunDirection[ 0 ] = sunDirection.x;
	lightConstants.c_sunDirection[ 1 ] = sunDirection.y;
	lightConstants.c_sunDirection[ 2 ] = sunDirection.z;
	lightConstants.c_sunColor[ 0 ] = sunColor.x;
	lightConstants.c_sunColor[ 1 ] = sunColor.y;
	lightConstants.c_sunColor[ 2 ] = sunColor.z;
	lightConstants.c_sunColor[ 3 ] = sunColor.w;

	int numLights = static_cast<int>( lights.size() );
	lightConstants.c_numLights = numLights;
	for( int lightIndex = 0; lightIndex < numLights; lightIndex++ )
	{
		lightConstants.c_lights[ lightIndex ] = lights[ lightIndex ];
	}

	g_engine->m_render->CopyCPUToGPU( &lightConstants, sizeof( LightConstants ), g_lightCBO );
	g_engine->m_render->BindConstantBuffer( k_lightConstantSlot, g_lightCBO );
}

//-----------------------------------------------------------------------------------------------
void CreateLightCBO()
{
	g_lightCBO = g_engine->m_render->CreateConstantBuffer( sizeof( LightConstants ) );
}

//-----------------------------------------------------------------------------------------------
void DeleteLightCBO()
{
	delete g_lightCBO;
	g_lightCBO = nullptr;
}

//-----------------------------------------------------------------------------------------------
void CreateSounds()
{

}
