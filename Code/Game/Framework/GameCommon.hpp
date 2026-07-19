#pragma once
#include "Engine/Audio/AudioSystem.hpp"
#include "Engine/Math/Vec4.hpp"


//-----------------------------------------------------------------------------------------------
struct Vec2;
struct Rgba8;
class ConstantBuffer;

//-----------------------------------------------------------------------------------------------
struct Light
{
	Vec4 c_color;
	Vec3 c_position;
	float LIGHT_EMPTY_PADDING0;
	Vec3 c_fwdDirection;
	float c_ambience;
	float c_minRadius;
	float c_maxRadius;
	float c_innerConeThreshold;
	float c_outerConeThreshold;
};

//-----------------------------------------------------------------------------------------------
struct LightConstants
{
	float c_sunColor[ 4 ];
	float c_sunDirection[ 3 ];
	int c_numLights;
	Light c_lights[ 8 ];
};
static const int k_lightConstantSlot = 8;
extern ConstantBuffer* g_lightCBO;

//-----------------------------------------------------------------------------------------------
enum GameState
{
	GAME_STATE_INVALID = -1,
	GAME_STATE_ATTRACT,
	GAME_STATE_PLAY,
	GAME_STATE_VICTORY
};

//-----------------------------------------------------------------------------------------------
enum ShaderMode
{
	SHADER_MODE_BLINN_PHONG,
	SHADER_MODE_PBR
};

//-----------------------------------------------------------------------------------------------
constexpr char FUNCTION_KEY_1 = 'p';
constexpr char FUNCTION_KEY_8 = 'w';
constexpr float WORLD_SIZE_X = 2.f;
constexpr float WORLD_SIZE_Y = 2.f;
constexpr float WORLD_SIZE_Z = 2.f;
constexpr float WORLD_VIEW_SIZE_X = 2.f;
constexpr float WORLD_VIEW_SIZE_Y = 2.f;
constexpr float SCREEN_SIZE_X = 1600.f;
constexpr float SCREEN_SIZE_Y = 800.f;
constexpr float WORLD_CENTER_X = WORLD_SIZE_X / 2.f;
constexpr float WORLD_CENTER_Y = WORLD_SIZE_Y / 2.f;
constexpr float WORLD_CENTER_Z = WORLD_SIZE_Z / 2.f;
constexpr float SCREEN_CENTER_X = SCREEN_SIZE_X / 2.f;
constexpr float SCREEN_CENTER_Y = SCREEN_SIZE_Y / 2.f;
constexpr float DEBUG_LINE_THICKNESS = 0.2f;

//-----------------------------------------------------------------------------------------------
extern SoundID audio_music;
extern SoundID audio_selectSound;
extern SoundID audio_testSound;

//-----------------------------------------------------------------------------------------------
void SetLightConstants( Vec3 const& sunDirection, Vec4 const& sunColor, std::vector<Light> const& lights );
void CreateLightCBO();
void DeleteLightCBO();

//-----------------------------------------------------------------------------------------------
void CreateSounds();