#include "Animation_Control.h"
#include "Aeroplane.h"
#include "Aeroplane_StrikeFlight.h"
#include "Aeroplane_Landing.h"
#include "Aeroplane_TakeOff.h"
#include "Animation_Data.h"
#include "ContentManager.h"
#include "Debug.h"
#include "GameInstance.h"
#include "GamePolicy.h"
#include "English.h"
#include "Font.h"
#include "Font_Control.h"
#include "GameMode.h"
#include "GameSettings.h"
#include "HImage.h"
#include "Handle_Items.h"
#include "Handle_UI.h"
#include "Helicopter.h"
#include "Helicopter_Rockets.h"
#include "Interactive_Tiles.h"
#include "Interface.h"
#include "Interface_Control.h"
#include "Isometric_Utils.h"
#include "Logger.h"
#include "Merc_Entering.h"
#include "Overhead.h"
#include "Radar_Screen.h"
#include "Render_Dirty.h"
#include "Render_Fun.h"
#include "RenderWorld.h"
#include "VehicleModel.h"
#include "Vehicle_Particles.h"
#include "Vehicles.h"
#include "Map_Screen_Helicopter.h"
#include "Place_Choice.h"
#include "Rotting_Corpses.h"
#include "Shading.h"
#include "Lighting.h"
#include "Soldier_Find.h"
#include "Sound_Control.h"
#include "Structure.h"
#include "SysUtil.h"
#include "Sys_Globals.h"
#include "Tactical_Placement_GUI.h"
#include "TileDef.h"
#include "Tile_Cache.h"
#include "Timer.h"
#include "Timer_Control.h"
#include "Side_Strips.h"
#include "UILayout.h"
#include "Viewport_Layers.h"
#include "Video.h"
#include "Viewport_Zoom.h"
#include "VObject.h"
#include "VObject_Blitters.h"
#include "VSurface.h"
#include "WCheck.h"
#include "WorldDef.h"

#include <string_theory/format>
#include <string_theory/string>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <stdint.h>
#include <vector>

UINT16* gpZBuffer = NULL;
UINT16  gZBufferPitch = 0;

// docs/viewport-upgrade-plan.md, stage 9: the blitters take the z-buffer's
// pitch from the target's, so the world layer (larger than the screen) has
// its own z-buffer; gpZBuffer is the one of the world's current target.
static UINT16* g_frame_z       = NULL;
static UINT16  g_frame_z_pitch = 0;
static UINT16* g_world_z       = NULL;
static UINT16  g_world_z_pitch = 0;

static void MakeZBuffer(SGPVSurface* const target, UINT32 const height, UINT16*& z, UINT16& pitch)
{
	SDL_Surface const& surface = target->GetSDLSurface();
	UINT32 const w = surface.pitch / surface.format->BytesPerPixel;
	z     = InitZBuffer(w, height);
	pitch = UINT16(w * sizeof(*z));
}

void InitZBuffers()
{
	MakeZBuffer(FRAME_BUFFER, SCREEN_HEIGHT, g_frame_z, g_frame_z_pitch);
	if (guiWORLDBUFFER)
	{
		MakeZBuffer(guiWORLDBUFFER, guiWORLDBUFFER->Height(), g_world_z, g_world_z_pitch);
	}
	SelectZBuffer();
}

void ShutdownZBuffers()
{
	if (g_world_z) ShutdownZBuffer(g_world_z);
	ShutdownZBuffer(g_frame_z);
	g_world_z = g_frame_z = gpZBuffer = NULL;
}

void SelectZBuffer()
{
	// The world's buffers are made after the game screen's init: its
	// z-buffer when it is first needed.
	if (!g_world_z && guiWORLDBUFFER)
	{
		MakeZBuffer(guiWORLDBUFFER, guiWORLDBUFFER->Height(), g_world_z, g_world_z_pitch);
	}
	if (!g_frame_z) return;
	bool const world = g_world_z && WorldTarget() == guiWORLDBUFFER;
	gpZBuffer     = world ? g_world_z       : g_frame_z;
	gZBufferPitch = world ? g_world_z_pitch : g_frame_z_pitch;
}

// Width of the current z-buffer in elements
static INT32 ZBufferWidth()
{
	return gZBufferPitch / sizeof(UINT16);
}

static INT16 gsCurrentGlowFrame     = 0;
static INT16 gsCurrentItemGlowFrame = 0;


// VIEWPORT OFFSET VALUES
// NOTE: THESE VALUES MUST BE MULTIPLES OF TILE SIZES!
#define VIEWPORT_XOFFSET_S        (WORLD_TILE_X * 1)
#define VIEWPORT_YOFFSET_S        (WORLD_TILE_Y * 2)
// How far the static pictures may reach from their tile's 40 x 20 pixels, these taken at
// the height of the low ground (up: a cliff). So far around what is drawn their tiles are
// looked for.
#define STATIC_REACH_X            (WORLD_TILE_X * 4)
#define STATIC_REACH_UP           (WORLD_TILE_Y * 18)
#define STATIC_REACH_DOWN         (WORLD_TILE_Y * 6)

enum RenderTilesFlags
{
	TILES_NONE                      = 0,
	TILES_DYNAMIC_CHECKFOR_INT_TILE = 0x00000400,
	TILES_DIRTY                     = 0x80000000,
	TILES_OBSCURED                  = 0x01000000,
	TILES_BASE                      = 0x02000000  // the raised tiles only, at the height of the low ground
};


// RENDERER FLAGS FOR DIFFERENT RENDER LEVELS
enum RenderLayerID : int8_t
{
	RENDER_STATIC_LAND,
	RENDER_STATIC_OBJECTS,
	RENDER_STATIC_SHADOWS,
	RENDER_STATIC_STRUCTS,
	RENDER_STATIC_ROOF,
	RENDER_STATIC_ONROOF,
	RENDER_STATIC_TOPMOST,
	RENDER_DYNAMIC_LAND,
	RENDER_DYNAMIC_OBJECTS,
	RENDER_DYNAMIC_SHADOWS,
	RENDER_DYNAMIC_STRUCT_MERCS,
	RENDER_DYNAMIC_MERCS,
	RENDER_DYNAMIC_STRUCTS,
	RENDER_DYNAMIC_ROOF,
	RENDER_DYNAMIC_HIGHMERCS,
	RENDER_DYNAMIC_ONROOF,
	RENDER_DYNAMIC_ROTORS, // of the helicopters on the ground, under those in the air
	RENDER_DYNAMIC_AIR,
	RENDER_DYNAMIC_TOPMOST,
	NUM_RENDER_FX_TYPES
};


#define NUM_ITEM_CYCLE_COLORS 20


#define MIN_SCROLL_OFFSET_X 20
#define MIN_SCROLL_OFFSET_Y 20

static UINT16 us16BPPItemCycleWhiteColors[NUM_ITEM_CYCLE_COLORS];
static UINT16 us16BPPItemCycleRedColors[NUM_ITEM_CYCLE_COLORS];
static UINT16 us16BPPItemCycleYellowColors[NUM_ITEM_CYCLE_COLORS];


static INT16 gusNormalItemOutlineColor;
static INT16 gusYellowItemOutlineColor;

INT16   gsRenderHeight = 0;
BOOLEAN gfRenderFullThisFrame = 0;


UINT8   gubCurScrollSpeedID = 1;
BOOLEAN gfDoVideoScroll     = TRUE;
BOOLEAN gfScrollPending     = FALSE;

static RenderLayerFlags uiLayerUsedFlags         = TILES_LAYER_ALL;
static RenderLayerFlags uiAdditiveLayerUsedFlags = TILES_LAYER_ALL;


static const UINT8 gsGlowFrames[] =
{
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	2, 4, 6, 8, 9, 8, 6, 4, 2, 0
};


INT16 gsTopLeftWorldX;                                  /**< Top left corner of the visible portion of the map (in map coordiantes). */
INT16 gsTopLeftWorldY;                                  /**< Top left corner of the visible portion of the map (in map coordiantes). */
INT16 gsBottomRightWorldX;                              /**< Bottom right corner of the visible portion of the map (in map coordiantes). */
INT16 gsBottomRightWorldY;                              /**< Bottom right corner of the visible portion of the map (in map coordiantes). */
BOOLEAN gfIgnoreScrolling = FALSE;

BOOLEAN gfIgnoreScrollDueToCenterAdjust = FALSE;

// Map coordiante system
// ---------------------
//   Center of the map is always (0, gsCY): (0, 1625) on a classic one.
//

// GLOBAL SCROLLING PARAMS
INT16 gsLeftX;      // Left edge of the current map in screen coordinates.
INT16 gsTopY;       // Top edge of the current map in screen coordinates.
INT16 gsRightX;     // Right edge of the current map in screen coordinates.
INT16 gsBottomY;    // Bottom edge of the current map in screen coordinates.
double gdScaleX;
double gdScaleY;
double gdBigScaleX;
double gdBigScaleY;

bool g_scroll_inertia = false;


// GLOBALS FOR CALCULATING STARTING PARAMETERS
static INT16 gsStartPointX_S;
static INT16 gsStartPointY_S;
static INT16 gsStartPointX_M;
static INT16 gsStartPointY_M;
static INT16 gsEndXS;
static INT16 gsEndYS;
// LARGER OFFSET VERSION FOR GIVEN LAYERS
// NOTE: Larger viewport offset values are used for static world surface rendering. That surface is blitted
//       during scrolling to speed up rendering and make scrolling smoother.
// TODO: maxrd2 drop all of these when SDL blitting is done
static INT16 gsLStartPointX_S;
static INT16 gsLStartPointY_S;
static INT16 gsLStartPointX_M;
static INT16 gsLStartPointY_M;
static INT16 gsLEndXS;
static INT16 gsLEndYS;

INT16 gsScrollXOffset = 0;
INT16 gsScrollYOffset = 0;
INT16 gsScrollXIncrement;
INT16 gsScrollTopExtra    = 0;
INT16 gsScrollBottomExtra = 0;
INT16 gsScrollYIncrement;

BOOLEAN gfScrolledToLeft;
BOOLEAN gfScrolledToRight;
BOOLEAN gfScrolledToTop;
BOOLEAN gfScrolledToBottom;

// Rendering flags (full, partial, etc.)
static RenderFlags gRenderFlags = RENDER_FLAG_NONE;

#define gClippingRect (g_ui.m_worldClippingRect)
static SGPRect gOldClipRect;
INT16   gsRenderCenterX;
INT16   gsRenderCenterY;
INT16   gsRenderWorldOffsetX = 0;
INT16   gsRenderWorldOffsetY = 10;


#ifdef _DEBUG

extern TileArray<UINT8> gubFOVDebugInfoInfo;
extern TileArray<UINT8> gubGridNoMarkers;
extern UINT8 gubGridNoValue;

extern BOOLEAN gfDisplayCoverValues;
static BOOLEAN gfDisplayGridNoVisibleValues = 0;
extern TileArray<INT16> gsCoverValue;
extern GridNo  gsBestCover;

static void RenderFOVDebugInfo(INT16 sStartPointX_M, INT16 sStartPointY_M, INT16 sStartPointX_S, INT16 sStartPointY_S, INT16 sEndXS, INT16 sEndYS);
static void RenderCoverDebugInfo(INT16 sStartPointX_M, INT16 sStartPointY_M, INT16 sStartPointX_S, INT16 sStartPointY_S, INT16 sEndXS, INT16 sEndYS);
static void RenderGridNoVisibleDebugInfo(INT16 sStartPointX_M, INT16 sStartPointY_M, INT16 sStartPointX_S, INT16 sStartPointY_S, INT16 sEndXS, INT16 sEndYS);

#endif


static void ResetLayerOptimizing(void)
{
	uiLayerUsedFlags         = TILES_LAYER_ALL;
	uiAdditiveLayerUsedFlags = TILES_LAYER_NONE;
}


void ResetSpecificLayerOptimizing(RenderLayerFlags const uiRowFlag)
{
	uiLayerUsedFlags |= uiRowFlag;
}


static void SumAdditiveLayerOptimization()
{
	uiLayerUsedFlags = uiAdditiveLayerUsedFlags;
}


void SetRenderFlags(RenderFlags const uiFlags)
{
	gRenderFlags |= uiFlags;
}


void ClearRenderFlags(RenderFlags const uiFlags)
{
	gRenderFlags &= ~uiFlags;
}


void RenderSetShadows(BOOLEAN fShadows)
{
	if (fShadows)
	{
		gRenderFlags |= RENDER_FLAG_SHADOWS;
	}
	else
	{
		gRenderFlags &= ~RENDER_FLAG_SHADOWS;
	}
}


static inline INT16 GetMapXYWorldY(INT32 WorldCellX, INT32 WorldCellY)
{
	INT16 RDistToCenterX = WorldCellX * CELL_X_SIZE - gCenterWorldX;
	INT16 RDistToCenterY = WorldCellY * CELL_Y_SIZE - gCenterWorldY;
	INT16 RScreenCenterY = RDistToCenterX + RDistToCenterY;
	return RScreenCenterY + gsCY - gsTopY;
}


static void Blt8BPPDataTo16BPPBufferTransZIncClip(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion);
static void Blt8BPPDataTo16BPPBufferTransZIncClipZSameZBurnsThrough(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion);
static void Blt8BPPDataTo16BPPBufferTransZIncObscureClip(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion);
static void Blt8BPPDataTo16BPPBufferTransZTransShadowIncClip(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion, INT16 sZIndex, const UINT16* p16BPPPalette);
static void Blt8BPPDataTo16BPPBufferTransZTransShadowIncObscureClip(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion, INT16 sZIndex, const UINT16* p16BPPPalette);


// The turret of a tank drawn as two layers (docs/tank-hull-and-turret-layers-plan.md),
// right after its hull: at the hull's anchor (x, y, plus the turret's offset),
// with the hull's shade and z-strips, one Z sublayer above the hull so that it
// passes over the hull's own pixels (the obscuring blitter needs a higher Z, not
// an equal one) and still burns through as the hull behind walls. In the dirty
// pass it registers its own background rectangle. dx: the turret's offset
// right of the hull's anchor (x includes it), for z-strips that line up with
// the hull's. is_hull: drawn in the hull's place, as deep as that one.
static void RenderTankTurret(SGPVObject* const vo, UINT16 const frame, INT16 const x, INT16 const y, INT16 const dx,
	UINT32 const uiFlags, UINT32 const uiLevelNodeFlags, BackgroundFlags const uiDirtyFlags, BOOLEAN const fSaveZ,
	bool const z_strips, BOOLEAN const fObscuredBlitter, UINT16 const sZLevel, INT16 const z_index,
	UINT16 const* const pShadeTable, RGBAShade const* const pRGBAShade, UINT16* const pDestBuf, UINT32 const uiDestPitchBYTES,
	UINT16 const z_above = 1, bool const is_hull = false)
{
	if (uiFlags & TILES_DIRTY)
	{
		if (uiLevelNodeFlags & LEVELNODE_LASTDYNAMIC) return;
		ETRLEObject const& e = vo->SubregionProperties(frame);
		INT16 const left = x + e.sOffsetX;
		INT16 const top  = y + e.sOffsetY;
		INT16 const h    = std::min((int)e.usHeight, std::max(0, WorldLayerBottom() - top));
		RegisterBackgroundRect(uiDirtyFlags, left, top, e.usWidth, h);
		if (fSaveZ) RegisterBackgroundRect(uiDirtyFlags | BGND_FLAG_SAVE_Z, left, top, e.usWidth, h);
		return;
	}

	if (!z_strips) return; // a tank is always drawn with its z-strips
	// (a layer with fewer frames than the hull has directions keeps the strips in its first one)
	INT16 const slot = z_index < vo->SubregionCount() ? z_index : INT16(0);
	SetTankLayerZStrips(vo, frame, z_index, dx, z_above == 0 && !is_hull, slot); // the strips of this frame's own rectangle, from the hull's anchor
	UINT16 const z = sZLevel + z_above;
	if (vo->IsRGBA())
	{
		RGBAShade const& shade = pRGBAShade ? *pRGBAShade : RGBA_SHADE_NONE;
		Blt32BPPDataTo16BPPBufferShadeZStrips(pDestBuf, uiDestPitchBYTES, gpZBuffer, z, vo, x, y, frame, &gClippingRect, slot, Z_SUBLAYERS, shade, NULL, fObscuredBlitter);
	}
	else if (fObscuredBlitter)
	{
		Blt8BPPDataTo16BPPBufferTransZTransShadowIncObscureClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, z, vo, x, y, frame, &gClippingRect, slot, pShadeTable);
	}
	else
	{
		Blt8BPPDataTo16BPPBufferTransZTransShadowIncClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, z, vo, x, y, frame, &gClippingRect, slot, pShadeTable);
	}
}


// docs/vehicle-code-shadow-plan.md: a vehicle's shadow (the hull's and the
// turret's joined), drawn right before its hull at the hull's anchor (x, y):
// the ground darkened by the shade table as the characters' shadows (S4) where
// nothing in front of the vehicle (a higher Z) lies; it writes no Z, so the
// hull and everything later is drawn over it. In the dirty pass it registers
// its own background rectangle.
static void RenderVehicleShadow(VehicleShadowMask const& m, INT16 const x, INT16 const y,
	UINT32 const uiFlags, UINT32 const uiLevelNodeFlags, BackgroundFlags const uiDirtyFlags, BOOLEAN const fSaveZ,
	UINT16 const sZLevel, UINT16* const pDestBuf, UINT32 const uiDestPitchBYTES)
{
	INT32 const left = x + m.x;
	INT32 const top  = y + m.y;
	if (uiFlags & TILES_DIRTY)
	{
		if (uiLevelNodeFlags & LEVELNODE_LASTDYNAMIC) return;
		INT16 const h = std::min((int)m.h, std::max(0, WorldLayerBottom() - top));
		RegisterBackgroundRect(uiDirtyFlags, left, top, m.w, h);
		if (fSaveZ) RegisterBackgroundRect(uiDirtyFlags | BGND_FLAG_SAVE_Z, left, top, m.w, h);
		return;
	}
	INT32 const x0 = std::max<INT32>(left, gClippingRect.iLeft);
	INT32 const y0 = std::max<INT32>(top,  gClippingRect.iTop);
	INT32 const x1 = std::min<INT32>(left + m.w, gClippingRect.iRight);
	INT32 const y1 = std::min<INT32>(top + m.h,  gClippingRect.iBottom);
	UINT32 const pitch = uiDestPitchBYTES / 2;
	for (INT32 sy = y0; sy < y1; ++sy)
	{
		UINT8 const* const src = &m.px[size_t(sy - top) * m.w];
		UINT16* const dst = pDestBuf + size_t(sy) * pitch;
		UINT16 const* const z = gpZBuffer + size_t(sy) * pitch;
		for (INT32 sx = x0; sx < x1; ++sx)
		{
			if (src[sx - left] && z[sx] < sZLevel) dst[sx] = ShadeTable[dst[sx]];
		}
	}
}


// ---- the 3D helicopters (docs/ah-64d-apache-pipeline-plan.md, sections 4 to 6)

// What one of them shows. Each layer's picture follows from the state it shows and
// its place from the hull's; none knows anything of the others.
struct HelicopterPictures
{
	struct Layer
	{
		SGPVObject* vo;
		UINT16      frame;
		INT16       dx; // from the hull's anchor
		INT16       dy;
	};
	Layer gun;      // hangs under the nose: the hull is drawn over it
	Layer flash;    // the gun's, while it fires
	Layer hull;
	Layer wheels;
	Layer lamps;
	Layer missiles; // those left on the wings
	Layer launch;   // the flash behind the one that leaves
	Layer tail;     // the tail rotor
	Layer rotor;    // the main rotor
	Layer doors;    // the open sliding door, the cabin behind it and the winch, over the hull
	Layer ramp;      // the open ramp in its tail and the hold, over the hull and its wheels
	Layer ramp_hull; // the hull in place of its own till the ramp is shut
	Layer ramp_crew; // the operators at the ropes on it
	Layer ramp_extensions; // from its end down to the ground
	Layer ramp_door_far;   // its clamshell doors (docs/mi-26-halo-pipeline-plan.md, G2): behind the open ramp, ...
	Layer ramp_door_near;  // ... and before all of it
	bool  ramp_doors_move; // the far one hides what it shuts
	std::vector<Layer> walkers; // (no pictures) the feet of each of drop.walkers
	INT32 ramp_end_y; // that way's end, on the ground
	Layer hooks[HELI_MOST_ROPES]; // (no pictures) the winch's hook, or each rope's
	Layer pylon;    // what of the hull stands over the main rotor, once more over it
	Layer rear_rotor; // the second main rotor, over the pylon
	Layer side_guns[2];        // in the windows of its sides
	Layer side_gun_shadows[2];
	// an aeroplane's (docs/su-24m-fencer-pipeline-plan.md, G1):
	Layer weapons[AEROPLANE_WEAPONS]; // those that hang there; none hides another
	Layer weapon_shadow;              // theirs together
	Layer nozzles;                    // the flames in its nozzles
	bool  takes_off;                  // all of it is from the films of its take-off (G2), with ...
	Layer film_parts;                 // ... what moves on the hull, over its wheels, ...
	Layer film_lamps;
	Layer film_shadows[2 + AEROPLANE_WEAPONS]; // ... and the shadows of the hull, of those parts and of its weapons
	Layer side_flashes[2];     // theirs while they cover those who go down, under the hull or over it as they are
	bool  side_gun_over_hull[2]; // that side faces the viewer
	HelicopterDropView drop; // the door, the ropes and who goes down
	bool  wheels_up; // the hull is the picture with its wheels folded, without their own
	bool  tail_in_front; // nearer to the viewer than the main rotor
	bool  flash_over_hull; // the gun points to the viewer's side: its flash is in front
	bool  launch_over_missiles; // the tails of its missiles point to the viewer's side
	INT32 hub_height;    // the main rotor's, pixels above the ground it stands on
	INT32 rear_hub_height;
	VehicleShadowMask const* shadow; // the hull's and the gun's
};


static HelicopterPictures GetHelicopterPictures(SOLDIERTYPE const& s, HelicopterLook const& look, UINT16 const hull_surface)
{
	HelicopterPictures p{};
	UINT8 const hull = UINT8(s.usAniFrame % 32);

	// (its side guns are layers of their own, below)
	UINT16 const gun_surface = HelicopterSideGunInHand(s) ? UINT16(INVALID_ANIMATION_SURFACE) : VehicleTurretSurface(s, hull_surface);
	UINT16 const turn = TankTurretFrame(VehicleTurretDirection(s));
	p.gun.vo    = GetTankTurretObject(gun_surface);
	p.gun.frame = VehicleTurretFrame(s, gun_surface); // (at its angle)
	if (p.gun.vo && p.gun.frame >= p.gun.vo->SubregionCount()) p.gun.vo = NULL;
	GetTankTurretOffset(gun_surface, s.usAniFrame, p.gun.dx, p.gun.dy);

	// its wheels folded: the hull's other picture, where it has one
	SGPVObject* const folded = GetHelicopterLayer(hull_surface, HelicopterLayer::WHEELS_UP);
	p.wheels_up = folded && HelicopterWheelsUp(s.helicopter);
	if (p.wheels_up) p.hull = { folded, hull, 0, 0 };
	p.shadow = GetVehicleShadowMask(hull_surface, s.usAniFrame, gun_surface, turn, p.gun.dx, p.gun.dy, 0xFFFF, p.wheels_up);

	// its flash, a few frames after each shot, has its angle's own pictures
	auto const flash_at = [&](HelicopterPictures::Layer& to, UINT16 const surface, HelicopterPictures::Layer const& gun, UINT16 const direction, UINT8 const step, INT32 ms, bool const again)
	{
		UINT16 per_dir = 0;
		SGPVObject* const flash = ms >= 0 ? GetTankGunFlash(surface, step, per_dir) : NULL;
		if (!flash) return;
		auto const duration = [&](UINT32 const i) { return flash->FrameDurationOr(i, TURRET_FLASH_MG_MS); };
		if (again)
		{
			UINT32 all = 0;
			for (UINT32 i = 0; i != per_dir; ++i) all += duration(UINT32(direction) * per_dir + i);
			ms %= std::max<INT32>(all, 1);
		}
		INT32 const f = TankTurretFlashFrame(UINT32(direction) * per_dir, per_dir, UINT32(ms), duration);
		if (f >= 0 && UINT32(f) < flash->SubregionCount()) to = { flash, UINT16(f), gun.dx, gun.dy };
	};
	auto const show_flash = [&](UINT16 const surface, HelicopterPictures::Layer const& gun)
	{
		bool machine_gun = false;
		flash_at(p.flash, surface, gun, turn, s.ubGunStep, gun.vo ? TankTurretFlashTime(s, machine_gun) : -1, false);
	};
	show_flash(gun_surface, p.gun);
	// (frame 0 points up on the screen, 8 to the right, 16 down)
	p.flash_over_hull = turn >= 8 && turn <= 24;

	// (all the files at the first look, not one by one while the engines run up)
	SGPVObject* const missiles      = GetHelicopterLayer(hull_surface, HelicopterLayer::MISSILES);
	SGPVObject* const rotor         = GetHelicopterLayer(hull_surface, HelicopterLayer::ROTOR);
	SGPVObject* const rotor_smeared = GetHelicopterLayer(hull_surface, HelicopterLayer::ROTOR_SMEARED);
	SGPVObject* const tail          = GetHelicopterLayer(hull_surface, HelicopterLayer::TAIL_ROTOR);
	SGPVObject* const tail_smeared  = GetHelicopterLayer(hull_surface, HelicopterLayer::TAIL_ROTOR_SMEARED);

	// the frames count those left, from one; without a launcher for them all are there
	UINT16 const most = missiles ? UINT16(missiles->SubregionCount() / 32) : 0;
	UINT16 const left = HelicopterRocketLauncher(s) ? std::min<UINT16>(HelicopterRocketsLeft(s), most) : most;
	if (left != 0) p.missiles = { missiles, UINT16(hull * most + left - 1), 0, 0 };

	VehicleEffects const& fx = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects;
	// where a point of the model is on the screen, from the hull's anchor; its height
	auto const place = [&](VehiclePoint const& pt, HelicopterPictures::Layer& l) -> INT16
	{
		double dx, dy;
		INT16  up;
		VehiclePointPlace(pt, UINT8((hull + 28) % 32), fx.units_per_metre, dx, dy, up); // (frame 0: north-west)
		dx += fx.shift_x;
		dy += fx.shift_y;
		l.dx = INT16(std::lround(2 * (dx - dy)));
		l.dy = INT16(std::lround(dx + dy) - up);
		return up;
	};

	// the door open for soldiers to go down (docs/mi-24v-sliding-doors-plan.md), or the ramp
	// (docs/mh-47e-chinook-pipeline-plan.md, G3)
	SGPVObject* const doors = GetHelicopterLayer(hull_surface, HelicopterLayer::DOORS);
	SGPVObject* const ramp  = GetHelicopterLayer(hull_surface, HelicopterLayer::RAMP);
	size_t const side = s.ubHiResDirection == look.drop_directions[0] ? 0 : s.ubHiResDirection == look.drop_directions[1] ? 1 : 2;
	if ((doors || ramp) && side != 2)
	{
		p.drop = HelicopterDropShown(s);
		SGPVObject* const door_far = GetHelicopterLayer(hull_surface, HelicopterLayer::RAMP_DOOR_FAR);
		bool const clamshell = ramp && door_far && p.drop.clamshell != 0;
		if (clamshell)
		{
			UINT16 const f = UINT16(side * HELI_DOOR_PHASES + p.drop.clamshell - 1);
			p.ramp_door_far   = { door_far, f, 0, 0 };
			p.ramp_door_near  = { GetHelicopterLayer(hull_surface, HelicopterLayer::RAMP_DOOR_NEAR), f, 0, 0 };
			p.ramp_doors_move = p.drop.clamshell != HELI_DOOR_PHASES;
		}
		if (p.drop.door != 0 || clamshell)
		{
			// (behind the opening clamshell doors the ramp is still up)
			UINT16 const f = UINT16(side * HELI_DOOR_PHASES + std::max<UINT8>(p.drop.door, 1) - 1);
			if (doors) p.doors = { doors, f, 0, 0 };
			if (ramp)
			{
				p.ramp      = { ramp, f, 0, 0 };
				p.ramp_hull = { GetHelicopterLayer(hull_surface, HelicopterLayer::RAMP_HULL), UINT16(side), 0, 0 };
				if (p.drop.ready) p.ramp_crew = { GetHelicopterLayer(hull_surface, HelicopterLayer::RAMP_CREW), UINT16(side), 0, 0 };
				if (p.drop.extensions != 0)
				{
					p.ramp_extensions = { GetHelicopterLayer(hull_surface, HelicopterLayer::RAMP_EXTENSIONS),
						UINT16(side * HELI_RAMP_EXTENSION_PHASES + p.drop.extensions - 1), 0, 0 };
					if (door_far && p.ramp_extensions.vo) p.ramp.vo = NULL; // (it is in their pictures)
				}
			}
		}
		if (!look.ramp_way.empty())
		{
			for (HelicopterDropView::Walker const& w : p.drop.walkers)
			{
				place(HelicopterRampPoint(look, fx.units_per_metre, w.file, w.cells), p.walkers.emplace_back());
			}
			HelicopterPictures::Layer end;
			place(VehiclePoint{ look.ramp_way.back().forward, 0, 0 }, end);
			p.ramp_end_y = end.dy;
		}
		for (size_t i = 0; i != look.rope_points.size(); ++i) place(HelicopterRopePoint(look, i, s.ubHiResDirection), p.hooks[i]);
	}

	if (HelicopterRockets const* const rockets = HelicopterRocketsOf(s))
	{
		// where a missile left: the flash of its motor (docs/ah-64d-apache-pipeline-plan.md, G6)
		LoadHelicopterRocketPictures(*rockets);
		UINT16 per_side;
		SGPVObject* const launch = GetHelicopterLaunchFlash(hull_surface, rockets->flash, per_side);
		UINT8 rail = 0;
		INT32 const launch_ms = launch ? HelicopterLaunchTime(s, rail) : -1;
		if (launch_ms >= 0)
		{
			VehiclePoint const& pt = rockets->points[std::min<size_t>(rail, rockets->points.size() - 1)];
			INT32 const f = TankTurretFlashFrame(UINT32(hull * 2 + (pt.right > 0 ? 1 : 0)) * per_side, per_side, UINT32(launch_ms),
				[&](UINT32 const i) { return launch->FrameDurationOr(i, TURRET_FLASH_MG_MS); });
			if (f >= 0)
			{
				p.launch.vo    = launch;
				p.launch.frame = UINT16(f);
				place(pt, p.launch);
			}
		}
	}
	p.launch_over_missiles = hull < 8 || hull > 24;

	RotorPicture const m = MainRotorPicture(s.helicopter, look, hull,
		rotor_smeared ? UINT16(rotor_smeared->SubregionCount() / HELI_SMEAR_PHASES) : 0);
	p.rotor.vo    = m.smeared ? rotor_smeared : rotor;
	p.rotor.frame = m.frame;
	p.hub_height  = place(look.hub, p.rotor);
	if (look.has_rear_rotor)
	{
		SGPVObject* const rear         = GetHelicopterLayer(hull_surface, HelicopterLayer::REAR_ROTOR);
		SGPVObject* const rear_smeared = GetHelicopterLayer(hull_surface, HelicopterLayer::REAR_ROTOR_SMEARED);
		RotorPicture const b = RearRotorPicture(s.helicopter, look, hull,
			rear_smeared ? UINT16(rear_smeared->SubregionCount() / HELI_SMEAR_PHASES) : 0);
		p.rear_rotor.vo    = b.smeared ? rear_smeared : rear;
		p.rear_rotor.frame = b.frame;
		p.rear_hub_height  = place(look.rear_hub, p.rear_rotor);
		p.pylon = { GetHelicopterLayer(hull_surface, HelicopterLayer::PYLON), hull, 0, 0 };
	}

	// the guns in its windows, each as it points (docs/mh-47e-chinook-pipeline-plan.md, G2)
	for (size_t i = 0; i != std::min(look.side_guns.size(), std::size(p.side_guns)); ++i)
	{
		bool   const right   = look.side_guns[i].right;
		UINT16 const surface = HelicopterSideGunSurface(hull_surface, right);
		HelicopterPictures::Layer& g = p.side_guns[i];
		g.vo = GetTankTurretObject(surface);
		if (!g.vo) continue;
		UINT8 aim, step;
		HelicopterSideGunAim(s, i, aim, step);
		UINT16 const direction = TankTurretFrame(aim);
		g.frame = GetTankGunSteps(surface) != 0 ? TankGunFrame(surface, direction, step) : direction;
		if (g.frame >= g.vo->SubregionCount()) g.vo = NULL;
		GetTankTurretOffset(surface, hull, g.dx, g.dy);
		p.side_gun_over_hull[i] = HelicopterSideGunOverHull(hull, right);
		p.side_gun_shadows[i]   = { GetVehicleTurretShadow(surface), direction, g.dx, g.dy };
		if (HelicopterSideGunInHand(s) == &look.side_guns[i])
		{
			show_flash(surface, g);
			p.flash_over_hull = p.side_gun_over_hull[i];
		}
		// (it covers those who go down)
		if (INT32 const ms = g.vo ? HelicopterCoverFlashTime(s, i) : -1; ms >= 0)
		{
			flash_at(p.side_flashes[i], surface, g, direction, step, ms, true);
		}
	}

	if (AeroplaneTakeOffMoment const* const m = AeroplaneRunwayView(s))
	{
		using Film  = AeroplaneTakeOffMoment::Film;
		using Flame = AeroplaneTakeOffMoment::Flame;
		p.takes_off = true;
		p.shadow    = NULL;
		p.hull      = {};
		p.wheels    = {};
		UINT16 const direction = s.ubHiResDirection / 8 % 4;
		UINT8  const shown     = AeroplaneWeaponsShown(s);
		auto const film = [&](TakeOffFilm const f, UINT32 const frame) { return HelicopterPictures::Layer{ GetTakeOffFilm(f), UINT16(frame), 0, 0 }; };
		auto const set  = [&](TakeOffFilm const parts, TakeOffFilm const weapons, TakeOffFilm const parts_shadow, TakeOffFilm const weapons_shadow, UINT16 const steps)
		{
			UINT32 const frame = UINT32(direction) * steps + m->step;
			p.film_parts      = film(parts, frame);
			p.film_shadows[1] = film(parts_shadow, frame);
			for (size_t i = 0; i != AEROPLANE_WEAPONS; ++i)
			{
				if (!(shown & 1 << i)) continue;
				p.weapons[i]          = film(weapons,        UINT32(frame * AEROPLANE_WEAPONS + i));
				p.film_shadows[2 + i] = film(weapons_shadow, UINT32(frame * AEROPLANE_WEAPONS + i));
			}
		};
		switch (m->film)
		{
			case Film::SWEEP:
				p.hull            = film(TakeOffFilm::SWEEP_HULL, direction);
				p.film_shadows[0] = film(TakeOffFilm::SWEEP_HULL_SHADOW, direction);
				p.wheels          = film(TakeOffFilm::RUN_WHEELS, direction * TAKE_OFF_WHEEL_STEPS + AeroplaneRunwayWheelStep());
				set(TakeOffFilm::SWEEP_PARTS, TakeOffFilm::SWEEP_WEAPONS, TakeOffFilm::SWEEP_PARTS_SHADOW, TakeOffFilm::SWEEP_WEAPONS_SHADOW, TAKE_OFF_SWEEP_STEPS);
				break;
			case Film::NOSE:
				p.film_lamps = film(TakeOffFilm::NOSE_LAMPS, direction * TAKE_OFF_NOSE_STEPS + m->step);
				set(TakeOffFilm::NOSE_PARTS, TakeOffFilm::NOSE_WEAPONS, TakeOffFilm::NOSE_PARTS_SHADOW, TakeOffFilm::NOSE_WEAPONS_SHADOW, TAKE_OFF_NOSE_STEPS);
				break;
			case Film::GEAR:
				p.hull            = film(TakeOffFilm::GEAR_HULL, direction);
				p.film_shadows[0] = film(TakeOffFilm::GEAR_HULL_SHADOW, direction);
				p.film_lamps      = film(TakeOffFilm::NOSE_LAMPS, direction * TAKE_OFF_NOSE_STEPS + TAKE_OFF_NOSE_STEPS - 1);
				set(TakeOffFilm::GEAR_PARTS, TakeOffFilm::GEAR_WEAPONS, TakeOffFilm::GEAR_PARTS_SHADOW, TakeOffFilm::GEAR_WEAPONS_SHADOW, TAKE_OFF_GEAR_STEPS);
				break;
		}
		switch (m->flame)
		{
			case Flame::IDLE:
				if (INT32 const phase = AeroplaneNozzlePhase(s, GetJA2Clock()); phase >= 0)
				{
					p.nozzles = { GetHelicopterLayer(hull_surface, HelicopterLayer::NOZZLES), UINT16(hull * AEROPLANE_NOZZLE_PHASES + phase), 0, 0 };
				}
				break;
			case Flame::IGNITES: p.nozzles = film(TakeOffFilm::FLAME_IGNITES, direction * TAKE_OFF_FLAME_STEPS + m->flame_step); break;
			case Flame::BURNS:   p.nozzles = film(TakeOffFilm::FLAME_BURNS,   direction * TAKE_OFF_FLAME_STEPS + m->flame_step); break;
			case Flame::NOSE:    p.nozzles = film(TakeOffFilm::FLAME_NOSE,    direction * TAKE_OFF_NOSE_STEPS  + m->flame_step); break;
			case Flame::CLIMBS:  p.nozzles = film(TakeOffFilm::FLAME_CLIMBS,  direction * TAKE_OFF_FLAME_STEPS + m->flame_step); break;
			case Flame::IDLE_NOSE:  p.nozzles = film(TakeOffFilm::FLAME_IDLE_NOSE,  direction * TAKE_OFF_NOSE_STEPS  + m->flame_step); break;
			case Flame::IDLE_CLIMB: p.nozzles = film(TakeOffFilm::FLAME_IDLE_CLIMB, direction * TAKE_OFF_FLAME_STEPS + m->flame_step); break;
		}
	}
	else if (look.aeroplane)
	{
		SGPVObject* const weapons = GetHelicopterLayer(hull_surface, HelicopterLayer::WEAPONS);
		SGPVObject* const shadows = GetHelicopterLayer(hull_surface, HelicopterLayer::WEAPON_SHADOWS);
		SGPVObject* const flames  = GetHelicopterLayer(hull_surface, HelicopterLayer::NOZZLES);
		UINT8 const shown = AeroplaneWeaponsShown(s);
		for (size_t i = 0; i != AEROPLANE_WEAPONS; ++i)
		{
			if (shown & 1 << i) p.weapons[i] = { weapons, UINT16(hull * AEROPLANE_WEAPONS + i), 0, 0 };
		}
		if (shown) p.weapon_shadow = { shadows, UINT16((hull << AEROPLANE_WEAPONS) + shown), 0, 0 };
		INT32 const phase = AeroplaneNozzlePhase(s, GetJA2Clock());
		if (phase >= 0) p.nozzles = { flames, UINT16(hull * AEROPLANE_NOZZLE_PHASES + phase), 0, 0 };
	}

	RotorPicture t = TailRotorPicture(s.helicopter, look, hull, tail ? UINT16(tail->SubregionCount() / 32) : 0);
	p.tail.vo = tail;
	if (t.smeared && tail_smeared)
	{
		t = TailRotorPicture(s.helicopter, look, hull, UINT16(tail_smeared->SubregionCount() / 32));
		p.tail.vo = tail_smeared;
	}
	p.tail.frame    = t.frame;
	p.tail_in_front = hull <= 7 || hull >= 25; // it flies away from the viewer
	return p;
}


