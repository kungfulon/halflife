#include "game_controls/vgui_avatarimage.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Image.h"
#include "vgui/ISurface.h"
#include <stdlib.h>

using namespace vgui2;

CAvatarImage::CAvatarImage( IImage *pBlockedImage, IImage *pFriendImage )
{
	ClearAvatarSteamID();
	m_pBlockedImage = pBlockedImage;
	m_pFriendImage = pFriendImage;
	m_bAdditive = false;
}

void CAvatarImage::ClearAvatarSteamID()
{
	m_bValid = false;
	m_bBlockedFriend = false;
	m_bFriend = false;
	m_nX = m_nY = 0;
	m_SteamID.Set( 0, k_EUniverseInvalid, k_EAccountTypeInvalid );
}

bool CAvatarImage::SetAvatarSteamID( CSteamID steamIDUser )
{
	ClearAvatarSteamID();
	if ( SteamFriends() && SteamUtils() )
	{
		m_SteamID = steamIDUser;
		int iAvatar = SteamFriends()->GetMediumFriendAvatar( steamIDUser );
		uint32 wide, tall;
		if ( SteamUtils()->GetImageSize( iAvatar, &wide, &tall ) )
		{
			int cubImage = wide * tall * 4;
			unsigned char *rgubDest = (unsigned char *)malloc( cubImage );
			if ( SteamUtils()->GetImageRGBA( iAvatar, rgubDest, cubImage ) )
				InitFromRGBA( rgubDest, wide, tall );
			free( rgubDest );
		}
		UpdateFriendStatus();
	}
	return m_bValid;
}

void CAvatarImage::UpdateFriendStatus()
{
	if ( !m_SteamID.IsValid() )
		return;
	if ( SteamFriends() && SteamUtils() )
	{
		m_bBlockedFriend = false;
		m_bFriend = false;
		EFriendRelationship eFR = SteamFriends()->GetFriendRelationship( m_SteamID );
		if ( eFR == k_EFriendRelationshipBlocked || eFR == k_EFriendRelationshipIgnored ||
			 eFR == k_EFriendRelationshipIgnoredFriend )
			m_bBlockedFriend = true;
		if ( eFR == k_EFriendRelationshipFriend || eFR == k_EFriendRelationshipIgnoredFriend )
			m_bFriend = true;
	}
}

void CAvatarImage::InitFromRGBA( const unsigned char *rgba, int width, int height )
{
	m_iTextureID = surface()->CreateNewTextureID( true );
	surface()->DrawSetTextureRGBA( m_iTextureID, rgba, width, height, 1, true );
	m_Color = Color( 255, 255, 255, 255 );
	m_nWide = width;
	m_nTall = height;
	m_bValid = true;
}

void CAvatarImage::Paint()
{
	if ( !m_bValid )
		return;

	if ( m_bFriend )
	{
		m_pFriendImage->SetPos( m_nX, m_nY + 1 );
		m_pFriendImage->SetSize( m_targetFriendImageWide, m_iAvatarHeight );
		m_pFriendImage->SetColor( Color( 255, 255, 255, 255 ) );
		m_pFriendImage->Paint();
	}
	if ( m_bBlockedFriend )
	{
		m_pBlockedImage->SetPos( m_nX + m_targetBlockedXInset, m_nY + 1 + m_targetBlockedYInset );
		m_pBlockedImage->SetSize( m_targetBlockedWide, m_targetBlockedWide );
		m_pBlockedImage->SetColor( Color( 255, 255, 255, 255 ) );
		m_pBlockedImage->Paint();
	}

	surface()->DrawSetColor( m_Color );
	surface()->DrawSetTexture( m_iTextureID );
	surface()->DrawTexturedRect( m_nX + m_targetAvatarXInset, m_nY + 1,
		m_nX + m_targetAvatarXInset + m_iAvatarWidth, m_nY + 1 + m_iAvatarHeight );
}

CAvatarImagePanel::CAvatarImagePanel( Panel *parent, const char *name ) : ImagePanel( parent, name )
{
}

void CAvatarImagePanel::SetPlayer( int iEntIndex, IImage *pBlockedImage, IImage *pFriendImage )
{
	if ( GetImage() )
		((CAvatarImage *)GetImage())->ClearAvatarSteamID();

	if ( iEntIndex && SteamUtils() )
	{
		VGuiLibraryPlayer_t playerInfo = gViewPortInterface->GetClientDllInterface()->GetPlayerInfo( iEntIndex );
		if ( playerInfo.m_nSteamID )
		{
			CSteamID steamIDForPlayer( playerInfo.m_nSteamID );
			if ( !GetImage() )
			{
				CAvatarImage *pImage = new CAvatarImage( pBlockedImage, pFriendImage );
				SetImage( pImage );
			}
			CAvatarImage *pAvImage = (CAvatarImage *)GetImage();
			pAvImage->SetAvatarSteamID( steamIDForPlayer );
			pAvImage->SetAvatarSize( 32, 32 );
			SetSize( pAvImage->GetWide(), GetTall() );
		}
	}
}

void CAvatarImagePanel::PaintBackground()
{
	if ( GetImage() )
		GetImage()->Paint();
}
