#include "Game/Gameplay/ChessMatch.hpp"
#include "Game/Gameplay/ChessPieceDefinitions.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Entities/ChessPlayer.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/Timer.hpp"
#include "Engine/Math/EulerAngles.hpp"

//-----------------------------------------------------------------------------------------------
ChessMatch::ChessMatch()
{
	m_chessBoard = new ChessBoard( this );

	PrintBoardState();

	SubscribeEventCallbackFunction( "ChessMove", Event_ChessMove );
	SubscribeEventCallbackFunction( "ChessOverride", Event_ChessOverride );
	SubscribeEventCallbackFunction( "ChessBegin", Event_ChessBegin );
	SubscribeEventCallbackFunction( "ChessValidate", Event_ChessValidate );
	SubscribeEventCallbackFunction( "ChessResign", Event_ChessResign );
	SubscribeEventCallbackFunction( "ChessOfferDraw", Event_ChessOfferDraw );
	SubscribeEventCallbackFunction( "ChessAcceptDraw", Event_ChessAcceptDraw );
	SubscribeEventCallbackFunction( "ChessRejectDraw", Event_ChessRejectDraw );
	SubscribeEventCallbackFunction( "ChessListen", Command_ChessListen );
	SubscribeEventCallbackFunction( "ChessConnect", Command_ChessConnect );
	SubscribeEventCallbackFunction( "ChessDisconnect", Command_ChessDisconnect );
	SubscribeEventCallbackFunction( "ChessServerInfo", Command_ChessServerInfo );
	SubscribeEventCallbackFunction( "ChessPlayerInfo", Command_ChessPlayerInfo );

	g_engine->m_devConsole->AddValidCommand( "ChessMove" );
	g_engine->m_devConsole->AddValidCommand( "ChessOverride" );
	g_engine->m_devConsole->AddValidCommand( "ChessBegin" );
	g_engine->m_devConsole->AddValidCommand( "ChessValidate" );
	g_engine->m_devConsole->AddValidCommand( "ChessResign" );
	g_engine->m_devConsole->AddValidCommand( "ChessOfferDraw" );
	g_engine->m_devConsole->AddValidCommand( "ChessAcceptDraw" );
	g_engine->m_devConsole->AddValidCommand( "ChessRejectDraw" );
	g_engine->m_devConsole->AddValidCommand( "ChessListen" );
	g_engine->m_devConsole->AddValidCommand( "ChessConnect" );
	g_engine->m_devConsole->AddValidCommand( "ChessDisconnect" );
	g_engine->m_devConsole->AddValidCommand( "ChessServerInfo" );
	g_engine->m_devConsole->AddValidCommand( "ChessPlayerInfo" );

	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/scratched-metal_albedo.png" );
	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/scratched-metal_normal-dx.png" );
	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/scratched-metal_metallic.png" );
	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/scratched-metal_roughness.png" );
	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/scratched-metal_ao.png" );
	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-albedo.png" );
	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-normal.png" );
	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-metal.png" );
	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-roughness.png" );
	g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/bamboo-wood-semigloss-ao.png" );
}

//-----------------------------------------------------------------------------------------------
ChessMatch::~ChessMatch()
{

}

//-----------------------------------------------------------------------------------------------
void ChessMatch::Update()
{
	ReceiveRemoteComand();
	m_chessBoard->Update();
}

//-----------------------------------------------------------------------------------------------
void ChessMatch::Render() const
{
	g_engine->m_render->BeginCamera( *g_game->m_worldCamera );

	m_chessBoard->Render();

	g_engine->m_render->EndCamera( *g_game->m_worldCamera );
}

//-----------------------------------------------------------------------------------------------
void ChessMatch::PrintBoardState()
{
	g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "============================================" );
	if( m_currentPlayerTurn == TEAM_PLAYER_1 )
	{
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "It is currently player 1 (Red)'s turn" );
	}
	else
	{
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "It is currently player 2 (Blue)'s turn" );
	}

	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, "  ABCDEFGH  " );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " +--------+ " );

	for( int rowIndex = 8; rowIndex >= 1; rowIndex-- )
	{
		std::string rowString = Stringf( "%d|        |%d", rowIndex, rowIndex );
		GetPiecesOnRow( rowString, rowIndex - 1 );
		g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, rowString );
	}

	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " +--------+ " );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, "  ABCDEFGH  " );
}