// A rectangle around all that is drawn of a helicopter; it may begin left of the
// screen or above it (an SGPRect has no negative numbers)
struct HelicopterArea
{
	INT32 left   = INT32_MAX;
	INT32 top    = INT32_MAX;
	INT32 right  = INT32_MIN;
	INT32 bottom = INT32_MIN;

	void Add(INT32 const x, INT32 const y, INT32 const w, INT32 const h)
	{
		left   = std::min(left, x);
		top    = std::min(top, y);
		right  = std::max(right, x + w);
		bottom = std::max(bottom, y + h);
	}

	void Add(HelicopterPictures::Layer const& l, INT32 const x, INT32 const y)
	{
		ETRLEObject const& e = l.vo->SubregionProperties(l.frame);
		Add(x + l.dx + e.sOffsetX, y + l.dy + e.sOffsetY, e.usWidth, e.usHeight);
	}

	// the dirty pass: the next frame puts back what is there now
	void Register(BackgroundFlags const flags) const
	{
		INT32 const end = std::min<INT32>(bottom, WorldLayerBottom());
		if (right <= left || end <= top) return;
		RegisterBackgroundRect(flags, INT16(left), INT16(top), INT16(right - left), INT16(end - top));
	}

	bool OnScreen() const
	{
		return left < gClippingRect.iRight && right > gClippingRect.iLeft &&
			top < gClippingRect.iBottom && bottom > gClippingRect.iTop;
	}
};


// Where the sun puts the shadow of a thing, from the ground right under it, for each
// pixel of its height: the rendered shadows' sun (tools/blender/render_tank_32.py,
// render.json "shadow_vector" for a metre, 24.4949 pixels)
constexpr double SUN_SHADOW_X = -9 / 24.4949;
constexpr double SUN_SHADOW_Y =  1 / 24.4949;


// A helicopter's shadow: the hull's and the guns' pictures and the main rotors' as
// dark as it is dense in the picture it shows now, no darker where both lie. x, y:
// the hull's anchor on the screen; flight: its height above the ground in pixels,
// which moves the shadow along the sun's rays. On the ground (z) it lies only where
// nothing in front of the helicopter does, else on everything below. It writes no Z.
static void RenderHelicopterShadow(HelicopterPictures const& p, INT32 const x, INT32 const y, INT32 const flight,
	UINT32 const uiFlags, BackgroundFlags const uiDirtyFlags, UINT16 const* const z, UINT16 const sZLevel,
	UINT16* const pDestBuf, UINT32 const uiDestPitchBYTES)
{
	auto const shadow_x = [x](INT32 const height) { return x + INT32(std::lround(height * SUN_SHADOW_X)); };
	auto const shadow_y = [y](INT32 const height) { return y + height + INT32(std::lround(height * SUN_SHADOW_Y)); };

	HelicopterArea area;
	VehicleShadowMask const* const hull = p.shadow;
	if (hull) area.Add(shadow_x(flight) + hull->x, shadow_y(flight) + hull->y, hull->w, hull->h);
	// what else throws one, and its height above the ground
	struct { HelicopterPictures::Layer const* layer; INT32 height; } const others[] =
	{
		{ &p.side_gun_shadows[0], flight },
		{ &p.side_gun_shadows[1], flight },
		{ &p.weapon_shadow,       flight },
		{ &p.rotor,               flight + p.hub_height },
		{ &p.rear_rotor,          flight + p.rear_hub_height },
		{ &p.film_shadows[0],     flight },
		{ &p.film_shadows[1],     flight },
		{ &p.film_shadows[2],     flight },
		{ &p.film_shadows[3],     flight },
		{ &p.film_shadows[4],     flight },
		{ &p.film_shadows[5],     flight },
	};
	static_assert(std::size(decltype(p.film_shadows){}) == 6);
	for (auto const& o : others)
	{
		if (o.layer->vo && o.layer->frame < o.layer->vo->SubregionCount()) area.Add(*o.layer, shadow_x(o.height), shadow_y(o.height));
	}

	if (uiFlags & TILES_DIRTY)
	{
		area.Register(uiDirtyFlags);
		return;
	}
	if (!area.OnScreen()) return;

	static std::vector<UINT8> shares; // of the full shadow, for each of the area's pixels
	INT32 const w = area.right - area.left;
	INT32 const h = area.bottom - area.top;
	shares.assign(size_t(w) * h, 0);
	auto const row = [&](INT32 const sx, INT32 const sy) { return &shares[size_t(sy - area.top) * w + (sx - area.left)]; };
	if (hull)
	{
		for (INT32 i = 0; i != hull->h; ++i)
		{
			UINT8 const* const src = &hull->px[size_t(i) * hull->w];
			UINT8*       const dst = row(shadow_x(flight) + hull->x, shadow_y(flight) + hull->y + i);
			for (INT32 k = 0; k != hull->w; ++k) dst[k] = src[k] ? 255 : 0;
		}
	}
	for (auto const& o : others)
	{
		RotorShadowMask const* const m = GetRotorShadowMask(o.layer->vo, o.layer->frame);
		if (!m) continue;
		for (INT32 i = 0; i != m->h; ++i)
		{
			UINT8 const* const src = &m->share[size_t(i) * m->w];
			UINT8*       const dst = row(shadow_x(o.height) + o.layer->dx + m->x, shadow_y(o.height) + o.layer->dy + m->y + i);
			for (INT32 k = 0; k != m->w; ++k) dst[k] = std::max(dst[k], src[k]);
		}
	}
	Blt16BPPBufferSoftShadow(pDestBuf, uiDestPitchBYTES, z, sZLevel, shares.data(), w, h, area.left, area.top, &gClippingRect);
}


// What of a helicopter hides a man, each at dx, dy on the screen (no picture: nothing): its hull
// and its near clamshell door
using HelicopterCovers = std::array<HelicopterPictures::Layer, 2>;


// A man beside or in a helicopter; z: not where something nearer than sZLevel is, NULL: over everything
static void DrawManBehindHull(UINT16* const buf, UINT32 const pitch, UINT16* const z, UINT16 const sZLevel, SOLDIERTYPE const& man,
	SGPVObject* const vo, UINT16 const frame, INT32 const x_, INT32 const y_, UINT8 const shade_level, SGPRect clip, HelicopterCovers const& covers)
{
	// what is there now comes back where the hull hides him
	std::vector<UINT16> behind;
	ETRLEObject const& e = vo->SubregionProperties(frame);
	INT32 const x0 = std::max<INT32>(clip.iLeft, x_ + e.sOffsetX), x1 = std::min<INT32>(clip.iRight,  x_ + e.sOffsetX + e.usWidth);
	INT32 const y0 = std::max<INT32>(clip.iTop,  y_ + e.sOffsetY), y1 = std::min<INT32>(clip.iBottom, y_ + e.sOffsetY + e.usHeight);
	if ((covers[0].vo || covers[1].vo) && x0 < x1)
	{
		for (INT32 y = y0; y < y1; ++y) behind.insert(behind.end(), &buf[y * (pitch / 2) + x0], &buf[y * (pitch / 2) + x1]);
	}
	if (vo->IsRGBA())
	{
		Blt32BPPDataTo16BPPBufferShadeZ(buf, pitch, z, sZLevel, vo, x_, y_, frame, &clip, man.rgbaShades[shade_level], &man.rgbaRecolour, false, false, false);
	}
	else if (z)
	{
		Blt8BPPDataTo16BPPBufferTransShadowZNBClip(buf, pitch, z, sZLevel, vo, x_, y_, frame, &clip, man.pShades[shade_level]);
	}
	else
	{
		Blt8BPPDataTo16BPPBufferTransShadowClip(buf, pitch, vo, x_, y_, frame, &clip, man.pShades[shade_level]);
	}
	if (behind.empty()) return;
	for (HelicopterPictures::Layer const& l : covers)
	{
		RotorShadowMask const* const m = GetRotorShadowMask(l.vo, l.frame);
		if (!m) continue;
		for (INT32 y = std::max<INT32>(y0, l.dy + m->y); y < std::min<INT32>(y1, l.dy + m->y + m->h); ++y)
		{
			for (INT32 x = std::max<INT32>(x0, l.dx + m->x); x < std::min<INT32>(x1, l.dx + m->x + m->w); ++x)
			{
				if (m->share[size_t(y - l.dy - m->y) * m->w + (x - l.dx - m->x)] < 128) continue;
				buf[y * (pitch / 2) + x] = behind[size_t(y - y0) * (x1 - x0) + (x - x0)];
			}
		}
	}
}


// Those who walk out over the ramp (docs/mh-47e-chinook-pipeline-plan.md, G4): they are not on
// the map yet, their pictures go along the ramp; those just off it on a roof, too, as they
// stand there. x, y: the hull's anchor on the screen; the farthest first.
class HelicopterWalkersPicture
{
	public:
		HelicopterWalkersPicture(SOLDIERTYPE const& s, HelicopterPictures const& p, INT32 const x, INT32 const y) :
			covers_{ { { p.ramp_hull.vo, p.ramp_hull.frame, INT16(x), INT16(y) },
				{ p.ramp_door_near.vo, p.ramp_door_near.frame, INT16(x), INT16(y) } } }
		{
			UINT8 const node = s.pLevelNode ? s.pLevelNode->ubShadeLevel : DEFAULT_SHADE_LEVEL;
			for (size_t i = 0; i != p.walkers.size(); ++i)
			{
				HelicopterDropView::Walker const& w = p.drop.walkers[i];
				Man m{ const_cast<SOLDIERTYPE*>(w.man), NULL, 0, x + p.walkers[i].dx, y + p.walkers[i].dy, CharacterShadeLevel(node, false), w.off };
				if (w.off)
				{
					// (on the ground he is drawn as everybody)
					if (m.man->bLevel == 0 || !m.man->pLevelNode) continue;
					UINT16 const surface = GetSoldierAnimationSurface(m.man);
					if (surface == INVALID_ANIMATION_SURFACE) continue;
					m.vo    = gAnimSurfaceDatabase[surface].hVideoObject;
					m.frame = m.man->usAniFrame;
					m.shade = CharacterShadeLevel(m.man->pLevelNode->ubShadeLevel, false);
					float dx, dy;
					FloatFromCellToScreenCoordinates(m.man->dXPos - s.dXPos, m.man->dYPos - s.dYPos, &dx, &dy);
					m.x = x + INT32(std::lround(dx));
					m.y = y + INT32(std::lround(dy)) + s.sHeightAdjustment + gpWorldLevelData[s.sGridNo].sHeight -
						m.man->sHeightAdjustment - gpWorldLevelData[m.man->sGridNo].sHeight;
				}
				else
				{
					UINT16 const surface = LoadSoldierAnimationSurface(*m.man, WALKING);
					if (surface == INVALID_ANIMATION_SURFACE) continue;
					AnimationSurfaceType const& a = gAnimSurfaceDatabase[surface];
					if (a.uiNumFramesPerDir == 0 || a.uiNumDirections != 8) continue;
					UINT8 const direction = OppositeDirection(HelicopterGameDirection(s.ubHiResDirection));
					m.vo    = a.hVideoObject;
					m.frame = UINT16(UINT32(w.cells / WALK_CELLS_A_FRAME) % a.uiNumFramesPerDir + a.uiNumFramesPerDir * OneCDirection(direction));
				}
				if (m.vo && m.frame < m.vo->SubregionCount()) men_.push_back(m);
			}
			std::stable_sort(men_.begin(), men_.end(), [](Man const& a, Man const& b) { return a.y < b.y; });
		}

		void AddTo(HelicopterArea& area) const
		{
			for (Man const& m : men_)
			{
				ETRLEObject const& e = m.vo->SubregionProperties(m.frame);
				area.Add(m.x + e.sOffsetX, m.y + e.sOffsetY, e.usWidth, e.usHeight);
			}
		}

		void Draw(UINT16* const buf, UINT32 const pitch, UINT16* const z = NULL, UINT16 const sZLevel = 0) const
		{
			for (Man const& m : men_)
			{
				DrawManBehindHull(buf, pitch, z, sZLevel, *m.man, m.vo, m.frame, m.x, m.y, m.shade, gClippingRect,
					m.off ? HelicopterCovers{} : covers_);
			}
		}

	private:
		static constexpr double WALK_CELLS_A_FRAME = 1.6; // the animation WALKING
		struct Man
		{
			SOLDIERTYPE* man;
			SGPVObject*  vo;
			UINT16       frame;
			INT32        x, y;
			UINT8        shade;
			bool         off;
		};
		std::vector<Man>          men_;
		HelicopterCovers          covers_;
};


// Out of an open sliding door or down a ramp: a rope from its hook, and the man in the
// doorway or on the ramp and then on the rope. His animation's rope ends lower than the winch: the rest is a line.
class HelicopterRopePicture
{
	public:
		// x, y: the hull's anchor on the screen
		HelicopterRopePicture(SOLDIERTYPE const& s, HelicopterLook const& look, HelicopterPictures const& p, size_t const rope, INT32 const x, INT32 const y) :
			hook_x_{ x + p.hooks[rope].dx }, hook_y_{ y + p.hooks[rope].dy }, to_x_{ hook_x_ }, to_y_{ hook_y_ + INT32(std::lround(p.drop.ropes[rope].out)) }
		{
			SOLDIERTYPE const* const man = p.drop.ropes[rope].man;
			if (!man || !man->pLevelNode) return;
			UINT16 const surface = GetSoldierAnimationSurface(man);
			if (surface == INVALID_ANIMATION_SURFACE) return;
			vo_ = gAnimSurfaceDatabase[surface].hVideoObject;
			if (!vo_ || man->usAniFrame >= vo_->SubregionCount()) { vo_ = NULL; return; }
			man_   = man;
			frame_ = man->usAniFrame;
			if (frame_ < HELI_ROPE_FIRST_FRAME)
			{
				if (p.ramp.vo) OnTheRamp(s, look, p, x, y);
				else           InTheDoorway(s, look);
				return;
			}

			float dx, dy;
			FloatFromCellToScreenCoordinates(man->dXPos - s.dXPos, man->dYPos - s.dYPos, &dx, &dy);
			x_ = x + INT32(std::lround(dx));
			y_ = y + INT32(std::lround(dy)) + s.sHeightAdjustment + gpWorldLevelData[s.sGridNo].sHeight -
				man->sHeightAdjustment - gpWorldLevelData[man->sGridNo].sHeight;
			ETRLEObject const& e = vo_->SubregionProperties(frame_);
			y_ -= HelicopterRopeRise(frame_, y_ + e.sOffsetY - hook_y_);
			// to the upper end of the rope in his picture
			to_y_ = y_ + e.sOffsetY;
			to_x_ = x_ + RopeTop(e);
		}

		void AddTo(HelicopterArea& area) const
		{
			if (to_y_ > hook_y_) area.Add(std::min(hook_x_, to_x_), hook_y_, std::abs(to_x_ - hook_x_) + 1, to_y_ - hook_y_ + 1);
			if (!man_) return;
			ETRLEObject const& e = vo_->SubregionProperties(frame_);
			area.Add(x_ + e.sOffsetX, y_ + e.sOffsetY, e.usWidth, e.usHeight);
		}

		INT32 HookY() const { return hook_y_; }

		void Draw(UINT16* const buf, UINT32 const pitch) const
		{
			UINT16 const* shades = NULL;
			UINT8 level = 0;
			if (man_)
			{
				level  = CharacterShadeLevel(man_->pLevelNode->ubShadeLevel, false);
				shades = man_->pShades[level];
			}
			UINT16 const colour = shades && !vo_->IsRGBA() ? shades[ROPE_COLOUR] : Get16BPPColor(FROMRGB(56, 56, 56));
			for (INT32 y = hook_y_; y < to_y_; ++y)
			{
				INT32 const x = hook_x_ + (to_x_ - hook_x_) * (y - hook_y_) / (to_y_ - hook_y_);
				if (x < gClippingRect.iLeft || gClippingRect.iRight <= x || y < gClippingRect.iTop || gClippingRect.iBottom <= y) continue;
				buf[y * (pitch / 2) + x] = colour;
			}
			if (!man_) return;

			SGPRect clip = gClippingRect;
			if (frame_ != man_->usAniFrame)
			{
				INT32 const left   = std::max<INT32>(clip.iLeft,   left_);
				INT32 const top    = std::max<INT32>(clip.iTop,    top_);
				INT32 const right  = std::min<INT32>(clip.iRight,  right_);
				INT32 const bottom = std::min<INT32>(clip.iBottom, bottom_);
				if (left >= right || top >= bottom) return;
				clip.iLeft   = UINT16(left);
				clip.iTop    = UINT16(top);
				clip.iRight  = UINT16(right);
				clip.iBottom = UINT16(bottom);
			}
			// (under its tail the hull hides him)
			DrawManBehindHull(buf, pitch, NULL, 0, *man_, vo_, frame_, x_, y_, level, clip, HelicopterCovers{ { hull_ } });
		}

	private:
		static constexpr UINT8  ROPE_COLOUR   = 200; // of the soldiers' palettes
		static constexpr UINT16 CROUCHES      = 69;  // his picture in the doorway: the animation's last, ...
		static constexpr INT32  CROUCHES_LEFT = -9;  // ... from here on; its rope is left of that
		static constexpr UINT16 COMES_FRAMES  = 9;   // he comes from behind the open door

		// the column of the picture's topmost pixels: the rope
		INT32 RopeTop(ETRLEObject const& e) const
		{
			if (vo_->IsRGBA()) return e.sOffsetX + e.usWidth / 2;
			for (UINT16 i = 0; i != e.usWidth; ++i)
			{
				if (vo_->GetETRLEPixelValue(frame_, i, 0) != 0) return e.sOffsetX + i;
			}
			return e.sOffsetX;
		}

		void InTheDoorway(SOLDIERTYPE const& s, HelicopterLook const& look)
		{
			UINT16 const f = frame_;
			frame_ = std::min<UINT16>(CROUCHES, UINT16(vo_->SubregionCount() - 1));
			// a metre along the hull across the screen and a metre up
			double const upm    = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects.units_per_metre;
			double const along  = upm * 4 * std::sqrt(0.5) * (s.ubHiResDirection == look.drop_directions[0] ? 1 : -1);
			double const up     = upm / 10 * 24.4949;
			INT32  const back   = hook_x_ - INT32(std::lround(look.doorway.back  * along));
			INT32  const front  = hook_x_ + INT32(std::lround(look.doorway.front * along));
			left_   = std::min(back, front);
			right_  = std::max(back, front);
			top_    = hook_y_ - INT32(std::lround(look.doorway.up   * up));
			bottom_ = hook_y_ + INT32(std::lround(look.doorway.down * up));
			// from behind the door to a third of the doorway
			double const come = std::min(1.0, double(f) / COMES_FRAMES);
			x_ = INT32(std::lround(back + (front - back) * (1.05 * come - 0.7))) - 5;
			y_ = bottom_ - 5;
			left_ = std::max(left_, x_ + CROUCHES_LEFT);
		}

		// he comes along the ramp to its end, under the hook
		void OnTheRamp(SOLDIERTYPE const& s, HelicopterLook const& look, HelicopterPictures const& p, INT32 const x, INT32 const y)
		{
			double const come = std::min(1.0, double(frame_) / COMES_FRAMES);
			frame_ = std::min<UINT16>(CROUCHES, UINT16(vo_->SubregionCount() - 1));
			double const upm = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType)->effects.units_per_metre;
			double dx, dy;
			INT16  up;
			VehiclePointPlace(VehiclePoint{ look.doorway.front * (1 - come), 0, 0 }, s.ubHiResDirection, upm, dx, dy, up);
			x_ = hook_x_ + INT32(std::lround(2 * (dx - dy)));
			y_ = hook_y_ + INT32(std::lround(dx + dy + look.doorway.down * upm / 10 * 24.4949));
			// (without the rope in that picture)
			left_   = x_ + CROUCHES_LEFT;
			top_    = y_ - 200;
			right_  = x_ + 200;
			bottom_ = y_ + 200;
			hull_   = { p.ramp_hull.vo, p.ramp_hull.frame, INT16(x), INT16(y) };
		}

		INT32 hook_x_, hook_y_;
		INT32 to_x_, to_y_; // the lower end of the line
		SOLDIERTYPE const* man_ = NULL;
		SGPVObject*        vo_  = NULL;
		UINT16 frame_ = 0;
		INT32  x_ = 0, y_ = 0; // his picture's anchor
		INT32  left_ = 0, top_ = 0, right_ = 0, bottom_ = 0; // the doorway
		HelicopterPictures::Layer hull_{}; // on the ramp: what hides him, at dx, dy on the screen
};


// Over everything (RENDER_DYNAMIC_ROTORS, RENDER_DYNAMIC_AIR). In the air: the whole helicopter, its shadow
// on all that lies below, then its layers from the lowest to the highest. On the
// ground, where it is drawn among the other things: only its main rotors, which turn
// over the heads of those beside it, and the pylon between the two.
static void RenderHelicopterAir(SOLDIERTYPE const& s, HelicopterPictures const& p, INT32 const x, INT32 const y,
	UINT32 const uiFlags, BackgroundFlags const uiDirtyFlags, UINT16 const* const pShadeTable, RGBAShade const* const pRGBAShade,
	UINT16* const pDestBuf, UINT32 const uiDestPitchBYTES)
{
	bool const in_air = HelicopterDrawnInAir(s);
	if (in_air) RenderHelicopterShadow(p, x, y, s.sHeightAdjustment, uiFlags, uiDirtyFlags, NULL, 0, pDestBuf, uiDestPitchBYTES);

	HelicopterPictures::Layer const* layers[29 + AEROPLANE_WEAPONS + 1];
	size_t before_rotor = 0; // after so many of them the ropes
	size_t n = 0;
	auto const add = [&](HelicopterPictures::Layer const& l)
	{
		if (l.vo && l.frame < l.vo->SubregionCount()) layers[n++] = &l;
	};
	if (in_air)
	{
		auto const side_guns = [&](bool const over_hull)
		{
			for (size_t i = 0; i != std::size(p.side_guns); ++i)
			{
				if (p.side_gun_over_hull[i] != over_hull) continue;
				add(p.side_guns[i]);
				add(p.side_flashes[i]);
			}
		};
		side_guns(false);
		add(p.gun);
		if (!p.flash_over_hull) add(p.flash);
		for (HelicopterPictures::Layer const* const l : { &p.hull, &p.doors, &p.wheels, &p.film_parts, &p.lamps }) add(*l);
		if (!p.ramp_doors_move) add(p.ramp_door_far);
		for (HelicopterPictures::Layer const* const l : { &p.ramp, &p.ramp_extensions, &p.ramp_crew }) add(*l);
		if (p.ramp_doors_move) add(p.ramp_door_far);
		add(p.ramp_door_near);
		side_guns(true);
		if (!p.launch_over_missiles) add(p.launch);
		add(p.missiles);
		for (HelicopterPictures::Layer const& l : p.weapons) add(l);
		add(p.nozzles);
		if (p.launch_over_missiles) add(p.launch);
		if (p.flash_over_hull) add(p.flash);
		if (!p.tail_in_front) add(p.tail);
		before_rotor = n;
	}
	add(p.rotor);
	add(p.pylon);
	add(p.rear_rotor);
	if (in_air && p.tail_in_front) add(p.tail);

	std::vector<HelicopterRopePicture> ropes;
	if (HelicopterLook const* const look = in_air && (p.doors.vo || p.ramp.vo) ? HelicopterLookOf(s) : NULL)
	{
		for (size_t i = 0; i != look->rope_points.size(); ++i) ropes.emplace_back(s, *look, p, i, x, y);
		// (the farthest first)
		std::stable_sort(ropes.begin(), ropes.end(), [](HelicopterRopePicture const& a, HelicopterRopePicture const& b) { return a.HookY() < b.HookY(); });
	}

	std::optional<HelicopterWalkersPicture> walkers;
	if (in_air && !p.walkers.empty()) walkers.emplace(s, p, x, y);

	if (uiFlags & TILES_DIRTY)
	{
		HelicopterArea area;
		for (size_t i = 0; i != n; ++i) area.Add(*layers[i], x, y);
		if (walkers) walkers->AddTo(area);
		for (HelicopterRopePicture const& r : ropes) r.AddTo(area);
		area.Register(uiDirtyFlags);
		return;
	}
	auto const draw_ropes = [&]
	{
		for (HelicopterRopePicture const& r : ropes) r.Draw(pDestBuf, uiDestPitchBYTES);
		if (walkers) walkers->Draw(pDestBuf, uiDestPitchBYTES);
	};
	for (size_t i = 0; i != n; ++i)
	{
		if (i == before_rotor) draw_ropes();
		HelicopterPictures::Layer const& l = *layers[i];
		bool const shines = &l == &p.lamps || &l == &p.flash || &l == &p.launch || &l == &p.nozzles || &l == &p.side_flashes[0] || &l == &p.side_flashes[1]; // (not shaded)
		if (l.vo->IsRGBA())
		{
			RGBAShade const& shade = pRGBAShade && !shines ? *pRGBAShade : RGBA_SHADE_NONE;
			Blt32BPPDataTo16BPPBufferShadeZ(pDestBuf, uiDestPitchBYTES, NULL, 0, l.vo, x + l.dx, y + l.dy, l.frame, &gClippingRect, shade, NULL, false, false, false, true);
		}
		else
		{
			Blt8BPPDataTo16BPPBufferTransShadowClip(pDestBuf, uiDestPitchBYTES, l.vo, x + l.dx, y + l.dy, l.frame, &gClippingRect, shines ? l.vo->CurrentShade() : pShadeTable);
		}
	}
	if (before_rotor == n) draw_ropes();
}


