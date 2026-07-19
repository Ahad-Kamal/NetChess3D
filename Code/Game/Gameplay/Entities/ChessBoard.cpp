#include "Game/Gameplay/Entities/ChessBoard.hpp"
#include "Game/Gameplay/ChessMatch.hpp"
#include "Game/Gameplay/ChessPieceDefinitions.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Core/DebugRender.hpp"

//-----------------------------------------------------------------------------------------------
ChessBoard::ChessBoard( ChessMatch* owner )
	: m_owner( owner )
{
	m_boardBox = AABB3( Vec3( -0.25f, -0.25f, -1.10f ), Vec3( 8.25f, 8.25f, -.1f ) );
	AddVertsForCube( m_vertexes, m_indexes, m_boardBox, Rgba8( 110, 85, 0 ), AABB2( 0.f, 0.f, 3.f, 1.f ) );

	for( int xTileIndex = 0; xTileIndex < 8; xTileIndex++ )
	{
		for( int yTileIndex = 0; yTileIndex < 8; yTileIndex++ )
		{
			AABB3 tile = AABB3( Vec3(), Vec3( 1.f, 1.f, 0.10f ) );
			tile.Translate( Vec3( static_cast<float>( xTileIndex ), static_cast<float>( yTileIndex ), -0.10f ) );

			if( ( xTileIndex + yTileIndex ) % 2 == 0 )
			{
				AddVertsForCube( m_vertexes, m_indexes, tile, Rgba8( 48, 48, 48 ) );
			}
			else
			{
				AddVertsForCube( m_vertexes, m_indexes, tile, Rgba8( 242, 242, 242 ) );
			}
		}
	}

	m_piecesOnBoard.resize( 64 );
	AddPiecesToBoard();
}

//-----------------------------------------------------------------------------------------------
ChessBoard::~ChessBoard()
{

}

//-----------------------------------------------------------------------------------------------
void ChessBoard::Update()
{
	for( unsigned int pieceIndex = 0; pieceIndex < m_p1ChessPieces.size(); pieceIndex++ )
	{
		m_p1ChessPieces[ pieceIndex ]->Update();
	}
	for( unsigned int pieceIndex = 0; pieceIndex < m_p2ChessPieces.size(); pieceIndex++ )
	{
		m_p2ChessPieces[ pieceIndex ]->Update();
	}

	Camera* worldCamera = g_game->m_worldCamera;
	Vec3 cameraFwdDirection = worldCamera->GetOrientation().GetForwardDir_IFwd_JLeft_KUp();
	RaycastResult3D raycast = RaycastVsBoard( worldCamera->GetPosition(), cameraFwdDirection, 5.f );
	if( raycast.m_didImpact )
	{
		//DebugAddWorldSphere( raycast.m_impactPos, 0.1f, 0.001f );
		m_hitTile = GetCoordFromPosition( Vec2( raycast.m_impactPos ) );
		ChessPiece* piece = GetPieceAtCoord( m_hitTile );
		if( piece && piece->m_team == m_owner->m_currentPlayerTurn )
		{
			if( piece->m_team == TEAM_PLAYER_1 )
			{
				piece->m_color = Rgba8( 255, 150, 150 );
			}
			else
			{
				piece->m_color = Rgba8( 100, 200, 255 );
			}
		}
	}
	else
	{
		m_hitTile = IntVec2( -1, -1 );
	}
}