//-----------------------------------------------------------------------------------------------
void ChessMatch::GetPiecesOnRow( std::string& rowString, int rowNumber )
{
	for( int tileIndex = 0; tileIndex < 8; tileIndex++ )
	{
		ChessPiece* piece = m_chessBoard->GetPieceAtCoord( IntVec2( tileIndex, rowNumber ) );

		if( piece == nullptr )
		{
			rowString[ tileIndex + 2 ] = '.';
			continue;
		}

		ChessPieceType type = piece->m_definition->GetPieceType();
		ChessTeam team = piece->m_team;
		if( type == ChessPieceType::PAWN )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString[ tileIndex + 2 ] = 'P';
			}
			else
			{
				rowString[ tileIndex + 2 ] = 'p';
			}
		}
		else if( type == ChessPieceType::ROOK )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString[ tileIndex + 2 ] = 'R';
			}
			else
			{
				rowString[ tileIndex + 2 ] = 'r';
			}
		}
		else if( type == ChessPieceType::KNIGHT )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString[ tileIndex + 2 ] = 'N';
			}
			else
			{
				rowString[ tileIndex + 2 ] = 'n';
			}
		}
		else if( type == ChessPieceType::BISHOP )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString[ tileIndex + 2 ] = 'B';
			}
			else
			{
				rowString[ tileIndex + 2 ] = 'b';
			}
		}
		else if( type == ChessPieceType::QUEEN )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString[ tileIndex + 2 ] = 'Q';
			}
			else
			{
				rowString[ tileIndex + 2 ] = 'q';
			}
		}
		else if( type == ChessPieceType::KING )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString[ tileIndex + 2 ] = 'K';
			}
			else
			{
				rowString[ tileIndex + 2 ] = 'k';
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
std::string ChessMatch::GetPiecesOnRow( int rowNumber )
{
	std::string rowString;
	for( int tileIndex = 0; tileIndex < 8; tileIndex++ )
	{
		ChessPiece* piece = m_chessBoard->GetPieceAtCoord( IntVec2( tileIndex, rowNumber ) );

		if( piece == nullptr )
		{
			rowString.push_back( '.' );
			continue;
		}

		ChessPieceType type = piece->m_definition->GetPieceType();
		ChessTeam team = piece->m_team;
		if( type == ChessPieceType::PAWN )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString.push_back( 'P' );
			}
			else
			{
				rowString.push_back( 'p' );
			}
		}
		else if( type == ChessPieceType::ROOK )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString.push_back( 'R' );
			}
			else
			{
				rowString.push_back( 'r' );
			}
		}
		else if( type == ChessPieceType::KNIGHT )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString.push_back( 'N' );
			}
			else
			{
				rowString.push_back( 'n' );
			}
		}
		else if( type == ChessPieceType::BISHOP )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString.push_back( 'B' );
			}
			else
			{
				rowString.push_back( 'b' );
			}
		}
		else if( type == ChessPieceType::QUEEN )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString.push_back( 'Q' );
			}
			else
			{
				rowString.push_back( 'q' );
			}
		}
		else if( type == ChessPieceType::KING )
		{
			if( team == TEAM_PLAYER_1 )
			{
				rowString.push_back( 'K' );
			}
			else
			{
				rowString.push_back( 'k' );
			}
		}
	}

	return rowString;
}

//-----------------------------------------------------------------------------------------------
std::string ChessMatch::GetBoardAsString()
{
	std::string boardString;

	for( int rowIndex = 0; rowIndex < 8; rowIndex++ )
	{
		std::string rowString = GetPiecesOnRow( rowIndex );
		boardString.append( rowString );
	}

	return boardString;
}

//-----------------------------------------------------------------------------------------------
void ChessMatch::ResetBoard()
{
	delete m_chessBoard;
	m_chessBoard = new ChessBoard( this );

	m_currentPlayerTurn = TEAM_PLAYER_1;
	m_turnCount = 0;
	m_weOfferDraw = false;
	m_theyOfferDraw = false;
	g_game->m_nextState = GAME_STATE_PLAY;
}

//-----------------------------------------------------------------------------------------------
void ChessMatch::ReceiveRemoteComand()
{
	NetworkSystem* networkSystem = g_engine->m_networkSys;

	if( networkSystem->m_recvQueue.empty() )
	{
		return;
	}

	std::string remoteCommand;
	
	while( !networkSystem->m_recvQueue.empty() )
	{
		remoteCommand.push_back( networkSystem->m_recvQueue.front() );
		networkSystem->m_recvQueue.pop_front();
	}

	Strings cmdAndArgs = SplitStringOnDelimiter( remoteCommand, ' ' );
	std::string command = cmdAndArgs[ 0 ];
	EventArgs args;
	for( unsigned int argIndex = 1; argIndex < cmdAndArgs.size(); argIndex++ )
	{
		Strings keyPair = SplitStringOnDelimiter( cmdAndArgs[ argIndex ], '=' );
		if( keyPair.size() != 2 )
		{
			continue;
		}

		args.SetValue( keyPair[ 0 ], keyPair[ 1 ] );
	}

	g_engine->m_eventSys->FireEvent( command, args );
}

//-----------------------------------------------------------------------------------------------
ChessBoard* ChessMatch::GetBoard()
{
	return m_chessBoard;
}

//-----------------------------------------------------------------------------------------------
IntVec2 ChessMatch::ConvertChessCoordToIntCoord( std::string const& chessCoord )
{
	char letter = chessCoord[ 0 ];
	int row = atoi( &chessCoord[ 1 ] ) - 1;

	if( letter == 'a' || letter == 'A' )
	{
		return IntVec2( 0, row );
	}
	if( letter == 'b' || letter == 'B' )
	{
		return IntVec2( 1, row );
	}
	if( letter == 'c' || letter == 'C' )
	{
		return IntVec2( 2, row );
	}
	if( letter == 'd' || letter == 'D' )
	{
		return IntVec2( 3, row );
	}
	if( letter == 'e' || letter == 'E' )
	{
		return IntVec2( 4, row );
	}
	if( letter == 'f' || letter == 'F' )
	{
		return IntVec2( 5, row );
	}
	if( letter == 'g' || letter == 'G' )
	{
		return IntVec2( 6, row );
	}
	if( letter == 'h' || letter == 'H' )
	{
		return IntVec2( 7, row );
	}

	return IntVec2();
}