class RenderTiles
{
	struct RenderFXType
	{
		RenderLayerFlags renderFlags;
		bool fDynamic;
		bool fZWrite;
		bool fZBlitter;
		bool fShadowBlitter;
		bool fLinkedListDirection;
		bool fMerc;
		bool fObscured;
		MAP_ELEMENT::NodeIndex startIndex;
	};

	static constexpr RenderFXType RenderFX[]
	{
		//                            Dynamc ZWrite ZBlit  Shadow LLDir  Merc   Obscrd
		{ TILES_STATIC_LAND,          false, false, false, false, false, false, false, MAP_ELEMENT::LAND_START_INDEX    },
		{ TILES_STATIC_OBJECTS,       false, true,  true,  false, true,  false, false, MAP_ELEMENT::OBJECT_START_INDEX  },
		{ TILES_STATIC_SHADOWS,       false, true,  true,  true,  true,  false, false, MAP_ELEMENT::SHADOW_START_INDEX  },
		{ TILES_STATIC_STRUCTURES,    false, true,  true,  false, true,  false, true , MAP_ELEMENT::STRUCT_START_INDEX  },
		{ TILES_STATIC_ROOF,          false, true,  true,  false, true,  false, false, MAP_ELEMENT::ROOF_START_INDEX    },
		{ TILES_STATIC_ONROOF,        false, true,  true,  false, true,  false, true , MAP_ELEMENT::ONROOF_START_INDEX  },
		{ TILES_STATIC_TOPMOST,       false, true,  true,  false, true,  false, false, MAP_ELEMENT::TOPMOST_START_INDEX },
		{ TILES_DYNAMIC_LAND,         true,  false, true,  false, false, false, false, MAP_ELEMENT::LAND_START_INDEX    },
		{ TILES_DYNAMIC_OBJECTS,      true,  false, true,  false, true,  false, false, MAP_ELEMENT::OBJECT_START_INDEX  },
		{ TILES_DYNAMIC_SHADOWS,      true,  false, false, true,  true,  false, false, MAP_ELEMENT::SHADOW_START_INDEX  },
		{ TILES_DYNAMIC_STRUCT_MERCS, true,  false, true,  false, true,  true,  false, MAP_ELEMENT::MERC_START_INDEX    },
		{ TILES_DYNAMIC_MERCS,        true,  false, true,  false, true,  true,  false, MAP_ELEMENT::MERC_START_INDEX    },
		{ TILES_DYNAMIC_STRUCTURES,   true,  false, true,  false, true,  false, false, MAP_ELEMENT::STRUCT_START_INDEX  },
		{ TILES_DYNAMIC_ROOF,         true,  false, true,  false, true,  false, false, MAP_ELEMENT::ROOF_START_INDEX    },
		{ TILES_DYNAMIC_HIGHMERCS,    true,  false, true,  false, true,  true,  false, MAP_ELEMENT::MERC_START_INDEX    },
		{ TILES_DYNAMIC_ONROOF,       true,  false, true,  false, true,  false, false, MAP_ELEMENT::ONROOF_START_INDEX  },
		{ TILES_DYNAMIC_AIR,          true,  false, false, false, true,  true,  false, MAP_ELEMENT::MERC_START_INDEX    },
		{ TILES_DYNAMIC_AIR,          true,  false, false, false, true,  true,  false, MAP_ELEMENT::MERC_START_INDEX    },
		{ TILES_DYNAMIC_TOPMOST,      true,  false, true,  false, true,  false, false, MAP_ELEMENT::TOPMOST_START_INDEX }
	};
	static_assert(std::size(RenderFX) == NUM_RENDER_FX_TYPES);

	static constexpr INT8 MAX_RENDERED_ITEMS{ 2 };

	INT32 iStartPointX_M;
	INT32 iStartPointY_M;
	INT32 iStartPointX_S;
	INT32 iStartPointY_S;
	INT32 iEndXS;
	INT32 iEndYS;

public:
	constexpr RenderTiles(INT32 iStartPointX_M_, INT32 iStartPointY_M_,
	                      INT32 iStartPointX_S_, INT32 iStartPointY_S_,
	                      INT32 iEndXS_,         INT32 iEndYS_)	noexcept :
		iStartPointX_M{ iStartPointX_M_ },
		iStartPointY_M{ iStartPointY_M_ },
		iStartPointX_S{ iStartPointX_S_ },
		iStartPointY_S{ iStartPointY_S_ },
		iEndXS{ iEndXS_ },
		iEndYS{ iEndYS_ }
	{
	}

