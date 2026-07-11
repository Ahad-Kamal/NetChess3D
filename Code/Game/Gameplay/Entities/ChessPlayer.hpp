#pragma once
#include "Game/Gameplay/Entity.hpp"
#include "Game/Gameplay/Entities/ChessPiece.hpp"
#include "Engine/Math/IntVec2.hpp"


//-----------------------------------------------------------------------------------------------
enum class CameraMode
{
	POV,
	SPECTATOR,
	FREE
};

//-----------------------------------------------------------------------------------------------
struct EulerAngles;

//-----------------------------------------------------------------------------------------------
class ChessPlayer : public Entity
{
public:
	ChessPlayer( Vec3 const& startingPosition, EulerAngles orientation );
	~ChessPlayer();

	void Update( float deltaSeconds ) override;
	void Render() const override;

	void ToggleCameraMode();
	void TogglePOVSide();
	void KeyboardControls( float deltaSeconds );
	void ControllerControls( float deltaSeconds );

	void MouseControls();

	std::string GetSelectedPieceName();

public:
	ChessTeam m_myTeam = TEAM_PLAYER_1;

private:
	ChessPiece* m_pieceReference;
	ChessPiece m_selectedPiece;

	bool m_validMove = false;
	bool m_isTeleporting = false;

public:
	bool m_hasSelected = false;

	CameraMode m_cameraMode = CameraMode::FREE;
};