//-----------------------------------------------------------------------------------------------
void ChessBoard::Render() const
{
	Texture* diffuseTexture = nullptr;
	Texture* normalTexture = nullptr;
	Texture* specGlossEmitTexture = nullptr;
	Texture* metallicTexture = nullptr;
	Texture* roughnessTexture = nullptr;
	Texture* aoTexture = nullptr;

	// PBR
	if( g_game->m_shaderMode == SHADER_MODE_PBR )
	{
		diffuseTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-albedo.png" );
		normalTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-normal.png" );
		metallicTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-metal.png" );
		roughnessTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-roughness.png" );
		aoTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-ao.png" );
	}
	// BlinnPhong
	else
	{
		diffuseTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/FunkyBricks_d.png" );
		normalTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/FunkyBricks_n.png" );
		specGlossEmitTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/FunkyBricks_sge.png" );
	}

	g_engine->m_render->RenderSetup( diffuseTexture );
	Vec3 normalizedLighting = g_game->m_sunDirection.GetNormalized();
	SetLightConstants( normalizedLighting, g_game->m_sunColor, g_game->m_lights );

	g_engine->m_render->BindTexture( normalTexture, 1 );
	g_engine->m_render->BindTexture( specGlossEmitTexture, 2 );
	g_engine->m_render->BindTexture( metallicTexture, 3 );
	g_engine->m_render->BindTexture( roughnessTexture, 4 );
	g_engine->m_render->BindTexture( aoTexture, 5 );

	g_engine->m_render->DrawVertexArray( m_vertexes, m_indexes );

	if( m_hitTile != IntVec2( -1, -1 ) )
	{
		VertexList tempVerts;
		AABB3 tileBox = AABB3( static_cast<float>( m_hitTile.x ) - 0.02f, static_cast<float>( m_hitTile.y ) - 0.02f, -0.11f, static_cast<float>( m_hitTile.x + 1 ) + 0.02f, static_cast<float>( m_hitTile.y + 1 ) + 0.02f, 0.01f );
		AddVertsForCube( tempVerts, tileBox, Rgba8::TRANSPARENT_WHITE );
		g_engine->m_render->BindShader( g_engine->m_render->GetDefaultShader() );
		g_engine->m_render->RenderSetup( nullptr, BlendMode::ALPHA);
		g_engine->m_render->DrawVertexArray( tempVerts );

		Shader* shader = nullptr;
		if( g_game->m_shaderMode == SHADER_MODE_PBR )
		{
			shader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/PBR", VertexType::VERTEX_PCUTBN );
		}
		else
		{
			shader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );
		}
		g_engine->m_render->BindShader( shader );
	}

	for( unsigned int pieceIndex = 0; pieceIndex < m_p1ChessPieces.size(); pieceIndex++ )
	{
		if( m_p1ChessPieces[ pieceIndex ] )
		{
			m_p1ChessPieces[ pieceIndex ]->Render();
		}
	}
	for( unsigned int pieceIndex = 0; pieceIndex < m_p2ChessPieces.size(); pieceIndex++ )
	{
		if( m_p2ChessPieces[ pieceIndex ] )
		{
			m_p2ChessPieces[ pieceIndex ]->Render();
		}
	}

	g_engine->m_render->BindDefaultTextureToAll();
}

//-----------------------------------------------------------------------------------------------
IntVec2 ChessBoard::GetCoordFromIndex( int index ) const
{
	int yCoord = index / 8;
	int xCoord = index % 8;
	return IntVec2( xCoord, yCoord );
}

//-----------------------------------------------------------------------------------------------
IntVec2 ChessBoard::GetCoordFromPosition( Vec2 position ) const
{
	return IntVec2( RoundDownToInt( position.x ), RoundDownToInt( position.y ) );
}

//-----------------------------------------------------------------------------------------------
int ChessBoard::GetIndexFromCoord( IntVec2 coord ) const
{
	return ( coord.y * 8 ) + coord.x;
}

//-----------------------------------------------------------------------------------------------
ChessPiece* ChessBoard::GetPieceAtCoord( IntVec2 coord )
{
	int index = ( coord.y * 8 ) + coord.x;
	return m_piecesOnBoard[ index ];
}

//-----------------------------------------------------------------------------------------------
Vec2 ChessBoard::GetTileCenterFromCoord( IntVec2 coord ) const
{
	float xPos = static_cast<float>( coord.x ) + 0.5f;
	float yPos = static_cast<float>( coord.y ) + 0.5f;

	return Vec2( xPos, yPos );
}