	template<typename... TArgs>
	void operator()(RenderTilesFlags uiFlags, TArgs... layerIDs) const
	{
		std::initializer_list<RenderLayerID> layers{ layerIDs... };
		Render(uiFlags, layers.size(), std::data(layers));
	}


private: void Render(RenderTilesFlags const uiFlags, size_t const ubNumLevels, RenderLayerID const * const psLevelIDs) const
{
	HVOBJECT hVObject = NULL; // XXX HACK000E
	BOOLEAN fPixelate = FALSE;
	INT16 sMultiTransShadowZBlitterIndex = -1;

	INT16 sZOffsetX = -1;
	INT16 sZOffsetY = -1;
	const ROTTING_CORPSE* pCorpse = NULL;
	UINT32 uiTileElemFlags = 0;

	UINT16          usImageIndex = 0;
	INT16           sZLevel      = 0;
	BackgroundFlags uiDirtyFlags = BGND_FLAG_NONE;
	UINT16 const*   pShadeTable  = 0;
	RGBAShade const* pRGBAShade  = 0; // the same shade for full colour soldiers
	RGBARecolour const* pRGBARecolour = 0; // their colours, see RGBARecolour
	HelicopterPictures heli{}; // a 3D helicopter's, see helicopter below

	INT32 iAnchorPosX_M = iStartPointX_M;
	INT32 iAnchorPosY_M = iStartPointY_M;
	INT32 iAnchorPosX_S = iStartPointX_S;
	INT32 iAnchorPosY_S = iStartPointY_S;

	UINT32                uiDestPitchBYTES = 0;
	UINT16*               pDestBuf         = 0;
	SGPVSurface::Lockable lock;
	if  (!(uiFlags & TILES_DIRTY))
	{
		lock.Lock(WorldTarget());
		pDestBuf         = lock.Buffer<UINT16>();
		uiDestPitchBYTES = lock.Pitch();
	}

	bool check_for_mouse_detections = false;
	if (uiFlags & TILES_DYNAMIC_CHECKFOR_INT_TILE &&
			ShouldCheckForMouseDetections())
	{
		BeginCurInteractiveTileCheck();
		// If we are in edit mode, don't do this
		check_for_mouse_detections = !gfEditMode;
	}

	INT8 bXOddFlag = 0;
	do
	{
		static INT32 iTileMapPos[500];

		{
			INT32 iTempPosX_M = iAnchorPosX_M;
			INT32 iTempPosY_M = iAnchorPosY_M;
			INT32 iTempPosX_S = iAnchorPosX_S;
			UINT32 uiMapPosIndex = 0;

			// Build tile index list. The view's corners reach over the map's edges: a place
			// there is kept as -1 - the nearest tile of the map, whose full ground picture
			// goes on (nothing else is drawn there)
			do
			{
				INT32 const iMapX = std::clamp<INT32>(iTempPosX_M, 0, WORLD_COLS - 1);
				INT32 const iMapY = std::clamp<INT32>(iTempPosY_M, 0, WORLD_ROWS - 1);
				INT32 const iTile = FASTMAPROWCOLTOPOS(iMapY, iMapX);
				iTileMapPos[uiMapPosIndex] = iMapX == iTempPosX_M && iMapY == iTempPosY_M ? iTile : -1 - iTile;

				iTempPosX_S += 40;
				iTempPosX_M++;
				iTempPosY_M--;

				uiMapPosIndex++;
			}
			while (iTempPosX_S < iEndXS);
		}

		for (UINT32 cnt = 0; cnt < ubNumLevels; cnt++)
		{
			RenderFXType const& RenderingFX{ RenderFX[psLevelIDs[cnt]] };
			RenderLayerFlags const uiRowFlags{ RenderingFX.renderFlags };
			bool const fDynamic{ RenderingFX.fDynamic };

			if (uiRowFlags & TILES_ALL_DYNAMICS && !(uiLayerUsedFlags & uiRowFlags) && !(uiFlags & TILES_DYNAMIC_CHECKFOR_INT_TILE)) continue;

			INT32 iTempPosX_M = iAnchorPosX_M;
			INT32 iTempPosY_M = iAnchorPosY_M;
			INT32 iTempPosX_S = iAnchorPosX_S;
			INT32 iTempPosY_S = iAnchorPosY_S;
			UINT32 uiMapPosIndex = 0;

			if (bXOddFlag) iTempPosX_S += 20;

			do
			{
				INT32 const iMapPos = iTileMapPos[uiMapPosIndex];
				bool const fBeyondMap = iMapPos < 0;
				const UINT32 uiTileIndex = fBeyondMap && psLevelIDs[cnt] == RENDER_STATIC_LAND ? -1 - iMapPos : iMapPos;
				uiMapPosIndex++;

				if (uiTileIndex < GRIDSIZE)
				{
					MAP_ELEMENT const& me = gpWorldLevelData[uiTileIndex];

					/* OK, we're searching through this loop anyway, might as well check
					 * for mouse position over objects. Experimental! */
					if (check_for_mouse_detections && me.pStructHead)
					{
						LogMouseOverInteractiveTile(uiTileIndex);
					}

					if (uiFlags & TILES_BASE && me.sHeight == 0) goto next_tile;

					INT8             n_visible_items = 0;
					ITEM_POOL const* item_pool       = 0;

					for (LEVELNODE * pNode = me.pLevelNodes[RenderingFX.startIndex]; pNode;)
					{
						bool fMerc          = RenderingFX.fMerc;
						bool fZWrite        = RenderingFX.fZWrite;
						bool fZBlitter      = RenderingFX.fZBlitter;
						bool fShadowBlitter = RenderingFX.fShadowBlitter;

						BOOLEAN fMultiZBlitter            = FALSE;
						BOOLEAN fIntensityBlitter         = FALSE;
						BOOLEAN fSaveZ                    = FALSE;
						BOOLEAN fWallTile                 = FALSE;
						BOOLEAN fMultiTransShadowZBlitter = FALSE;
						BOOLEAN fObscuredBlitter          = FALSE;
						UINT32 uiAniTileFlags = 0;
						RGBAShade lit_shade = RGBA_SHADE_NONE; // ANITILE_LIT: the ground's light
						INT16 gsForceSoldierZLevel = 0;

						// a tank drawn as two layers: its turret, drawn after the hull
						// (docs/tank-hull-and-turret-layers-plan.md)
						SGPVObject* turret_vo = NULL;
						UINT16 turret_frame = 0;
						SGPVObject* gun_vo = NULL;    // its elevating gun (docs/m109a6-paladin-pipeline-plan.md, E2)
						UINT16 gun_frame = 0;
						SGPVObject* flash_vo = NULL;
						UINT16 flash_frame = 0;
						SGPVObject* tracks_vo = NULL; // a layered tank's running gear
						UINT16 tracks_frame = 0;
						SGPVObject* steer_vo = NULL; // a truck's steering front wheels
						UINT16 steer_frame = 0;
						SGPVObject* lock_vo = NULL;   // a howitzer's travel lock (E3)
						UINT16 lock_frame = 0;
						bool   lock_folded = false;
						SGPVObject* lamps_vo = NULL;  // its lamps' glow while its headlights burn
						UINT16 lamps_frame = 0;
						SGPVObject* shtora_vo = NULL; // the T-90's Shtora glow over its turret
						UINT16 shtora_frame = 0;
						INT16  turret_dx = 0;
						INT16  turret_dy = 0;
						INT16  layer_x = 0;
						INT16  layer_y = 0;
						// its shadow, drawn before the hull (docs/vehicle-code-shadow-plan.md)
						VehicleShadowMask const* shadow = NULL;
						// a 3D helicopter: heli has its layers and its shadow
						SOLDIERTYPE const* helicopter = NULL;

						const UINT32 uiLevelNodeFlags = pNode->uiFlags;

						//Looking up height every time here is alot better than doing it above!
						INT16 const sTileHeight = uiFlags & TILES_BASE ? 0 : me.sHeight;

						INT16 sModifiedTileHeight = (sTileHeight / 80 - 1) * 80;
						if (sModifiedTileHeight < 0) sModifiedTileHeight = 0;

						BOOLEAN fRenderTile = TRUE;
						if (!(uiLevelNodeFlags & LEVELNODE_REVEAL))
						{
							fPixelate = FALSE;
						}
						else if (fDynamic)
						{
							fPixelate = TRUE;
						}
						else
						{
							fRenderTile = FALSE;
						}

						// non-type specific setup
						INT16 sXPos = iTempPosX_S;
						INT16 sYPos = iTempPosY_S;

						TILE_ELEMENT const* TileElem  = 0;
						// setup for any tile type except mercs
						if (!fMerc)
						{
							if (uiLevelNodeFlags & (LEVELNODE_ROTTINGCORPSE | LEVELNODE_CACHEDANITILE))
							{
								if (fDynamic)
								{
									if (!(uiLevelNodeFlags & LEVELNODE_DYNAMIC) && !(uiLevelNodeFlags & LEVELNODE_LASTDYNAMIC))
									{
										fRenderTile = FALSE;
									}
								}
								else if (uiLevelNodeFlags & LEVELNODE_DYNAMIC)
								{
									fRenderTile = FALSE;
								}
							}
							else
							{
								TileElem =
									uiLevelNodeFlags & LEVELNODE_REVEALTREES ? &gTileDatabase[pNode->usIndex + 2] :
									&gTileDatabase[pNode->usIndex];

								// Handle independent-per-tile animations (i.e.: doors, exploding things, etc.)
								if (fDynamic && uiLevelNodeFlags & LEVELNODE_ANIMATION && pNode->sCurrentFrame != -1)
								{
									Assert(TileElem->pAnimData);
									TileElem = &gTileDatabase[TileElem->pAnimData->pusFrames[pNode->sCurrentFrame]];
								}

								// Set Tile elem flags here!
								uiTileElemFlags = TileElem->uiFlags;

								if (!fPixelate)
								{
									if (fDynamic)
									{
										if (!(uiLevelNodeFlags & LEVELNODE_DYNAMIC) && !(uiLevelNodeFlags & LEVELNODE_LASTDYNAMIC) && !(uiTileElemFlags & DYNAMIC_TILE))
										{
											if (uiTileElemFlags & ANIMATED_TILE)
											{
												Assert(TileElem->pAnimData);
												TileElem        = &gTileDatabase[TileElem->pAnimData->pusFrames[TileElem->pAnimData->bCurrentFrame]];
												uiTileElemFlags = TileElem->uiFlags;
											}
											else
											{
												fRenderTile = FALSE;
											}
										}
									}
									else
									{
										if (uiTileElemFlags & ANIMATED_TILE ||
												((uiTileElemFlags & DYNAMIC_TILE || uiLevelNodeFlags & LEVELNODE_DYNAMIC) && !(uiFlags & TILES_OBSCURED)))
										{
											fRenderTile = FALSE;
										}
									}
								}
							}

							// OK, ATE, CHECK FOR AN OBSCURED TILE AND MAKE SURE IF LEVELNODE IS SET
							// WE DON'T RENDER UNLESS WE HAVE THE RENDER FLAG SET!
							if (RenderingFX.fObscured)
							{
								if (uiFlags & TILES_OBSCURED)
								{
									if (uiLevelNodeFlags & LEVELNODE_SHOW_THROUGH)
									{
										fObscuredBlitter = TRUE;
									}
									else
									{
										// Do not render if we are not on this render loop!
										fRenderTile = FALSE;
									}
								}
								else
								{
									if (uiLevelNodeFlags & LEVELNODE_SHOW_THROUGH)
									{
										fRenderTile = FALSE;
									}
								}
							}

							if (fRenderTile)
							{
								// Set flag to set layer as used
								if (fDynamic || fPixelate)
								{
									uiAdditiveLayerUsedFlags |= uiRowFlags;
								}

								if (uiLevelNodeFlags & LEVELNODE_DYNAMICZ)
								{
									fSaveZ  = TRUE;
									fZWrite = TRUE;
								}

								if (uiLevelNodeFlags & LEVELNODE_CACHEDANITILE)
								{
									ANITILE const& a = *pNode->pAniTile;
									hVObject         = gpTileCache[a.sCachedTileID].pImagery->vo;
									usImageIndex     = a.sCurrentFrame;
									uiAniTileFlags   = a.uiFlags;
									if (uiAniTileFlags & ANITILE_LIT && !(uiAniTileFlags & ANITILE_SHINES))
									{
										// the light of the ground under it (docs/vehicle-particles-plan.md)
										LEVELNODE const* const ground = a.sGridNo != NOWHERE ? gpWorldLevelData[a.sGridNo].pLandHead : NULL;
										lit_shade = LightLevelRGBAShade(ground ? ground->ubShadeLevel : DEFAULT_SHADE_LEVEL);
									}

									float dOffsetX;
									float dOffsetY;
									// Position corpse based on it's float position
									if (uiLevelNodeFlags & LEVELNODE_ROTTINGCORPSE)
									{
										pCorpse     = ROTTING_CORPSE::FromID(a.v.user.uiData);
										pShadeTable = pCorpse->pShades[pNode->ubShadeLevel];
										pRGBAShade  = &pCorpse->rgbaShades[pNode->ubShadeLevel];
										pRGBARecolour = &pCorpse->rgbaRecolour;

										// the 3D Hummer's wreck at the live one's brightness by the hour
										// (docs/hummer-wreck-plan.md, W8)
										double const brightness = CorpseBrightness(pCorpse->def.ubType);
										if (brightness != 1 && pShadeTable)
										{
											static UINT16 wreck_table[256];
											static RGBAShade wreck_rgba;
											DarkenShadeTable(pShadeTable, brightness, wreck_table);
											pShadeTable = wreck_table;
											wreck_rgba = DarkenedRGBAShade(*pRGBAShade, brightness);
											pRGBAShade = &wreck_rgba;
										}

										// OK, if this is a corpse.... stop if not visible
										if (pCorpse->def.bVisible != 1 && !(gTacticalStatus.uiFlags & SHOW_ALL_MERCS)) goto next_prev_node;

										INT16 x;
										INT16 y;
										ConvertGridNoToCenterCellXY(pCorpse->def.sGridNo, &x, &y);
										dOffsetX = x - gsRenderCenterX;
										dOffsetY = y - gsRenderCenterY;
									}
									else
									{
										dOffsetX = a.sRelativeX - gsRenderCenterX;
										dOffsetY = a.sRelativeY - gsRenderCenterY;
									}

									// Calculate guy's position
									float dTempX_S;
									float dTempY_S;
									FloatFromCellToScreenCoordinates(dOffsetX, dOffsetY, &dTempX_S, &dTempY_S);

									sXPos = g_ui.m_tacticalMapCenterX + (INT16)dTempX_S;
									sYPos = g_ui.m_tacticalMapCenterY + (INT16)dTempY_S - sTileHeight;

									// Adjust for offset position on screen
									sXPos -= gsRenderWorldOffsetX;
									sYPos -= gsRenderWorldOffsetY;
								}
								else
								{
									hVObject     = TileElem->hTileSurface;
									usImageIndex = TileElem->usRegionIndex;

									if (TileElem->uiFlags & IGNORE_WORLD_HEIGHT)
									{
										sYPos -= sModifiedTileHeight;
									}
									else if (!(uiLevelNodeFlags & LEVELNODE_IGNOREHEIGHT))
									{
										sYPos -= sTileHeight;
									}

									if (!(uiFlags & TILES_DIRTY))
									{
										// no lamp lights the ground past the map's edge
										hVObject->CurrentShade(fBeyondMap ? pNode->ubNaturalShadeLevel : pNode->ubShadeLevel);
									}
								}


								//ADJUST FOR RELATIVE OFFSETS
								if (uiLevelNodeFlags & LEVELNODE_USERELPOS)
								{
									sXPos += pNode->sRelativeX;
									sYPos += pNode->sRelativeY;
								}

								if (uiLevelNodeFlags & LEVELNODE_USEZ)
								{
									sYPos -= pNode->sRelativeZ;
								}

								//ADJUST FOR ABSOLUTE POSITIONING
								if (uiLevelNodeFlags & LEVELNODE_USEABSOLUTEPOS)
								{
									float dOffsetX = pNode->sRelativeX - gsRenderCenterX;
									float dOffsetY = pNode->sRelativeY - gsRenderCenterY;

									// OK, DONT'T ASK... CONVERSION TO PROPER Y NEEDS THIS...
									dOffsetX -= CELL_Y_SIZE;

									float dTempX_S;
									float dTempY_S;
									FloatFromCellToScreenCoordinates(dOffsetX, dOffsetY, &dTempX_S, &dTempY_S);

									sXPos = g_ui.m_tacticalMapCenterX + (INT16)dTempX_S;
									sYPos = g_ui.m_tacticalMapCenterY + (INT16)dTempY_S;

									// Adjust for offset position on screen
									sXPos -= gsRenderWorldOffsetX;
									sYPos -= gsRenderWorldOffsetY;

									sYPos -= pNode->sRelativeZ;
								}
							}

							// COUNT # OF ITEMS AT THIS LOCATION
							if (uiLevelNodeFlags & LEVELNODE_ITEM)
							{
								// Set item pool for this location.
								item_pool = item_pool ? item_pool->pNext : pNode->pItemPool;
								WORLDITEM const& wi = GetWorldItem(item_pool->iItemIndex);

								/* Limit rendering of items to MAX_RENDERED_ITEMS. Do not render
								 * hidden items either. */
								if (wi.bVisible != VISIBLE             ||
										wi.usFlags & WORLD_ITEM_DONTRENDER ||
										n_visible_items == MAX_RENDERED_ITEMS)
								{
									if (!(gTacticalStatus.uiFlags & SHOW_ALL_ITEMS)) goto next_prev_node;
								}
								++n_visible_items;

								if (wi.bRenderZHeightAboveLevel > 0)
								{
									sYPos -= wi.bRenderZHeightAboveLevel;
								}
							}

							// If render tile is false...
							if (!fRenderTile) goto next_prev_node;
						}

						// specific code for node types on a per-tile basis
						switch (uiRowFlags)
						{
							case TILES_STATIC_LAND:
								goto zlevel_land;

							case TILES_STATIC_OBJECTS:
								// ATE: Modified to use constant z level, as these are same level as land items
								goto zlevel_objects;

							case TILES_STATIC_SHADOWS:
								if (uiLevelNodeFlags & LEVELNODE_EXITGRID)
								{
									fIntensityBlitter = TRUE;
									fShadowBlitter    = FALSE;
								}
								goto zlevel_shadows;

							case TILES_STATIC_STRUCTURES:
								if (TileElem)
								{
									if (TileElem->uiFlags & MULTI_Z_TILE) fMultiZBlitter = TRUE;
									if (TileElem->uiFlags & WALL_TILE)    fWallTile      = TRUE;
								}
								goto zlevel_structures;

							case TILES_STATIC_ROOF:
								// ATE: Added for shadows on roofs
								if (TileElem && TileElem->uiFlags & ROOFSHADOW_TILE)
								{
									fShadowBlitter = TRUE;
								}
								goto zlevel_roof;

							case TILES_STATIC_ONROOF:
								goto zlevel_onroof;

							case TILES_STATIC_TOPMOST:
								goto zlevel_topmost;

							case TILES_DYNAMIC_LAND:
								uiDirtyFlags = BGND_FLAG_SINGLE | BGND_FLAG_ANIMATED;
zlevel_land:
								sZLevel = LAND_Z_LEVEL;
								break;

							case TILES_DYNAMIC_OBJECTS:
								uiDirtyFlags = BGND_FLAG_SINGLE | BGND_FLAG_ANIMATED;
zlevel_objects:
								if (uiTileElemFlags & CLIFFHANG_TILE)
								{
									sZLevel = LAND_Z_LEVEL;
								}
								else if (uiTileElemFlags & OBJECTLAYER_USEZHEIGHT)
								{
									INT16 const world_y = GetMapXYWorldY(iTempPosX_M, iTempPosY_M);
									sZLevel = (world_y * Z_SUBLAYERS) + LAND_Z_LEVEL;
								}
								else
								{
									sZLevel = OBJECT_Z_LEVEL;
								}
								break;

							case TILES_DYNAMIC_SHADOWS:
							{
								uiDirtyFlags = BGND_FLAG_SINGLE | BGND_FLAG_ANIMATED;
zlevel_shadows:
								INT16 const world_y = GetMapXYWorldY(iTempPosX_M, iTempPosY_M);
								sZLevel = std::max(((world_y - 80) * Z_SUBLAYERS) + SHADOW_Z_LEVEL, 0);
								break;
							}

							case TILES_DYNAMIC_STRUCTURES:
							{
								uiDirtyFlags = BGND_FLAG_SINGLE | BGND_FLAG_ANIMATED;
zlevel_structures:
								INT16 world_y = GetMapXYWorldY(iTempPosX_M, iTempPosY_M);
								if (uiLevelNodeFlags & LEVELNODE_ROTTINGCORPSE)
								{
									if (pCorpse->def.usFlags & ROTTING_CORPSE_VEHICLE)
									{
										if (pNode->pStructureData)
										{
											DB_STRUCTURE const& dbs = *pNode->pStructureData->pDBStructureRef->pDBStructure;
											sZOffsetX = dbs.bZTileOffsetX;
											sZOffsetY = dbs.bZTileOffsetY;
										}
										world_y = GetMapXYWorldY(iTempPosX_M + sZOffsetX, iTempPosY_M + sZOffsetY);
										sZLevel = STRUCT_Z_LEVEL;
									}
									else
									{
										sZOffsetX = -1;
										sZOffsetY = -1;
										world_y   = GetMapXYWorldY(iTempPosX_M + sZOffsetX, iTempPosY_M + sZOffsetY);
										world_y  += 20;
										sZLevel   = LAND_Z_LEVEL;
									}
								}
								else if (uiLevelNodeFlags & LEVELNODE_PHYSICSOBJECT)
								{
									world_y += pNode->sRelativeZ;
									sZLevel  = ONROOF_Z_LEVEL;
								}
								else if (uiLevelNodeFlags & LEVELNODE_ITEM)
								{
									WORLDITEM const& wi = GetWorldItem(pNode->pItemPool->iItemIndex);
									if (wi.bRenderZHeightAboveLevel > 0)
									{
										sZLevel  = STRUCT_Z_LEVEL + wi.bRenderZHeightAboveLevel;
									}
									else
									{
										sZLevel = OBJECT_Z_LEVEL;
									}
								}
								else if (uiAniTileFlags & ANITILE_SMOKE_EFFECT)
								{
									sZLevel = OBJECT_Z_LEVEL;
								}
								else if (uiAniTileFlags & ANITILE_LIT)
								{
									// a vehicle's particle: a structure of its tile, its height
									// only in the picture (behind a tank on the tile in front)
									sZLevel = STRUCT_Z_LEVEL;
								}
								else if (uiLevelNodeFlags & LEVELNODE_USEZ)
								{
									if (uiLevelNodeFlags & LEVELNODE_NOZBLITTER)
									{
										world_y += 40;
									}
									else
									{
										world_y += pNode->sRelativeZ;
									}
									sZLevel = ONROOF_Z_LEVEL;
								}
								else
								{
									sZLevel = STRUCT_Z_LEVEL;
								}
								sZLevel += world_y * Z_SUBLAYERS;
								break;
							}

							case TILES_DYNAMIC_ROOF:
							{
								uiDirtyFlags = BGND_FLAG_SINGLE | BGND_FLAG_ANIMATED;
zlevel_roof:
								// Automatically adjust height.
								sYPos -= WALL_HEIGHT;

								INT16 const world_y = WALL_HEIGHT + GetMapXYWorldY(iTempPosX_M, iTempPosY_M);
								sZLevel = (world_y * Z_SUBLAYERS) + ROOF_Z_LEVEL;
								break;
							}

							case TILES_DYNAMIC_ONROOF:
							{
								uiDirtyFlags = BGND_FLAG_SINGLE | BGND_FLAG_ANIMATED;
zlevel_onroof:
								// Automatically adjust height.
								sYPos -= WALL_HEIGHT;

								INT16 world_y = GetMapXYWorldY(iTempPosX_M, iTempPosY_M);
								if (uiLevelNodeFlags & LEVELNODE_ROTTINGCORPSE)
								{
									world_y += WALL_HEIGHT + 40;
								}
								if (uiLevelNodeFlags & LEVELNODE_ROTTINGCORPSE)
								{ // XXX duplicate?
									world_y += WALL_HEIGHT + 40;
								}
								else
								{
									world_y += WALL_HEIGHT;
								}
								sZLevel = (world_y * Z_SUBLAYERS) + ONROOF_Z_LEVEL;
								break;
							}

							case TILES_DYNAMIC_TOPMOST:
								uiDirtyFlags = BGND_FLAG_SINGLE | BGND_FLAG_ANIMATED;
zlevel_topmost:
								sZLevel = TOPMOST_Z_LEVEL;
								break;

							case TILES_DYNAMIC_MERCS:
							case TILES_DYNAMIC_HIGHMERCS:
							case TILES_DYNAMIC_STRUCT_MERCS:
							case TILES_DYNAMIC_AIR:
							{
								SOLDIERTYPE const& s = *pNode->pSoldier;
								if (uiRowFlags == TILES_DYNAMIC_AIR && !IsModelHelicopterBody(s.ubBodyType)) goto next_node;
								if (uiRowFlags == TILES_DYNAMIC_AIR && HelicopterDrawnInAir(s) == (psLevelIDs[cnt] == RENDER_DYNAMIC_ROTORS)) goto next_node;
								if (IsOnHelicopterRope(s)) goto next_node; // drawn with the helicopter
								if (AeroplaneIsNotThereYet(s)) goto next_node; // its landing is still to be seen

								// Set flag to set layer as used
								uiAdditiveLayerUsedFlags |= uiRowFlags;

								switch (uiRowFlags)
								{
									case TILES_DYNAMIC_MERCS:
										// (it takes no tiles then, so it is not multi-tiled: drawn over everything, TILES_DYNAMIC_AIR)
										if (AeroplaneIsOnRunwayFilm(s)) goto next_node;
										// If we are multi-tiled, ignore here
										if (s.uiStatusFlags & SOLDIER_MULTITILE) goto next_node;
										// If we are at a higher level, no not do anything unless we are at the highmerc stage
										if (s.bLevel > 0) goto next_node;
										break;

									case TILES_DYNAMIC_HIGHMERCS:
										// If we are multi-tiled, ignore here
										if (s.uiStatusFlags & SOLDIER_MULTITILE) goto next_node;
										// If we are at a lower level, no not do anything unless we are at the highmerc stage
										if (s.bLevel == 0) goto next_node;
										break;

									case TILES_DYNAMIC_STRUCT_MERCS:
										// If we are not multi-tiled, ignore here
										if (!(s.uiStatusFlags & SOLDIER_MULTITILE))
										{
											// If we are at a low level, no not do anything unless we are at the merc stage
											if (s.bLevel == 0) goto next_node;
										}
										else
										{
											// up in the air it is drawn over everything (TILES_DYNAMIC_AIR)
											if (HelicopterDrawnInAir(s)) goto next_node;

											fSaveZ                    = TRUE;
											fMultiTransShadowZBlitter = TRUE;
											fZBlitter                 = TRUE;

											// ATE: Use one direction for queen!
											sMultiTransShadowZBlitterIndex =
												s.ubBodyType == QUEENMONSTER ? 0 :
												OneCDirection(s.bDirection);
										}
										break;
									default:
										break;
								}

								// IF we are not active, or are a placeholder for multi-tile animations do nothing
								if (!s.bActive || uiLevelNodeFlags & LEVELNODE_MERCPLACEHOLDER) goto next_node;

								// Skip if we cannot see the guy!
								if (s.bLastRenderVisibleValue == -1 && !(gTacticalStatus.uiFlags & SHOW_ALL_MERCS)) goto next_node;
								// ... and everybody while a helicopter landing spot is picked
								if (PlaceChoiceHidesPeople()) goto next_node;

								// Get animation surface....
								UINT16 const usAnimSurface = GetSoldierAnimationSurface(&s);
								if (usAnimSurface == INVALID_ANIMATION_SURFACE) goto next_node;

								// Shade guy always lighter than sceane default!
								UINT8 ubShadeLevel;
								if (s.fBeginFade)
								{
									ubShadeLevel = s.ubFadeLevel;
								}
								else
								{
									// the player's layered tank may take the light of the ground under
									// it (docs/tank-night-darkening.md, mode "light"): not its own
									// node's, which its fake merc light brightens at night
									UINT8 tile_shade = pNode->ubShadeLevel;
									bool const map_light = TankShadedByMapLight(s, usAnimSurface) && s.sGridNo != NOWHERE;
									if (map_light)
									{
										MAP_ELEMENT const& me = gpWorldLevelData[s.sGridNo];
										LEVELNODE const* const ground = s.bLevel > 0 && me.pRoofHead ? me.pRoofHead : me.pLandHead;
										if (ground) tile_shade = UINT8((ground->ubShadeLevel & 0x0f) | (pNode->ubShadeLevel & 0x30));
									}
									ubShadeLevel = CharacterShadeLevel(tile_shade, map_light);
								}
								pShadeTable = s.pShades[ubShadeLevel];
								pRGBAShade  = &s.rgbaShades[ubShadeLevel];
								pRGBARecolour = &s.rgbaRecolour;

								// Position guy based on guy's position
								float const dOffsetX = s.dXPos - gsRenderCenterX;
								float const dOffsetY = s.dYPos - gsRenderCenterY;

								// Calculate guy's position
								float dTempX_S;
								float dTempY_S;
								FloatFromCellToScreenCoordinates(dOffsetX, dOffsetY, &dTempX_S, &dTempY_S);

								sXPos = g_ui.m_tacticalMapCenterX + (INT16)dTempX_S;
								sYPos = g_ui.m_tacticalMapCenterY + (INT16)dTempY_S - sTileHeight;

								// Adjust for offset position on screen
								sXPos -= gsRenderWorldOffsetX;
								sYPos -= gsRenderWorldOffsetY;

								// Adjust for soldier height
								sYPos -= s.sHeightAdjustment;

								// Handle shade stuff....
								if (!s.fBeginFade)
								{
									// Special effect - draw ghost if is seen by a guy in player's team but not current guy
									// ATE: Todo: setup flag for 'bad-guy' - can releive some checks in renderer
									if (!s.bNeutral && s.bSide != OUR_TEAM)
									{
										INT8 bGlowShadeOffset = 0;

										if (gTacticalStatus.ubCurrentTeam == OUR_TEAM)
										{
											// Shade differently depending on visiblity
											if (s.bLastRenderVisibleValue == 0)
											{
												bGlowShadeOffset = 10;
											}

											const SOLDIERTYPE* const sel = GetSelectedMan();
											if (sel                                       &&
													!SeesCurrently(*sel, s)                   &&
													s.usAnimState         != CHARIOTS_OF_FIRE &&
													s.usAnimState         != BODYEXPLODING)
											{
												bGlowShadeOffset = 10;
											}
										}

										UINT16* const* pShadeStart =
											s.bLevel == 0 ? &s.pGlowShades[0] : &s.pShades[20];
										RGBAShade const* const pRGBAShadeStart =
											s.bLevel == 0 ? &s.rgbaGlowShades[0] : &s.rgbaShades[20];

										// Set shade
										// If a bad guy is highlighted
										if (gSelectedGuy != NULL && gSelectedGuy->bSide != OUR_TEAM)
										{
											if (gSelectedGuy == &s)
											{
												pShadeTable = pShadeStart[gsGlowFrames[gsCurrentGlowFrame] + bGlowShadeOffset];
												pRGBAShade  = &pRGBAShadeStart[gsGlowFrames[gsCurrentGlowFrame] + bGlowShadeOffset];
												gsForceSoldierZLevel = TOPMOST_Z_LEVEL;
											}
											else
											{
												// Are we dealing with a not-so visible merc?
												if (bGlowShadeOffset == 10)
												{
													pShadeTable = s.effect_shade;
													pRGBAShade  = &s.rgbaEffectShade;
												}
											}
										}
										else
										{
											// Not highlighted, but maybe we are in enemy's turn and they have the baton
											if (gTacticalStatus.ubCurrentTeam == OUR_TEAM ||
													s.uiStatusFlags & SOLDIER_UNDERAICONTROL) // Does he have baton?
											{
												pShadeTable = pShadeStart[gsGlowFrames[gsCurrentGlowFrame] + bGlowShadeOffset];
												pRGBAShade  = &pRGBAShadeStart[gsGlowFrames[gsCurrentGlowFrame] + bGlowShadeOffset];
												if (gsGlowFrames[gsCurrentGlowFrame] >= 7)
												{
													gsForceSoldierZLevel = TOPMOST_Z_LEVEL;
												}
											}
										}
									}
								}

								{ // Calculate Z level
									INT16 world_y;
									if (s.uiStatusFlags & SOLDIER_MULTITILE)
									{
										if (pNode->pStructureData)
										{
											DB_STRUCTURE const& dbs = *pNode->pStructureData->pDBStructureRef->pDBStructure;
											sZOffsetX = dbs.bZTileOffsetX;
											sZOffsetY = dbs.bZTileOffsetY;
										}
										world_y = GetMapXYWorldY(iTempPosX_M + sZOffsetX, iTempPosY_M + sZOffsetY);
									}
									else
									{
										world_y = GetMapXYWorldY(iTempPosX_M, iTempPosY_M);
									}

									if (s.uiStatusFlags & SOLDIER_VEHICLE)
									{
										sZLevel = (world_y * Z_SUBLAYERS) + STRUCT_Z_LEVEL;
									}
									else if (gsForceSoldierZLevel != 0)
									{
										sZLevel = gsForceSoldierZLevel;
									}
									else if (s.sZLevelOverride != -1)
									{
										sZLevel = s.sZLevelOverride;
									}
									else if (s.dHeightAdjustment > 0)
									{
										world_y += WALL_HEIGHT + 20;
										sZLevel = (world_y * Z_SUBLAYERS) + ONROOF_Z_LEVEL;
									}
									else
									{
										sZLevel = (world_y * Z_SUBLAYERS) + MERC_Z_LEVEL;
									}
								}

								if (!(uiFlags & TILES_DIRTY) && s.fForceShade)
								{
									pShadeTable = s.pForcedShade;
									// the only forced shade is the white flash
									pRGBAShade  = s.pForcedShade == White16BPPPalette ? &RGBA_SHADE_WHITE : &s.rgbaShades[DEFAULT_SHADE_LEVEL];
								}

								hVObject = gAnimSurfaceDatabase[usAnimSurface].hVideoObject;
								if (!hVObject) goto next_node;

								// the player's layered tank at its brightness to its pictures' original
								// colours, by day and at night (game.json tank_brightness,
								// docs/tank-night-darkening.md): hull, turret and recoil frames alike,
								// not its flashes
								if (!s.fForceShade && pShadeTable)
								{
									double const brightness = TankBrightness(s, usAnimSurface);
									if (brightness != 1)
									{
										static UINT16 tank_table[256];
										static RGBAShade tank_rgba;
										DarkenShadeTable(pShadeTable, brightness, tank_table);
										pShadeTable = tank_table;
										if (pRGBAShade)
										{
											tank_rgba = DarkenedRGBAShade(*pRGBAShade, brightness);
											pRGBAShade = &tank_rgba;
										}
									}
								}

								{ // the turret over the hull, as the hull (same place, shade and z-strips)
									// the hull's own layers, with or without a turret
									auto const hull_layers = [&]
									{
										// the running gear over the hull, its phase by the distance driven
										// (docs/m1a2-abrams-pipeline-plan.md, G3)
										UINT16 trk_per_dir = 0;
										SGPVObject* const trk = GetTankHullTracks(usAnimSurface, trk_per_dir);
										if (trk && trk_per_dir != 0)
										{
											UINT32 const f = UINT32(s.usAniFrame) * trk_per_dir + VehicleTrackPhase(s, trk_per_dir);
											if (f < trk->SubregionCount())
											{
												tracks_vo    = trk;
												tracks_frame = UINT16(f);
											}
										}
										// the steering front wheels, rolling with the others
										// (docs/m923a2-pipeline-plan.md, section 3)
										UINT8 angles;
										UINT8 const angle = VehicleSteerAngle(s, angles);
										if (angles != 0)
										{
											UINT16 str_per_dir = 0;
											SGPVObject* const str = GetVehicleHullSteer(usAnimSurface, str_per_dir);
											UINT32 f;
											if (str && VehicleSteerFrame(s.usAniFrame, angle, angles,
												VehicleTrackPhase(s, str_per_dir / angles), str_per_dir, f) && f < str->SubregionCount())
											{
												steer_vo    = str;
												steer_frame = UINT16(f);
											}
										}
										// the lamps' glow (docs/m1a2-abrams-pipeline-plan.md, G4.2)
										if (VehicleHeadlightsBurning(s))
										{
											lamps_vo = GetTankHullLights(usAnimSurface);
											if (lamps_vo && s.usAniFrame < lamps_vo->SubregionCount()) lamps_frame = s.usAniFrame;
											else lamps_vo = NULL;
										}
									};

									UINT16 const turret_surface = VehicleTurretSurface(s, usAnimSurface);
									if (HelicopterLook const* const look = HelicopterLookOf(s))
									{
										// a 3D helicopter, on the ground or in the air
										hull_layers();
										helicopter  = &s;
										heli        = GetHelicopterPictures(s, *look, usAnimSurface);
										if (!heli.wheels_up && !heli.takes_off)
										{
											heli.hull   = { hVObject, s.usAniFrame, 0, 0 };
											heli.wheels = { tracks_vo, tracks_frame, 0, 0 };
										}
										if (heli.ramp_hull.vo) heli.hull = heli.ramp_hull;
										heli.lamps  = { lamps_vo, lamps_frame, 0, 0 };
										if (lamps_vo && heli.film_lamps.vo) heli.lamps = heli.film_lamps;
										// (on the ground: with a turret's over the hull, else
										// between the gun and the hull)
										if (heli.flash.vo && heli.flash.frame >= heli.flash.vo->SubregionCount()) heli.flash.vo = NULL;
										if (heli.flash_over_hull)
										{
											flash_vo    = heli.flash.vo;
											flash_frame = heli.flash.frame;
											turret_dx   = heli.flash.dx;
											turret_dy   = heli.flash.dy;
										}
									}
									else if (turret_surface != INVALID_ANIMATION_SURFACE)
									{
										turret_vo    = GetTankTurretObject(turret_surface);
										turret_frame = TankTurretFrame(VehicleTurretDirection(s));
										if (turret_vo && turret_frame >= turret_vo->SubregionCount()) turret_vo = NULL;
										GetTankTurretOffset(turret_surface, s.usAniFrame, turret_dx, turret_dy);
										if (turret_vo)
										{
											gun_vo    = GetTankGunObject(turret_surface);
											gun_frame = TankGunFrame(turret_surface, turret_frame, s.ubGunStep);
											if (gun_vo && gun_frame >= gun_vo->SubregionCount()) gun_vo = NULL;
											if (gun_vo && HasGunLock(s))
											{
												lock_vo     = GetTankHullLock(usAnimSurface);
												lock_folded = s.ubGunLockPhase == GUN_LOCK_FOLDED;
												UINT32 const f = UINT32(s.usAniFrame) * GUN_LOCK_PHASES + s.ubGunLockPhase;
												if (lock_vo && f < lock_vo->SubregionCount()) lock_frame = UINT16(f);
												else lock_vo = NULL;
											}
										}

										hull_layers();
										// the hull's and the turret's shadows joined (the turret's
										// direction frame, also while the barrel recoils)
										shadow = GetVehicleShadowMask(usAnimSurface, s.usAniFrame,
											turret_surface, turret_frame, turret_dx, turret_dy, gun_vo ? gun_frame : 0xFFFF);

										// the T-90's Shtora glow, one frame a turret direction
										// (game.json tank_shtora_glow, docs/t90-pipeline-plan.md)
										if (turret_vo)
										{
											shtora_vo = GetTankTurretShtora(turret_surface);
											shtora_frame = turret_frame;
										}

										// its muzzle flash, a few frames after a shot
										bool machine_gun = false;
										INT32 const ms = turret_vo ? TankTurretFlashTime(s, machine_gun) : -1;
										UINT16 per_dir = 0;
										// (an elevating gun's has its elevation's own pictures)
										if (ms >= 0) flash_vo = gun_vo && !machine_gun ?
											GetTankGunFlash(turret_surface, s.ubGunStep, per_dir) :
											GetTankTurretFlash(turret_surface, machine_gun, per_dir);
										if (flash_vo)
										{
											// the PNG's frame durations, else the fixed tempo
											UINT32 const fixed_ms = machine_gun ? TURRET_FLASH_MG_MS : TURRET_FLASH_CANNON_MS;
											SGPVObject const* const fv = flash_vo;
											INT32 const f = TankTurretFlashFrame(UINT32(turret_frame) * per_dir, per_dir, UINT32(ms),
												[&](UINT32 const i) { return fv->FrameDurationOr(i, fixed_ms); });
											if (f < 0 || UINT32(f) >= flash_vo->SubregionCount()) flash_vo = NULL;
											else flash_frame = UINT16(f);
										}

										UINT16 const turret_direction_frame = turret_frame;
										// the barrel recoiling after a cannon shot: <turret>_rcl instead of the turret
										UINT16 rcl_per_dir = 0;
										SGPVObject* const rcl_vo = ms >= 0 && !machine_gun ?
											GetTankTurretRecoil(turret_surface, rcl_per_dir) : NULL;
										if (rcl_vo && rcl_per_dir != 0)
										{
											INT32 const f = TankTurretFlashFrame(UINT32(turret_frame) * rcl_per_dir, rcl_per_dir, UINT32(ms),
												[&](UINT32 const i) { return rcl_vo->FrameDurationOr(i, TURRET_RECOIL_MS); });
											if (f >= 0 && UINT32(f) < rcl_vo->SubregionCount())
											{
												turret_vo    = rcl_vo;
												turret_frame = UINT16(f);
											}
										}

										// an elevating gun's tube sliding back along its bore: <gun>_rcl
										// instead of the gun (docs/m109a6-paladin-pipeline-plan.md, E4)
										if (gun_vo && ms >= 0 && !machine_gun)
										{
											UINT32 first;
											UINT16 n;
											SGPVObject* const gun_rcl = GetTankGunRecoil(turret_surface, s.ubGunStep, turret_direction_frame, first, n);
											INT32 const f = !gun_rcl ? -1 : TankTurretFlashFrame(first, n, UINT32(ms),
												[&](UINT32 const i) { return gun_rcl->FrameDurationOr(i, TURRET_RECOIL_MS); });
											if (f >= 0)
											{
												gun_vo    = gun_rcl;
												gun_frame = UINT16(f);
											}
										}

										// the cannon's recoil: the whole tank drawn pushed back from the barrel
										INT16 recoil_dx, recoil_dy;
										if (turret_vo && TankRecoilOffset(s, recoil_dx, recoil_dy))
										{
											sXPos += recoil_dx;
											sYPos += recoil_dy;
										}
									}
									else if (IsTurretlessHull(usAnimSurface))
									{
										// the truck (docs/m923a2-pipeline-plan.md, E1)
										hull_layers();
										shadow = GetVehicleShadowMask(usAnimSurface, s.usAniFrame,
											INVALID_ANIMATION_SURFACE, 0, 0, 0, 0xFFFF);
									}
									else if (IsTwoAxisTank(s))
									{
										// the classic tank: its flash over the whole tank picture, whose
										// frame shows the turret (docs/tank-firing-while-moving-plan.md, K2)
										bool machine_gun = false;
										INT32 const ms = TankTurretFlashTime(s, machine_gun);
										UINT16 per_dir = 0;
										if (ms >= 0) flash_vo = GetTankTurretFlash(usAnimSurface, machine_gun, per_dir);
										if (flash_vo)
										{
											// the cannon's flash cut from the classic shot file keeps its
											// TANK_SHOOT tempo (turret_flashes.py --flash-from): the
											// animation's delay times game_durations_multiplier, as
											// RESETTIMECOUNTER() takes it for the animation
											UINT32 const fixed_ms = machine_gun ? TURRET_FLASH_MG_MS :
												UINT32(gAnimControl[TANK_SHOOT].sSpeed * gamepolicy(game_durations_multiplier) + 0.5);
											SGPVObject const* const fv = flash_vo;
											INT32 const f = TankTurretFlashFrame(UINT32(TankTurretFrame(s.ubTurretDirection)) * per_dir, per_dir, UINT32(ms),
												[&](UINT32 const i) { return fv->FrameDurationOr(i, fixed_ms); });
											if (f < 0 || UINT32(f) >= flash_vo->SubregionCount()) flash_vo = NULL;
											else flash_frame = UINT16(f);
										}
										INT16 recoil_dx, recoil_dy;
										if (TankRecoilOffset(s, recoil_dx, recoil_dy))
										{
											sXPos += recoil_dx;
											sYPos += recoil_dy;
										}
										// its lamps' glow, the picture's frame (docs/classic-tank-effects-plan.md, stage 2)
										if (VehicleHeadlightsBurning(s))
										{
											lamps_vo = GetTankHullLights(usAnimSurface);
											if (lamps_vo && s.usAniFrame < lamps_vo->SubregionCount()) lamps_frame = s.usAniFrame;
											else lamps_vo = NULL;
										}
									}
								}

								// ATE: If we are in a gridno that we should not use obscure blitter, set!
								if (!(me.ubExtFlags[0] & MAPELEMENT_EXT_NOBURN_STRUCT))
								{
									fObscuredBlitter = TRUE;
								}
								else
								{
									// ATE: Artificially increase z-level...
									sZLevel += 2;
								}

								usImageIndex = s.usAniFrame;

								uiDirtyFlags = BGND_FLAG_SINGLE | BGND_FLAG_ANIMATED;
								break;
							}
							default:
								break;
						}

						// Adjust for interface level
						sYPos += gsRenderHeight;

						if (!fRenderTile) goto next_prev_node;

						if (uiLevelNodeFlags & LEVELNODE_HIDDEN &&
								/* If it is a roof and SHOW_ALL_ROOFS is on, turn off hidden tile check */
								(!TileElem || !(TileElem->uiFlags & ROOF_TILE) || !(gTacticalStatus.uiFlags & SHOW_ALL_ROOFS)))
							goto next_prev_node;

						if (uiLevelNodeFlags & LEVELNODE_ROTTINGCORPSE)
						{
							// Set fmerc flag!
							fMerc = TRUE;
							fZWrite = TRUE;

							sMultiTransShadowZBlitterIndex = GetCorpseStructIndex(&pCorpse->def, TRUE);
							fMultiTransShadowZBlitter      = TRUE;
						}

						if (uiLevelNodeFlags & LEVELNODE_LASTDYNAMIC && !(uiFlags & TILES_DIRTY))
						{
							// Remove flags!
							pNode->uiFlags &= ~LEVELNODE_LASTDYNAMIC;
							fZWrite = TRUE;
						}

						layer_x = sXPos;
						layer_y = sYPos;

						if (uiRowFlags == TILES_DYNAMIC_AIR)
						{
							if (helicopter) RenderHelicopterAir(*helicopter, heli, layer_x, layer_y,
								uiFlags, uiDirtyFlags, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES);
							goto next_prev_node;
						}
						if (helicopter)
						{
							// on the ground: its shadow, then the gun under its nose and
							// over it the hull, one Z sublayer higher (see RenderTankTurret())
							RenderHelicopterShadow(heli, layer_x, layer_y, helicopter->sHeightAdjustment,
								uiFlags, uiDirtyFlags, gpZBuffer, sZLevel, pDestBuf, uiDestPitchBYTES);
							for (size_t i = 0; i != std::size(heli.side_guns); ++i)
							{
								HelicopterPictures::Layer const& g = heli.side_guns[i];
								if (heli.side_gun_over_hull[i]) continue;
								if (g.vo) RenderTankTurret(g.vo, g.frame, layer_x + g.dx, layer_y + g.dy, g.dx,
									uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
									fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 0);
								HelicopterPictures::Layer const& f = heli.side_flashes[i];
								if (f.vo) RenderTankTurret(f.vo, f.frame, layer_x + f.dx, layer_y + f.dy, f.dx,
									uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
									fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, f.vo->CurrentShade(), NULL, pDestBuf, uiDestPitchBYTES, 0);
							}
							if (heli.gun.vo) RenderTankTurret(heli.gun.vo, heli.gun.frame, layer_x + heli.gun.dx, layer_y + heli.gun.dy, heli.gun.dx,
								uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
								fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 0);
							if (heli.flash.vo && !heli.flash_over_hull) RenderTankTurret(heli.flash.vo, heli.flash.frame, layer_x + heli.flash.dx, layer_y + heli.flash.dy, heli.flash.dx,
								uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
								fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, heli.flash.vo->CurrentShade(), NULL, pDestBuf, uiDestPitchBYTES, 0);
							sZLevel += 1;
						}

						if (shadow) RenderVehicleShadow(*shadow, layer_x, layer_y,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, sZLevel, pDestBuf, uiDestPitchBYTES);

						// RENDER
						if (uiLevelNodeFlags & LEVELNODE_WIREFRAME &&
								!gGameSettings.fOptions[TOPTION_TOGGLE_WIREFRAME])
						{
						}
						else if (helicopter && heli.ramp_hull.vo)
						{
							// (its own hull has parts that vanish when the ramp opens)
							RenderTankTurret(heli.ramp_hull.vo, heli.ramp_hull.frame, layer_x, layer_y, 0,
								uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
								fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 0, true);
						}
						else if (uiFlags & TILES_DIRTY)
						{
							if (!(uiLevelNodeFlags & LEVELNODE_LASTDYNAMIC))
							{
								ETRLEObject const& pTrav = hVObject->SubregionProperties(usImageIndex);
								UINT32 const uiBrushHeight = pTrav.usHeight;
								UINT32 const uiBrushWidth  = pTrav.usWidth;
								sXPos += pTrav.sOffsetX;
								sYPos += pTrav.sOffsetY;

								INT16 const h = std::min((int) uiBrushHeight, std::max(0, WorldLayerBottom() - sYPos));
								RegisterBackgroundRect(uiDirtyFlags, sXPos, sYPos, uiBrushWidth, h);
								if (fSaveZ)
								{
									RegisterBackgroundRect(uiDirtyFlags | BGND_FLAG_SAVE_Z, sXPos, sYPos, uiBrushWidth, h);
								}
							}
						}
						else if (uiLevelNodeFlags & LEVELNODE_DISPLAY_AP)
						{
							ETRLEObject const& pTrav = hVObject->SubregionProperties(usImageIndex);
							sXPos += pTrav.sOffsetX;
							sYPos += pTrav.sOffsetY;

							UINT8 const foreground = gfUIDisplayActionPointsBlack ? FONT_MCOLOR_BLACK : FONT_MCOLOR_WHITE;
							SetFontAttributes(TINYFONT1, foreground);
							SetFontDestBuffer(WorldSaveTarget(), 0, gsVIEWPORT_WINDOW_START_Y, WorldLayerRight(), WorldLayerBottom());
							ST::string buf = ST::format("{}", pNode->uiAPCost);
							INT16 sX;
							INT16 sY;
							FindFontCenterCoordinates(sXPos, sYPos, 1, 1, buf, TINYFONT1, &sX, &sY);
							MPrintBuffer(pDestBuf, uiDestPitchBYTES, sX, sY, buf);
							SetFontDestBuffer(FRAME_BUFFER);
						}
						else if (uiLevelNodeFlags & LEVELNODE_ITEM)
						{
							UINT16     outline_colour;
							bool const on_roof = uiRowFlags == TILES_STATIC_ONROOF || uiRowFlags == TILES_DYNAMIC_ONROOF;
							if (gGameSettings.fOptions[TOPTION_GLOW_ITEMS])
							{
								UINT16 const *palette =
									on_roof                                    ? us16BPPItemCycleYellowColors :
									gTacticalStatus.uiFlags & RED_ITEM_GLOW_ON ? us16BPPItemCycleRedColors    :
									us16BPPItemCycleWhiteColors;
								outline_colour = palette[gsCurrentItemGlowFrame];
							}
							else
							{
								outline_colour =
									on_roof ? gusYellowItemOutlineColor :
									gusNormalItemOutlineColor;
							}

							const BOOLEAN bBlitClipVal = BltIsClippedOrOffScreen(hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
							if (bBlitClipVal == FALSE)
							{
								if (fObscuredBlitter)
								{
									Blt8BPPDataTo16BPPBufferOutlineZPixelateObscured(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, outline_colour);
								}
								else
								{
									Blt8BPPDataTo16BPPBufferOutlineZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, outline_colour);
								}
							}
							else if (bBlitClipVal == TRUE)
							{
								if (fObscuredBlitter)
								{
									Blt8BPPDataTo16BPPBufferOutlineZPixelateObscuredClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, outline_colour, &gClippingRect);
								}
								else
								{
									Blt8BPPDataTo16BPPBufferOutlineZClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, outline_colour, &gClippingRect);
								}
							}
						}
						// ATE: Check here for a lot of conditions!
						else if (uiLevelNodeFlags & LEVELNODE_PHYSICSOBJECT)
						{
							const BOOLEAN bBlitClipVal = BltIsClippedOrOffScreen(hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);

							if (fShadowBlitter)
							{
								if (bBlitClipVal == FALSE)
								{
									Blt8BPPDataTo16BPPBufferShadowZNB(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
								}
								else
								{
									Blt8BPPDataTo16BPPBufferShadowZNBClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
								}
							}
							else
							{
								if (bBlitClipVal == FALSE)
								{
									Blt8BPPDataTo16BPPBufferOutlineZNB(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
								}
								else if (bBlitClipVal == TRUE)
								{
									Blt8BPPDataTo16BPPBufferOutlineClip(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex, SGP_TRANSPARENT, &gClippingRect);
								}
							}
						}
						else
						{
							if (hVObject->IsRGBA() && fMerc)
							{
								// Full colour soldiers and corpses (GetAnimationSurfaceColours(),
								// corpses without palette colour changes). The same choices as
								// for the palettised ones below, with the shade and colours of
								// the soldier or corpse and alpha blending.
								SGPRect const* const clip  = &gClippingRect;
								RGBAShade const&     shade = pRGBAShade ? *pRGBAShade : RGBA_SHADE_NONE;
								if (fMultiTransShadowZBlitter)
								{
									if (fZBlitter)
									{
										Blt32BPPDataTo16BPPBufferShadeZStrips(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, clip, sMultiTransShadowZBlitterIndex, Z_SUBLAYERS, shade, pRGBARecolour, fObscuredBlitter);
									}
								}
								else if (fPixelate)
								{
									Blt32BPPDataTo16BPPBufferShadeZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, clip, shade, pRGBARecolour, false, false, true);
								}
								else if (fZBlitter)
								{
									Blt32BPPDataTo16BPPBufferShadeZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, clip, shade, pRGBARecolour, fZWrite, !fZWrite && fObscuredBlitter, false);

									if (uiLevelNodeFlags & LEVELNODE_UPDATESAVEBUFFERONCE)
									{
										SGPVSurface::Lock l(WorldSaveTarget());
										Blt32BPPDataTo16BPPBufferShadeZ(l.Buffer<UINT16>(), l.Pitch(), NULL, 0, hVObject, sXPos, sYPos, usImageIndex, clip, shade, pRGBARecolour, false, false, false);
										pNode->uiFlags &= ~LEVELNODE_UPDATESAVEBUFFERONCE;
									}
								}
								else
								{
									Blt32BPPDataTo16BPPBufferShadeZ(pDestBuf, uiDestPitchBYTES, NULL, 0, hVObject, sXPos, sYPos, usImageIndex, clip, shade, pRGBARecolour, false, false, false);
								}
							}
							else if (hVObject->IsRGBA() && (uiAniTileFlags & (ANITILE_LIT | ANITILE_EXPLOSION)))
							{
								// Full colour tile cache animations shaded by the ground's light
								// (docs/vehicle-particles-plan.md): as the full colour objects below,
								// with the shade, dithered (no green tint while fading out); explosions
								// too, which shine by themselves
								SGPRect const* const clip = &gClippingRect;
								if (fPixelate)
								{
									Blt32BPPDataTo16BPPBufferShadeZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, clip, lit_shade, NULL, fZWrite, false, true, true);
								}
								else if (fZBlitter)
								{
									Blt32BPPDataTo16BPPBufferShadeZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, clip, lit_shade, NULL, fZWrite, false, false, true);
								}
								else
								{
									Blt32BPPDataTo16BPPBufferShadeZ(pDestBuf, uiDestPitchBYTES, NULL, 0, hVObject, sXPos, sYPos, usImageIndex, clip, lit_shade, NULL, false, false, false, true);
								}
							}
							else if (hVObject->IsRGBA())
							{
								// Full colour objects: tile cache animations, without
								// corpses (docs/png-images.md). The same choices as for the
								// palettised objects below, with alpha blending; they are not
								// lit, like the palettised tile cache animations.
								SGPRect const* const clip = &gClippingRect;
								if (fPixelate)
								{
									Blt32BPPDataTo16BPPBufferAlphaZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, clip, fZWrite, true);
								}
								else if (fShadowBlitter)
								{
									Blt32BPPDataTo16BPPBufferShadow(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex, clip);
								}
								else if (fZBlitter)
								{
									Blt32BPPDataTo16BPPBufferAlphaZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, clip, fZWrite, false);
								}
								else
								{
									Blt32BPPDataTo16BPPBufferAlpha(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex, clip, SGP_TRANSPARENT);
								}

								if (uiLevelNodeFlags & LEVELNODE_UPDATESAVEBUFFERONCE)
								{
									SGPVSurface::Lock l(WorldSaveTarget());
									Blt32BPPDataTo16BPPBufferAlphaZ(l.Buffer<UINT16>(), l.Pitch(), gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, clip, true, false);
									pNode->uiFlags &= ~LEVELNODE_UPDATESAVEBUFFERONCE;
								}
							}
							else if (fMultiTransShadowZBlitter)
							{
								if (fZBlitter)
								{
									if (fObscuredBlitter)
									{
										Blt8BPPDataTo16BPPBufferTransZTransShadowIncObscureClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect, sMultiTransShadowZBlitterIndex, pShadeTable);
									}
									else
									{
										Blt8BPPDataTo16BPPBufferTransZTransShadowIncClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect, sMultiTransShadowZBlitterIndex, pShadeTable);
									}
								}
							}
							else if (fMultiZBlitter)
							{
								if (fZBlitter)
								{
									if (fObscuredBlitter)
									{
										Blt8BPPDataTo16BPPBufferTransZIncObscureClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
									}
									else
									{
										if (fWallTile)
										{
											Blt8BPPDataTo16BPPBufferTransZIncClipZSameZBurnsThrough(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
										}
										else
										{
											Blt8BPPDataTo16BPPBufferTransZIncClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
										}
									}
								}
								else
								{
									Blt8BPPDataTo16BPPBufferTransparentClip(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
								}
							}
							else
							{
								const BOOLEAN bBlitClipVal = BltIsClippedOrOffScreen(hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
								if (bBlitClipVal == TRUE)
								{
									if (fPixelate)
									{
										Blt8BPPDataTo16BPPBufferTransZNBClipTranslucent(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
									}
									else if (fMerc)
									{
										if (fZBlitter)
										{
											if (fZWrite)
											{
												Blt8BPPDataTo16BPPBufferTransShadowZClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect, pShadeTable);
											}
											else
											{
												if (fObscuredBlitter)
												{
													Blt8BPPDataTo16BPPBufferTransShadowZNBObscuredClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect, pShadeTable);
												}
												else
												{
													Blt8BPPDataTo16BPPBufferTransShadowZNBClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect, pShadeTable);
												}
											}

											if (uiLevelNodeFlags & LEVELNODE_UPDATESAVEBUFFERONCE)
											{
												SGPVSurface::Lock l(WorldSaveTarget());

												// BLIT HERE
												Blt8BPPDataTo16BPPBufferTransShadowClip(l.Buffer<UINT16>(), l.Pitch(), hVObject, sXPos, sYPos, usImageIndex, &gClippingRect, pShadeTable);

												// Turn it off!
												pNode->uiFlags &= ~LEVELNODE_UPDATESAVEBUFFERONCE;
											}
										}
										else
										{
											Blt8BPPDataTo16BPPBufferTransShadowClip(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect, pShadeTable);
										}
									}
									else if (fShadowBlitter)
									{
										if (fZBlitter)
										{
											if (fZWrite)
											{
												Blt8BPPDataTo16BPPBufferShadowZClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
											}
											else
											{
												Blt8BPPDataTo16BPPBufferShadowZClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
											}
										}
										else
										{
											Blt8BPPDataTo16BPPBufferShadowClip(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
										}
									}
									else if (fIntensityBlitter)
									{
										if (fZBlitter)
										{
											if (fZWrite)
											{
												Blt8BPPDataTo16BPPBufferIntensityZClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
											}
											else
											{
												Blt8BPPDataTo16BPPBufferIntensityZClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
											}
										}
										else
										{
											Blt8BPPDataTo16BPPBufferIntensityClip(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
										}
									}
									else if (fZBlitter)
									{
										if (fZWrite)
										{
											if (fObscuredBlitter)
											{
												Blt8BPPDataTo16BPPBufferTransZClipPixelateObscured(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
											}
											else
											{
												Blt8BPPDataTo16BPPBufferTransZClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
											}
										}
										else
										{
											Blt8BPPDataTo16BPPBufferTransZNBClip(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
										}

										if (uiLevelNodeFlags & LEVELNODE_UPDATESAVEBUFFERONCE)
										{
											SGPVSurface::Lock l(WorldSaveTarget());

											// BLIT HERE
											Blt8BPPDataTo16BPPBufferTransZClip(l.Buffer<UINT16>(), l.Pitch(), gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);

											// Turn it off!
											pNode->uiFlags &= ~LEVELNODE_UPDATESAVEBUFFERONCE;
										}
									}
									else
									{
										Blt8BPPDataTo16BPPBufferTransparentClip(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex, &gClippingRect);
									}
								}
								else if (bBlitClipVal == FALSE)
								{
									if (fPixelate)
									{
										if (fZWrite)
										{
											Blt8BPPDataTo16BPPBufferTransZTranslucent(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
										}
										else
										{
											Blt8BPPDataTo16BPPBufferTransZNBTranslucent(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
										}
									}
									else if (fMerc)
									{
										if (fZBlitter)
										{
											if (fZWrite)
											{
												Blt8BPPDataTo16BPPBufferTransShadowZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, pShadeTable);
											}
											else
											{
												if (fObscuredBlitter)
												{
													Blt8BPPDataTo16BPPBufferTransShadowZNBObscured(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, pShadeTable);
												}
												else
												{
													Blt8BPPDataTo16BPPBufferTransShadowZNB(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex, pShadeTable);
												}
											}

											if (uiLevelNodeFlags & LEVELNODE_UPDATESAVEBUFFERONCE)
											{
												SGPVSurface::Lock l(WorldSaveTarget());

												// BLIT HERE
												Blt8BPPDataTo16BPPBufferTransShadow(l.Buffer<UINT16>(), l.Pitch(), hVObject, sXPos, sYPos, usImageIndex, pShadeTable);

												// Turn it off!
												pNode->uiFlags &= ~LEVELNODE_UPDATESAVEBUFFERONCE;
											}
										}
										else
										{
											Blt8BPPDataTo16BPPBufferTransShadow(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex, pShadeTable);
										}
									}
									else if (fShadowBlitter)
									{
										if (fZBlitter)
										{
											if (fZWrite)
											{
												Blt8BPPDataTo16BPPBufferShadowZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
											}
											else
											{
												Blt8BPPDataTo16BPPBufferShadowZNB(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
											}
										}
										else
										{
											Blt8BPPDataTo16BPPBufferShadow(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex);
										}
									}
									else if (fIntensityBlitter)
									{
										if (fZBlitter)
										{
											if (fZWrite)
											{
												Blt8BPPDataTo16BPPBufferIntensityZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
											}
											else
											{
												Blt8BPPDataTo16BPPBufferIntensityZNB(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
											}
										}
										else
										{
											Blt8BPPDataTo16BPPBufferIntensity(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex);
										}
									}
									else if (fZBlitter)
									{
										if (fZWrite)
										{
											if (fObscuredBlitter)
											{
												Blt8BPPDataTo16BPPBufferTransZPixelateObscured(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
											}
											else
											{
												Blt8BPPDataTo16BPPBufferTransZ(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
											}
										}
										else
										{
											Blt8BPPDataTo16BPPBufferTransZNB(pDestBuf, uiDestPitchBYTES, gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);
										}

										if (uiLevelNodeFlags & LEVELNODE_UPDATESAVEBUFFERONCE)
										{
											SGPVSurface::Lock l(WorldSaveTarget());

											// BLIT HERE
											Blt8BPPDataTo16BPPBufferTransZ(l.Buffer<UINT16>(), l.Pitch(), gpZBuffer, sZLevel, hVObject, sXPos, sYPos, usImageIndex);

											// Turn it off!
											pNode->uiFlags &= ~LEVELNODE_UPDATESAVEBUFFERONCE;
										}

									}
									else
									{
										Blt8BPPDataTo16BPPBufferTransparent(pDestBuf, uiDestPitchBYTES, hVObject, sXPos, sYPos, usImageIndex);
									}
								}
							}
						}

						// the running gear over the hull (the hull's parts in front of it are
						// cut out of its pictures), then the turret and its flash above it
						if (tracks_vo) RenderTankTurret(tracks_vo, tracks_frame, layer_x, layer_y, 0,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 1);
						// the steering front wheels (the hull and the other wheels in front of
						// them are cut out of their pictures)
						UINT16 const wheels = (tracks_vo ? 1 : 0) + (steer_vo ? 1 : 0);
						if (steer_vo) RenderTankTurret(steer_vo, steer_frame, layer_x, layer_y, 0,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, wheels);
						// the lamps' glow over the hull, unshaded (it shines), under the turret
						UINT16 const lamps_z = wheels + 1;
						if (lamps_vo) RenderTankTurret(lamps_vo, lamps_frame, layer_x, layer_y, 0,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, lamps_vo->CurrentShade(), NULL, pDestBuf, uiDestPitchBYTES, lamps_z);
						// the travel lock folded on the front plate, under the turret and the gun
						bool const lock_under = lock_vo && lock_folded;
						UINT16 const above = wheels + (lamps_vo ? 1 : 0) + (lock_under ? 1 : 0);
						if (lock_under) RenderTankTurret(lock_vo, lock_frame, layer_x, layer_y, 0,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, above);
						if (turret_vo) RenderTankTurret(turret_vo, turret_frame, layer_x + turret_dx, layer_y + turret_dy, turret_dx,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 1 + above);
						// the elevating gun over the turret (the turret's parts in front of it
						// are cut out of its pictures)
						if (gun_vo) RenderTankTurret(gun_vo, gun_frame, layer_x + turret_dx, layer_y + turret_dy, turret_dx,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 2 + above);
						// the lock round the gun, over it (its hidden parts are cut out of its pictures)
						bool const lock_over = lock_vo && !lock_folded;
						if (lock_over) RenderTankTurret(lock_vo, lock_frame, layer_x, layer_y, 0,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 3 + above);
						UINT16 const above_gun = above + (gun_vo ? 1 : 0) + (lock_over ? 1 : 0);
						// the Shtora's glow on the turret, unshaded (it shines)
						if (shtora_vo) RenderTankTurret(shtora_vo, shtora_frame, layer_x + turret_dx, layer_y + turret_dy, turret_dx,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, shtora_vo->CurrentShade(), NULL, pDestBuf, uiDestPitchBYTES, 2 + above_gun);
						// the flash over the turret, unshaded (it shines)
						if (flash_vo) RenderTankTurret(flash_vo, flash_frame, layer_x + turret_dx, layer_y + turret_dy, turret_dx,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, flash_vo->CurrentShade(), NULL, pDestBuf, uiDestPitchBYTES, 2 + above_gun + (shtora_vo ? 1 : 0));
						// a helicopter's missiles and its tail rotor (the hull's parts in front
						// of them are cut out of their pictures); its main rotor turns over
						// everything (TILES_DYNAMIC_AIR)
						// and the flash of the one that leaves, unshaded, on their far or near side
						if (helicopter)
						{
							// its open ramp and those who walk out over it (docs/mh-47e-chinook-pipeline-plan.md, G4);
							// a tile nearer than the hull, for the grass under it
							INT32 before_hull = 1 + above + 10 * Z_SUBLAYERS; // (each before the one drawn before it)
							for (HelicopterPictures::Layer const* const l : { heli.ramp_doors_move ? &heli.ramp : &heli.ramp_door_far,
								heli.ramp_doors_move ? &heli.ramp_door_far : &heli.ramp, &heli.ramp_extensions, &heli.ramp_door_near })
							{
								if (l->vo && l->frame < l->vo->SubregionCount()) RenderTankTurret(l->vo, l->frame, layer_x, layer_y, 0,
									uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
									fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, before_hull++);
							}
							if (!heli.walkers.empty())
							{
								HelicopterWalkersPicture const men(*helicopter, heli, layer_x, layer_y);
								if (uiFlags & TILES_DIRTY)
								{
									HelicopterArea area;
									men.AddTo(area);
									area.Register(uiDirtyFlags);
								}
								else
								{
									// (as deep as those who stand at its end: before all of the helicopter)
									men.Draw(pDestBuf, uiDestPitchBYTES, gpZBuffer, UINT16(sZLevel + heli.ramp_end_y * Z_SUBLAYERS));
								}
							}
							for (size_t i = 0; i != std::size(heli.side_guns); ++i)
							{
								HelicopterPictures::Layer const& g = heli.side_guns[i];
								if (!heli.side_gun_over_hull[i]) continue;
								if (g.vo) RenderTankTurret(g.vo, g.frame, layer_x + g.dx, layer_y + g.dy, g.dx,
									uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
									fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 1 + above);
								HelicopterPictures::Layer const& f = heli.side_flashes[i];
								if (f.vo) RenderTankTurret(f.vo, f.frame, layer_x + f.dx, layer_y + f.dy, f.dx,
									uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
									fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, f.vo->CurrentShade(), NULL, pDestBuf, uiDestPitchBYTES, 2 + above);
							}
							auto const launch_flash = [&]()
							{
								if (heli.launch.vo) RenderTankTurret(heli.launch.vo, heli.launch.frame, layer_x + heli.launch.dx, layer_y + heli.launch.dy, heli.launch.dx,
									uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
									fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, heli.launch.vo->CurrentShade(), NULL, pDestBuf, uiDestPitchBYTES, 1 + above);
							};
							if (!heli.launch_over_missiles) launch_flash();
							if (heli.missiles.vo) RenderTankTurret(heli.missiles.vo, heli.missiles.frame, layer_x, layer_y, 0,
								uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
								fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 1 + above);
							if (heli.launch_over_missiles) launch_flash();
							// an aeroplane's hanging weapons (the hull's parts in front of them are cut out), then
							// the flames in its nozzles, unshaded
							for (HelicopterPictures::Layer const& w : heli.weapons)
							{
								if (w.vo) RenderTankTurret(w.vo, w.frame, layer_x, layer_y, 0,
									uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
									fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 1 + above);
							}
							if (heli.nozzles.vo) RenderTankTurret(heli.nozzles.vo, heli.nozzles.frame, layer_x, layer_y, 0,
								uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
								fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, heli.nozzles.vo->CurrentShade(), NULL, pDestBuf, uiDestPitchBYTES, 2 + above);
						}
						if (helicopter && heli.tail.vo && heli.tail.frame < heli.tail.vo->SubregionCount()) RenderTankTurret(heli.tail.vo, heli.tail.frame, layer_x, layer_y, 0,
							uiFlags, uiLevelNodeFlags, uiDirtyFlags, fSaveZ, fMultiTransShadowZBlitter && fZBlitter,
							fObscuredBlitter, sZLevel, sMultiTransShadowZBlitterIndex, pShadeTable, pRGBAShade, pDestBuf, uiDestPitchBYTES, 2 + above);

next_prev_node:
						if (RenderingFX.fLinkedListDirection)
						{
next_node:
							pNode = pNode->pNext;
						}
						else
						{
							pNode = fBeyondMap ? nullptr : pNode->pPrevNode;
						}
					}
				}
				else
				{
					if (gfEditMode)
					{
						// ATE: Used here in the editor to denote when an area is not in the world
						/* Kris:  Fixed a couple things here...
						 * It seems that scrolling to the bottom right hand corner of the
						 * map, would cause the end of the world to be drawn.  Now, this
						 * would only crash on my computer and not Emmons, so this should
						 * work.  Also, I changed the color from fluorescent green to
						 * black, which is easier on the eyes, and prevent the drawing of
						 * the end of the world if it would be drawn on the editor's
						 * taskbar. */
						if (iTempPosY_S < 360)
						{
							ColorFillVideoSurfaceArea(WorldTarget(), iTempPosX_S, iTempPosY_S, iTempPosX_S + 40, std::min(iTempPosY_S + 20, 360), Get16BPPColor(FROMRGB(0, 0, 0)));
						}
					}
				}

next_tile:
				iTempPosX_S += 40;
				iTempPosX_M++;
				iTempPosY_M--;
			} while (iTempPosX_S < iEndXS);
		}

		if (bXOddFlag)
		{
			iAnchorPosY_M++;
		}
		else
		{
			iAnchorPosX_M++;
		}

		bXOddFlag = !bXOddFlag;
		iAnchorPosY_S += 10;
	}
	while (iAnchorPosY_S < iEndYS);

	if (uiFlags & TILES_DYNAMIC_CHECKFOR_INT_TILE) EndCurInteractiveTileCheck();
}
}; // class RenderTiles


// memcpy's the background to the new scroll position, and renders the missing strip
// via the RenderStaticWorldRect. Dynamic stuff will be updated on the next frame
// by the normal render cycle
// Renders a part of the world anew, after a shift or in a new light (its z-buffer
// cleared as the video manager's scroll strips do).
static void RenderWorldPart(INT32 const left, INT32 const top, INT32 const right, INT32 const bottom, BOOLEAN const fDynamicsToo)
{
	if (left >= right || top >= bottom) return;
	for (INT32 y = top; y != bottom; ++y)
	{
		std::fill_n(gpZBuffer + y * ZBufferWidth() + left, right - left, LAND_Z_LEVEL);
	}
	RenderStaticWorldRect(left, top, right, bottom, fDynamicsToo);
}


// docs/viewport-upgrade-plan.md, stage 4: with the world as its own layer
// the world's buffer is shifted (instead of the back buffer, which holds the
// UI) and the uncovered edges are rendered. The steps happen while the
// world's dynamic part is not drawn (scroll inertia) and a full render
// follows when the scrolling stops, as with the video manager's shift.
static void ShiftWorldLayer(INT16 const dx, INT16 const dy)
{
	INT32 const top    = gsVIEWPORT_WINDOW_START_Y;
	INT32 const bottom = WorldLayerBottom();
	INT32 const width  = WorldLayerRight();
	INT32 const height = bottom - top;
	INT32 const adx    = std::abs(dx);
	INT32 const ady    = std::abs(dy);

	if (adx >= width || ady >= height)
	{
		std::fill_n(gpZBuffer, WorldRenderBottom() * ZBufferWidth(), LAND_Z_LEVEL);
		RenderStaticWorldRect(gsVIEWPORT_START_X, gsVIEWPORT_START_Y, WorldLayerRight(), WorldRenderBottom(), FALSE);
		return;
	}

	{ SGPVSurface::Lock l(WorldTarget());
		UINT16* const buf   = l.Buffer<UINT16>();
		UINT32  const pitch = l.Pitch() / 2;
		INT32   const n     = width - adx;
		INT32   const srcX  = dx > 0 ? dx : 0;
		INT32   const dstX  = dx > 0 ? 0  : adx;
		if (dy >= 0)
		{
			for (INT32 y = top; y < bottom - dy; ++y)
			{
				std::memmove(buf + y * pitch + dstX, buf + (y + dy) * pitch + srcX, n * sizeof(UINT16));
			}
		}
		else
		{
			for (INT32 y = bottom - 1; y >= top + ady; --y)
			{
				std::memmove(buf + y * pitch + dstX, buf + (y + dy) * pitch + srcX, n * sizeof(UINT16));
			}
		}
	}

	if (dx > 0) RenderWorldPart(WorldLayerRight() - dx, top, WorldLayerRight(), bottom, TRUE);
	if (dx < 0) RenderWorldPart(gsVIEWPORT_START_X, top, gsVIEWPORT_START_X + adx, bottom, TRUE);
	if (dy > 0) RenderWorldPart(gsVIEWPORT_START_X, bottom - dy, WorldLayerRight(), bottom, TRUE);
	if (dy < 0) RenderWorldPart(gsVIEWPORT_START_X, top, WorldLayerRight(), top + ady, TRUE);

	// all of the world's zone moved
	WorldDrawScope const world;
	WorldDrawAddRect(0, top, width, bottom);
}


static void ScrollBackground(INT16 sScrollXIncrement, INT16 sScrollYIncrement)
{
	if (WorldKeyMode())
	{
		// The UI drawn over the world (names and bars above the mercs) was
		// covered by the shifted picture before; in the UI layer it is
		// cleared (its background rects are dropped while scrolling).
		WorldLayerClearFrame();

		ShiftWorldLayer(sScrollXIncrement, sScrollYIncrement);

		FreeBackgroundRectType(BGND_FLAG_ANIMATED);
	}
	else if (!gfDoVideoScroll)
	{
		// Clear z-buffer
		std::fill_n(gpZBuffer, WorldRenderBottom() * ZBufferWidth(), LAND_Z_LEVEL);

		RenderStaticWorldRect(gsVIEWPORT_START_X, gsVIEWPORT_START_Y, WorldLayerRight(), WorldRenderBottom(), FALSE);

		FreeBackgroundRectType(BGND_FLAG_ANIMATED);
	}
	else
	{
		gsScrollXIncrement += sScrollXIncrement;
		gsScrollYIncrement += sScrollYIncrement;
	}
}


enum ScrollType {
	ScrollType_Undefined,
	ScrollType_Horizontal,
	ScrollType_Vertical
};

static BOOLEAN ApplyScrolling(INT16 sTempRenderCenterX, INT16 sTempRenderCenterY, BOOLEAN fForceAdjust, BOOLEAN fCheckOnly,
				ScrollType scrollType=ScrollType_Undefined);
static void ClearMarkedTiles(void);
static void RenderDynamicWorld(void);
static void RenderMarkedWorld(void);
static void RenderRoomInfo(INT16 sStartPointX_M, INT16 sStartPointY_M, INT16 sStartPointX_S, INT16 sStartPointY_S, INT16 sEndXS, INT16 sEndYS);
static void RenderStaticWorld(void);


// Render routine takes center X, Y and Z coordinate and gets world
// Coordinates for the window from that using the following functions
// For coordinate transformations
void RenderWorld(void)
{
	// docs/viewport-upgrade-plan.md: the changed parts reach the frame at the end
	WorldDrawScope const world;

	// stage 9: the world's size for the zoom out, and its z-buffer
	ViewportZoomUpdateWorldExtent();
	SelectZBuffer();

	gfRenderFullThisFrame = FALSE;

	// If we are testing renderer, set background to pink!
	if (gTacticalStatus.uiFlags & DEBUGCLIFFS)
	{
		ColorFillVideoSurfaceArea(WorldTarget(), 0, gsVIEWPORT_WINDOW_START_Y, WorldLayerRight(), WorldLayerBottom(), Get16BPPColor(FROMRGB(0, 255, 0)));
		SetRenderFlags(RENDER_FLAG_FULL);
	}

	if (gTacticalStatus.uiFlags & SHOW_Z_BUFFER)
	{
		SetRenderFlags(RENDER_FLAG_FULL);
	}

	// For now here, update animated tiles
	if (COUNTERDONE(ANIMATETILES))
	{
		for (UINT32 i = 0; i != gusNumAnimatedTiles; ++i)
		{
			TILE_ANIMATION_DATA& a = *gTileDatabase[gusAnimatedTiles[i]].pAnimData;
			if (++a.bCurrentFrame >= a.ubNumFrames) a.bCurrentFrame = 0;
		}
	}

	// HERE, UPDATE GLOW INDEX
	if (COUNTERDONE(GLOW_ENEMYS))
	{
		gsCurrentGlowFrame     = (gsCurrentGlowFrame     + 1) % lengthof(gsGlowFrames);
		gsCurrentItemGlowFrame = (gsCurrentItemGlowFrame + 1) % NUM_ITEM_CYCLE_COLORS;
	}

	if (gRenderFlags & RENDER_FLAG_FULL)
	{
		// The world's zone of the frame is transparent again (layers active)
		WorldLayerClearFrame();

		gfRenderFullThisFrame = TRUE;
		gfTopMessageDirty     = TRUE;

		// Dirty the interface...
		fInterfacePanelDirty = DIRTYLEVEL2;

		// Apply scrolling sets some world variables
		ApplyScrolling(gsRenderCenterX, gsRenderCenterY, TRUE, FALSE);
		ResetLayerOptimizing();

		if (gRenderFlags & RENDER_FLAG_NOZ)
		{
			RenderStaticWorldRect(gsVIEWPORT_START_X, gsVIEWPORT_START_Y, WorldLayerRight(), WorldRenderBottom(), FALSE);
		}
		else
		{
			RenderStaticWorld();
		}

		if (!(gRenderFlags & RENDER_FLAG_SAVEOFF)) UpdateSaveBuffer();
	}
	else if (gRenderFlags & RENDER_FLAG_MARKED)
	{
		ResetLayerOptimizing();
		RenderMarkedWorld();
		if (!(gRenderFlags & RENDER_FLAG_SAVEOFF)) UpdateSaveBuffer();
	}

	if (!g_scroll_inertia               ||
			gRenderFlags & RENDER_FLAG_NOZ  ||
			gRenderFlags & RENDER_FLAG_FULL ||
			gRenderFlags & RENDER_FLAG_MARKED)
	{
		RenderDynamicWorld();
	}

	if (g_scroll_inertia) EmptyBackgroundRects();

	if (gRenderFlags & RENDER_FLAG_ROOMIDS)
	{
		RenderRoomInfo(gsStartPointX_M, gsStartPointY_M, gsStartPointX_S, gsStartPointY_S, gsEndXS, gsEndYS);
	}

#ifdef _DEBUG
	if (gRenderFlags & RENDER_FLAG_FOVDEBUG)
	{
		RenderFOVDebugInfo(gsStartPointX_M, gsStartPointY_M, gsStartPointX_S, gsStartPointY_S, gsEndXS, gsEndYS);
	}
	else if (gfDisplayCoverValues)
	{
		RenderCoverDebugInfo(gsStartPointX_M, gsStartPointY_M, gsStartPointX_S, gsStartPointY_S, gsEndXS, gsEndYS);
	}
	else if (gfDisplayGridNoVisibleValues)
	{
		RenderGridNoVisibleDebugInfo(gsStartPointX_M, gsStartPointY_M, gsStartPointX_S, gsStartPointY_S, gsEndXS, gsEndYS);
	}
#endif


	if (gRenderFlags & RENDER_FLAG_MARKED) ClearMarkedTiles();

	gRenderFlags &= ~(RENDER_FLAG_FULL | RENDER_FLAG_MARKED | RENDER_FLAG_ROOMIDS);

	if (gTacticalStatus.uiFlags & SHOW_Z_BUFFER)
	{
		// COPY Z BUFFER TO FRAME BUFFER
		SGPVSurface::Lock l(WorldTarget());
		UINT16* const pDestBuf = l.Buffer<UINT16>();

		for (UINT32 i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; ++i)
		{
			pDestBuf[i] = gpZBuffer[i];
		}
	}
}


static void CalcRenderParameters(INT16 sLeft, INT16 sTop, INT16 sRight, INT16 sBottom);
static void ResetRenderParameters(void);

// The tiles the moving things are looked for on when something of a vehicle, a wreck or
// a 3D helicopter in the air may be seen though its tile is well beyond the edges
// (CalcRenderParameters() reckons them)
struct FarTiles
{
	bool  wanted = false;
	INT32 start_x_m, start_y_m, start_x_s, start_y_s, end_x_s, end_y_s;
};
static FarTiles g_far_tiles;


// Where RenderTiles draws a tile's 40 x 20 pixels, were it as high as the low ground
static void TilePlace(INT32 const grid, INT32& x, INT32& y)
{
	INT16 dx;
	INT16 dy;
	FromCellToScreenCoordinates((grid % WORLD_COLS - 1) * CELL_X_SIZE - gsRenderCenterX, grid / WORLD_COLS * CELL_Y_SIZE - gsRenderCenterY, &dx, &dy);
	x = g_ui.m_tacticalMapCenterX + dx;
	y = g_ui.m_tacticalMapCenterY + dy;
}


// Start with a center X,Y,Z world coordinate and render direction
// Determine WorldIntersectionPoint and the starting block from these
// Then render away!
void RenderStaticWorldRect(INT16 sLeft, INT16 sTop, INT16 sRight, INT16 sBottom, BOOLEAN fDynamicsToo)
{
	// While scrolling the strips are not invalidated (the video manager copies
	// them itself): the world layer is told of them.
	WorldDrawScope const world;
	WorldDrawAddRect(sLeft, sTop, sRight, sBottom);

	// Calculate render starting parameters
	CalcRenderParameters(sLeft, sTop, sRight, sBottom);

	// Reset layer optimizations
	ResetLayerOptimizing();

	RenderTiles const RenderTiles(gsLStartPointX_M, gsLStartPointY_M, gsLStartPointX_S, gsLStartPointY_S, gsLEndXS, gsLEndYS);

	// STATICS
	RenderTiles(TILES_BASE, RENDER_STATIC_LAND);
	RenderTiles(TILES_NONE, RENDER_STATIC_LAND);
	RenderTiles(TILES_NONE, RENDER_STATIC_OBJECTS);

	if (gRenderFlags & RENDER_FLAG_SHADOWS)
	{
		RenderTiles(TILES_NONE, RENDER_STATIC_SHADOWS);
	}

	RenderTiles(TILES_NONE,
		RENDER_STATIC_STRUCTS,
		RENDER_STATIC_ROOF,
		RENDER_STATIC_ONROOF,
		RENDER_STATIC_TOPMOST);

	//ATE: Do obsucred layer!
	RenderTiles(TILES_OBSCURED, RENDER_STATIC_STRUCTS, RENDER_STATIC_ONROOF);

	if (fDynamicsToo)
	{
		// DYNAMICS
		FarTiles const& f = g_far_tiles;
		class RenderTiles const RenderMoving = f.wanted ?
			::RenderTiles(f.start_x_m, f.start_y_m, f.start_x_s, f.start_y_s, f.end_x_s, f.end_y_s) : RenderTiles;
		RenderMoving(TILES_NONE,
			RENDER_DYNAMIC_LAND,
			RENDER_DYNAMIC_OBJECTS,
			RENDER_DYNAMIC_SHADOWS,
			RENDER_DYNAMIC_STRUCT_MERCS,
			RENDER_DYNAMIC_MERCS,
			RENDER_DYNAMIC_STRUCTS,
			RENDER_DYNAMIC_ROOF,
			RENDER_DYNAMIC_HIGHMERCS,
			RENDER_DYNAMIC_ONROOF);
		RenderMoving(TILES_NONE, RENDER_DYNAMIC_ROTORS);
		RenderMoving(TILES_NONE, RENDER_DYNAMIC_AIR);

		SumAdditiveLayerOptimization();
	}

	ResetRenderParameters();

	if (!gfDoVideoScroll) InvalidateRegionEx(sLeft, sTop, sRight, sBottom);
}


static void RenderStaticWorld(void)
{
	// Calculate render starting parameters
	CalcRenderParameters(gsVIEWPORT_START_X, gsVIEWPORT_START_Y, WorldLayerRight(), WorldRenderBottom());

	// Clear z-buffer
	std::fill_n(gpZBuffer, WorldRenderBottom() * ZBufferWidth(), LAND_Z_LEVEL);

	FreeBackgroundRectType(BGND_FLAG_ANIMATED);
	InvalidateBackgroundRects();

	RenderTiles const RenderTiles(gsLStartPointX_M, gsLStartPointY_M, gsLStartPointX_S, gsLStartPointY_S, gsLEndXS, gsLEndYS);

	// Every ground tile, always: where nothing is drawn here the last frame's picture
	// stays, and UpdateSaveBuffer() makes it the background. (Once the tiles wholly
	// hidden by something were left out, found by the Z buffer after the moving things
	// were drawn: a vehicle hid some too, and there pieces of it and of its shadow
	// stayed behind; docs/vehicles-current-implementation.md, section 25)
	// First the ground below the raised tiles: the cliffs' pictures leave gaps.
	RenderTiles(TILES_BASE, RENDER_STATIC_LAND);
	RenderTiles(TILES_NONE, RENDER_STATIC_LAND);
	RenderTiles(TILES_NONE, RENDER_STATIC_OBJECTS);

	if (gRenderFlags & RENDER_FLAG_SHADOWS)
	{
		RenderTiles(TILES_NONE, RENDER_STATIC_SHADOWS);
	}

	RenderTiles(TILES_NONE,
		RENDER_STATIC_STRUCTS,
		RENDER_STATIC_ROOF,
		RENDER_STATIC_ONROOF,
		RENDER_STATIC_TOPMOST);

	//ATE: Do obsucred layer!
	RenderTiles(TILES_OBSCURED, RENDER_STATIC_STRUCTS, RENDER_STATIC_ONROOF);

	InvalidateRegionEx(gsVIEWPORT_START_X, gsVIEWPORT_WINDOW_START_Y, WorldLayerRight(), WorldLayerBottom());
	ResetRenderParameters();
}


struct ViewPart
{
	INT32 left, top, right, bottom;
	INT32 Area() const { return (right - left) * (bottom - top); }
};


// The parts of the view the pictures on the marked tiles may reach into. Tiles near
// one another share a part.
static std::vector<ViewPart> PartsOfMarkedTiles(void)
{
	ViewPart const view = { gsVIEWPORT_START_X, gsVIEWPORT_WINDOW_START_Y, WorldLayerRight(), WorldLayerBottom() };
	std::vector<ViewPart> parts;
	for (INT32 i = 0; i != WORLD_MAX; ++i)
	{
		MAP_ELEMENT const& me = gpWorldLevelData[i];
		if (!(me.uiFlags & MAPELEMENT_REDRAW)) continue;

		INT32 x;
		INT32 y;
		TilePlace(i, x, y);
		y += gsRenderHeight - me.sHeight;
		INT32 const down = std::max<INT32>(STATIC_REACH_DOWN, me.sHeight); // its ground lies on the low ground too
		ViewPart p =
		{
			std::max<INT32>(x - STATIC_REACH_X,                view.left),
			std::max<INT32>(y - WORLD_TILE_Y * 11,             view.top),
			std::min<INT32>(x + WORLD_TILE_X + STATIC_REACH_X, view.right),
			std::min<INT32>(y + WORLD_TILE_Y + down,           view.bottom)
		};
		if (p.left >= p.right || p.top >= p.bottom) continue;

		// joined with another part where this makes less to draw
		for (size_t k = 0; k < parts.size();)
		{
			ViewPart const& q = parts[k];
			ViewPart const both = { std::min(p.left, q.left), std::min(p.top, q.top), std::max(p.right, q.right), std::max(p.bottom, q.bottom) };
			if (both.Area() > p.Area() + q.Area())
			{
				++k;
				continue;
			}
			p = both;
			parts.erase(parts.begin() + k);
			k = 0;
		}
		parts.push_back(p);
	}

	// parts lying partly over one another may come to more than the view itself
	INT32 area = 0;
	for (ViewPart const& p : parts) area += p.Area();
	if (area > view.Area()) parts.assign(1, view);
	return parts;
}


// Draws anew the parts of the view where the marked tiles are (their light has changed,
// an item has gone), all that is there and with the z-buffer cleared: the picture is that
// of a full redraw. (Once only the pictures on the marked tiles were drawn, over the old
// ones: bushes and rubble kept their old light, the z-buffer held them already, and what
// is seen through a wall vanished behind it.)
static void RenderMarkedWorld(void)
{
	RestoreBackgroundRects();
	FreeBackgroundRectType(BGND_FLAG_ANIMATED);
	InvalidateBackgroundRects();

	for (ViewPart const& p : PartsOfMarkedTiles())
	{
		RenderWorldPart(p.left, p.top, p.right, p.bottom, FALSE);
		// (the world's own layer has been told of it there)
		if (!WorldLayerOn()) InvalidateRegionEx(p.left, p.top, p.right, p.bottom);
	}
}


// An aeroplane's strike over the map (Aeroplane_StrikeFlight.h): it stands on no tile and comes from
// beyond the map's edges. Its shadows on all that lies below, or the rest over everything
static void RenderAeroplaneStrike(bool const shadows, UINT32 const uiFlags)
{
	using Kind = AeroplaneStrikeScene::Kind;
	AeroplaneStrikeScene const* const scene = AeroplaneStrikeSceneNow();
	if (!scene) return;

	// the target's middle on the screen
	INT16 cell_x, cell_y, dx, dy;
	ConvertGridNoToCenterCellXY(scene->target, &cell_x, &cell_y);
	FromCellToScreenCoordinates(cell_x - gsRenderCenterX, cell_y - gsRenderCenterY, &dx, &dy);
	INT32 const x0 = g_ui.m_tacticalMapCenterX + dx - gsRenderWorldOffsetX;
	INT32 const y0 = g_ui.m_tacticalMapCenterY + dy - gsRenderWorldOffsetY + gsRenderHeight - gpWorldLevelData[scene->target].sHeight;

	SGPVSurface::Lockable lock;
	UINT16* buf   = NULL;
	UINT32  pitch = 0;
	if (!(uiFlags & TILES_DIRTY))
	{
		lock.Lock(WorldTarget());
		buf   = lock.Buffer<UINT16>();
		pitch = lock.Pitch();
	}
	BackgroundFlags const dirty = BGND_FLAG_SINGLE | BGND_FLAG_ANIMATED;

	if (shadows)
	{
		for (Kind const kind : { Kind::WEAPON_SHADOW, Kind::AEROPLANE_SHADOW })
		{
			HelicopterPictures p{};
			size_t n = 0;
			AeroplaneStrikeScene::Sprite const* one = NULL;
			for (AeroplaneStrikeScene::Sprite const& s : scene->sprites)
			{
				if (s.kind != kind || n == std::size(p.film_shadows)) continue;
				p.film_shadows[n++] = { s.vo, s.frame, 0, 0 };
				one = &s; // (all of a kind are at one place)
			}
			if (!one) continue;
			INT32 const height = INT32(std::lround(one->height));
			RenderHelicopterShadow(p, x0 + INT32(std::lround(one->x)), y0 + INT32(std::lround(one->y)) - height, height,
				uiFlags, dirty, NULL, 0, buf, pitch);
		}
		return;
	}

	// in the day's or the night's light, at its own brightness, as on the ground
	SOLDIERTYPE const& s = *scene->aeroplane;
	UINT8  const level      = CharacterShadeLevel(ubAmbientLightLevel, false);
	double const brightness = TankBrightness(s, GetSoldierAnimationSurface(&s));
	UINT16 const* const shade_table = s.pShades[level];
	static UINT16 table[256];
	if (shade_table) DarkenShadeTable(shade_table, brightness, table);
	RGBAShade const rgba = DarkenedRGBAShade(s.rgbaShades[level], brightness);
	// (the ground's own light would make white smoke bright blue at night)
	RGBAShade const smoke_shade = s.rgbaShades[level];

	HelicopterArea smoke; // (all of its puffs as one)
	for (AeroplaneStrikeScene::Sprite const& i : scene->sprites)
	{
		if (i.kind == Kind::AEROPLANE_SHADOW || i.kind == Kind::WEAPON_SHADOW) continue;
		INT32 const x = x0 + INT32(std::lround(i.x));
		INT32 const y = y0 + INT32(std::lround(i.y - i.height));
		if (uiFlags & TILES_DIRTY)
		{
			HelicopterArea area;
			(i.kind == Kind::SMOKE ? smoke : area).Add({ i.vo, i.frame, 0, 0 }, x, y);
			area.Register(dirty);
		}
		else if (i.vo->IsRGBA())
		{
			RGBAShade const& shade = i.kind == Kind::SHINES ? RGBA_SHADE_NONE : i.kind == Kind::SMOKE ? smoke_shade : rgba;
			Blt32BPPDataTo16BPPBufferShadeZ(buf, pitch, NULL, 0, i.vo, x, y, i.frame, &gClippingRect, shade, NULL, false, false, false, true);
		}
		else
		{
			Blt8BPPDataTo16BPPBufferTransShadowClip(buf, pitch, i.vo, x, y, i.frame, &gClippingRect,
				i.kind == Kind::SHINES || !shade_table ? i.vo->CurrentShade() : table);
		}
	}
	smoke.Register(dirty);
}


static void RenderDynamicWorld(void)
{
	CalcRenderParameters(gsVIEWPORT_START_X, gsVIEWPORT_START_Y, WorldLayerRight(), WorldRenderBottom());

	RestoreBackgroundRects();

	RenderTiles const RenderView(gsStartPointX_M, gsStartPointY_M, gsStartPointX_S, gsStartPointY_S, gsEndXS, gsEndYS);
	FarTiles const& f = g_far_tiles;
	RenderTiles const RenderTiles = f.wanted ?
		::RenderTiles(f.start_x_m, f.start_y_m, f.start_x_s, f.start_y_s, f.end_x_s, f.end_y_s) : RenderView;

	RenderTiles(TILES_DIRTY,
		RENDER_DYNAMIC_OBJECTS,
		RENDER_DYNAMIC_SHADOWS,
		RENDER_DYNAMIC_STRUCT_MERCS,
		RENDER_DYNAMIC_MERCS,
		RENDER_DYNAMIC_STRUCTS,
		RENDER_DYNAMIC_HIGHMERCS,
		RENDER_DYNAMIC_ROOF,
		RENDER_DYNAMIC_ONROOF,
		RENDER_DYNAMIC_ROTORS,
		RENDER_DYNAMIC_AIR,
		RENDER_DYNAMIC_TOPMOST);
	RenderAeroplaneStrike(true,  TILES_DIRTY);
	RenderAeroplaneStrike(false, TILES_DIRTY);

	// The tactical placement (1:1 view) has no tactical panel: its own panel
	// is drawn over the world afterwards.
	if ((!GameMode::getInstance()->isEditorMode() || !gfEditMode) && !gfTacticalPlacementGUIActive)
	{
		// The world drawn so far reaches the frame before the panel is drawn
		// over it, the panel is not part of the world.
		WorldDrawFlush();
		WorldDrawPause const ui;
		RenderTacticalInterface();
	}

	SaveBackgroundRects();

	RenderTiles(TILES_NONE,
		RENDER_DYNAMIC_OBJECTS,
		RENDER_DYNAMIC_SHADOWS,
		RENDER_DYNAMIC_STRUCT_MERCS,
		RENDER_DYNAMIC_MERCS,
		RENDER_DYNAMIC_STRUCTS);

	RenderTiles(TILES_NONE,
		RENDER_DYNAMIC_ROOF,
		RENDER_DYNAMIC_HIGHMERCS,
		RENDER_DYNAMIC_ONROOF);

	// the 3D helicopters: the rotors of those on the ground, then those in the air
	RenderTiles(TILES_NONE, RENDER_DYNAMIC_ROTORS);
	RenderTiles(TILES_NONE, RENDER_DYNAMIC_AIR);
	RenderAeroplaneStrike(true, TILES_NONE);

	// ATE: check here for mouse over structs.....
	RenderView(TILES_DYNAMIC_CHECKFOR_INT_TILE, RENDER_DYNAMIC_TOPMOST);
	RenderAeroplaneStrike(false, TILES_NONE);

	SumAdditiveLayerOptimization();
	ResetRenderParameters();
}


static BOOLEAN HandleScrollDirections(UINT32 ScrollFlags, INT16 sScrollXStep, INT16 sScrollYStep, BOOLEAN fCheckOnly)
{
	// printf("HandleScrollDirections: %d, (%4d, %4d), %d\n", ScrollFlags, sScrollXStep, sScrollYStep, fCheckOnly);
	INT16 scroll_x = 0;
	if (ScrollFlags & SCROLL_LEFT)  scroll_x -= sScrollXStep;
	if (ScrollFlags & SCROLL_RIGHT) scroll_x += sScrollXStep;

	INT16 scroll_y = 0;
	if (ScrollFlags & SCROLL_UP)    scroll_y -= sScrollYStep;
	if (ScrollFlags & SCROLL_DOWN)  scroll_y += sScrollYStep;

	if (scroll_x != 0)
	{
		// Check horizontal
		INT16 sTempX_W;
		INT16 sTempY_W;
		FromScreenToCellCoordinates(scroll_x, 0, &sTempX_W, &sTempY_W);
		const INT16 sTempRenderCenterX = gsRenderCenterX + sTempX_W;
		const INT16 sTempRenderCenterY = gsRenderCenterY + sTempY_W;
		if (!ApplyScrolling(sTempRenderCenterX, sTempRenderCenterY, FALSE, fCheckOnly, ScrollType_Horizontal))
		{
			scroll_x = 0;
		}
	}

	if (scroll_y != 0)
	{
		// Check vertical
		INT16 sTempX_W;
		INT16 sTempY_W;
		FromScreenToCellCoordinates(0, scroll_y, &sTempX_W, &sTempY_W);
		const INT16 sTempRenderCenterX = gsRenderCenterX + sTempX_W;
		const INT16 sTempRenderCenterY = gsRenderCenterY + sTempY_W;
		if (!ApplyScrolling(sTempRenderCenterX, sTempRenderCenterY, FALSE, fCheckOnly, ScrollType_Vertical))
		{
			scroll_y = 0;
		}
	}

	const BOOLEAN fAGoodMove = (scroll_x != 0 || scroll_y != 0);

	if( fAGoodMove && !fCheckOnly && !( gRenderFlags & RENDER_FLAG_FULL )) {
		ScrollBackground( scroll_x, scroll_y );
	}

	return fAGoodMove;
}


static UINT ScrollSpeed(void)
{
	UINT speed = 20 << (_KeyDown(SHIFT) ? 2 : gubCurScrollSpeedID);
	if (!gfDoVideoScroll) speed *= 2;
	return speed;
}


// While the viewport is zoomed, scrolling where the world cannot move any
// further (the map's edge) moves the zoomed part of the frame instead, so
// every edge of the map can be reached. Same speed as scrolling the world:
// ScrollSpeed() pixels per NEXTSCROLL (20 ms), half of it vertically.
static void PanZoomedViewport(UINT32 const ScrollFlags)
{
	static UINT32 uiLastPanTime = 0;
	UINT32 const now = GetClock();
	UINT32 const dt  = std::min<UINT32>(now - uiLastPanTime, 50);
	uiLastPanTime = now;

	if (ScrollFlags == 0 || !ViewportZoomIsActive()) return;

	INT16 const speed = ScrollSpeed();
	INT32 const step  = std::max<INT32>(1, speed * dt / 20);

	INT32 dx = 0;
	INT32 dy = 0;
	if (ScrollFlags & SCROLL_LEFT  && !HandleScrollDirections(SCROLL_LEFT,  speed, speed / 2, TRUE)) dx -= step;
	if (ScrollFlags & SCROLL_RIGHT && !HandleScrollDirections(SCROLL_RIGHT, speed, speed / 2, TRUE)) dx += step;
	if (ScrollFlags & SCROLL_UP    && !HandleScrollDirections(SCROLL_UP,    speed, speed / 2, TRUE)) dy -= std::max<INT32>(1, step / 2);
	if (ScrollFlags & SCROLL_DOWN  && !HandleScrollDirections(SCROLL_DOWN,  speed, speed / 2, TRUE)) dy += std::max<INT32>(1, step / 2);
	ViewportZoomPan(dx, dy);
}


void ScrollWorld(void)
{
	SelectZBuffer(); // the scroll steps draw the world's edges
	static UINT8   ubOldScrollSpeed        = 0;
	static BOOLEAN fFirstTimeInSlideToMode = TRUE;

	if (gfIgnoreScrollDueToCenterAdjust)
	{
		//	gfIgnoreScrollDueToCenterAdjust = FALSE;
		return;
	}

	BOOLEAN fIgnoreInput = FALSE;

	// While mercs come out of a helicopter the UI is locked, but the player looks around the map
	// as he likes: only what would move the camera by itself stays locked (SetRenderCenter()).
	bool const watches_drop = IsHelicopterRunActive();
	if (watches_drop) gTacticalStatus.sSlideTarget = NOWHERE;

	if (gfIgnoreScrolling && !watches_drop) return;
	if (gCurrentUIMode == LOCKUI_MODE && !watches_drop) fIgnoreInput = TRUE;

	// If in editor, ignore scrolling if any of the shift keys pressed with arrow keys
	if (gfEditMode && _KeyDown(CTRL)) return;

	if (_KeyDown(ALT)) return;

	UINT32 ScrollFlags = 0;
	BOOLEAN fIsScrollingByOffset = gsScrollXOffset != 0 || gsScrollYOffset != 0;

	do
	{
		// Check for sliding
		if (gTacticalStatus.sSlideTarget != NOWHERE)
		{
			// Ignore all input...
			// Check if we have reached out dest!
			if (fFirstTimeInSlideToMode)
			{
				ubOldScrollSpeed = gubCurScrollSpeedID;
				fFirstTimeInSlideToMode = FALSE;

				// The slide brings the target to the render center: it has to
				// end up in the zoomed part of the viewport too.
				ViewportZoomCenterCrop();
			}

			ScrollFlags = 0;
			INT8 bDirection;
			if (SoldierLocationRelativeToScreen(gTacticalStatus.sSlideTarget, &bDirection, &ScrollFlags) &&
					GridNoOnVisibleWorldTile(gTacticalStatus.sSlideTarget))
			{
				static const UINT32 gScrollDirectionFlags[] =
				{
					SCROLL_UP | SCROLL_RIGHT,
					SCROLL_RIGHT,
					SCROLL_DOWN | SCROLL_RIGHT,
					SCROLL_DOWN,
					SCROLL_DOWN | SCROLL_LEFT,
					SCROLL_LEFT,
					SCROLL_UP | SCROLL_LEFT,
					SCROLL_UP,
				};

				ScrollFlags  = gScrollDirectionFlags[bDirection];
				fIgnoreInput = TRUE;
			}
			else
			{
				// We've stopped!
				gTacticalStatus.sSlideTarget = NOWHERE;
			}
		}
		else
		{
			// Restore old scroll speed
			if (!fFirstTimeInSlideToMode)
			{
				gubCurScrollSpeedID = ubOldScrollSpeed;
			}
			fFirstTimeInSlideToMode = TRUE;
		}

		if (!fIgnoreInput)
		{
			// Check keys
			if (_KeyDown(SDLK_UP))    ScrollFlags |= SCROLL_UP;
			if (_KeyDown(SDLK_DOWN))  ScrollFlags |= SCROLL_DOWN;
			if (_KeyDown(SDLK_RIGHT)) ScrollFlags |= SCROLL_RIGHT;
			if (_KeyDown(SDLK_LEFT))  ScrollFlags |= SCROLL_LEFT;

			// Do mouse - PUT INTO A TIMER!
			// Put a counter on starting from mouse, if we have not started already!
			if (!g_scroll_inertia && !gfScrollPending)
			{
				if (!COUNTERDONE(STARTSCROLL)) break;
			}

			if (!gfIsUsingTouch && !fIsScrollingByOffset) {
				// The screen edges: the real mouse position, not the zoomed one.
				if (gusPhysMouseYPos <  NO_PX_SHOW_EXIT_CURS)                       ScrollFlags |= SCROLL_UP;
				if (gusPhysMouseYPos >= SCREEN_HEIGHT - NO_PX_SCROLL_DOWN_TRIGGER)  ScrollFlags |= SCROLL_DOWN;
				// (next to the 1366x768 side strips where these are shown)
				if (InTacticalRightEdgeZone(gusPhysMouseXPos, gusPhysMouseYPos)) ScrollFlags |= SCROLL_RIGHT;
				if (InTacticalLeftEdgeZone( gusPhysMouseXPos, gusPhysMouseYPos)) ScrollFlags |= SCROLL_LEFT;
			}
		}
	}
	while (FALSE);

	PanZoomedViewport(ScrollFlags);

	BOOLEAN fAGoodMove   = FALSE;
	INT16   sScrollXStep = -1;
	INT16   sScrollYStep = -1;
	if (ScrollFlags != 0)
	{
		// Adjust speed based on whether shift is down
		const UINT speed = ScrollSpeed();
		sScrollXStep = speed;
		sScrollYStep = speed / 2;

		fAGoodMove = HandleScrollDirections(ScrollFlags, sScrollXStep, sScrollYStep, TRUE);
	} else if (fIsScrollingByOffset) {
		if (std::abs(gsScrollXOffset) >= MIN_SCROLL_OFFSET_X || std::abs(gsScrollYOffset) >= MIN_SCROLL_OFFSET_Y) {
			sScrollXStep = (gsScrollXOffset / MIN_SCROLL_OFFSET_X) * MIN_SCROLL_OFFSET_X;
			sScrollYStep = (gsScrollYOffset / MIN_SCROLL_OFFSET_Y) * MIN_SCROLL_OFFSET_Y;
			if (sScrollXStep != 0) {
				ScrollFlags |= (sScrollXStep > 0) ? SCROLL_LEFT : SCROLL_RIGHT;
			}
			if (sScrollYStep != 0) {
				ScrollFlags |= (sScrollYStep > 0) ? SCROLL_UP : SCROLL_DOWN;
			}
			sScrollXStep = std::abs(sScrollXStep);
			sScrollYStep = std::abs(sScrollYStep);

			fAGoodMove = HandleScrollDirections(ScrollFlags, sScrollXStep, sScrollYStep, TRUE);
		}
	}

	// Has this been an OK scroll?
	if (fAGoodMove)
	{
		if (COUNTERDONE(NEXTSCROLL) || fIsScrollingByOffset)
		{
			// Are we starting a new scroll?
			if (!g_scroll_inertia && !gfScrollPending)
			{
				// We are starting to scroll - setup scroll pending
				gfScrollPending = TRUE;

				// Remove any interface stuff
				ClearInterface();

				// Return so that next frame things will be erased!
				return;
			}

			// If here, set scroll pending to false
			gfScrollPending = FALSE;

			g_scroll_inertia = true;

			if (fIsScrollingByOffset) {
				SetRenderFlags(RENDER_FLAG_FULL);
				gsScrollXOffset %= MIN_SCROLL_OFFSET_X;
				gsScrollYOffset %= MIN_SCROLL_OFFSET_Y;
			}
			// Now we actually begin our scrolling
			HandleScrollDirections(ScrollFlags, sScrollXStep, sScrollYStep, FALSE);
		}
	}
	else
	{
		// ATE: Also if scroll pending never got to scroll....
		if (gfScrollPending)
		{
			// Do a complete rebuild!
			gfScrollPending = FALSE;

			// Restore Interface!
			RestoreInterface();

			DeleteVideoOverlaysArea();
		}

		// Check if we have just stopped scrolling!
		if (g_scroll_inertia)
		{
			SetRenderFlags(RENDER_FLAG_FULL);

			// Restore Interface!
			RestoreInterface();

			DeleteVideoOverlaysArea();
		}

		g_scroll_inertia = false;
		gfScrollPending  = FALSE;
	}
}


void InitRenderParams(UINT8 ubRestrictionID)
{
	// FIXME incorrect use of CELL_X_SIZE/CELL_Y_SIZE and WORLD_ROWS/WORLD_COLS
	//       it only works as intended because they have the same value as the counterpart
	INT16 gTopLeftWorldLimitX;     // XXX HACK000E
	INT16 gTopLeftWorldLimitY;     // XXX HACK000E
	INT16 gBottomRightWorldLimitX; // XXX HACK000E
	INT16 gBottomRightWorldLimitY; // XXX HACK000E
	switch (ubRestrictionID)
	{
		case 0: // Default!
			gTopLeftWorldLimitX = CELL_X_SIZE;
			gTopLeftWorldLimitY = CELL_X_SIZE * WORLD_ROWS / 2;

			gBottomRightWorldLimitX = CELL_Y_SIZE * WORLD_COLS;
			gBottomRightWorldLimitY = CELL_X_SIZE * WORLD_ROWS / 2;
			break;

		case 1: // BAEMENT LEVEL 1
			gTopLeftWorldLimitX = CELL_X_SIZE * WORLD_ROWS * 3 / 10;
			gTopLeftWorldLimitY = CELL_X_SIZE * WORLD_ROWS     /  2;

			gBottomRightWorldLimitX = CELL_X_SIZE * WORLD_ROWS * 7 / 10;
			gBottomRightWorldLimitY = CELL_X_SIZE * WORLD_ROWS     /  2;
			break;

		default: abort(); // HACK000E
	}

	// A new map (sector change, basement, loaded game): back to no zoom.
	ViewportZoomReset();

	// Convert Bounding box into screen coords
	FromCellToScreenCoordinates(gTopLeftWorldLimitX,     gTopLeftWorldLimitY,     &gsLeftX, &gsTopY);
	FromCellToScreenCoordinates(gBottomRightWorldLimitX, gBottomRightWorldLimitY, &gsRightX, &gsBottomY);

	// Adjust for interface height tabbing!
	gsTopY += ROOF_LEVEL_HEIGHT;

	SLOGD("World Screen Width {} Height {}", gsRightX - gsLeftX, gsBottomY - gsTopY);

	// Determine scale factors
	// First scale world screen coords for VIEWPORT ratio
	const double dWorldX = gsRightX - gsLeftX;
	const double dWorldY = gsBottomY - gsTopY;

	// for the 88x44 radar; Radar_Screen.cc scales them to its current size
	gdScaleX = (double)RADAR_WINDOW_SMALL_WIDTH  / dWorldX;
	gdScaleY = (double)RADAR_WINDOW_SMALL_HEIGHT / dWorldY;

	gdBigScaleX = (double)RADAR_WINDOW_BIG_WIDTH  / dWorldX;
	gdBigScaleY = (double)RADAR_WINDOW_BIG_HEIGHT / dWorldY;

	const UINT32 n = NUM_ITEM_CYCLE_COLORS;
	for (UINT32 i = 0; i < n; ++i)
	{
		const UINT32 l = (i < n / 2 ? i + 1 : n - i) * (250 / (n / 2));
		us16BPPItemCycleWhiteColors[i]  = Get16BPPColor(FROMRGB(l, l, l));
		us16BPPItemCycleRedColors[i]    = Get16BPPColor(FROMRGB(l, 0, 0));
		us16BPPItemCycleYellowColors[i] = Get16BPPColor(FROMRGB(l, l, 0));
	}

	gusNormalItemOutlineColor = Get16BPPColor(FROMRGB(255, 255, 255));
	gusYellowItemOutlineColor = Get16BPPColor(FROMRGB(255, 255,   0));
}

/** This function checks whether the render screen can be moved to new position. */
static BOOLEAN ApplyScrolling(INT16 sTempRenderCenterX, INT16 sTempRenderCenterY, BOOLEAN fForceAdjust, BOOLEAN fCheckOnly,
				ScrollType scrollType)
{
	// The view goes from tile to tile. Only after an aeroplane that takes off it goes by cells:
	// so fast an aeroplane would tremble in a view that jumps by whole tiles.
	bool const by_cells = AeroplaneOnRunwayGoesOn() || AeroplaneStrikeMovesCamera();
	if (!by_cells)
	{
		// Make sure it's a multiple of 5
		sTempRenderCenterX = sTempRenderCenterX / CELL_X_SIZE * CELL_X_SIZE + CELL_X_SIZE / 2;
		sTempRenderCenterY = sTempRenderCenterY / CELL_X_SIZE * CELL_Y_SIZE + CELL_Y_SIZE / 2;
	}

	// From render center in world coords, convert to render center in "screen" coords
	INT16 sScreenCenterX;
	INT16 sScreenCenterY;
	FromCellToScreenCoordinates(sTempRenderCenterX, sTempRenderCenterY, &sScreenCenterX, &sScreenCenterY);

	// Adjust for offset position on screen
	sScreenCenterX -=  0;
	sScreenCenterY -= 10;

	const INT16 sX_S = g_ui.m_tacticalMapCenterX;
	const INT16 sY_S = g_ui.m_tacticalMapCenterY;

	// The tactical placement's panel covers a part of the view: the world may
	// go that much further, so the map's edge can be brought out from under it.
	const INT16 top_padding    = SCROLL_TOP_PADDING    - gsScrollTopExtra;
	const INT16 bottom_padding = SCROLL_BOTTOM_PADDING + gsScrollBottomExtra;

	// Get corners in screen coords
	const INT16 sTopLeftWorldX = sScreenCenterX - sX_S;
	const INT16 sTopLeftWorldY = sScreenCenterY - sY_S;

	const INT16 sBottomRightWorldX = sScreenCenterX + sX_S;
	const INT16 sBottomRightWorldY = sScreenCenterY + sY_S;

	// Checking if screen shows areas outside of the map
	const BOOLEAN fOutLeft   = (gsLeftX + SCROLL_LEFT_PADDING > sTopLeftWorldX);
	const BOOLEAN fOutRight  = (gsRightX + SCROLL_RIGHT_PADDING < sBottomRightWorldX);
	const BOOLEAN fOutTop    = (gsTopY + top_padding >= sTopLeftWorldY);            /* top of the screen is above top of the map */
	const BOOLEAN fOutBottom = (gsBottomY + bottom_padding < sBottomRightWorldY);          /* bottom of the screen is below bottom if the map */

	const int mapHeight = (gsBottomY + bottom_padding) - (gsTopY + top_padding);
	const int screenHeight = 2 * sY_S;

	const int mapWidth = (gsRightX + SCROLL_RIGHT_PADDING) - (gsLeftX + SCROLL_LEFT_PADDING);
	const int screenWidth = 2 * sX_S; // the world shown (zoomed out: larger)

	BOOLEAN fScrollGood = FALSE;

	if (!fOutRight && !fOutLeft && !fOutTop && !fOutBottom)
	{
		// Nothing goes outside the borders of the map.
		// Can change render center.
		fScrollGood = TRUE;
	}
	else
	{
		// Something is outside the border.
		// Let's check if we can move horizontally or vertically.

		if((scrollType == ScrollType_Horizontal)
			&& (((sTempRenderCenterX < gsRenderCenterX) && !fOutLeft)                /** moving left */
			|| ((sTempRenderCenterX > gsRenderCenterX) && !fOutRight)))            /** moving right */
		{
			// can move
			fScrollGood = TRUE;
		}

		if((scrollType == ScrollType_Vertical)
			&& (((sTempRenderCenterY < gsRenderCenterY) && !fOutTop)
			|| ((sTempRenderCenterY > gsRenderCenterY) && !fOutBottom)))
		{
			// can move
			fScrollGood = TRUE;
		}
	}

	// If in editor, anything goes
	if (gfEditMode && _KeyDown(SHIFT)) fScrollGood = TRUE;

	if (!fScrollGood)
	{
		if (fForceAdjust)
		{
			INT16 newScreenCenterX = sScreenCenterX;
			INT16 newScreenCenterY = sScreenCenterY;

			if (screenHeight > mapHeight)
			{
				// printf("screen height is bigger than map height\n");
				newScreenCenterY = gsCY + (top_padding + bottom_padding) / 2;
			}
			else if (fOutTop)
			{
				newScreenCenterY = gsTopY + top_padding + sY_S;
			}
			else if (fOutBottom)
			{
				newScreenCenterY = gsBottomY + bottom_padding - sY_S;
			}

			if (screenWidth > mapWidth)
			{
				// printf("screen width is bigger than map width\n");
				newScreenCenterX = gsCX + (SCROLL_LEFT_PADDING + SCROLL_RIGHT_PADDING) / 2;
			}
			else if (fOutLeft)
			{
				newScreenCenterX = gsLeftX + SCROLL_LEFT_PADDING + sX_S;
			}
			else if (fOutRight)
			{
				newScreenCenterX = gsRightX + SCROLL_RIGHT_PADDING - sX_S;
			}

			INT16 sTempPosX_W;
			INT16 sTempPosY_W;
			FromScreenToCellCoordinates(newScreenCenterX, newScreenCenterY, &sTempPosX_W, &sTempPosY_W);
			sTempRenderCenterX = sTempPosX_W;
			sTempRenderCenterY = sTempPosY_W;
			fScrollGood = TRUE;
		}
	}

	if (fScrollGood && !fCheckOnly)
	{
		// Make sure it's a multiple of 5
		gsRenderCenterX = by_cells ? sTempRenderCenterX : INT16(sTempRenderCenterX / CELL_X_SIZE * CELL_X_SIZE + CELL_X_SIZE / 2);
		gsRenderCenterY = by_cells ? sTempRenderCenterY : INT16(sTempRenderCenterY / CELL_X_SIZE * CELL_Y_SIZE + CELL_Y_SIZE / 2);

		gsTopLeftWorldX = sTopLeftWorldX - gsLeftX;
		gsTopLeftWorldY = sTopLeftWorldY - gsTopY;

		gsBottomRightWorldX = sBottomRightWorldX - gsLeftX;
		gsBottomRightWorldY = sBottomRightWorldY - gsTopY;

		gfScrolledToLeft   = std::abs(sTopLeftWorldX  - gsLeftX) <= std::abs(SCROLL_LEFT_PADDING);
		gfScrolledToRight  = std::abs(sBottomRightWorldX  - gsRightX) <= std::abs(SCROLL_RIGHT_PADDING) + CELL_X_SIZE;
		gfScrolledToTop    = std::abs(sTopLeftWorldY  - gsTopY) <= std::abs(top_padding);
		gfScrolledToBottom = std::abs(sBottomRightWorldY  - gsBottomY) <= std::abs(bottom_padding) + CELL_Y_SIZE * 2;

		SetPositionSndsVolumeAndPanning();
	}

	return fScrollGood;
}


static void ClearMarkedTiles(void)
{
	FOR_EACH_WORLD_TILE(i)
	{
		i->uiFlags &= ~MAPELEMENT_REDRAW;
	}
}


#define Z_STRIP_DELTA_Y  (Z_SUBLAYERS * 10)

/**********************************************************************************************
Blt8BPPDataTo16BPPBufferTransZIncClip

	Blits an image into the destination buffer, using an ETRLE brush as a source, and a 16-bit
	buffer as a destination. As it is blitting, it checks the Z value of the ZBuffer, and if the
	pixel's Z level is below that of the current pixel, it is written on, and the Z value is
	updated to the current value, for any non-transparent pixels. The Z-buffer is 16 bit, and
	must be the same dimensions (including Pitch) as the destination.

**********************************************************************************************/
static void Blt8BPPDataTo16BPPBufferTransZIncClip(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion)
{
	UINT32 Unblitted;
	INT32  LSCount;
	UINT16 usZLevel, usZColsToGo, usZIndex;

	Assert(hSrcVObject != NULL);
	Assert(pBuffer     != NULL);

	// Get Offsets from Index into structure
	ETRLEObject const& pTrav    = hSrcVObject->SubregionProperties(usIndex);
	INT32       const  usHeight = pTrav.usHeight;
	INT32       const  usWidth  = pTrav.usWidth;

	// Add to start position of dest buffer
	INT32 const iTempX = iX + pTrav.sOffsetX;
	INT32 const iTempY = iY + pTrav.sOffsetY;

	INT32 ClipX1;
	INT32 ClipY1;
	INT32 ClipX2;
	INT32 ClipY2;
	if (clipregion == NULL)
	{
		ClipX1 = ClippingRect.iLeft;
		ClipY1 = ClippingRect.iTop;
		ClipX2 = ClippingRect.iRight;
		ClipY2 = ClippingRect.iBottom;
	}
	else
	{
		ClipX1 = clipregion->iLeft;
		ClipY1 = clipregion->iTop;
		ClipX2 = clipregion->iRight;
		ClipY2 = clipregion->iBottom;
	}

	// Calculate rows hanging off each side of the screen
	const INT32 LeftSkip   = std::min(ClipX1 - std::min(ClipX1, iTempX), usWidth);
	INT32       TopSkip    = std::min(ClipY1 - std::min(ClipY1, iTempY), usHeight);
	const INT32 RightSkip  = std::clamp(iTempX + usWidth - ClipX2, 0, usWidth);
	const INT32 BottomSkip = std::clamp(iTempY + usHeight - ClipY2, 0, usHeight);

	// calculate the remaining rows and columns to blit
	const INT32 BlitLength = usWidth  - LeftSkip - RightSkip;
	INT32       BlitHeight = usHeight - TopSkip  - BottomSkip;

	// check if whole thing is clipped
	if (LeftSkip >= usWidth  || RightSkip  >= usWidth)  return;
	if (TopSkip  >= usHeight || BottomSkip >= usHeight) return;

	UINT8 const* SrcPtr   = hSrcVObject->PixData(pTrav);
	UINT8*       DestPtr  = (UINT8*)pBuffer  + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	UINT8*       ZPtr     = (UINT8*)pZBuffer + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	const UINT32 LineSkip = uiDestPitchBYTES - BlitLength * 2;
	UINT16 const* const p16BPPPalette = hSrcVObject->CurrentShade();

	if (hSrcVObject->ppZStripInfo == NULL)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}
	// setup for the z-column blitting stuff
	auto const& pZInfo = hSrcVObject->ppZStripInfo[usIndex];
	if (!pZInfo)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}

	UINT16 usZStartLevel = (INT16)usZValue + pZInfo->bInitialZChange * Z_STRIP_DELTA_Y;
	// set to odd number of pixels for first column

	UINT16 usZStartCols;
	if  (LeftSkip > pZInfo->ubFirstZStripWidth)
	{
		usZStartCols = LeftSkip - pZInfo->ubFirstZStripWidth;
		usZStartCols = 20 - usZStartCols % 20;
	}
	else if (LeftSkip < pZInfo->ubFirstZStripWidth)
	{
		usZStartCols = pZInfo->ubFirstZStripWidth - LeftSkip;
	}
	else
	{
		usZStartCols = 20;
	}

	usZColsToGo = usZStartCols;

	const INT8* const pZArray = pZInfo->pbZChange;

	UINT16 usZStartIndex;
	if (LeftSkip >= pZInfo->ubFirstZStripWidth)
	{
		// Index into array after doing left clipping
		usZStartIndex = 1 + (LeftSkip - pZInfo->ubFirstZStripWidth) / 20;

		//calculates the Z-value after left-side clipping
		if (usZStartIndex)
		{
			for (UINT16 i = 0; i < usZStartIndex; i++)
			{
				switch (pZArray[i])
				{
					case -1: usZStartLevel -= Z_STRIP_DELTA_Y; break;
					case  0: /* no change */                   break;
					case  1: usZStartLevel += Z_STRIP_DELTA_Y; break;
				}
			}
		}
	}
	else
	{
		usZStartIndex = 0;
	}

	usZLevel = usZStartLevel;
	usZIndex = usZStartIndex;

	UINT32 PxCount;

	while (TopSkip > 0)
	{
		for (;;)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80) continue;
			if (PxCount == 0) break;
			SrcPtr += PxCount;
		}
		TopSkip--;
	}

	do
	{
		usZLevel = usZStartLevel;
		usZIndex = usZStartIndex;
		usZColsToGo = usZStartCols;
		for (LSCount = LeftSkip; LSCount > 0; LSCount -= PxCount)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitTransparent;
				}
			}
			else
			{
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					SrcPtr += LSCount;
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitNonTransLoop;
				}
				SrcPtr += PxCount;
			}
		}

		LSCount = BlitLength;
		while (LSCount > 0)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