//-----------------------------------------------------------------------------------------------
std::string ChessMatch::ConvertIntCoordToChessCoord( IntVec2 intCoord )
{
	std::string yCoord = std::to_string( intCoord.y + 1 );

	switch( intCoord.x )
	{
		case 0:	return "a" + yCoord;
		case 1: return "b" + yCoord;
		case 2: return "c" + yCoord;
		case 3: return "d" + yCoord;
		case 4: return "e" + yCoord;
		case 5: return "f" + yCoord;
		case 6: return "g" + yCoord;
		case 7: return "h" + yCoord;
		default: return "";
	}
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::IsChessOverrideValid( std::string const& boardString )
{
	bool isValid = true;
	for( unsigned charIndex = 0; charIndex < boardString.size(); charIndex++ )
	{
		switch( boardString[ charIndex ] )
		{
			case 'p':
				continue;

			case 'P':
				continue;

			case 'r':
				continue;

			case 'R':
				continue;

			case 'n':
				continue;

			case 'N':
				continue;

			case 'b':
				continue;

			case 'B':
				continue;

			case 'q':
				continue;

			case 'Q':
				continue;

			case 'k':
				continue;

			case 'K':
				continue;

			case '.':
				continue;

			default:
				isValid = false;
				break;
		}
	}

	return isValid;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Event_ChessMove( EventArgs& args )
{
	ChessMatch* chessMatch = g_game->m_chessMatch;

	// Remote checking
	NetState netState = g_engine->m_networkSys->GetNetState();
	int numClients = g_engine->m_networkSys->GetNumClients();
	bool isRemote = args.GetValue( "remote", false );

	if( !isRemote )
	{
		if( netState == NET_STATE_SERVER_LISTENING && numClients > 0 )
		{
			if( g_game->m_player->m_myTeam == TEAM_PLAYER_1 )
			{
				if( chessMatch->m_currentPlayerTurn != TEAM_PLAYER_1 )
				{
					g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "It is not your turn, it is currently " + chessMatch->m_player2Name + " (Blue)'s turn" );
					return true;
				}
			}
			else
			{
				if( chessMatch->m_currentPlayerTurn != TEAM_PLAYER_2 )
				{
					g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "It is not your turn, it is currently " + chessMatch->m_player1Name + " (Red)'s turn" );
					return true;
				}
			}

		}
		else if( netState == NET_STATE_CLIENT_CONNECTED )
		{
			if( g_game->m_player->m_myTeam == TEAM_PLAYER_2 )
			{
				if( chessMatch->m_currentPlayerTurn != TEAM_PLAYER_2 )
				{
					g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "It is not your turn, it is currently " + chessMatch->m_player1Name + " (Red)'s turn" );
					return true;
				}
			}
			else
			{
				if( chessMatch->m_currentPlayerTurn != TEAM_PLAYER_1 )
				{
					g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "It is not your turn, it is currently " + chessMatch->m_player2Name + " (Blue)'s turn" );
					return true;
				}
			}

		}
	}


	// "from" and "to" args check
	std::string fromChessCoord = args.GetValue( "from", "" );
	std::string toChessCoord = args.GetValue( "to", "" );
	bool isTeleporting = args.GetValue( "teleport", false );
	std::string promotionString = args.GetValue( "promoteTo", "" );
	ChessPieceType promotionType = ChessPieceType::INVALID;
	bool isPromoting = false;

	if( !promotionString.empty() )
	{
		isPromoting = true;
		promotionType = ChessPieceDefinition::GetTypeFromString( promotionString );
	}
	if( fromChessCoord.empty() || toChessCoord.empty() )
	{
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Illegal chess move; must have from= and to= arguments!" );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Example: ChessMove from=a2 to=a4" );
		return true;
	}	

	// Valid coords checks
	// Coords length check
	if( fromChessCoord.size() != 2 )
	{
		std::string errorString = "Illegal \"from=\" square \"" + fromChessCoord + "\"; must be a two-letter [Column][Rank] ";
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, errorString );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Examples: C2, F5; A1 is bottom left and H8 is top-right" );
		return true;
	}
	if( toChessCoord.size() != 2 )
	{
		std::string errorString = "Illegal \"to=\" square \"" + toChessCoord + "\"; must be a two-letter [Column][Rank] ";
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, errorString );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Examples: C2, F5; A1 is bottom left and H8 is top-right" );
		return true;
	}
	// Coords letter check
	if( !( fromChessCoord[ 0 ] >= 65 && fromChessCoord[ 0 ] <= 72 ) && !( fromChessCoord[ 0 ] >= 97 && fromChessCoord[ 0 ] <= 104 ) )
	{
		std::string errorString = "Illegal \"from=\" square \"" + fromChessCoord + "\"; must be a two-letter [Column][Rank] ";
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, errorString );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Examples: C2, F5; A1 is bottom left and H8 is top-right" );
		return true;
	}
	if( !( toChessCoord[ 0 ] >= 65 && toChessCoord[ 0 ] <= 72 ) && !( toChessCoord[ 0 ] >= 97 && toChessCoord[ 0 ] <= 104 ) )
	{
		std::string errorString = "Illegal \"to=\" square \"" + toChessCoord + "\"; must be a two-letter [Column][Rank] ";
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, errorString );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Examples: C2, F5; A1 is bottom left and H8 is top-right" );
		return true;
	}
	// Coords number check
	if( !( fromChessCoord[ 1 ] >= 49 && fromChessCoord[ 1 ] <= 56 ) )
	{
		std::string errorString = "Illegal \"from=\" square \"" + fromChessCoord + "\"; must be a two-letter [Column][Rank] ";
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, errorString );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Examples: C2, F5; A1 is bottom left and H8 is top-right" );
		return true;
	}
	if( !( toChessCoord[ 1 ] >= 49 && toChessCoord[ 1 ] <= 56 ) )
	{
		std::string errorString = "Illegal \"to=\" square \"" + toChessCoord + "\"; must be a two-letter [Column][Rank] ";
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, errorString );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Examples: C2, F5; A1 is bottom left and H8 is top-right" );
		return true;
	}
	// Different coords check
	if( fromChessCoord == toChessCoord )
	{
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "The \"from\" and \"to\" coordinates can't be the same tile!" );
		return true;
	}

	IntVec2 fromCoord = ConvertChessCoordToIntCoord( fromChessCoord );
	IntVec2 toCoord = ConvertChessCoordToIntCoord( toChessCoord );

	ChessPiece* fromPiece = chessMatch->m_chessBoard->GetPieceAtCoord( fromCoord );
	ChessPiece* toPiece = chessMatch->m_chessBoard->GetPieceAtCoord( toCoord );

	// Check for if there is a piece at from coord
	if( fromPiece == nullptr )
	{
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "There is no piece at " + fromChessCoord + "!" );
		return true;
	}
	// Check for if piece at from coord belongs to the current player
	if( fromPiece->m_team != chessMatch->m_currentPlayerTurn )
	{
		int currentPlayer = static_cast<int>( chessMatch->m_currentPlayerTurn ) + 1;
		std::string errorString;
		if( currentPlayer == 1 )
		{
			errorString = "The " + fromPiece->m_definition->GetPieceName() + " at " + fromChessCoord + " belongs to " + chessMatch->m_player2Name + " (Blue); it is currently " + chessMatch->m_player1Name + " (Red)'s turn";
		}
		else
		{
			errorString = "The " + fromPiece->m_definition->GetPieceName() + " at " + fromChessCoord + " belongs to " + chessMatch->m_player1Name + " (Red); it is currently " + chessMatch->m_player2Name + " (Blue)'s turn";
		}
		
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, errorString );
		return true;
	}
	// Check if from and to pieces are on different teams
	if( toPiece != nullptr && fromPiece->m_team == toPiece->m_team )
	{
		std::string errorString = "Can't move to " + fromChessCoord + ", since it is occupied by your own " + toPiece->m_definition->GetPieceName() + "!";
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, errorString );
		return true;
	}

	// Check for piece specific rules
	bool isCapturing = false;
	if( toPiece != nullptr )
	{
		isCapturing = true;
	}
	if( !( fromPiece->CheckMoveForMe( toCoord, isCapturing, isTeleporting, true ) ) )
	{
		std::string errorString = "Invalid move for piece type " + fromPiece->m_definition->GetPieceName() + "!";
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, errorString );
		return true;
	}

	// Check for if a promotion should occur
	if( fromPiece->m_definition->GetPieceType() == ChessPieceType::PAWN )
	{
		if( fromPiece->m_team == TEAM_PLAYER_1 && toCoord.y == 7 && !isPromoting )
		{
			g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Illegal chess move; pawn must be promoted. NOTE: promotion must occur in dev console" );
			g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Example: ChessMove from=a7 to=a8 promoteTo=Queen" );
			g_engine->m_devConsole->SetMode( DevConsoleMode::OPEN_FULL );
			return true;
		}
		if( fromPiece->m_team == TEAM_PLAYER_2 && toCoord.y == 0 && !isPromoting )
		{
			g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Illegal chess move; pawn must be promoted. NOTE: promotion must occur in dev console" );
			g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Example: ChessMove from=a2 to=a1 promoteTo=Queen" );
			g_engine->m_devConsole->SetMode( DevConsoleMode::OPEN_FULL );
			return true;
		}
	}

	// Valid move logic
	// Promote piece
	if( isPromoting )
	{
		if( !chessMatch->m_chessBoard->PromotePawn( fromPiece, promotionType, toCoord ) )
		{
			g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Invalid promotion" );
			return true;
		}
	}
	// Capture Piece, if one was captured
	if( isCapturing )
	{
		chessMatch->m_chessBoard->RemovePiece( toPiece );
	}
	// Move piece
	chessMatch->m_chessBoard->MovePiece( fromPiece, toCoord );
	fromPiece->m_turnLastMoved = chessMatch->m_turnCount;

	// Check for victory state
	if( !chessMatch->m_chessBoard->CheckForCapturedKing( chessMatch->m_currentPlayerTurn ) )
	{
		g_game->m_nextState = GAME_STATE_VICTORY;
		return true;
	}

	// Switch turns
	if( chessMatch->m_currentPlayerTurn == TEAM_PLAYER_1 )
	{
		chessMatch->m_currentPlayerTurn = TEAM_PLAYER_2;
	}
	else
	{
		chessMatch->m_currentPlayerTurn = TEAM_PLAYER_1;
	}

	if( g_game->m_player->m_cameraMode == CameraMode::POV )
	{
		g_game->m_player->TogglePOVSide();
	}
	chessMatch->PrintBoardState();
	chessMatch->m_turnCount++;

	// Fire Remote Command
	if( !isRemote )
	{
		if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
		{
			args.SetValue( "cmd", "ChessMove" );
			g_engine->m_networkSys->Command_RemoteCmd( args );
		}
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Event_ChessOverride( EventArgs& args )
{
	std::string boardString = args.GetValue( "board", "" );

	// Check for 64 characters
	if( boardString.size() < 64 )
	{
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Illegal board: too few characters provided" );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Example: ChessOverride board=RNBQKBNRPPPPPPPP................................pppppppprnbqkbnr" );
		return true;
	}
	if( boardString.size() > 64 )
	{
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Illegal board: too many characters provided" );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Example: ChessOverride board=RNBQKBNRPPPPPPPP................................pppppppprnbqkbnr" );
		return true;
	}

	// Check for invalid characters
	if( !IsChessOverrideValid( boardString ) )
	{
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Illegal board: invalid character detected" );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, " Valid characters are: '.','p','P','r','R','n','N','b','B','q','Q','k','K'" );
		return true;
	}

	// Perform override
	g_game->m_chessMatch->m_chessBoard->SetPiecesOnBoard( boardString );
	g_game->m_chessMatch->PrintBoardState();

	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Event_ChessBegin( EventArgs& args )
{
	bool isRemote = args.GetValue( "remote", false );
	std::string p1Name = args.GetValue( "firstPlayer", g_game->m_chessMatch->m_player1Name );

	ChessMatch* chessMatch = g_game->m_chessMatch;
	chessMatch->ResetBoard();
	chessMatch->m_player1Name = p1Name;

	if( !isRemote )
	{
		g_game->m_player->m_myTeam = TEAM_PLAYER_1;
	}
	else
	{
		g_game->m_player->m_myTeam = TEAM_PLAYER_2;
	}

	g_engine->m_devConsole->AddLine( Rgba8::GREEN, "Game Begun" );

	if( !isRemote )
	{
		NetState netState = g_engine->m_networkSys->GetNetState();
		int numClients = g_engine->m_networkSys->GetNumClients();
		if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
		{
			args.SetValue( "cmd", "ChessBegin" );
			g_engine->m_networkSys->Command_RemoteCmd( args );
		}
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Event_ChessValidate( EventArgs& args )
{
	bool isRemote = args.GetValue( "remote", false );
	bool isVerbose = args.GetValue( "verbose", false );
	std::string state = args.GetValue( "state", "" );
	std::string p1Name = args.GetValue( "player1", "" );
	std::string p2Name = args.GetValue( "player2", "" );
	int turnCount = args.GetValue( "move", -1 );
	std::string board = args.GetValue( "board", "" );

	ChessMatch* chessMatch = g_game->m_chessMatch;
	if( !isRemote )
	{
		if( state.empty() )
		{
			g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Invalid command, missing state parameter" );
			g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "Example: ChessValidate state=Player1Turn player1=Squirrel player2=Matt move=1 board=RNBKQBNRPPPPPPPP................................pppppppprnbkqbnr" );
			g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "Valid states: Player1Turn, Player2Turn, GameOver" );
			return true;
		}
		if( state != "Player1Turn" && state != "Player2Turn" && state != "GameOver" )
		{
			g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Invalid command, invalid state parameter" );
			g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "Example: ChessValidate state=Player1Turn player1=Squirrel player2=Matt move=1 board=RNBKQBNRPPPPPPPP................................pppppppprnbkqbnr" );
			g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "Valid states: Player1Turn, Player2Turn, GameOver" );
			return true;
		}
		if( p1Name.empty() )
		{
			args.SetValue( "player1", chessMatch->m_player1Name );
		}
		else
		{
			args.SetValue( "player1", p1Name );
		}
		if( p2Name.empty() )
		{
			args.SetValue( "player2", chessMatch->m_player2Name );
		}
		else
		{
			args.SetValue( "player2", p2Name );
		}
		if( turnCount < 0 )
		{
			std::string turnString = std::to_string( chessMatch->m_turnCount );
			args.SetValue( "move", turnString );
		}
		else
		{
			std::string turnString = std::to_string( turnCount );
			args.SetValue( "move", turnString );
		}
		if( board.empty() )
		{
			args.SetValue( "board", chessMatch->GetBoardAsString() );
		}
		else if( board.size() != 64 )
		{
			g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Invalid command, board size is not equal to 64. Leave the 'board' parameter empty if you want to validate the current board layout" );
			g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "Example: ChessValidate state=Player1Turn player1=Squirrel player2=Matt move=1 board=RNBKQBNRPPPPPPPP................................pppppppprnbkqbnr" );
			return true;
		}
		else
		{
			args.SetValue( "board", board );
		}

		NetState netState = g_engine->m_networkSys->GetNetState();
		int numClients = g_engine->m_networkSys->GetNumClients();
		if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
		{
			args.SetValue( "cmd", "ChessValidate" );
			g_engine->m_networkSys->Command_RemoteCmd( args );
		}
	}
	else
	{
		g_engine->m_devConsole->AddLine( Rgba8::YELLOW, "ChessValidate command received from opponent" );
		if( isVerbose )
		{
			g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Opponent state: " + state );
			g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Opponent player 1 name: " + p1Name );
			g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Opponent player 2 name: " + p2Name );
			std::string turnString = std::to_string( turnCount );
			g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Opponent turn number: " + turnString );
			g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Opponent board: " + board );
		}

		bool isValid = true;
		// Check state
		std::string myState;
		if( g_game->m_currentState == GAME_STATE_VICTORY )
		{
			myState = "GameOver";
		}
		else if( chessMatch->m_currentPlayerTurn == TEAM_PLAYER_1 )
		{
			myState = "Player1Turn";
		}
		else if( chessMatch->m_currentPlayerTurn == TEAM_PLAYER_2 )
		{
			myState = "Player2Turn";
		}
		if( myState != state )
		{
			isValid = false;
		}

		// Check names
		if( chessMatch->m_player1Name != p1Name )
		{
			isValid = false;
		}
		if( chessMatch->m_player2Name != p2Name )
		{
			isValid = false;
		}

		// Check turn count
		if( chessMatch->m_turnCount != turnCount )
		{
			isValid = false;
		}

		// Check board
		std::string myBoard = chessMatch->GetBoardAsString();
		if( myBoard != board )
		{
			isValid = false;
		}

		if( !isValid )
		{
			EventArgs cmdArgs;
			//cmdArgs.SetValue( "cmd", "ChessDisconnect" );
			cmdArgs.SetValue( "reason", "VALIDATION_FAILED" );
			//g_engine->m_networkSys->Command_RemoteCmd( cmdArgs );

			g_engine->m_eventSys->FireEvent( "ChessDisconnect", cmdArgs );
		}
		else
		{
			EventArgs cmdArgs;
			cmdArgs.SetValue( "cmd", "Echo" );
			cmdArgs.SetValue( "text", "VALIDATION_SUCCESS" );
			g_engine->m_networkSys->Command_RemoteCmd( cmdArgs );
		}
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Event_ChessResign( EventArgs& args )
{
	bool isRemote = args.GetValue( "remote", false );
	NetState netState = g_engine->m_networkSys->GetNetState();
	int numClients = g_engine->m_networkSys->GetNumClients();

	if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
	{
		if( !isRemote ) // We are forfeiting
		{
			if( g_game->m_player->m_myTeam == TEAM_PLAYER_1 ) // Player 1 resigns, so Player 2 wins
			{
				g_game->m_chessMatch->m_currentPlayerTurn = TEAM_PLAYER_2;
				g_game->m_nextState = GAME_STATE_VICTORY;
			}
			else // Player 2 resigns, so Player 1 wins
			{
				g_game->m_chessMatch->m_currentPlayerTurn = TEAM_PLAYER_1;
				g_game->m_nextState = GAME_STATE_VICTORY;
			}

			args.SetValue( "cmd", "ChessResign" );
			g_engine->m_networkSys->Command_RemoteCmd( args );
		}
		else // Opponent is forfeiting
		{
			if( g_game->m_player->m_myTeam == TEAM_PLAYER_1 ) // Player 2 resigns, so Player 1 wins
			{
				g_game->m_chessMatch->m_currentPlayerTurn = TEAM_PLAYER_1;
				g_game->m_nextState = GAME_STATE_VICTORY;
			}
			else // Player 1 resigns, so Player 2 wins
			{
				g_game->m_chessMatch->m_currentPlayerTurn = TEAM_PLAYER_2;
				g_game->m_nextState = GAME_STATE_VICTORY;
			}
			g_engine->m_devConsole->AddLine( Rgba8::YELLOW, "Opponent has forfeited" );
		}
	}
	else
	{
		if( g_game->m_chessMatch->m_currentPlayerTurn == TEAM_PLAYER_1 ) // Player 1 resigns, so Player 2 wins
		{
			g_game->m_chessMatch->m_currentPlayerTurn = TEAM_PLAYER_2;
			g_game->m_nextState = GAME_STATE_VICTORY;
		}
		else // Player 2 resigns, so Player 1 wins
		{
			g_game->m_chessMatch->m_currentPlayerTurn = TEAM_PLAYER_1;
			g_game->m_nextState = GAME_STATE_VICTORY;
		}
	}


	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Event_ChessOfferDraw( EventArgs& args )
{
	bool isRemote = args.GetValue( "remote", false );

	if( !isRemote ) // We offer a draw to the opponent
	{
		g_game->m_chessMatch->m_weOfferDraw = true;

		NetState netState = g_engine->m_networkSys->GetNetState();
		int numClients = g_engine->m_networkSys->GetNumClients();
		if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
		{
			args.SetValue( "cmd", "ChessOfferDraw" );
			g_engine->m_networkSys->Command_RemoteCmd( args );
		}
	}
	else // Opponent offers a draw to us
	{
		g_game->m_chessMatch->m_theyOfferDraw = true;
		g_engine->m_devConsole->SetMode( DevConsoleMode::OPEN_FULL );
		g_engine->m_devConsole->AddLine( Rgba8::YELLOW, "Opponent has offered you a draw. Accept with ChessAcceptDraw or Reject with ChessRejectDraw" );
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Event_ChessAcceptDraw( EventArgs& args )
{
	bool isRemote = args.GetValue( "remote", false );

	ChessMatch* chessMatch = g_game->m_chessMatch;
	if( !isRemote )
	{
		if( !chessMatch->m_theyOfferDraw ) // They never offered us a draw
		{
			g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Opponent has not offered you a draw" );
		}
		else // We accept their draw
		{
			chessMatch->m_currentPlayerTurn = TEAM_INAVLID;
			g_game->m_nextState = GAME_STATE_VICTORY;

			NetState netState = g_engine->m_networkSys->GetNetState();
			int numClients = g_engine->m_networkSys->GetNumClients();
			if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
			{
				args.SetValue( "cmd", "ChessAcceptDraw" );
				g_engine->m_networkSys->Command_RemoteCmd( args );
			}
		}
	}
	else
	{
		if( !chessMatch->m_weOfferDraw ) // We never offered them a draw
		{
			NetState netState = g_engine->m_networkSys->GetNetState();
			int numClients = g_engine->m_networkSys->GetNumClients();
			if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
			{
				EventArgs cmdArgs;
				cmdArgs.SetValue( "cmd", "Echo" );
				cmdArgs.SetValue( "text", "We_have_not_offered_you_a_draw" );
				g_engine->m_networkSys->Command_RemoteCmd( cmdArgs );
			}
		}
		else // They accepted our draw
		{
			g_engine->m_devConsole->AddLine( Rgba8::YELLOW, "Draw Accepted" );
			chessMatch->m_currentPlayerTurn = TEAM_INAVLID;
			g_game->m_nextState = GAME_STATE_VICTORY;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Event_ChessRejectDraw( EventArgs& args )
{
	bool isRemote = args.GetValue( "remote", false );

	ChessMatch* chessMatch = g_game->m_chessMatch;
	if( !isRemote )
	{
		if( !chessMatch->m_theyOfferDraw ) // They never offered us a draw
		{
			g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Opponent has not offered you a draw" );
		}
		else // We reject their draw
		{
			chessMatch->m_weOfferDraw = false;
			chessMatch->m_theyOfferDraw = false;

			NetState netState = g_engine->m_networkSys->GetNetState();
			int numClients = g_engine->m_networkSys->GetNumClients();
			if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
			{
				args.SetValue( "cmd", "ChessRejectDraw" );
				g_engine->m_networkSys->Command_RemoteCmd( args );
			}
		}
	}
	else
	{
		if( !chessMatch->m_weOfferDraw ) // We never offered them a draw
		{
			NetState netState = g_engine->m_networkSys->GetNetState();
			int numClients = g_engine->m_networkSys->GetNumClients();
			if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
			{
				EventArgs cmdArgs;
				cmdArgs.SetValue( "cmd", "Echo" );
				cmdArgs.SetValue( "text", "We_have_not_offered_you_a_draw" );
				g_engine->m_networkSys->Command_RemoteCmd( cmdArgs );
			}
		}
		else // They rejected our draw
		{
			g_engine->m_devConsole->AddLine( Rgba8::YELLOW, "Draw Rejected" );
			chessMatch->m_weOfferDraw = false;
			chessMatch->m_theyOfferDraw = false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Command_ChessListen( EventArgs& args )
{
	g_engine->m_networkSys->StopServer();

	std::string portNumber = args.GetValue( "port", "3100" );
	g_engine->m_networkSys->m_port = portNumber;

	g_engine->m_networkSys->StartServer();
	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Command_ChessConnect( EventArgs& args )
{
	g_engine->m_networkSys->StopClient();

	std::string remoteAddress = args.GetValue( "ip", "127.0.0.1" );
	std::string portNumber = args.GetValue( "port", "3100" );
	g_engine->m_networkSys->m_remoteAddress = remoteAddress;
	g_engine->m_networkSys->m_port = portNumber;

	g_engine->m_networkSys->StartClient();
	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Command_ChessDisconnect( EventArgs& args )
{
	bool isRemote = args.GetValue( "remote", false );
	std::string reason = args.GetValue( "reason", "" );

	NetworkSystem* networkSys = g_engine->m_networkSys;
	NetState netState = networkSys->GetNetState();
	int numClients = networkSys->GetNumClients();

	// Fire Remote Command
	if( !isRemote )
	{
		args.SetValue( "cmd", "ChessDisconnect" );
		g_engine->m_networkSys->Command_RemoteCmd( args );
	}

	if( netState == NET_STATE_SERVER_LISTENING && numClients > 0 )
	{
		//networkSys->StopServer();
		networkSys->m_stopTimer = new Timer( 2.0, &Clock::GetSystemClock() );
		networkSys->m_stopTimer->Start();

		if( isRemote )
		{
			g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "Client has Disconnected" );
			if( !reason.empty() )
			{
				g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Reason: " + reason );
			}
			g_engine->m_devConsole->AddLine( Rgba8::YELLOW, "Disconnecting..." );
		}
		else
		{
			g_engine->m_devConsole->AddLine( Rgba8::YELLOW, "Disconnecting from Client..." );
		}
	}
	else if( netState == NET_STATE_CLIENT_CONNECTED )
	{
		//networkSys->StopClient();
		networkSys->m_stopTimer = new Timer( 2.0, &Clock::GetSystemClock() );
		networkSys->m_stopTimer->Start();

		if( isRemote )
		{
			g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "Server has Disconnected" );
			if( !reason.empty() )
			{
				g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Reason: " + reason );
			}
			g_engine->m_devConsole->AddLine( Rgba8::YELLOW, "Disconnecting..." );
		}
		else
		{
			g_engine->m_devConsole->AddLine( Rgba8::YELLOW, "Disconnecting from Server..." );
		}
	}
	else
	{
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Command_ChessServerInfo( EventArgs& args )
{
	bool isRemote = args.GetValue( "remote", false );
	std::string ip = args.GetValue( "ip", "" );
	std::string port = args.GetValue( "port", "" );
	std::string name = args.GetValue( "name", "" );

	NetState netState = g_engine->m_networkSys->GetNetState();
	int numClients = g_engine->m_networkSys->GetNumClients();
	if( !isRemote )
	{
		if( ip.empty() )
		{
			ip = g_engine->m_networkSys->m_remoteAddress;
		}
		else if( !( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED ) )
		{
			g_engine->m_networkSys->m_remoteAddress = ip;
		}
		if( port.empty() )
		{
			port = g_engine->m_networkSys->m_port;
		}
		else if( !( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED ) )
		{
			g_engine->m_networkSys->m_port = port;
		}
		if( name.empty() )
		{
			name = g_game->m_chessMatch->m_serverName;
		}
		else if( !( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED ) )
		{
			g_game->m_chessMatch->m_serverName = name;
		}
	}
		
	DevConsole* devConsole = g_engine->m_devConsole;
	devConsole->AddLine( Rgba8::YELLOW, "Chess Server Info:" );
	devConsole->AddLine( Rgba8::WHITE, "IP Address: " + ip );
	devConsole->AddLine( Rgba8::WHITE, "Port: " + port );
	devConsole->AddLine( Rgba8::WHITE, "Server Name: " + name );

	return true;
}

//-----------------------------------------------------------------------------------------------
bool ChessMatch::Command_ChessPlayerInfo( EventArgs& args )
{
	bool isRemote = args.GetValue( "remote", false );
	std::string name = args.GetValue( "name", "" );

	if( name.empty() )
	{
		g_engine->m_devConsole->AddLine( DevConsole::ERRORS, "Invalid command, no name provided" );
		g_engine->m_devConsole->AddLine( Rgba8::ORANGE, "Example: ChessPlayerInfo name=MyName" );
		return true;
	}

	if( !isRemote )
	{
		if( g_game->m_player->m_myTeam == TEAM_PLAYER_1 )
		{
			g_game->m_chessMatch->m_player1Name = name;
			g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Player 1 name changed to " + name );
		}
		else
		{
			g_game->m_chessMatch->m_player2Name = name;
			g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Player 2 name changed to " + name );
		}

		NetState netState = g_engine->m_networkSys->GetNetState();
		int numClients = g_engine->m_networkSys->GetNumClients();
		if( ( netState == NET_STATE_SERVER_LISTENING && numClients > 0 ) || netState == NET_STATE_CLIENT_CONNECTED )
		{
			args.SetValue( "cmd", "ChessPlayerInfo" );
			g_engine->m_networkSys->Command_RemoteCmd( args );
		}
	}
	else
	{
		if( g_game->m_player->m_myTeam == TEAM_PLAYER_1 )
		{
			g_game->m_chessMatch->m_player2Name = name;
			g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Player 2 name changed to " + name );
		}
		else
		{
			g_game->m_chessMatch->m_player1Name = name;
			g_engine->m_devConsole->AddLine( Rgba8::WHITE, "Player 1 name changed to " + name );
		}
	}

	return true;
}
