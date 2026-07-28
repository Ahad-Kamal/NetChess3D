#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Entity.hpp"
#include "Game/Gameplay/Entities/ChessPlayer.hpp"
#include "Game/Gameplay/Entities/Prop.hpp"
#include "Game/Gameplay/ChessMatch.hpp"
#include "Game/Framework/App.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/ObjUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Renderer/SimpleTriangleFont.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "ChessPieceDefinitions.hpp"
#include "ThirdParty/DearImGui/imgui.h"


//-----------------------------------------------------------------------------------------------
Game* g_game = nullptr;
RandomNumberGenerator* g_rng = nullptr;
BitmapFont* g_bitmapFont = nullptr;

//-----------------------------------------------------------------------------------------------
Game::Game()
{
	Startup();
}

//-----------------------------------------------------------------------------------------------
Game::~Game()
{
	NetworkSystem* networkSys = g_engine->m_networkSys;
	NetState netState = networkSys->GetNetState();
	if( netState == NET_STATE_SERVER_LISTENING )
	{
		networkSys->StopServer();
	}
	else if( netState == NET_STATE_CLIENT_CONNECTING || netState == NET_STATE_CLIENT_CONNECTED )
	{
		networkSys->StopClient();
	}
	DeleteLightCBO();
	ChessPieceDefinition::ClearPieceDefs();
}

//-----------------------------------------------------------------------------------------------
void Game::Startup()
{
	g_game = this;
	m_gameClock = new Clock( Clock::GetSystemClock() );

	//Shader* blinnPhongShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );
	//g_engine->m_render->BindShader( blinnPhongShader );

	g_engine->m_render->ChangeSamplerMode( SamplerMode::BILINEAR_WRAP );

	CreateLightCBO();
	m_showLights = std::vector<bool>( 8, true );
	CreateLights();
	SetLightConstants( Vec3(), Vec4(1.f, 1.f, 1.f, 1.f), m_lights);
	g_engine->m_render->SetPerFrameConstants( 0, Vec3() );

	m_worldCamera = new Camera();
	m_screenCamera = new Camera();

 	m_worldCamera->SetPerspectiveView( g_engine->m_window->m_config.m_clientAspect, 60.f, 0.1f, 1000.f );
	m_worldCamera->SetCameraToRenderTransform( Mat44::DirectXCameraToRenderMatrix );

	m_screenCamera->SetOrthoView( Vec2( 0.f, 0.f ), Vec2( SCREEN_SIZE_X, SCREEN_SIZE_Y ) );

	g_bitmapFont = g_engine->m_render->CreateOrGetBitmapFont( "Data/Images/SquirrelFixedFont" );

	g_engine->m_devConsole->PrintCommandsToConsole();
	AddCommandsToDevConsole();

	InitializeStartTriangleVerts();
	TransformVertexArrayXY3D( 3, m_startVerts, 1.f, 0.f, Vec2( SCREEN_CENTER_X, SCREEN_CENTER_Y ) );

	Vec2 worldCenter( WORLD_SIZE_X * 0.5f, WORLD_SIZE_Y * 0.5f );

 	m_player = new ChessPlayer( Vec3( -2.f, 0.f, 1.5f ), EulerAngles() );
	m_worldCamera->SetPosition( m_player->m_position );
	m_worldCamera->SetOrientation( m_player->m_orientation );

	//AddDebugObjects();
	ObjTesting();

	ChessPieceDefinition::InitializePieceDefs();
	m_chessMatch = new ChessMatch();
}

//-----------------------------------------------------------------------------------------------
void Game::Update()
{
	float deltaSeconds = static_cast<float>( m_gameClock->GetDeltaSeconds() );

	UpdateStates();
	UpdateKeyboardInput();
	UpdateControllerInput();

	if( m_currentState == GAME_STATE_ATTRACT )
	{
		UpdateAttractMode( deltaSeconds );
		return;
	}
	if( m_currentState == GAME_STATE_VICTORY )
	{
		return;
	}
	if( m_showGUI )
	{
		UpdateDearImGui();
	}

	UpdateNonChessEntities( deltaSeconds );
	SetLightConstants( m_sunDirection, m_sunColor, m_lights );
	m_player->Update( deltaSeconds );
	m_chessMatch->Update();

	DeleteGarbageEntities();

	m_screenCamera->SetOrthoView( Vec2( 0.f, 0.f ), Vec2( SCREEN_SIZE_X, SCREEN_SIZE_Y ) );
	m_worldCamera->SetPerspectiveView( g_engine->m_window->m_config.m_clientAspect, 60.f, 0.1f, 100.f );

	g_engine->m_render->SetPerFrameConstants( m_debugID, m_player->m_position );
}