BlitTransparent: // skip transparent pixels
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount)) PxCount = LSCount;
				LSCount -= PxCount;
				DestPtr += 2 * PxCount;
				ZPtr    += 2 * PxCount;
				for (;;)
				{
					if (PxCount >= usZColsToGo)
					{
						PxCount -= usZColsToGo;
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_STRIP_DELTA_Y;
						}
						else if (delta > 0)
						{
							usZLevel += Z_STRIP_DELTA_Y;
						}
					}
					else
					{
						usZColsToGo -= PxCount;
						break;
					}
				}
			}
			else
			{
BlitNonTransLoop: // blit non-transparent pixels
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					Unblitted = PxCount - LSCount;
					PxCount = LSCount;
				}
				else
				{
					Unblitted = 0;
				}
				LSCount -= PxCount;

				do
				{
					if (*(UINT16*)ZPtr < usZLevel)
					{
						*(UINT16*)ZPtr = usZLevel;
						*(UINT16*)DestPtr = p16BPPPalette[*SrcPtr];
					}
					SrcPtr++;
					DestPtr += 2;
					ZPtr += 2;
					if (--usZColsToGo == 0)
					{
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_STRIP_DELTA_Y;
						}
						else if (delta > 0)
						{
							usZLevel += Z_STRIP_DELTA_Y;
						}
					}
				}
				while (--PxCount > 0);
				SrcPtr += Unblitted;
			}
		}

		while (*SrcPtr++ != 0) {} // skip along until we hit and end-of-line marker
		DestPtr += LineSkip;
		ZPtr += LineSkip;
	}
	while (--BlitHeight > 0);
}