//-----------------------------------------------------------------------------------------------
void ChessBoard::MovePiece( ChessPiece*& pieceToMove, IntVec2 coord )
{
	int oldTileIndex = GetIndexFromCoord( GetCoordFromPosition( Vec2( pieceToMove->m_position ) ) );
	int newTileIndex = GetIndexFromCoord( coord );

	m_piecesOnBoard[ newTileIndex ] = pieceToMove;
	m_piecesOnBoard[ oldTileIndex ] = nullptr;

	pieceToMove->TranslatePieceToCoord( coord );
	pieceToMove->m_timesMoved++;
}

//-----------------------------------------------------------------------------------------------
void ChessBoard::AddPiece( ChessPiece*& pieceToAdd, IntVec2 coord )
{
	ChessTeam team = pieceToAdd->m_team;
	if( team == TEAM_PLAYER_2 && pieceToAdd->m_definition->GetPieceType() == ChessPieceType::KNIGHT )
	{
		pieceToAdd->RotatePiece( EulerAngles( 180.f, 0.f, 0.f ) );
	}
	pieceToAdd->SetPieceAtCoord( coord );

	if( team == TEAM_PLAYER_1 )
	{
		m_p1ChessPieces.push_back( pieceToAdd );
	}
	else
	{
		m_p2ChessPieces.push_back( pieceToAdd );
	}

	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = pieceToAdd;
}

//-----------------------------------------------------------------------------------------------
void ChessBoard::RemovePiece( ChessPiece*& pieceToRemove )
{
	int boardIndex = GetIndexFromCoord( GetCoordFromPosition( Vec2( pieceToRemove->m_position ) ) );
	int teamIndex = -1;
	ChessTeam pieceTeam = pieceToRemove->m_team;
	if( pieceTeam == TEAM_PLAYER_1 )
	{
		for( unsigned int pieceIndex = 0; pieceIndex < m_p1ChessPieces.size(); pieceIndex++ )
		{
			if( pieceToRemove == m_p1ChessPieces[ pieceIndex ] )
			{
				teamIndex = pieceIndex;
				break;
			}
		}
	}
	else
	{
		for( unsigned int pieceIndex = 0; pieceIndex < m_p2ChessPieces.size(); pieceIndex++ )
		{
			if( pieceToRemove == m_p2ChessPieces[ pieceIndex ] )
			{
				teamIndex = pieceIndex;
				break;
			}
		}
	}

	delete pieceToRemove;
	pieceToRemove = nullptr;

	m_piecesOnBoard[ boardIndex ] = nullptr;

	// This shouldn't happen, but this catch is here if it does
	if( teamIndex == -1 )
	{
		ERROR_AND_DIE( "Piece could not be removed");
	}

	if( pieceTeam == TEAM_PLAYER_1 )
	{
		//m_p1ChessPieces[ teamIndex ] = nullptr;
		m_p1ChessPieces.erase( m_p1ChessPieces.begin() + teamIndex);
	}
	else
	{
		//m_p2ChessPieces[ teamIndex ] = nullptr;
		m_p2ChessPieces.erase( m_p2ChessPieces.begin() + teamIndex);
	}
}

//-----------------------------------------------------------------------------------------------
bool ChessBoard::CheckForCapturedKing( ChessTeam currentPlayer )
{
	bool isKing = false;
	if( currentPlayer == TEAM_PLAYER_1 )
	{
		for( unsigned int pieceIndex = 0; pieceIndex < m_p2ChessPieces.size(); pieceIndex++ )
		{
			if( m_p2ChessPieces[ pieceIndex ] && m_p2ChessPieces[ pieceIndex ]->m_definition->GetPieceType() == ChessPieceType::KING )
			{
				isKing = true;
				break;
			}
		}
	}
	else
	{
		for( unsigned int pieceIndex = 0; pieceIndex < m_p1ChessPieces.size(); pieceIndex++ )
		{
			if( m_p1ChessPieces[ pieceIndex ] && m_p1ChessPieces[ pieceIndex ]->m_definition->GetPieceType() == ChessPieceType::KING )
			{
				isKing = true;
				break;
			}
		}
	}

	return isKing;
}

