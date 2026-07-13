#pragma once
#include "Game/Gameplay/Entities/ChessBoard.hpp"
#include "Game/Gameplay/Entities/ChessPiece.hpp"
#include "Engine/Core/EventSystem.hpp"
#include <vector>


//-----------------------------------------------------------------------------------------------
class ChessMatch
{
	friend class ChessPlayer;
public:
	ChessMatch();
	~ChessMatch();

	void Update();
	void Render() const;

	ChessBoard* GetBoard();

private:
	void PrintBoardState();
	void GetPiecesOnRow( std::string& rowString, int rowNumber );
	std::string GetPiecesOnRow( int rowNumber );
	std::string GetBoardAsString();

	void ResetBoard();

	void ReceiveRemoteComand();

	static IntVec2 ConvertChessCoordToIntCoord( std::string const& chessCoord );
	static std::string ConvertIntCoordToChessCoord( IntVec2 intCoord );
	static bool IsChessOverrideValid( std::string const& boardString );

	static bool Event_ChessMove( EventArgs& args );
	static bool Event_ChessOverride( EventArgs& args );
	static bool Event_ChessBegin( EventArgs& args );
	static bool Event_ChessValidate( EventArgs& args );

	static bool Event_ChessResign( EventArgs& args );
	static bool Event_ChessOfferDraw( EventArgs& args );
	static bool Event_ChessAcceptDraw( EventArgs& args );
	static bool Event_ChessRejectDraw( EventArgs& args );

	static bool Command_ChessListen( EventArgs& args );
	static bool Command_ChessConnect( EventArgs& args );
	static bool Command_ChessDisconnect( EventArgs& args );

	static bool Command_ChessServerInfo( EventArgs& args );
	static bool Command_ChessPlayerInfo( EventArgs& args );

public:
	ChessTeam m_currentPlayerTurn = TEAM_PLAYER_1;

	unsigned char m_turnCount = 0;
	bool m_showDebug = false;
	bool m_weOfferDraw = false;
	bool m_theyOfferDraw = false;

	std::string m_player1Name = "Player1";
	std::string m_player2Name = "Player2";
	std::string m_serverName = "Ahad's Server";

private:
	ChessBoard* m_chessBoard;	
};