/**********************************************************************************************
Blt8BPPDataTo16BPPBufferTransZIncClipSaveZBurnsThrough

	Blits an image into the destination buffer, using an ETRLE brush as a source, and a 16-bit
	buffer as a destination. As it is blitting, it checks the Z value of the ZBuffer, and if the
	pixel's Z level is below that of the current pixel, it is written on, and the Z value is
	updated to the current value, for any non-transparent pixels. The Z-buffer is 16 bit, and
	must be the same dimensions (including Pitch) as the destination.

**********************************************************************************************/
static void Blt8BPPDataTo16BPPBufferTransZIncClipZSameZBurnsThrough(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion)
{
	UINT32 Unblitted;
	INT32  LSCount;
	UINT16 usZLevel, usZColsToGo, usZStartIndex, usZIndex;

	Assert(hSrcVObject != NULL);
	Assert(pBuffer     != NULL);

	// Get Offsets from Index into structure
	ETRLEObject const& pTrav    = hSrcVObject->SubregionProperties(usIndex);
	INT32       const  usHeight = pTrav.usHeight;
	INT32       const  usWidth  = pTrav.usWidth;

	// Add to start position of dest buffer
	INT32 const iTempX = iX + pTrav.sOffsetX;
	INT32 const iTempY = iY + pTrav.sOffsetY;

	INT32 ClipX1;
	INT32 ClipY1;
	INT32 ClipX2;
	INT32 ClipY2;
	if (clipregion == NULL)
	{
		ClipX1 = ClippingRect.iLeft;
		ClipY1 = ClippingRect.iTop;
		ClipX2 = ClippingRect.iRight;
		ClipY2 = ClippingRect.iBottom;
	}
	else
	{
		ClipX1 = clipregion->iLeft;
		ClipY1 = clipregion->iTop;
		ClipX2 = clipregion->iRight;
		ClipY2 = clipregion->iBottom;
	}

	// Calculate rows hanging off each side of the screen
	const INT32 LeftSkip   = std::min(ClipX1 - std::min(ClipX1, iTempX), usWidth);
	INT32       TopSkip    = std::min(ClipY1 - std::min(ClipY1, iTempY), usHeight);
	const INT32 RightSkip  = std::clamp(iTempX + usWidth - ClipX2, 0, usWidth);
	const INT32 BottomSkip = std::clamp(iTempY + usHeight - ClipY2, 0, usHeight);

	// calculate the remaining rows and columns to blit
	const INT32 BlitLength = usWidth  - LeftSkip - RightSkip;
	INT32       BlitHeight = usHeight - TopSkip  - BottomSkip;

	// check if whole thing is clipped
	if (LeftSkip >= usWidth  || RightSkip  >= usWidth)  return;
	if (TopSkip  >= usHeight || BottomSkip >= usHeight) return;

	UINT8 const* SrcPtr   = hSrcVObject->PixData(pTrav);
	UINT8*       DestPtr  = (UINT8*)pBuffer  + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	UINT8*       ZPtr     = (UINT8*)pZBuffer + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	const UINT32 LineSkip = uiDestPitchBYTES - BlitLength * 2;
	UINT16 const* const p16BPPPalette = hSrcVObject->CurrentShade();

	if (hSrcVObject->ppZStripInfo == NULL)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}
	// setup for the z-column blitting stuff
	auto const& pZInfo = hSrcVObject->ppZStripInfo[usIndex];
	if (!pZInfo)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}

	UINT16 usZStartLevel = (INT16)usZValue + pZInfo->bInitialZChange * Z_STRIP_DELTA_Y;
	// set to odd number of pixels for first column

	UINT16 usZStartCols;
	if (LeftSkip > pZInfo->ubFirstZStripWidth)
	{
		usZStartCols = LeftSkip - pZInfo->ubFirstZStripWidth;
		usZStartCols = 20 - usZStartCols % 20;
	}
	else if (LeftSkip < pZInfo->ubFirstZStripWidth)
	{
		usZStartCols  = pZInfo->ubFirstZStripWidth - LeftSkip;
	}
	else
	{
		usZStartCols = 20;
	}

	usZColsToGo = usZStartCols;

	const INT8* const pZArray = pZInfo->pbZChange;

	if (LeftSkip >= pZInfo->ubFirstZStripWidth)
	{
		// Index into array after doing left clipping
		usZStartIndex = 1 + (LeftSkip - pZInfo->ubFirstZStripWidth) / 20;

		//calculates the Z-value after left-side clipping
		if (usZStartIndex)
		{
			for (UINT16 i = 0; i < usZStartIndex; i++)
			{
				switch (pZArray[i])
				{
					case -1: usZStartLevel -= Z_STRIP_DELTA_Y; break;
					case  0: /* no change */                   break;
					case  1: usZStartLevel += Z_STRIP_DELTA_Y; break;
				}
			}
		}
	}
	else
	{
		usZStartIndex = 0;
	}

	usZLevel = usZStartLevel;
	usZIndex = usZStartIndex;

	UINT32 PxCount;

	while (TopSkip > 0)
	{
		for (;;)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80) continue;
			if (PxCount == 0) break;
			SrcPtr += PxCount;
		}
		TopSkip--;
	}

	do
	{
		usZLevel = usZStartLevel;
		usZIndex = usZStartIndex;
		usZColsToGo = usZStartCols;
		for (LSCount = LeftSkip; LSCount > 0; LSCount -= PxCount)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitTransparent;
				}
			}
			else
			{
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					SrcPtr += LSCount;
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitNonTransLoop;
				}
				SrcPtr += PxCount;
			}
		}

		LSCount = BlitLength;
		while (LSCount > 0)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