//-----------------------------------------------------------------------------------------------
bool ChessBoard::PromotePawn( ChessPiece*& pieceToPromote, ChessPieceType pieceToPromoteInto, IntVec2 coordMovingTo )
{
	// Check if we're a pawn
	if( pieceToPromote->m_definition->GetPieceType() != ChessPieceType::PAWN )
	{
		return false;
	}

	// Check if we're a valid promotion
	if( pieceToPromoteInto == ChessPieceType::PAWN || pieceToPromoteInto == ChessPieceType::KING || pieceToPromoteInto == ChessPieceType::INVALID )
	{
		return false;
	}

	// Check if we're on the right row
	ChessTeam team = pieceToPromote->m_team;
	if( team == TEAM_PLAYER_1 )
	{
		if( coordMovingTo.y != 7 )
		{
			return false;
		}
	}
	else
	{
		if( coordMovingTo.y != 0 )
		{
			return false;
		}
	}

	// Promote
	unsigned char timesMoved = pieceToPromote->m_timesMoved; 
	ChessPieceDefinition* defOfPieceToAdd = ChessPieceDefinition::GetPieceDefFromType( pieceToPromoteInto );
	ChessPiece* promotedPiece = new ChessPiece( defOfPieceToAdd, team, this );
	IntVec2 currentCoord = GetCoordFromPosition( Vec2( pieceToPromote->m_position ) );
	promotedPiece->m_timesMoved = timesMoved;
	RemovePiece( pieceToPromote );
	AddPiece( promotedPiece, currentCoord );

	pieceToPromote = promotedPiece;
	return true;
}

//-----------------------------------------------------------------------------------------------
void ChessBoard::SetPiecesOnBoard( std::string const& boardString )
{
	for( int tileIndex = 0; tileIndex < 64; tileIndex++ )
	{
		IntVec2 coord = GetCoordFromIndex( tileIndex );
		ChessPiece* currentPiece = GetPieceAtCoord( coord );

		ChessPieceDefinition* defOfPieceToAdd = ChessPieceDefinition::GetPieceDefFromChar( boardString[ tileIndex ] );
		ChessPieceType pieceTypeToAdd = defOfPieceToAdd->GetPieceType();
		ChessTeam pieceTeamToAdd = ChessPiece::GetTeamFromChar( boardString[ tileIndex ] );

		// Do nothing, cause the piece at this tile is the same as what we would like to add
		if( currentPiece != nullptr && currentPiece->m_team == pieceTeamToAdd && currentPiece->m_definition->GetPieceType() == pieceTypeToAdd )
		{
			continue;
		}
		// Do nothing, cause there is not a piece here and we are not adding one
		if( currentPiece == nullptr && pieceTypeToAdd == ChessPieceType::INVALID )
		{
			continue;
		}

		// Removing a piece on a tile
		if( pieceTypeToAdd == ChessPieceType::INVALID )
		{
			RemovePiece( currentPiece );
			continue;
		}

		// Placing a piece on an empty tile
		if( currentPiece == nullptr )
		{
			ChessPiece* piece = new ChessPiece( defOfPieceToAdd, pieceTeamToAdd, this );
			AddPiece( piece, coord );
			continue;
		}

		// Replacing a piece on a tile with another piece
		ChessPiece* piece = new ChessPiece( defOfPieceToAdd, pieceTeamToAdd, this );
		RemovePiece( currentPiece );
		AddPiece( piece, coord );
	}
}