//-----------------------------------------------------------------------------------------------
void Game::Render() const
{
	Renderer* renderer = g_engine->m_render;
	renderer->BindShader( renderer->GetDefaultShader() );

	if( m_currentState == GAME_STATE_ATTRACT )
	{
		RenderAttractMode();
		return;
	}
	if( m_currentState == GAME_STATE_VICTORY )
	{
		RenderVictoryScreen();
		return;
	}

	//RenderNonChessEntities();

	g_engine->m_render->BeginCamera( *m_worldCamera );

	Shader* shader = nullptr;
	if( m_shaderMode == SHADER_MODE_PBR )
	{
		shader = renderer->CreateOrGetShader( "Data/Shaders/PBR", VertexType::VERTEX_PCUTBN );
	}
	else
	{
		shader = renderer->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );
	}
	renderer->BindShader( shader );

	m_testObj->Render();
	m_chessMatch->Render();
	m_player->Render();
	g_engine->m_render->EndCamera( *m_worldCamera );

	g_engine->m_render->BeginCamera( *m_screenCamera );

	if( m_shaderMode == SHADER_MODE_BLINN_PHONG )
	{
		g_engine->m_render->RenderEmissive( m_screenCamera );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::Shutdown()
{
	delete m_gameClock;
	m_gameClock = nullptr;

	/*g_engine->m_audio->StopSound( m_gameMusic );
	g_engine->m_audio->StopSound( m_menuMusic );*/

	g_engine->m_devConsole->ClearLog();
}

//-----------------------------------------------------------------------------------------------
void Game::SetGameMusicSpeed( float speed )
{
	g_engine->m_audio->SetSoundPlaybackSpeed( m_music, speed );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateStates()
{
	if( m_currentState != m_nextState )
	{
		if( m_currentState != GAME_STATE_INVALID )
		{
			g_engine->m_audio->StartSound( audio_testSound );
		}
		if( m_nextState == GAME_STATE_PLAY )
		{
			g_engine->m_input->SetCursorMode( CursorMode::FPS );
		}
		if( m_nextState == GAME_STATE_ATTRACT )
		{
			g_engine->m_input->SetCursorMode( CursorMode::POINTER );
		}

		m_currentState = m_nextState;
	}
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateDearImGui()
{
	//ImGui::ShowDemoWindow( &m_showGUI );

	ImGui::SetNextWindowSize( ImVec2( 400.f, 850.f ), ImGuiCond_FirstUseEver );
	ImGui::PushStyleColor( ImGuiCol_TitleBgActive, ImVec4( 0.2f, 0.6f, 0.8f, 1.f ) ); 
	ImGui::PushStyleColor( ImGuiCol_Header, ImVec4( 0.2f, 0.6f, 0.8f, 1.f ) );
	ImGui::PushStyleColor( ImGuiCol_Button, ImVec4( 0.1f, 0.1f, 0.1f, 1.f ) );
	ImGui::PushStyleColor( ImGuiCol_FrameBg, ImVec4( 0.1f, 0.1f, 0.1f, 1.f ) );
	ImGui::PushStyleColor( ImGuiCol_WindowBg, ImVec4( 0.33f, 0.33f, 0.33f, 1.f ) );

	ImGui::Begin( "Settings", &m_showGUI );

	if( ImGui::CollapsingHeader( "Piece Options", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		std::string pieceString = "Piece Selected: " + m_player->GetSelectedPieceName();
		ImGui::Text( pieceString.c_str() );

		ImGui::Checkbox( "Piece debug render", &g_game->m_chessMatch->m_showDebug );
	}

	if( ImGui::Button( "Change Camera Mode" ) )
	{
		m_player->ToggleCameraMode();
	}

	if( ImGui::CollapsingHeader( "Light Options", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		ImGui::Text( "Sunlight Direction" );
		if( ImGui::SliderFloat( "Sun X Direction", &m_sunDirection.x, -20.f, 20.f ) )
		{
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}
		if( ImGui::SliderFloat( "Sun Y Direction", &m_sunDirection.y, -20.f, 20.f ) )
		{
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}
		if( ImGui::SliderFloat( "Sun Z Direction", &m_sunDirection.z, -20.f, 20.f ) )
		{
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}

		ImGui::Text( "Sunlight Color" );
		float sunColor[ 4 ] = { m_sunColor.x, m_sunColor.y, m_sunColor.z, m_sunColor.w };
		if( ImGui::ColorPicker4( "Sun Color", sunColor ) )
		{
			m_sunColor = Vec4( sunColor[ 0 ], sunColor[ 1 ], sunColor[ 2 ], sunColor[ 3 ] );
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}

		ImGui::Text( "Point Light toggles" );
		if( ImGui::RadioButton( "Show Point Light 1", m_showLights[ 0 ] ) )
		{
			m_showLights[ 0 ] = !m_showLights[ 0 ];
			CreateLights();
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}
		if( ImGui::RadioButton( "Show Point Light 2", m_showLights[ 1 ] ) )
		{
			m_showLights[ 1 ] = !m_showLights[ 1 ];
			CreateLights();
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}
		if( ImGui::RadioButton( "Show Point Light 3", m_showLights[ 2 ] ) )
		{
			m_showLights[ 2 ] = !m_showLights[ 2 ];
			CreateLights();
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}
		if( ImGui::RadioButton( "Show Point Light 4", m_showLights[ 3 ] ) )
		{
			m_showLights[ 3 ] = !m_showLights[ 3 ];
			CreateLights();
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}

		ImGui::Text( "Spotlight toggles" );
		if( ImGui::RadioButton( "Show Spotlight 1", m_showLights[ 4 ] ) )
		{
			m_showLights[ 4 ] = !m_showLights[ 4 ];
			CreateLights();
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}
		if( ImGui::RadioButton( "Show Spotlight 2", m_showLights[ 5 ] ) )
		{
			m_showLights[ 5 ] = !m_showLights[ 5 ];
			CreateLights();
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}
		if( ImGui::RadioButton( "Show Spotlight 3", m_showLights[ 6 ] ) )
		{
			m_showLights[ 6 ] = !m_showLights[ 6 ];
			CreateLights();
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}
		if( ImGui::RadioButton( "Show Spotlight 4", m_showLights[ 7 ] ) )
		{
			m_showLights[ 7 ] = !m_showLights[ 7 ];
			CreateLights();
			SetLightConstants( m_sunDirection, m_sunColor, m_lights );
		}
	}

	ImGui::Text( "Debug Shader options" );
	if( ImGui::SliderInt( "Debug int", &m_debugID, 0, 15 ) )
	{
		//g_engine->m_render->SetPerFrameConstants( m_debugID );
	}

	if( ImGui::RadioButton( "Shader Mode", m_shaderSwitch ) )
	{
		m_shaderSwitch = !m_shaderSwitch;

		m_shaderMode = ( m_shaderSwitch ) ? SHADER_MODE_PBR : SHADER_MODE_BLINN_PHONG;
	}
	if( m_shaderSwitch )
	{
		ImGui::Text( "Current Shader: PBR" );
	}
	else
	{
		ImGui::Text( "Current Shader: BlinnPhong with Bloom" );
	}

	ImGui::PopStyleColor();
	ImGui::PopStyleColor();
	ImGui::PopStyleColor();
	ImGui::PopStyleColor();
	ImGui::PopStyleColor();
	ImGui::End();

	if( m_showGUI )
	{
		g_engine->m_input->SetCursorMode( CursorMode::POINTER );
	}
	else
	{
		g_engine->m_input->SetCursorMode( CursorMode::FPS );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateAttractMode( [[maybe_unused]] float deltaSeconds )
{
	m_time += deltaSeconds * 1.25f;
	m_startAlpha = 127.5f * cosf( m_time * 2.0f ) + 127.5f;

	for( int startIndex = 0; startIndex < 3; startIndex++ )
	{
		m_startVerts[ startIndex ].m_color = Rgba8( 0, 255, 0, (unsigned int)m_startAlpha );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::RenderAttractMode() const
{
	g_engine->m_render->BeginCamera( *m_screenCamera );

	//g_engine->m_render->ClearScreen( m_clearColor );

	// Draw Start Button
	g_engine->m_render->RenderSetup();
	g_engine->m_render->ChangeBlendMode( BlendMode::ALPHA );
	g_engine->m_render->DrawVertexArray( 3, m_startVerts );

	// Draw Text
	std::vector<Vertex> textStarshipDropShadowVerts;
	AddVertsForTextTriangles2D( textStarshipDropShadowVerts, "Attract", Vec2( 600.f, 700.f ), 40.f, Rgba8( 255, 0, 0 ) );
	g_engine->m_render->RenderSetup();
	g_engine->m_render->DrawVertexArray( (int)textStarshipDropShadowVerts.size(), textStarshipDropShadowVerts.data() );

	std::vector<Vertex> textGoldDropShadowVerts;
	AddVertsForTextTriangles2D( textGoldDropShadowVerts, "Screen", Vec2( 800.f, 700.f ), 40.f, Rgba8( 0, 0, 255 ) );
	g_engine->m_render->RenderSetup();
	g_engine->m_render->DrawVertexArray( (int)textGoldDropShadowVerts.size(), textGoldDropShadowVerts.data() );
}

//-----------------------------------------------------------------------------------------------
void Game::RenderVictoryScreen() const
{
	g_engine->m_render->BeginCamera( *m_screenCamera );

	std::vector<Vertex> winTextVerts;
	std::string victoryString;
	if( m_chessMatch->m_currentPlayerTurn == TEAM_PLAYER_1 )
	{
		victoryString = "Player 1 Wins!";
	}
	else if( m_chessMatch->m_currentPlayerTurn == TEAM_PLAYER_2 )
	{
		victoryString = "Player 2 Wins!";
	}
	else
	{
		victoryString = "     Draw     ";
	}
	AddVertsForTextTriangles2D( winTextVerts, victoryString, Vec2( 600.f, 400.f ), 40.f, Rgba8( 255, 255, 255 ) );
	g_engine->m_render->RenderSetup();
	g_engine->m_render->DrawVertexArray( (int)winTextVerts.size(), winTextVerts.data() );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateNonChessEntities( float deltaSeconds )
{
	if( m_currentState == GAME_STATE_ATTRACT )
	{
		m_time += deltaSeconds;
		m_startAlpha = 127.5f * cosf( m_time * 2.0f ) + 127.5f;
	}

	AABB2 debugBox = AABB2( 1.f, 785.f, 1600.f, 795.f );
	std::string debugText;
	switch( m_debugID )
	{
		case 0: debugText = "Debug ID (0); Render Mode is: Normal rendering"; break;
		case 1: debugText = "Debug ID (1); Render Mode is: Diffuse map texel only"; break;
		case 2: debugText = "Debug ID (2); Render Mode is: Normal map texel only"; break;
		case 3: debugText = "Debug ID (3); Render Mode is: Spec/Gloss/Emit map texel only"; break;
		case 4: debugText = "Debug ID (4); Render Mode is: UV texture coordinates"; break;
		case 5: debugText = "Debug ID (5); Render Mode is: World-space surface tangents"; break;
		case 6: debugText = "Debug ID (6); Render Mode is: World-space surface bitangents"; break;
		case 7: debugText = "Debug ID (7); Render Mode is: World-space surface normals"; break;
		case 8: debugText = "Debug ID (8); Render Mode is: World-space map normals"; break;
		case 9: debugText = "Debug ID (9); Render Mode is: Surface lighting"; break;
		case 10: debugText = "Debug ID (10); Render Mode is: Normal-mapped lighting"; break;
		case 11: debugText = "Debug ID (11); Render Mode is: Total Diffuse lighting"; break;
		case 12: debugText = "Debug ID (12); Render Mode is: Total Specular lighting"; break;
		case 13: debugText = "Debug ID (13); Render Mode is: Point and Spotlights only"; break;
	}
	DebugAddScreenText( debugText, debugBox, 20.f, Vec2( 0.f, 1.f ), 0.f );

	AABB2 guiTextBox = AABB2( 1.f, 770.f, 1600.f, 780.f );
	std::string guiText = "Press F1 to toggle GUI; Press F4 to toggle camera Mode";
	DebugAddScreenText( guiText, guiTextBox, 20.f, Vec2( 0.f, 1.f ), 0.f );

	/*AABB2 selectingTextBox = AABB2( 800.f, 770.f, 1600.f, 780.f );
	std::string selectingText;
	if( m_player->m_hasSelected )
	{
		selectingText = "Has Selected";
	}
	else
	{
		selectingText = "Has Not Selected";
	}
	DebugAddScreenText( selectingText, selectingTextBox, 20.f, Vec2( 1.f, 0.f ), 0.f );*/

	/*AABB2 positionBox = AABB2( 1.f, 784.f, 800.f, 799.f );
	std::string positionText = Stringf( "Position: %.2f, %.2f, %.2f", m_player->m_position.x, m_player->m_position.y, m_player->m_position.z );
	DebugAddScreenText( positionText, positionBox, 15.f, Vec2( 0.f, 1.f ), 0.f );

	AABB2 timeBox = AABB2( 800.f, 784.f, 1599.f, 799.f );
	float totalSeconds = static_cast<float>( Clock::GetSystemClock().GetTotalSeconds() );
	float framesPerSecond = static_cast<float>( Clock::GetSystemClock().GetFrameCount() ) / totalSeconds;
	float timeScale = static_cast<float>( Clock::GetSystemClock().GetTimeScale() );
	std::string timeText = Stringf( "Time: %.2f FPS: %.1f Scale: %.2f", totalSeconds, framesPerSecond, timeScale );
	DebugAddScreenText( timeText, timeBox, 15.f, Vec2( 1.f, 0.f ), 0.f );*/
}

//-----------------------------------------------------------------------------------------------
void Game::RenderNonChessEntities() const
{
	g_engine->m_render->BeginCamera( *m_worldCamera );
	g_engine->m_render->BindTexture( nullptr );
	//m_grid->Render();
	SetLightConstants( Vec3(), Vec4( 1.f, 1.f, 1.f, 1.f ), m_lights );
	m_testObj->Render();
	g_engine->m_render->EndCamera( *m_worldCamera );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateKeyboardInput()
{
	if( m_currentState != GAME_STATE_PLAY )
	{
		return;
	}

	InputSystem* input = g_engine->m_input;
	if( input->WasKeyJustPressed( '0' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 0 );
		m_debugID = 0;
	}
	if( input->WasKeyJustPressed( '1' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 1 );
		m_debugID = 1;
	}
	if( input->WasKeyJustPressed( '2' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 2 );
		m_debugID = 2;
	}
	if( input->WasKeyJustPressed( '3' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 3 );
		m_debugID = 3;
	}
	if( input->WasKeyJustPressed( '4' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 4 );
		m_debugID = 4;
	}
	if( input->WasKeyJustPressed( '5' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 5 );
		m_debugID = 5;
	}
	if( input->WasKeyJustPressed( '6' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 6 );
		m_debugID = 6;
	}
	if( input->WasKeyJustPressed( '7' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 7 );
		m_debugID = 7;
	}
	if( input->WasKeyJustPressed( '8' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 8 );
		m_debugID = 8;
	}
	if( input->WasKeyJustPressed( '9' ) )
	{
		//g_engine->m_render->SetPerFrameConstants( 9 );
		m_debugID = 9;
	}

	if( input->WasKeyJustPressed( KEYCODE_F1 ) )
	{
		m_showGUI = !m_showGUI;

		if( m_showGUI )
		{
			input->SetCursorMode( CursorMode::POINTER );
		}
		else
		{
			input->SetCursorMode( CursorMode::FPS );
		}
	}

	if( g_engine->m_input->WasKeyJustPressed( KEYCODE_F2 ) )
	{
		m_sunDirection.x -= 1.f;
		AABB2 textBox = AABB2( 1.f, 755.f, 800.f, 765.f );
		std::string text = Stringf( "Sun Direction X: %0.f", m_sunDirection.x );
		DebugAddScreenText( text, textBox, 10.f, Vec2( 0.f, 1.f ), 2.f );
	}
	if( g_engine->m_input->WasKeyJustPressed( KEYCODE_F3 ) )
	{
		m_sunDirection.x += 1.f;
		AABB2 textBox = AABB2( 1.f, 755.f, 800.f, 765.f );
		std::string text = Stringf( "Sun Direction X: %0.f", m_sunDirection.x );
		DebugAddScreenText( text, textBox, 10.f, Vec2( 0.f, 1.f ), 2.f );
	}

	if( g_engine->m_input->WasKeyJustPressed( KEYCODE_F5 ) )
	{
		m_sunDirection.y -= 1.f;
		AABB2 textBox = AABB2( 1.f, 755.f, 800.f, 765.f );
		std::string text = Stringf( "Sun Direction Y: %0.f", m_sunDirection.y );
		DebugAddScreenText( text, textBox, 10.f, Vec2( 0.f, 1.f ), 2.f );
	}
	if( g_engine->m_input->WasKeyJustPressed( KEYCODE_F6 ) )
	{
		m_sunDirection.y += 1.f;
		AABB2 textBox = AABB2( 1.f, 755.f, 800.f, 765.f );
		std::string text = Stringf( "Sun Direction Y: %0.f", m_sunDirection.y );
		DebugAddScreenText( text, textBox, 10.f, Vec2( 0.f, 1.f ), 2.f );
	}

	if( g_engine->m_input->WasKeyJustPressed( KEYCODE_F7 ) )
	{
		Vec3 endPosition = m_worldCamera->GetPosition() + ( m_worldCamera->GetCameraToWorldTransform().GetIBasis3D() * 5 );
		DebugAddWorldCylinder( Vec3( m_player->m_position ), endPosition,
			0.03f, 10.f, Rgba8::YELLOW, Rgba8::YELLOW, DebugRenderMode::X_RAY );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateControllerInput()
{
	XboxController const& controller = g_engine->m_input->m_controllers[ 0 ];

	if( m_currentState == GAME_STATE_ATTRACT && ( controller.WasButtonJustPressed( XboxButtonID::START ) || controller.WasButtonJustPressed( XboxButtonID::A ) ) )
	{
		m_nextState = GAME_STATE_PLAY;
	}

	if( m_currentState == GAME_STATE_ATTRACT && controller.WasButtonJustPressed( XboxButtonID::SELECT ) )
	{
		g_app->m_isQuitting = true;
	}

	if( m_currentState == GAME_STATE_PLAY && controller.WasButtonJustPressed( XboxButtonID::SELECT ) )
	{
		m_nextState = GAME_STATE_ATTRACT;
	}
}

//-----------------------------------------------------------------------------------------------
void Game::InitializeStartTriangleVerts()
{
	m_startVerts[ 0 ].m_position = Vec3( -200.f, 200.f, 0.f );
	m_startVerts[ 1 ].m_position = Vec3( -200.f, -200.f, 0.f );
	m_startVerts[ 2 ].m_position = Vec3( 200.f, 0.f, 0.f );

	for( int vertIndex = 0; vertIndex < 3; vertIndex++ )
	{
		m_startVerts[ vertIndex ].m_color = Rgba8( 0, 255, 0 );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::AddDebugObjects()
{
	// Grid
	m_grid = new Prop( Vec3(), EulerAngles() );
	//CreateGrid();

	// World Basis
	DebugAddWorldBasis( Mat44(), -1.f, 0.05f, 1.f );

	//// X axis text
	//Mat44 xMatrix = Mat44();
	//xMatrix.AppendTranslation3D( Vec3( 6.f, 0.f, 1.f ) );
	//xMatrix.AppendZRotation( -90.f );
	//std::string xAxisText = "x - forward";
	//DebugAddWorldText( xAxisText, xMatrix, 1.f, Vec2( 0.5f, 0.5f ), -1.f, Rgba8::RED, Rgba8::RED );

	//// Y axis text
	//Mat44 yMatrix = Mat44();
	//yMatrix.AppendTranslation3D( Vec3( 0.f, 4.f, 1.f ) );
	//yMatrix.AppendZRotation( 180.f );
	//std::string yAxisText = "y - left ";
	//DebugAddWorldText( yAxisText, yMatrix, 1.f, Vec2( 0.5f, 0.5f ), -1.f, Rgba8::GREEN, Rgba8::GREEN );

	//// Z axis text
	//Mat44 zMatrix = Mat44();
	//zMatrix.AppendTranslation3D( Vec3( 0.f, -1.f, 3.f ) );
	//zMatrix.AppendXRotation( 90.f );
	//zMatrix.AppendYRotation( 180.f );
	//std::string zAxisText = " z - up";
	//DebugAddWorldText( zAxisText, zMatrix, 1.f, Vec2( 0.5f, 0.5f ), -1.f, Rgba8::BLUE, Rgba8::BLUE );
}

//-----------------------------------------------------------------------------------------------
void Game::DeleteGarbageEntities()
{

}

//-----------------------------------------------------------------------------------------------
void Game::AddCommandsToDevConsole()
{
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MAJOR, "Chess Commands" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessMove" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessOverride" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessBegin" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessValidate" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessResign" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessOfferDraw" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessAcceptDraw" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessRejectDraw" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessListen" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessConnect" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessDisconnect" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessServerInfo" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " ChessPlayerInfo" );
}

//-----------------------------------------------------------------------------------------------
void Game::AddControlsToDevConsole()
{
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MAJOR, "Controls:" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Yaw and Pitch: Mouse, Right Stick" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Roll: Q/E, Left/Right Trigger" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Move left and right: A/D, Left Stick" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Move forward and back: W/S, Left Stick" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Move up and down: C/Z, Left/Right Shoulder" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Reset position and orientation: H, Start" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Increase speed: Shift, A button" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Pause: P" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Step Frame: O" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Slow motion: T" );
}

//-----------------------------------------------------------------------------------------------
void Game::CreateLights()
{
	m_lights.clear();

	// Point Lights
	if( m_showLights[ 0 ] )
	{
		Light pointLight1;
		pointLight1.c_position = Vec3( 0.f, 0.f, 1.f );
		pointLight1.c_color = Vec4( 1.f, 1.f, 1.f, 1.f );
		pointLight1.c_ambience = 0.5f;
		pointLight1.c_minRadius = 0.1f;
		pointLight1.c_maxRadius = 2.f;
		pointLight1.c_fwdDirection = Vec3( 1.f, 0.f, 0.f );
		pointLight1.c_innerConeThreshold = -2.f;
		pointLight1.c_outerConeThreshold = -3.f;
		m_lights.push_back( pointLight1 );
	}

	if( m_showLights[ 1 ] )
	{
		Light pointLight2;
		pointLight2.c_position = Vec3( 8.f, 0.f, 1.f );
		pointLight2.c_color = Vec4( 1.f, 1.f, 1.f, 1.f );
		pointLight2.c_ambience = 0.5f;
		pointLight2.c_minRadius = 0.1f;
		pointLight2.c_maxRadius = 2.f;
		pointLight2.c_fwdDirection = Vec3( 1.f, 0.f, 0.f );
		pointLight2.c_innerConeThreshold = -2.f;
		pointLight2.c_outerConeThreshold = -3.f;
		m_lights.push_back( pointLight2 );
	}

	if( m_showLights[ 2 ] )
	{
		Light pointLight3;
		pointLight3.c_position = Vec3( 0.f, 8.f, 1.f );
		pointLight3.c_color = Vec4( 1.f, 1.f, 1.f, 1.f );
		pointLight3.c_ambience = 0.5f;
		pointLight3.c_minRadius = 0.1f;
		pointLight3.c_maxRadius = 2.f;
		pointLight3.c_fwdDirection = Vec3( 1.f, 0.f, 0.f );
		pointLight3.c_innerConeThreshold = -2.f;
		pointLight3.c_outerConeThreshold = -3.f;
		m_lights.push_back( pointLight3 );
	}

	if( m_showLights[ 3 ] )
	{
		Light pointLight4;
		pointLight4.c_position = Vec3( 8.f, 8.f, 1.f );
		pointLight4.c_color = Vec4( 1.f, 1.f, 1.f, 1.f );
		pointLight4.c_ambience = 0.5f;
		pointLight4.c_minRadius = 0.1f;
		pointLight4.c_maxRadius = 2.f;
		pointLight4.c_fwdDirection = Vec3( 1.f, 0.f, 0.f );
		pointLight4.c_innerConeThreshold = -2.f;
		pointLight4.c_outerConeThreshold = -3.f;
		m_lights.push_back( pointLight4 );
	}

	// Spotlights
	if( m_showLights[ 4 ] )
	{
		Light spotight1;
		spotight1.c_position = Vec3( 4.f, -1.f, 0.5f );
		spotight1.c_color = Vec4( 1.f, 1.f, 1.f, 1.f );
		spotight1.c_ambience = 0.5f;
		spotight1.c_minRadius = 0.1f;
		spotight1.c_maxRadius = 5.f;
		spotight1.c_fwdDirection = Vec3( 0.f, 1.f, 0.f );
		spotight1.c_innerConeThreshold = 0.9f;
		spotight1.c_outerConeThreshold = 0.85f;
		m_lights.push_back( spotight1 );
	}

	if( m_showLights[ 5 ] )
	{
		Light spotight2;
		spotight2.c_position = Vec3( 4.f, 9.f, 0.5f );
		spotight2.c_color = Vec4( 1.f, 1.f, 1.f, 1.f );
		spotight2.c_ambience = 0.5f;
		spotight2.c_minRadius = 0.1f;
		spotight2.c_maxRadius = 5.f;
		spotight2.c_fwdDirection = Vec3( 0.f, -1.f, 0.f );
		spotight2.c_innerConeThreshold = 0.9f;
		spotight2.c_outerConeThreshold = 0.85f;
		m_lights.push_back( spotight2 );
	}

	if( m_showLights[ 6 ] )
	{
		Light spotight3;
		spotight3.c_position = Vec3( -1.f, 4.f, 0.5f );
		spotight3.c_color = Vec4( 1.f, 1.f, 1.f, 1.f );
		spotight3.c_ambience = 0.5f;
		spotight3.c_minRadius = 0.1f;
		spotight3.c_maxRadius = 5.f;
		spotight3.c_fwdDirection = Vec3( 1.f, 0.f, 0.f );
		spotight3.c_innerConeThreshold = 0.9f;
		spotight3.c_outerConeThreshold = 0.85f;
		m_lights.push_back( spotight3 );
	}

	if( m_showLights[ 7 ] )
	{
		Light spotight4;
		spotight4.c_position = Vec3( 9.f, 4.f, 0.5f );
		spotight4.c_color = Vec4( 1.f, 1.f, 1.f, 1.f );
		spotight4.c_ambience = 0.5f;
		spotight4.c_minRadius = 0.1f;
		spotight4.c_maxRadius = 5.f;
		spotight4.c_fwdDirection = Vec3( -1.f, 0.f, 0.f );
		spotight4.c_innerConeThreshold = 0.9f;
		spotight4.c_outerConeThreshold = 0.85f;
		m_lights.push_back( spotight4 );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::CreateCube( Prop* cube )
{
	// -Y Magenta Face
	AddVertsForQuad3D( cube->m_vertexes, Vec3( -0.5f, -0.5f, -0.5f ), Vec3( 0.5f, -0.5f, -0.5f ), Vec3( 0.5f, -0.5f, 0.5f ), Vec3( -0.5f, -0.5f, 0.5f ), Rgba8::MAGENTA );
	// +Y Green Face
	AddVertsForQuad3D( cube->m_vertexes, Vec3( 0.5f, 0.5f, -0.5f ), Vec3( -0.5f, 0.5f, -0.5f ), Vec3( -0.5f, 0.5f, 0.5f ), Vec3( 0.5f, 0.5f, 0.5f ), Rgba8::GREEN );
	// +Z Blue Face
	AddVertsForQuad3D( cube->m_vertexes, Vec3( -0.5f, 0.5f, 0.5f ), Vec3( -0.5f, -0.5f, 0.5f ), Vec3( 0.5f, -0.5f, 0.5f ), Vec3( 0.5f, 0.5f, 0.5f ), Rgba8::BLUE );
	// -Z Yellow Face
	AddVertsForQuad3D( cube->m_vertexes, Vec3( 0.5f, 0.5f, -0.5f ), Vec3( 0.5f, -0.5f, -0.5f ), Vec3( -0.5f, -0.5f, -0.5f ), Vec3( -0.5f, 0.5f, -0.5f ), Rgba8::YELLOW );
	// +X Red Face
	AddVertsForQuad3D( cube->m_vertexes, Vec3( 0.5f, -0.5f, -0.5f ), Vec3( 0.5f, 0.5f, -0.5f ), Vec3( 0.5f, 0.5f, 0.5f ), Vec3( 0.5f, -0.5f, 0.5f ), Rgba8::RED );
	// -X Cyan Face
	AddVertsForQuad3D( cube->m_vertexes, Vec3( -0.5f, 0.5f, -0.5f ), Vec3( -0.5f, -0.5f, -0.5f ), Vec3( -0.5f, -0.5f, 0.5f ), Vec3( -0.5f, 0.5f, 0.5f ), Rgba8::CYAN );
}

//-----------------------------------------------------------------------------------------------
void Game::CreateGrid()
{
	// X Lines
	float yPos = -100.f;
	for( int i = 0; i < 200; i++ )
	{
		if( yPos == 0.f )
		{
			AABB3 bounds = AABB3( -100.f, -0.1f, -0.1f, 100.f, 0.1f, 0.1f );
			AddVertsForCube( m_grid->m_vertexes, m_grid->m_indices, bounds, Rgba8::RED );
		}
		else if( fmodf( yPos, 5.f ) == 0.f )
		{
			AABB3 bounds = AABB3( -100.f, -0.05f, -0.05f, 100.f, 0.05f, 0.05f );
			bounds.Translate( Vec3( 0.f, yPos, 0.f ) );
			AddVertsForCube( m_grid->m_vertexes, m_grid->m_indices, bounds, Rgba8( 150, 0, 0 ) );
		}
		else
		{
			AABB3 bounds = AABB3( -100.f, -0.025f, -0.025f, 100.f, 0.025f, 0.025f );
			bounds.Translate( Vec3( 0.f, yPos, 0.f ) );
			AddVertsForCube( m_grid->m_vertexes, m_grid->m_indices, bounds, Rgba8::DARK_GREY );
		}
		
		yPos += 1.f;
	}

	// Green Lines
	float xPos = -100.f;
	for( int j = 0; j < 200; j++ )
	{
		if( xPos == 0.f )
		{
			AABB3 bounds = AABB3( -0.1f, -100.f, -0.1f, 0.1f, 100.f, 0.1f );
			AddVertsForCube( m_grid->m_vertexes, bounds, Rgba8::GREEN );
		}
		else if( fmodf( xPos, 5.f ) == 0.f )
		{
			AABB3 bounds = AABB3(-0.05f, -100.f, -0.05f, 0.05f, 100.f, 0.05f );
			bounds.Translate( Vec3( xPos, 0.f, 0.f ) );
			AddVertsForCube( m_grid->m_vertexes, bounds, Rgba8( 0, 150, 0 ) );
		}
		else
		{
			AABB3 bounds = AABB3( -0.025f, -100.f, -0.025f, 0.025f, 100.f, 0.025f );
			bounds.Translate( Vec3( xPos, 0.f, 0.f ) );
			AddVertsForCube( m_grid->m_vertexes, bounds, Rgba8::DARK_GREY );
		}

		xPos += 1.f;
	}
}

//-----------------------------------------------------------------------------------------------
void Game::ObjTesting()
{
	VertexList verts;
	IndexList indices;
	LoadObjFromFile( verts, "Data/Models/luigi.obj" );
	//LoadObjFromFile( verts, indices, "Data/Models/luigi.obj" );
	Indexify( verts, indices );
	//GenerateNormalsPerSurface( verts );
	GenerateNormalsPerVertex( verts, indices );
	//GenerateTangentsFromUVs( verts, indices );
	GenerateTangentsArbitrary( verts );

	m_testObj = new Prop( Vec3( 50.f, 10.f, 17.5f ), EulerAngles( 180.f, 0.f, 90.f ) );
	m_testObj->m_vertexes = verts;
	m_testObj->m_indices = indices;
 	m_testObj->m_texture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/luigi_grp.png" );
}