BlitTransparent: // skip transparent pixels
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount)) PxCount = LSCount;
				LSCount -= PxCount;
				DestPtr += 2 * PxCount;
				ZPtr    += 2 * PxCount;
				for (;;)
				{
					if (PxCount >= usZColsToGo)
					{
						PxCount -= usZColsToGo;
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_STRIP_DELTA_Y;
						}
						else if (delta > 0)
						{
							usZLevel += Z_STRIP_DELTA_Y;
						}
					}
					else
					{
						usZColsToGo -= PxCount;
						break;
					}
				}
			}
			else
			{
BlitNonTransLoop: // blit non-transparent pixels
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					Unblitted = PxCount - LSCount;
					PxCount = LSCount;
				}
				else
				{
					Unblitted = 0;
				}
				LSCount -= PxCount;

				do
				{
					if (*(UINT16*)ZPtr <= usZLevel)
					{
						*(UINT16*)ZPtr = usZLevel;
						*(UINT16*)DestPtr = p16BPPPalette[*SrcPtr];
					}
					SrcPtr++;
					DestPtr += 2;
					ZPtr += 2;
					if (--usZColsToGo == 0)
					{
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_STRIP_DELTA_Y;
						}
						else if (delta > 0)
						{
							usZLevel += Z_STRIP_DELTA_Y;
						}
					}
				}
				while (--PxCount > 0);
				SrcPtr += Unblitted;
			}
		}

		while (*SrcPtr++ != 0) {} // skip along until we hit and end-of-line marker
		DestPtr += LineSkip;
		ZPtr += LineSkip;
	}
	while (--BlitHeight > 0);
}


/**********************************************************************************************
Blt8BPPDataTo16BPPBufferTransZIncObscureClip

	Blits an image into the destination buffer, using an ETRLE brush as a source, and a 16-bit
	buffer as a destination. As it is blitting, it checks the Z value of the ZBuffer, and if the
	pixel's Z level is below that of the current pixel, it is written on, and the Z value is
	updated to the current value, for any non-transparent pixels. The Z-buffer is 16 bit, and
	must be the same dimensions (including Pitch) as the destination.

	//ATE: This blitter makes the values that are =< z value pixellate rather than not
	// render at all

**********************************************************************************************/
static void Blt8BPPDataTo16BPPBufferTransZIncObscureClip(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion)
{
	UINT32 Unblitted;
	INT32  LSCount;
	UINT16 usZLevel, usZColsToGo, usZIndex;

	Assert(hSrcVObject != NULL);
	Assert(pBuffer     != NULL);

	// Get Offsets from Index into structure
	ETRLEObject const& pTrav    = hSrcVObject->SubregionProperties(usIndex);
	INT32       const  usHeight = pTrav.usHeight;
	INT32       const  usWidth  = pTrav.usWidth;

	// Add to start position of dest buffer
	INT32 const iTempX = iX + pTrav.sOffsetX;
	INT32 const iTempY = iY + pTrav.sOffsetY;

	INT32 ClipX1;
	INT32 ClipY1;
	INT32 ClipX2;
	INT32 ClipY2;
	if (clipregion == NULL)
	{
		ClipX1 = ClippingRect.iLeft;
		ClipY1 = ClippingRect.iTop;
		ClipX2 = ClippingRect.iRight;
		ClipY2 = ClippingRect.iBottom;
	}
	else
	{
		ClipX1 = clipregion->iLeft;
		ClipY1 = clipregion->iTop;
		ClipX2 = clipregion->iRight;
		ClipY2 = clipregion->iBottom;
	}

	// Calculate rows hanging off each side of the screen
	const INT32 LeftSkip   = std::min(ClipX1 - std::min(ClipX1, iTempX), usWidth);
	INT32       TopSkip    = std::min(ClipY1 - std::min(ClipY1, iTempY), usHeight);
	const INT32 RightSkip  = std::clamp(iTempX + usWidth - ClipX2, 0, usWidth);
	const INT32 BottomSkip = std::clamp(iTempY + usHeight - ClipY2, 0, usHeight);

	UINT32 uiLineFlag = iTempY & 1;

	// calculate the remaining rows and columns to blit
	const INT32 BlitLength = usWidth  - LeftSkip - RightSkip;
	INT32       BlitHeight = usHeight - TopSkip  - BottomSkip;

	// check if whole thing is clipped
	if (LeftSkip >= usWidth  || RightSkip  >= usWidth)  return;
	if (TopSkip  >= usHeight || BottomSkip >= usHeight) return;

	UINT8 const* SrcPtr   = hSrcVObject->PixData(pTrav);
	UINT8*       DestPtr  = (UINT8*)pBuffer  + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	UINT8*       ZPtr     = (UINT8*)pZBuffer + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	const UINT32 LineSkip = uiDestPitchBYTES - BlitLength * 2;
	UINT16 const* const p16BPPPalette = hSrcVObject->CurrentShade();

	if (hSrcVObject->ppZStripInfo == NULL)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}
	// setup for the z-column blitting stuff
	auto const& pZInfo = hSrcVObject->ppZStripInfo[usIndex];
	if (!pZInfo)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}

	UINT16 usZStartLevel = (INT16)usZValue + pZInfo->bInitialZChange * Z_STRIP_DELTA_Y;
	// set to odd number of pixels for first column

	UINT16 usZStartCols;
	if (LeftSkip > pZInfo->ubFirstZStripWidth)
	{
		usZStartCols = LeftSkip - pZInfo->ubFirstZStripWidth;
		usZStartCols = 20 - usZStartCols % 20;
	}
	else if (LeftSkip < pZInfo->ubFirstZStripWidth)
	{
		usZStartCols = pZInfo->ubFirstZStripWidth - LeftSkip;
	}
	else
	{
		usZStartCols = 20;
	}

	usZColsToGo = usZStartCols;

	const INT8* const pZArray  = pZInfo->pbZChange;

	UINT16 usZStartIndex;
	if (LeftSkip >= pZInfo->ubFirstZStripWidth)
	{
		// Index into array after doing left clipping
		usZStartIndex = 1 + (LeftSkip - pZInfo->ubFirstZStripWidth) / 20;

		//calculates the Z-value after left-side clipping
		if (usZStartIndex)
		{
			for (UINT16 i = 0; i < usZStartIndex; i++)
			{
				switch (pZArray[i])
				{
					case -1: usZStartLevel -= Z_STRIP_DELTA_Y; break;
					case  0: /* no change */                   break;
					case  1: usZStartLevel += Z_STRIP_DELTA_Y; break;
				}
			}
		}
	}
	else
	{
		usZStartIndex = 0;
	}

	usZLevel = usZStartLevel;
	usZIndex = usZStartIndex;

	UINT32 PxCount;

	while (TopSkip > 0)
	{
		for (;;)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80) continue;
			if (PxCount == 0) break;
			SrcPtr += PxCount;
		}
		uiLineFlag ^= 1; // XXX evaluate before loop
		TopSkip--;
	}

	do
	{
		usZLevel = usZStartLevel;
		usZIndex = usZStartIndex;
		usZColsToGo = usZStartCols;
		for (LSCount = LeftSkip; LSCount > 0; LSCount -= PxCount)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitTransparent;
				}
			}
			else
			{
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					SrcPtr += LSCount;
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitNonTransLoop;
				}
				SrcPtr += PxCount;
			}
		}

		LSCount = BlitLength;
		while (LSCount > 0)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
BlitTransparent: // skip transparent pixels
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount)) PxCount = LSCount;
				LSCount -= PxCount;
				DestPtr += 2 * PxCount;
				ZPtr    += 2 * PxCount;
				for (;;)
				{
					if (PxCount >= usZColsToGo)
					{
						PxCount -= usZColsToGo;
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_STRIP_DELTA_Y;
						}
						else if (delta > 0)
						{
							usZLevel += Z_STRIP_DELTA_Y;
						}
					}
					else
					{
						usZColsToGo -= PxCount;
						break;
					}
				}
			}
			else
			{
BlitNonTransLoop: // blit non-transparent pixels
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					Unblitted = PxCount - LSCount;
					PxCount = LSCount;
				}
				else
				{
					Unblitted = 0;
				}
				LSCount -= PxCount;

				do
				{
					if (*(UINT16*)ZPtr < usZLevel ||
							uiLineFlag == (((uintptr_t)DestPtr & 2) != 0)) // XXX update Z when pixelating?
					{
						*(UINT16*)ZPtr = usZLevel;
						*(UINT16*)DestPtr = p16BPPPalette[*SrcPtr];
					}
					SrcPtr++;
					DestPtr += 2;
					ZPtr += 2;
					if (--usZColsToGo == 0)
					{
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_STRIP_DELTA_Y;
						}
						else if (delta > 0)
						{
							usZLevel += Z_STRIP_DELTA_Y;
						}
					}
				}
				while (--PxCount > 0);
				SrcPtr += Unblitted;
			}
		}

		while (*SrcPtr++ != 0) {} // skip along until we hit and end-of-line marker
		uiLineFlag ^= 1;
		DestPtr += LineSkip;
		ZPtr += LineSkip;
	}
	while (--BlitHeight > 0);
}


/* Blitter Specs
	* 1) 8 to 16 bpp
	* 2) strip z-blitter
	* 3) clipped
	* 4) trans shadow - if value is 254, makes a shadow */
static void Blt8BPPDataTo16BPPBufferTransZTransShadowIncObscureClip(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion, INT16 sZIndex, const UINT16* p16BPPPalette)
{
	UINT32 Unblitted;
	INT32  LSCount;
	UINT16 usZLevel, usZColsToGo, usZIndex;

	Assert(hSrcVObject != NULL);
	Assert(pBuffer     != NULL);

	// Get Offsets from Index into structure
	ETRLEObject const& pTrav    = hSrcVObject->SubregionProperties(usIndex);
	INT32       const  usHeight = pTrav.usHeight;
	INT32       const  usWidth  = pTrav.usWidth;

	// Add to start position of dest buffer
	INT32 const iTempX = iX + pTrav.sOffsetX;
	INT32 const iTempY = iY + pTrav.sOffsetY;

	INT32 ClipX1;
	INT32 ClipY1;
	INT32 ClipX2;
	INT32 ClipY2;
	if (clipregion == NULL)
	{
		ClipX1 = ClippingRect.iLeft;
		ClipY1 = ClippingRect.iTop;
		ClipX2 = ClippingRect.iRight;
		ClipY2 = ClippingRect.iBottom;
	}
	else
	{
		ClipX1 = clipregion->iLeft;
		ClipY1 = clipregion->iTop;
		ClipX2 = clipregion->iRight;
		ClipY2 = clipregion->iBottom;
	}

	// Calculate rows hanging off each side of the screen
	const INT32 LeftSkip   = std::min(ClipX1 - std::min(ClipX1, iTempX), usWidth);
	INT32       TopSkip    = std::min(ClipY1 - std::min(ClipY1, iTempY), usHeight);
	const INT32 RightSkip  = std::clamp(iTempX + usWidth - ClipX2, 0, usWidth);
	const INT32 BottomSkip = std::clamp(iTempY + usHeight - ClipY2, 0, usHeight);

	UINT32 uiLineFlag = iTempY & 1;

	// calculate the remaining rows and columns to blit
	const INT32 BlitLength = usWidth - LeftSkip - RightSkip;
	INT32       BlitHeight = usHeight - TopSkip - BottomSkip;

	// check if whole thing is clipped
	if (LeftSkip >= usWidth  || RightSkip  >= usWidth)  return;
	if (TopSkip  >= usHeight || BottomSkip >= usHeight) return;

	UINT8 const* SrcPtr   = hSrcVObject->PixData(pTrav);
	UINT8*       DestPtr = (UINT8*)pBuffer  + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	UINT8*       ZPtr    = (UINT8*)pZBuffer + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	const UINT32 LineSkip = uiDestPitchBYTES - BlitLength * 2;

	if (hSrcVObject->ppZStripInfo == NULL)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}
	// setup for the z-column blitting stuff
	auto const& pZInfo = hSrcVObject->ppZStripInfo[sZIndex];
	if (!pZInfo)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}

	UINT16 usZStartLevel = (INT16)usZValue + pZInfo->bInitialZChange * Z_SUBLAYERS * 10;

	UINT16 usZStartCols;
	if (LeftSkip > pZInfo->ubFirstZStripWidth)
	{
		usZStartCols = LeftSkip - pZInfo->ubFirstZStripWidth;
		usZStartCols = 20 - usZStartCols % 20;
	}
	else if (LeftSkip < pZInfo->ubFirstZStripWidth)
	{
		usZStartCols = pZInfo->ubFirstZStripWidth - LeftSkip;
	}
	else
	{
		usZStartCols = 20;
	}

	// set to odd number of pixels for first column
	usZColsToGo = usZStartCols;

	const INT8* const pZArray = pZInfo->pbZChange;

	UINT16 usZStartIndex;
	if (LeftSkip >= usZColsToGo)
	{
		// Index into array after doing left clipping
		usZStartIndex = 1 + (LeftSkip - pZInfo->ubFirstZStripWidth) / 20;

		//calculates the Z-value after left-side clipping
		if (usZStartIndex)
		{
			for (UINT16 i = 0; i < usZStartIndex; i++)
			{
				switch (pZArray[i])
				{
					case -1: usZStartLevel -= Z_SUBLAYERS; break;
					case  0: /* no change */               break;
					case  1: usZStartLevel += Z_SUBLAYERS; break;
				}
			}
		}
	}
	else
	{
		usZStartIndex = 0;
	}

	usZLevel = usZStartLevel;
	usZIndex = usZStartIndex;

	UINT32 PxCount;

	while (TopSkip > 0)
	{
		for (;;)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80) continue;
			if (PxCount == 0) break;
			SrcPtr += PxCount;
		}
		TopSkip--;
	}

	do
	{
		usZLevel = usZStartLevel;
		usZIndex = usZStartIndex;
		usZColsToGo = usZStartCols;
		for (LSCount = LeftSkip; LSCount > 0; LSCount -= PxCount)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitTransparent;
				}
			}
			else
			{
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					SrcPtr += LSCount;
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitNonTransLoop;
				}
				SrcPtr += PxCount;
			}
		}

		LSCount = BlitLength;
		while (LSCount > 0)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
BlitTransparent: // skip transparent pixels
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount)) PxCount = LSCount;
				LSCount -= PxCount;
				DestPtr += 2 * PxCount;
				ZPtr    += 2 * PxCount;
				for (;;)
				{
					if (PxCount >= usZColsToGo)
					{
						PxCount -= usZColsToGo;
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_STRIP_DELTA_Y;
						}
						else if (delta > 0)
						{
							usZLevel += Z_STRIP_DELTA_Y;
						}
					}
					else
					{
						usZColsToGo -= PxCount;
						break;
					}
				}
			}
			else
			{
BlitNonTransLoop: // blit non-transparent pixels
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					Unblitted = PxCount - LSCount;
					PxCount = LSCount;
				}
				else
				{
					Unblitted = 0;
				}
				LSCount -= PxCount;

				do
				{
					if (*(UINT16*)ZPtr < usZLevel ||
							uiLineFlag == (((uintptr_t)DestPtr & 2) != 0)) // XXX update Z when pixelating?
					{
						*(UINT16*)ZPtr = usZLevel;
						UINT8 Px = *SrcPtr;
						if (Px == 254)
						{
							*(UINT16*)DestPtr = ShadeTable[*(UINT16*)DestPtr];
						}
						else
						{
							*(UINT16*)DestPtr = p16BPPPalette[Px];
						}
					}
					SrcPtr++;
					DestPtr += 2;
					ZPtr += 2;
					if (--usZColsToGo == 0)
					{
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_STRIP_DELTA_Y;
						}
						else if (delta > 0)
						{
							usZLevel += Z_STRIP_DELTA_Y;
						}
					}
				}
				while (--PxCount > 0);
				SrcPtr += Unblitted;
			}
		}

		while (*SrcPtr++ != 0) {} // skip along until we hit and end-of-line marker
		uiLineFlag ^= 1;
		DestPtr += LineSkip;
		ZPtr += LineSkip;
	}
	while (--BlitHeight > 0);
}