//-----------------------------------------------------------------------------------------------
RaycastResult3D ChessBoard::RaycastVsBoard( Vec3 const& rayStartPos, Vec3 const& rayFwdNormal, float rayMaxLength )
{
	AABB3 tileBox = AABB3( Vec3( 0.f, 0.f, -0.1f ), Vec3( 8.f, 8.f, 0.f ) );
	RaycastResult3D boardRaycast = RaycastVsAABB3D( rayStartPos, rayFwdNormal, rayMaxLength, tileBox );
	if( boardRaycast.m_didImpact )
	{
		boardRaycast.m_impactPos.x = GetClamped( boardRaycast.m_impactPos.x, 0.02f, 7.98f );
		boardRaycast.m_impactPos.y = GetClamped( boardRaycast.m_impactPos.y, 0.02f, 7.98f );
	}
	else
	{
		boardRaycast.m_implactDist = FLT_MAX;
	}

	RaycastResult3D pieceRaycast = RaycastVsPieces( rayStartPos, rayFwdNormal, rayMaxLength );
	if( pieceRaycast.m_didImpact )
	{
		pieceRaycast.m_impactPos.x = GetClamped( pieceRaycast.m_impactPos.x, 0.02f, 7.98f );
		pieceRaycast.m_impactPos.y = GetClamped( pieceRaycast.m_impactPos.y, 0.02f, 7.98f );
	}

	if( pieceRaycast.m_didImpact && pieceRaycast.m_implactDist < boardRaycast.m_implactDist )
	{
		return pieceRaycast;
	}

	return boardRaycast;
}

//-----------------------------------------------------------------------------------------------
RaycastResult3D ChessBoard::RaycastVsPieces( Vec3 const& rayStartPos, Vec3 const& rayFwdNormal, float rayMaxLength )
{
	RaycastResult3D result = RaycastResult3D( rayStartPos, rayFwdNormal, rayMaxLength );
	std::vector<RaycastResult3D> raycastResults;
	raycastResults.resize( m_piecesOnBoard.size() );

	for( unsigned int pieceIndex = 0; pieceIndex < m_piecesOnBoard.size(); pieceIndex++ )
	{
		ChessPiece* piece = m_piecesOnBoard[ pieceIndex ];
		if( !piece )
		{
			continue;
		}

		raycastResults[ pieceIndex ] = piece->RaycastVsMe( rayStartPos, rayFwdNormal, rayMaxLength );

		RaycastResult3D* raycast = &raycastResults[ pieceIndex ];
		if( !result.m_didImpact && raycast->m_didImpact )
		{
			result = *raycast;
		}
		else if( result.m_didImpact && raycast->m_didImpact )
		{
			if( result.m_implactDist > raycast->m_implactDist )
			{
				result = *raycast;
			}
		}
	}

	return result;
}

