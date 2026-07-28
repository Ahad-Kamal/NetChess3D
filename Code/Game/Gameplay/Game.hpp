#pragma once
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/Vec4.hpp"
#include "Engine/Core/Vertex.hpp"


//-----------------------------------------------------------------------------------------------
class Game;
class App;
class Camera;
class Entity;
class Clock;
class ChessPlayer;
class Prop;
class BitmapFont;
class ChessMatch;

//-----------------------------------------------------------------------------------------------
extern Game* g_game;
extern RandomNumberGenerator* g_rng;
extern BitmapFont* g_bitmapFont;

//-----------------------------------------------------------------------------------------------
class Game
{
public:
	Game();
	~Game();
	void Startup();
	void Update();
	void Render() const;
	void Shutdown();

	void SetGameMusicSpeed( float speed );

private:
	void UpdateStates();
	void UpdateDearImGui();
	void UpdateAttractMode( float deltaSeconds );
	void RenderAttractMode() const;

	void RenderVictoryScreen() const;

	void UpdateNonChessEntities( float deltaSeconds );
	void RenderNonChessEntities() const;

	void UpdateKeyboardInput();
	void UpdateControllerInput();

	void InitializeStartTriangleVerts();
	void AddDebugObjects();

	void DeleteGarbageEntities();

	void AddCommandsToDevConsole();
	void AddControlsToDevConsole();

	void CreateLights();
	void CreateCube( Prop* cube );
	void CreateGrid();
	void ObjTesting();

public:
	ChessMatch* m_chessMatch = nullptr;

	ChessPlayer*		m_player = nullptr;
	Prop*		m_grid = nullptr;
	Prop*		m_testObj = nullptr;

	Camera*		m_worldCamera;
	Camera*		m_screenCamera;

	Clock*		m_gameClock;

	GameState	m_currentState = GAME_STATE_INVALID;
	GameState	m_nextState = GAME_STATE_ATTRACT;

	Vec3 m_sunDirection = Vec3( 3.f, 1.f, -2.f );
	Vec4 m_sunColor = Vec4( 1.f, 1.f, 1.f, 0.85f );

	std::vector<Light> m_lights;

	ShaderMode m_shaderMode = SHADER_MODE_BLINN_PHONG;
	bool m_shaderSwitch = false;

private:
	std::vector<bool> m_showLights;
	Vertex m_startVerts[ 3 ];
	float m_startAlpha = 255.f;
	float m_time = 0.f;

	int m_debugID = 0;
	bool m_showGUI = false;
	Rgba8 m_clearColor = Rgba8( 0, 0, 0, 1 );
	SoundPlaybackID m_music;
};