/* Blitter Specs
	* 1) 8 to 16 bpp
	* 2) strip z-blitter
	* 3) clipped
	* 4) trans shadow - if value is 254, makes a shadow */
static void Blt8BPPDataTo16BPPBufferTransZTransShadowIncClip(UINT16* pBuffer, UINT32 uiDestPitchBYTES, UINT16* pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect* clipregion, INT16 sZIndex, const UINT16* p16BPPPalette)
{
	UINT32 Unblitted;
	INT32  LSCount;
	UINT16 usZLevel, usZColsToGo, usZIndex;

	Assert(hSrcVObject != NULL);
	Assert(pBuffer     != NULL);

	// Get Offsets from Index into structure
	ETRLEObject const& pTrav    = hSrcVObject->SubregionProperties(usIndex);
	INT32       const  usHeight = pTrav.usHeight;
	INT32       const  usWidth  = pTrav.usWidth;

	// Add to start position of dest buffer
	INT32 const iTempX = iX + pTrav.sOffsetX;
	INT32 const iTempY = iY + pTrav.sOffsetY;

	INT32 ClipX1;
	INT32 ClipY1;
	INT32 ClipX2;
	INT32 ClipY2;
	if (clipregion == NULL)
	{
		ClipX1 = ClippingRect.iLeft;
		ClipY1 = ClippingRect.iTop;
		ClipX2 = ClippingRect.iRight;
		ClipY2 = ClippingRect.iBottom;
	}
	else
	{
		ClipX1 = clipregion->iLeft;
		ClipY1 = clipregion->iTop;
		ClipX2 = clipregion->iRight;
		ClipY2 = clipregion->iBottom;
	}

	// Calculate rows hanging off each side of the screen
	const INT32 LeftSkip   = std::min(ClipX1 - std::min(ClipX1, iTempX), usWidth);
	INT32       TopSkip    = std::min(ClipY1 - std::min(ClipY1, iTempY), usHeight);
	const INT32 RightSkip  = std::clamp(iTempX + usWidth - ClipX2, 0, usWidth);
	const INT32 BottomSkip = std::clamp(iTempY + usHeight - ClipY2, 0, usHeight);

	// calculate the remaining rows and columns to blit
	const INT32 BlitLength = usWidth  - LeftSkip - RightSkip;
	INT32       BlitHeight = usHeight - TopSkip  - BottomSkip;

	// check if whole thing is clipped
	if (LeftSkip >= usWidth  || RightSkip  >= usWidth)  return;
	if (TopSkip  >= usHeight || BottomSkip >= usHeight) return;

	UINT8 const* SrcPtr   = hSrcVObject->PixData(pTrav);
	UINT8*       DestPtr  = (UINT8*)pBuffer  + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	UINT8*       ZPtr     = (UINT8*)pZBuffer + uiDestPitchBYTES * (iTempY + TopSkip) + (iTempX + LeftSkip) * 2;
	const UINT32 LineSkip = uiDestPitchBYTES - BlitLength * 2;

	if (hSrcVObject->ppZStripInfo == NULL)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}
	// setup for the z-column blitting stuff
	auto const& pZInfo = hSrcVObject->ppZStripInfo[sZIndex];
	if (!pZInfo)
	{
		SLOGW("Missing Z-Strip info on multi-Z object");
		return;
	}

	UINT16 usZStartLevel = (INT16)usZValue + pZInfo->bInitialZChange * Z_SUBLAYERS * 10;

	UINT16 usZStartCols;
	if (LeftSkip > pZInfo->ubFirstZStripWidth)
	{
		usZStartCols = LeftSkip - pZInfo->ubFirstZStripWidth;
		usZStartCols = 20 - usZStartCols % 20;
	}
	else if (LeftSkip < pZInfo->ubFirstZStripWidth)
	{
		usZStartCols = pZInfo->ubFirstZStripWidth - LeftSkip;
	}
	else
	{
		usZStartCols = 20;
	}

	// set to odd number of pixels for first column
	usZColsToGo = usZStartCols;

	const INT8* const pZArray = pZInfo->pbZChange;

	UINT16 usZStartIndex;
	if (LeftSkip >= usZColsToGo)
	{
		// Index into array after doing left clipping
		usZStartIndex = 1 + (LeftSkip - pZInfo->ubFirstZStripWidth) / 20;

		// calculates the Z-value after left-side clipping
		if (usZStartIndex)
		{
			for (UINT16 i = 0; i < usZStartIndex; i++)
			{
				switch (pZArray[i])
				{
					case -1: usZStartLevel -= Z_SUBLAYERS; break;
					case  0: /* no change */               break;
					case  1: usZStartLevel += Z_SUBLAYERS; break;
				}
			}
		}
	}
	else
	{
		usZStartIndex = 0;
	}

	usZLevel = usZStartLevel;
	usZIndex = usZStartIndex;

	UINT32 PxCount;

	while (TopSkip > 0)
	{
		for (;;)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80) continue;
			if (PxCount == 0) break;
			SrcPtr += PxCount;
		}
		TopSkip--;
	}

	do
	{
		usZLevel = usZStartLevel;
		usZIndex = usZStartIndex;
		usZColsToGo = usZStartCols;
		for (LSCount = LeftSkip; LSCount > 0; LSCount -= PxCount)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitTransparent;
				}
			}
			else
			{
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					SrcPtr += LSCount;
					PxCount -= LSCount;
					LSCount = BlitLength;
					goto BlitNonTransLoop;
				}
				SrcPtr += PxCount;
			}
		}

		LSCount = BlitLength;
		while (LSCount > 0)
		{
			PxCount = *SrcPtr++;
			if (PxCount & 0x80)
			{
BlitTransparent: // skip transparent pixels
				PxCount &= 0x7F;
				if (PxCount > static_cast<UINT32>(LSCount)) PxCount = LSCount;
				LSCount -= PxCount;
				DestPtr += 2 * PxCount;
				ZPtr    += 2 * PxCount;
				for (;;)
				{
					if (PxCount >= usZColsToGo)
					{
						PxCount -= usZColsToGo;
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_STRIP_DELTA_Y;
						}
						else if (delta > 0)
						{
							usZLevel += Z_STRIP_DELTA_Y;
						}
					}
					else
					{
						usZColsToGo -= PxCount;
						break;
					}
				}
			}
			else
			{
BlitNonTransLoop: // blit non-transparent pixels
				if (PxCount > static_cast<UINT32>(LSCount))
				{
					Unblitted = PxCount - LSCount;
					PxCount = LSCount;
				}
				else
				{
					Unblitted = 0;
				}
				LSCount -= PxCount;

				do
				{
					if (*(UINT16*)ZPtr <= usZLevel)
					{
						*(UINT16*)ZPtr = usZLevel;

						UINT32 Px = *SrcPtr;
						if (Px == 254)
						{
							*(UINT16*)DestPtr = ShadeTable[*(UINT16*)DestPtr];
						}
						else
						{
							*(UINT16*)DestPtr = p16BPPPalette[*SrcPtr];
						}
					}
					SrcPtr++;
					DestPtr += 2;
					ZPtr += 2;
					if (--usZColsToGo == 0)
					{
						usZColsToGo = 20;

						INT8 delta = pZArray[usZIndex++];
						if (delta < 0)
						{
							usZLevel -= Z_SUBLAYERS;
						}
						else if (delta > 0)
						{
							usZLevel += Z_SUBLAYERS;
						}
					}
				}
				while (--PxCount > 0);
				SrcPtr += Unblitted;
			}
		}

		while (*SrcPtr++ != 0) {} // skip along until we hit and end-of-line marker
		DestPtr += LineSkip;
		ZPtr += LineSkip;
	}
	while (--BlitHeight > 0);
}


static void RenderRoomInfo(INT16 sStartPointX_M, INT16 sStartPointY_M, INT16 sStartPointX_S, INT16 sStartPointY_S, INT16 sEndXS, INT16 sEndYS)
{
	INT16 sAnchorPosX_M = sStartPointX_M;
	INT16 sAnchorPosY_M = sStartPointY_M;
	INT16 sAnchorPosX_S = sStartPointX_S;
	INT16 sAnchorPosY_S = sStartPointY_S;

	SGPVSurface::Lock l(WorldTarget());
	UINT16* const pDestBuf         = l.Buffer<UINT16>();
	UINT32  const uiDestPitchBYTES = l.Pitch();

	BOOLEAN bXOddFlag = FALSE;
	do
	{
		INT16 sTempPosX_M = sAnchorPosX_M;
		INT16 sTempPosY_M = sAnchorPosY_M;
		INT16 sTempPosX_S = sAnchorPosX_S;
		INT16 sTempPosY_S = sAnchorPosY_S;

		if (bXOddFlag) sTempPosX_S += 20;

		do
		{
			const GridNo usTileIndex = FASTMAPROWCOLTOPOS(sTempPosY_M, sTempPosX_M);
			if (usTileIndex < GRIDSIZE)
			{
				const INT16 sX = sTempPosX_S + WORLD_TILE_X / 2 - 5;
				INT16       sY = sTempPosY_S + WORLD_TILE_Y / 2 - 5;

				// THIS ROOM STUFF IS ONLY DONE IN THE EDITOR...
				// ADJUST BY SHEIGHT
				sY -= gpWorldLevelData[usTileIndex].sHeight;

				if (gubWorldRoomInfo[usTileIndex] != NO_ROOM)
				{
					SetFont(SMALLCOMPFONT);
					SetFontDestBuffer(WorldTarget(), 0, 0, WorldLayerRight(), WorldRenderBottom());
					switch (gubWorldRoomInfo[usTileIndex] % 5)
					{
						case 0: SetFontForeground(FONT_GRAY3);   break;
						case 1: SetFontForeground(FONT_YELLOW);  break;
						case 2: SetFontForeground(FONT_LTRED);   break;
						case 3: SetFontForeground(FONT_LTBLUE);  break;
						case 4: SetFontForeground(FONT_LTGREEN); break;
					}
					MPrintBuffer(pDestBuf, uiDestPitchBYTES, sX, sY, ST::format("{}", gubWorldRoomInfo[usTileIndex]));
					SetFontDestBuffer(FRAME_BUFFER);
				}
			}

			sTempPosX_S += 40;
			sTempPosX_M++;
			sTempPosY_M--;
		}
		while (sTempPosX_S < sEndXS);

		if (bXOddFlag)
		{
			sAnchorPosY_M++;
		}
		else
		{
			sAnchorPosX_M++;
		}

		bXOddFlag = !bXOddFlag;
		sAnchorPosY_S += 10;
	}
	while (sAnchorPosY_S < sEndYS);
}


#ifdef _DEBUG

static void RenderFOVDebugInfo(INT16 sStartPointX_M, INT16 sStartPointY_M, INT16 sStartPointX_S, INT16 sStartPointY_S, INT16 sEndXS, INT16 sEndYS)
{
	INT16 sAnchorPosX_M = sStartPointX_M;
	INT16 sAnchorPosY_M = sStartPointY_M;
	INT16 sAnchorPosX_S = sStartPointX_S;
	INT16 sAnchorPosY_S = sStartPointY_S;

	SGPVSurface::Lock l(WorldTarget());
	UINT16* const pDestBuf         = l.Buffer<UINT16>();
	UINT32  const uiDestPitchBYTES = l.Pitch();

	BOOLEAN bXOddFlag = FALSE;
	do
	{
		INT16 sTempPosX_M = sAnchorPosX_M;
		INT16 sTempPosY_M = sAnchorPosY_M;
		INT16 sTempPosX_S = sAnchorPosX_S;
		INT16 sTempPosY_S = sAnchorPosY_S;

		if (bXOddFlag) sTempPosX_S += 20;

		do
		{
			const GridNo usTileIndex = FASTMAPROWCOLTOPOS(sTempPosY_M, sTempPosX_M);
			if (usTileIndex < GRIDSIZE)
			{
				const INT16 sX = sTempPosX_S + WORLD_TILE_X / 2 - 5;
				INT16       sY = sTempPosY_S + WORLD_TILE_Y / 2 - 5;

				// Adjust for interface level
				sY -= gpWorldLevelData[usTileIndex].sHeight;
				sY += gsRenderHeight;

				if (gubFOVDebugInfoInfo[usTileIndex] != 0)
				{
					SetFont(SMALLCOMPFONT);
					SetFontDestBuffer(WorldTarget(), 0, 0, WorldLayerRight(), WorldRenderBottom());
					SetFontForeground(FONT_GRAY3);
					MPrintBuffer(pDestBuf, uiDestPitchBYTES, sX, sY, ST::format("{}", gubFOVDebugInfoInfo[usTileIndex]));
					SetFontDestBuffer(FRAME_BUFFER);

					Blt8BPPDataTo16BPPBufferTransparentClip(pDestBuf, uiDestPitchBYTES, gTileDatabase[0].hTileSurface, sTempPosX_S, sTempPosY_S, 0, &gClippingRect);
				}

				if (gubGridNoMarkers[usTileIndex] == gubGridNoValue)
				{
					SetFont(SMALLCOMPFONT);
					SetFontDestBuffer(WorldTarget(), 0, 0, WorldLayerRight(), WorldRenderBottom());
					SetFontForeground(FONT_FCOLOR_YELLOW);
					MPrintBuffer(pDestBuf, uiDestPitchBYTES, sX, sY + 4, "x");
					SetFontDestBuffer(FRAME_BUFFER);
				}
			}

			sTempPosX_S += 40;
			sTempPosX_M++;
			sTempPosY_M--;
		}
		while (sTempPosX_S < sEndXS);

		if (bXOddFlag)
		{
			sAnchorPosY_M++;
		}
		else
		{
			sAnchorPosX_M++;
		}

		bXOddFlag = !bXOddFlag;
		sAnchorPosY_S += 10;
	}
	while (sAnchorPosY_S < sEndYS);
}


static void RenderCoverDebugInfo(INT16 sStartPointX_M, INT16 sStartPointY_M, INT16 sStartPointX_S, INT16 sStartPointY_S, INT16 sEndXS, INT16 sEndYS)
{
	INT16 sAnchorPosX_M = sStartPointX_M;
	INT16 sAnchorPosY_M = sStartPointY_M;
	INT16 sAnchorPosX_S = sStartPointX_S;
	INT16 sAnchorPosY_S = sStartPointY_S;

	SGPVSurface::Lock l(WorldTarget());
	UINT16* const pDestBuf         = l.Buffer<UINT16>();
	UINT32  const uiDestPitchBYTES = l.Pitch();

	BOOLEAN bXOddFlag = FALSE;
	do
	{
		INT16 sTempPosX_M = sAnchorPosX_M;
		INT16 sTempPosY_M = sAnchorPosY_M;
		INT16 sTempPosX_S = sAnchorPosX_S;
		INT16 sTempPosY_S = sAnchorPosY_S;

		if (bXOddFlag) sTempPosX_S += 20;

		do
		{
			const GridNo usTileIndex = FASTMAPROWCOLTOPOS(sTempPosY_M, sTempPosX_M);
			if (usTileIndex < GRIDSIZE)
			{
				const INT16 sX = sTempPosX_S + WORLD_TILE_X / 2 - 5;
				INT16       sY = sTempPosY_S + WORLD_TILE_Y / 2 - 5;

				// Adjust for interface level
				sY -= gpWorldLevelData[usTileIndex].sHeight;
				sY += gsRenderHeight;

				if (gsCoverValue[usTileIndex] != 0x7F7F)
				{
					SetFont(SMALLCOMPFONT);
					SetFontDestBuffer(WorldTarget(), 0, 0, WorldLayerRight(), WorldRenderBottom());
					if (usTileIndex == gsBestCover)
					{
						SetFontForeground(FONT_MCOLOR_RED);
					}
					else if (gsCoverValue[usTileIndex] < 0)
					{
						SetFontForeground(FONT_MCOLOR_WHITE);
					}
					else
					{
						SetFontForeground(FONT_GRAY3);
					}
					MPrintBuffer(pDestBuf, uiDestPitchBYTES, sX, sY, ST::format("{}", gsCoverValue[usTileIndex]));
					SetFontDestBuffer(FRAME_BUFFER);
				}
			}

			sTempPosX_S += 40;
			sTempPosX_M++;
			sTempPosY_M--;
		}
		while (sTempPosX_S < sEndXS);

		if (bXOddFlag)
		{
			sAnchorPosY_M++;
		}
		else
		{
			sAnchorPosX_M++;
		}

		bXOddFlag = !bXOddFlag;
		sAnchorPosY_S += 10;
	}
	while (sAnchorPosY_S < sEndYS);
}


static void RenderGridNoVisibleDebugInfo(INT16 sStartPointX_M, INT16 sStartPointY_M, INT16 sStartPointX_S, INT16 sStartPointY_S, INT16 sEndXS, INT16 sEndYS)
{
	INT16 sAnchorPosX_M = sStartPointX_M;
	INT16 sAnchorPosY_M = sStartPointY_M;
	INT16 sAnchorPosX_S = sStartPointX_S;
	INT16 sAnchorPosY_S = sStartPointY_S;

	SGPVSurface::Lock l(WorldTarget());
	UINT16* const pDestBuf         = l.Buffer<UINT16>();
	UINT32  const uiDestPitchBYTES = l.Pitch();

	BOOLEAN bXOddFlag = FALSE;
	do
	{
		INT16 sTempPosX_M = sAnchorPosX_M;
		INT16 sTempPosY_M = sAnchorPosY_M;
		INT16 sTempPosX_S = sAnchorPosX_S;
		INT16 sTempPosY_S = sAnchorPosY_S;

		if (bXOddFlag) sTempPosX_S += 20;

		do
		{
			const GridNo usTileIndex = FASTMAPROWCOLTOPOS(sTempPosY_M, sTempPosX_M);
			if (usTileIndex < GRIDSIZE)
			{
				const INT16 sX = sTempPosX_S + WORLD_TILE_X / 2 - 5;
				INT16       sY = sTempPosY_S + WORLD_TILE_Y / 2 - 5;

				// Adjust for interface level
				sY -= gpWorldLevelData[usTileIndex].sHeight;
				sY += gsRenderHeight;

				SetFont(SMALLCOMPFONT);
				SetFontDestBuffer(WorldTarget(), 0, 0, WorldLayerRight(), WorldRenderBottom());

				if (!GridNoOnVisibleWorldTile(usTileIndex))
				{
					SetFontForeground(FONT_MCOLOR_RED);
				}
				else
				{
					SetFontForeground(FONT_GRAY3);
				}
				MPrintBuffer(pDestBuf, uiDestPitchBYTES, sX, sY, ST::format("{}", usTileIndex));
				SetFontDestBuffer(FRAME_BUFFER);
			}

			sTempPosX_S += 40;
			sTempPosX_M++;
			sTempPosY_M--;
		}
		while (sTempPosX_S < sEndXS);

		if (bXOddFlag)
		{
			sAnchorPosY_M++;
		}
		else
		{
			sAnchorPosX_M++;
		}

		bXOddFlag = !bXOddFlag;
		sAnchorPosY_S += 10;
	}
	while (sAnchorPosY_S < sEndYS);
}

#endif


// How far from its tile something of a vehicle on the ground may be seen, in pixels: beside
// it, below and above it, and how high what throws the farthest shadow is. The numbers
// here hold for every vehicle but a larger helicopter.
struct VehicleReach
{
	INT32 beside = 520;
	INT32 below  = 270;
	INT32 above  = 430;
	INT32 height = 170;
};


// A helicopter's: as far as its main rotors' blades turn (and no part of its hull or its
// tail rotor is farther away)
static VehicleReach HelicopterReach(HelicopterLook const& look, double const units_per_metre)
{
	VehicleReach r;
	auto const add = [&](VehiclePoint const& hub)
	{
		double const units  = (std::hypot(hub.forward, hub.right) + look.rotor_radius) * units_per_metre;
		double const height = hub.up * units_per_metre / 10 * 24.4949; // as VehiclePointPlace()
		r.beside = std::max(r.beside, INT32(std::ceil(units * 2 * std::sqrt(2))));
		r.below  = std::max(r.below,  INT32(std::ceil(units * std::sqrt(2) + height * SUN_SHADOW_Y))); // the shadow
		r.above  = std::max(r.above,  INT32(std::ceil(units * std::sqrt(2) + height)));
		r.height = std::max(r.height, INT32(std::ceil(height)));
	};
	add(look.hub);
	if (look.has_rear_rotor) add(look.rear_hub);
	return r;
}


static void CalcRenderParameters(INT16 sLeft, INT16 sTop, INT16 sRight, INT16 sBottom)
{
	INT16 sTempPosX_W, sTempPosY_W;

	gOldClipRect = gClippingRect;

	// Set new clipped rect
	gClippingRect.iLeft   = std::max((int) gsVIEWPORT_START_X, (int) sLeft);
	gClippingRect.iRight  = std::min((int) WorldLayerRight(), (int) sRight);
	gClippingRect.iTop    = std::max((int) gsVIEWPORT_WINDOW_START_Y, (int) sTop);
	gClippingRect.iBottom = std::min((int) WorldLayerBottom(), (int) sBottom);

	gsEndXS = sRight  + VIEWPORT_XOFFSET_S;
	gsEndYS = sBottom + VIEWPORT_YOFFSET_S;

	const INT16 sRenderCenterX_W = gsRenderCenterX;
	const INT16 sRenderCenterY_W = gsRenderCenterY;

	// STEP THREE - determine starting point in world coords
	// a) Determine where in screen coords to start rendering
	gsStartPointX_S = g_ui.m_tacticalMapCenterX - (sLeft - VIEWPORT_XOFFSET_S);
	gsStartPointY_S = g_ui.m_tacticalMapCenterY - (sTop  - VIEWPORT_YOFFSET_S);

	// b) Convert these distances into world distances
	FromScreenToCellCoordinates(gsStartPointX_S, gsStartPointY_S, &sTempPosX_W, &sTempPosY_W);

	// c) World start point is Render center minus this distance
	const INT16 sStartPointX_W = sRenderCenterX_W - sTempPosX_W + CELL_X_SIZE;
	const INT16 sStartPointY_W = sRenderCenterY_W - sTempPosY_W;

	// d) screen start point is screen distances minus screen center
	gsStartPointX_S = sLeft - VIEWPORT_XOFFSET_S;
	gsStartPointY_S = sTop  - VIEWPORT_YOFFSET_S;

	// STEP FOUR - Determine Start block
	// a) Find start block
	gsStartPointX_M = floor(DOUBLE(sStartPointX_W) / DOUBLE(CELL_X_SIZE));
	gsStartPointY_M = floor(DOUBLE(sStartPointY_W) / DOUBLE(CELL_Y_SIZE));

	// STEP 5 - Determine offsets for tile center and convert to screen values
	// Make sure these coordinates are multiples of scroll steps
	const INT16 sOffsetX_W = sStartPointX_W - gsStartPointX_M * CELL_X_SIZE;
	const INT16 sOffsetY_W = sStartPointY_W - gsStartPointY_M * CELL_Y_SIZE;

	INT16 sOffsetX_S;
	INT16 sOffsetY_S;
	FromCellToScreenCoordinates(sOffsetX_W, sOffsetY_W, &sOffsetX_S, &sOffsetY_S);

	gsStartPointX_S -= sOffsetX_S;
	gsStartPointY_S -= sOffsetY_S;

	/////////////////////////////////////////
	//ATE: CALCULATE LARGER OFFSET VALUES
	// Everything is drawn gsRenderHeight lower (the ground's height below the view's
	// centre, a level more on the roofs)
	INT16 const sDown = (gsRenderHeight + WORLD_TILE_Y - 1) / WORLD_TILE_Y * WORLD_TILE_Y;
	gsLEndXS = sRight  + STATIC_REACH_X;
	gsLEndYS = sBottom + STATIC_REACH_UP - gsRenderHeight;

	// STEP THREE - determine starting point in world coords
	// a) Determine where in screen coords to start rendering
	gsLStartPointX_S = g_ui.m_tacticalMapCenterX - (sLeft - STATIC_REACH_X);
	gsLStartPointY_S = g_ui.m_tacticalMapCenterY - (sTop  - STATIC_REACH_DOWN - sDown);

	// b) Convert these distances into world distances
	FromScreenToCellCoordinates(gsLStartPointX_S, gsLStartPointY_S, &sTempPosX_W, &sTempPosY_W);

	// c) World start point is Render center minus this distance
	const INT16 sLStartPointX_W = sRenderCenterX_W - sTempPosX_W + CELL_X_SIZE;
	const INT16 sLStartPointY_W = sRenderCenterY_W - sTempPosY_W;

	// d) screen start point is screen distances minus screen center
	gsLStartPointX_S = sLeft - STATIC_REACH_X;
	gsLStartPointY_S = sTop  - STATIC_REACH_DOWN - sDown;

	// STEP FOUR - Determine Start block
	// a) Find start block
	gsLStartPointX_M = floor(DOUBLE(sLStartPointX_W) / DOUBLE(CELL_X_SIZE));
	gsLStartPointY_M = floor(DOUBLE(sLStartPointY_W) / DOUBLE(CELL_Y_SIZE));

	// STEP 5 - Adjust screen coordinates to tile center, so it matches small viewport
	gsLStartPointX_S -= sOffsetX_S;
	gsLStartPointY_S -= sOffsetY_S;

	/////////////////////////////////////////
	// The moving things are looked for farther away where a vehicle, a wreck or a 3D
	// helicopter needs it: its tile is beyond the first offsets, but something of it, of its
	// gun, flash or rotor or of their shadows may be seen (VehicleReach; the higher it flies,
	// the farther away is its tile below the view and its shadow to the left)
	INT32 side  = STATIC_REACH_X;
	INT32 above = STATIC_REACH_DOWN + sDown;
	INT32 below = STATIC_REACH_UP - gsRenderHeight;
	FarTiles& f = g_far_tiles;
	f.wanted = false;
	auto const reach = [&](GridNo const grid, INT32 const flight, VehicleReach const& r)
	{
		if (grid == NOWHERE) return;
		INT32 x;
		INT32 y;
		TilePlace(grid, x, y);
		INT32 const beside = std::max(sLeft - x, x - sRight);
		INT32 const over   = sTop - y;
		INT32 const under  = y - sBottom;
		if (beside < VIEWPORT_XOFFSET_S && over < VIEWPORT_YOFFSET_S && under < VIEWPORT_YOFFSET_S) return; // found anyway
		if (beside > r.beside + INT32((r.height + flight) * -SUN_SHADOW_X)) return;
		if (over   > r.below + gsRenderHeight) return;
		if (under  > r.above + flight + gpWorldLevelData[grid].sHeight - gsRenderHeight) return;
		f.wanted = true;
		side  = std::max(side,  beside / WORLD_TILE_X * WORLD_TILE_X + WORLD_TILE_X);
		above = std::max(above, over   / WORLD_TILE_Y * WORLD_TILE_Y + WORLD_TILE_Y);
		below = std::max(below, under  + 1);
	};
	CFOR_EACH_SOLDIER(s)
	{
		if (!(s->uiStatusFlags & SOLDIER_VEHICLE) || !s->bInSector) continue;
		HelicopterLook const* const look = HelicopterLookOf(*s);
		if (AeroplaneIsOnRunwayFilm(*s) && s->sGridNo != NOWHERE)
		{
			// (its flame is long, and beyond the map's edge its tile stays behind)
			INT32 const dx = std::abs(INT32(s->dXPos) - s->sGridNo % WORLD_COLS * CELL_X_SIZE);
			INT32 const dy = std::abs(INT32(s->dYPos) - s->sGridNo / WORLD_COLS * CELL_Y_SIZE);
			reach(s->sGridNo, s->sHeightAdjustment, VehicleReach{ 900 + 2 * (dx + dy), 450 + dx + dy, 600 + dx + dy, 170 });
			continue;
		}
		reach(s->sGridNo, s->sHeightAdjustment, look ?
			HelicopterReach(*look, GCM->getVehicle(GetVehicle(s->bVehicleID).ubVehicleType)->effects.units_per_metre) : VehicleReach());
	}
	CFOR_EACH_ROTTING_CORPSE(c)
	{
		if (c->def.usFlags & ROTTING_CORPSE_VEHICLE) reach(c->def.sGridNo, 0, VehicleReach());
	}
	ForEachHelicopterRocket([&](GridNo const grid, INT32 const height) { reach(grid, height, VehicleReach()); });
	if (!f.wanted) return;
	FromScreenToCellCoordinates(INT16(g_ui.m_tacticalMapCenterX - (sLeft - side)), INT16(g_ui.m_tacticalMapCenterY - (sTop - above)), &sTempPosX_W, &sTempPosY_W);
	f.start_x_m = INT32(floor(DOUBLE(sRenderCenterX_W - sTempPosX_W + CELL_X_SIZE) / CELL_X_SIZE));
	f.start_y_m = INT32(floor(DOUBLE(sRenderCenterY_W - sTempPosY_W) / CELL_Y_SIZE));
	f.start_x_s = sLeft - side - sOffsetX_S;
	f.start_y_s = sTop - above - sOffsetY_S;
	f.end_x_s   = sRight + side;
	f.end_y_s   = sBottom + below;
}


static void ResetRenderParameters(void)
{
	// Restore clipping rect
	gClippingRect = gOldClipRect;
}


void RenderWorldForSnapshot(INT16 const sCellX, INT16 const sCellY)
{
	SelectZBuffer();
	ApplyScrolling(sCellX, sCellY, TRUE, FALSE);
	std::fill_n(gpZBuffer, WorldRenderBottom() * ZBufferWidth(), LAND_Z_LEVEL);
	RenderStaticWorldRect(gsVIEWPORT_START_X, gsVIEWPORT_START_Y, WorldLayerRight(), WorldRenderBottom(), TRUE);
}


void SetRenderCenter(INT16 sNewX, INT16 sNewY)
{
	if (gfIgnoreScrolling) return;

	// Apply these new coordinates to the renderer!
	ApplyScrolling(sNewX, sNewY, TRUE, FALSE);

	// What is put in the render center has to be in the middle of the zoomed
	// part of the viewport too.
	ViewportZoomCenterCrop();

	// Set flag to ignore scrolling this frame
	gfIgnoreScrollDueToCenterAdjust = TRUE;

	// Set full render flag!
	// DIRTY THE WORLD!
	SetRenderFlags(RENDER_FLAG_FULL);

	gfPlotNewMovement = TRUE;

	if (gfScrollPending)
	{
		// Do a complete rebuild!
		gfScrollPending = FALSE;

		// Restore Interface!
		RestoreInterface();

		DeleteVideoOverlaysArea();
	}

	g_scroll_inertia = false;
}


#ifdef _DEBUG

void RenderFOVDebug(void)
{
	RenderFOVDebugInfo(gsStartPointX_M, gsStartPointY_M, gsStartPointX_S, gsStartPointY_S, gsEndXS, gsEndYS);
}

void RenderCoverDebug(void)
{
	RenderCoverDebugInfo(gsStartPointX_M, gsStartPointY_M, gsStartPointX_S, gsStartPointY_S, gsEndXS, gsEndYS);
}

#endif