//-----------------------------------------------------------------------------------------------
void ChessBoard::AddPiecesToBoard()
{
	IntVec2 coord;

	// Add player 1 pieces
	// Pawns
	for( int pawnIndex = 0; pawnIndex < 8; pawnIndex++ )
	{
		ChessPiece* pawn = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 0 ], TEAM_PLAYER_1, this );
		coord = IntVec2( pawnIndex, 1 );
		pawn->SetPieceAtCoord( coord );
		m_p1ChessPieces.push_back( pawn );
		m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = pawn;
	}

	// Rooks
	ChessPiece* rook11 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 1 ], TEAM_PLAYER_1, this );
	coord = IntVec2( 0, 0 );
	rook11->SetPieceAtCoord( coord );
	m_p1ChessPieces.push_back( rook11 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = rook11;

	ChessPiece* rook12 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 1 ], TEAM_PLAYER_1, this );
	coord = IntVec2( 7, 0 );
	rook12->SetPieceAtCoord( coord );
	m_p1ChessPieces.push_back( rook12 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = rook12;

	// Knights
	ChessPiece* knight11 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 2 ], TEAM_PLAYER_1, this );
	coord = IntVec2( 1, 0 );
	knight11->SetPieceAtCoord( coord );
	m_p1ChessPieces.push_back( knight11 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = knight11;

	ChessPiece* knight12 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 2 ], TEAM_PLAYER_1, this );
	coord = IntVec2( 6, 0 );
	knight12->SetPieceAtCoord( coord );
	m_p1ChessPieces.push_back( knight12 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = knight12;

	// Bishops
	ChessPiece* bishop11 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 3 ], TEAM_PLAYER_1, this );
	coord = IntVec2( 2, 0 );
	bishop11->SetPieceAtCoord( coord );
	m_p1ChessPieces.push_back( bishop11 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = bishop11;

	ChessPiece* bishop12 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 3 ], TEAM_PLAYER_1, this );
	coord = IntVec2( 5, 0 );
	bishop12->SetPieceAtCoord( coord );
	m_p1ChessPieces.push_back( bishop12 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = bishop12;

	// Queen
	ChessPiece* queen1 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 4 ], TEAM_PLAYER_1, this );
	coord = IntVec2( 3, 0 );
	queen1->SetPieceAtCoord( coord );
	m_p1ChessPieces.push_back( queen1 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = queen1;

	// King
	ChessPiece* king1 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 5 ], TEAM_PLAYER_1, this );
	coord = IntVec2( 4, 0 );
	king1->SetPieceAtCoord( coord );
	m_p1ChessPieces.push_back( king1 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = king1;

	// Add player 2 pieces
	// Pawns
	for( int pawnIndex = 0; pawnIndex < 8; pawnIndex++ )
	{
		ChessPiece* pawn = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 0 ], TEAM_PLAYER_2, this );
		coord = IntVec2( pawnIndex, 6 );
		pawn->SetPieceAtCoord( coord );
		m_p2ChessPieces.push_back( pawn );
		m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = pawn;
	}

	// Rooks
	ChessPiece* rook21 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 1 ], TEAM_PLAYER_2, this );
	coord = IntVec2( 0, 7 );
	rook21->SetPieceAtCoord( coord );
	m_p2ChessPieces.push_back( rook21 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = rook21;

	ChessPiece* rook22 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 1 ], TEAM_PLAYER_2, this );
	coord = IntVec2( 7, 7 );
	rook22->SetPieceAtCoord( coord );
	m_p2ChessPieces.push_back( rook22 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = rook22;

	// Knights
	ChessPiece* knight21 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 2 ], TEAM_PLAYER_2, this );
	knight21->RotatePiece( EulerAngles( 180.f, 0.f, 0.f ) );
	coord = IntVec2( 1, 7 );
	knight21->SetPieceAtCoord( coord );
	m_p2ChessPieces.push_back( knight21 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = knight21;

	ChessPiece* knight22 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 2 ], TEAM_PLAYER_2, this );
	knight22->RotatePiece( EulerAngles( 180.f, 0.f, 0.f ) );
	coord = IntVec2( 6, 7 );
	knight22->SetPieceAtCoord( coord );
	m_p2ChessPieces.push_back( knight22 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = knight22;

	// Bishops
	ChessPiece* bishop21 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 3 ], TEAM_PLAYER_2, this );
	coord = IntVec2( 2, 7 );
	bishop21->SetPieceAtCoord( coord );
	m_p2ChessPieces.push_back( bishop21 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = bishop21;

	ChessPiece* bishop22 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 3 ], TEAM_PLAYER_2, this );
	coord = IntVec2( 5, 7 );
	bishop22->SetPieceAtCoord( coord );
	m_p2ChessPieces.push_back( bishop22 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = bishop22;

	// Queen
	ChessPiece* queen2 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 4 ], TEAM_PLAYER_2, this );
	coord = IntVec2( 3, 7 );
	queen2->SetPieceAtCoord( coord );
	m_p2ChessPieces.push_back( queen2 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = queen2;

	// King
	ChessPiece* king2 = new ChessPiece( &ChessPieceDefinition::s_pieceDefs[ 5 ], TEAM_PLAYER_2, this );
	coord = IntVec2( 4, 7 );
	king2->SetPieceAtCoord( coord );
	m_p2ChessPieces.push_back( king2 );
	m_piecesOnBoard[ GetIndexFromCoord( coord ) ] = king2;
}