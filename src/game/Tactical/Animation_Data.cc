#include "Directories.h"
#include "Aeroplane.h"
#include "HImage.h"
#include "Overhead.h"
#include "STCI.h"
#include "Structure.h"
#include "VObject.h"
#include "WCheck.h"
#include "Debug.h"
#include "Animation_Data.h"
#include "Animation_Control.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "ContentManager.h"
#include "GameInstance.h"
#include "Logger.h"
#include "WeaponClassAnimationModel.h"
#include "WeaponModels.h"
#include "Json.h"
#include "SGPFile.h"
#include "policy/GamePolicy.h"
#include "Rotting_Corpses.h"
#include "Helicopter.h"
#include "VehicleModel.h"
#include "Vehicles.h"
#include "Game_Clock.h"
#include "Shading.h"
#include "WorldDef.h"

#include <string_theory/string>
#include <cmath>
#include <cstring>
#include <map>

#include <algorithm>
#include <iterator>
#include <stdexcept>

#define EMPTY_SLOT					-1
#define TO_INIT					0

#define ANIMPROFILEFILENAME				BINARYDATADIR "/ja2prof.dat"

#define PATH_STRUCT					ANIMSDIR "/STRUCTDATA/"
#define SUFFIX						".JSD"



ANIM_PROF *gpAnimProfiles = NULL;
static UINT8 gubNumAnimProfiles = 0;

INT8 gbAnimUsageHistory[ NUM_ANIMATION_SURFACES ][ MAX_NUM_SOLDIERS ];


#define M(name, file, type, flags, dir, profile)	{ name, file, type, flags, dir, TO_INIT, NULL, 0, profile }

AnimationSurfaceType gAnimSurfaceDatabase[NUM_ANIMATION_SURFACES] =
{
	M(RGMBASICWALKING,      ANIMSDIR "/s_merc/s_r_walk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMSTANDING,          ANIMSDIR "/s_merc/s_r_std.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMCROUCHING,         ANIMSDIR "/s_merc/s_r_c.sti",       C_STRUCT,  0,                        8, -1),
	M(RGMSNEAKING,          ANIMSDIR "/s_merc/s_r_swat.sti",    C_STRUCT,  0,                        8, -1),
	M(RGMRUNNING,           ANIMSDIR "/s_merc/s_r_run.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMPRONE,             ANIMSDIR "/s_merc/s_r_prn.sti",     P_STRUCT,  0,                        8,  0),
	M(RGMSTANDAIM,          ANIMSDIR "/s_merc/s_sr_aim.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMHITHARD,           ANIMSDIR "/s_merc/s_diehd.sti",     FB_STRUCT, 0,                        8, -1),
	M(RGMHITSTAND,          ANIMSDIR "/s_merc/s_diefwd.sti",    F_STRUCT,  0,                        8, -1),
	M(RGMHITHARDBLOOD,      ANIMSDIR "/s_merc/s_diehdb.sti",    FB_STRUCT, 0,                        8, -1),
	M(RGMCROUCHAIM,         ANIMSDIR "/s_merc/s_cr_aim.sti",    C_STRUCT,  0,                        8, -1),
	M(RGMHITFALLBACK,       ANIMSDIR "/s_merc/s_diebac.sti",    FB_STRUCT, 0,                        8, -1),
	M(RGMROLLOVER,          ANIMSDIR "/s_merc/s_roll.sti",      P_STRUCT,  0,                        8, -1),
	M(RGMCLIMBROOF,         ANIMSDIR "/s_merc/s_climb.sti",     S_STRUCT,  0,                        4, -1),
	M(RGMFALL,              ANIMSDIR "/s_merc/s_fall.sti",      S_STRUCT,  0,                        4, -1),
	M(RGMFALLF,             ANIMSDIR "/s_merc/s_fallf.sti",     S_STRUCT,  0,                        4, -1),
	M(RGMHITCROUCH,         ANIMSDIR "/s_merc/s_c_die.sti",     C_STRUCT,  0,                        8, -1),
	M(RGMHITPRONE,          ANIMSDIR "/s_merc/s_p_die.sti",     P_STRUCT,  0,                        8, -1),
	M(RGMHOPFENCE,          ANIMSDIR "/s_merc/s_hop.sti",       NO_STRUCT, 0,                        4, -1),
	M(RGMPUNCH,             ANIMSDIR "/s_merc/s_punch.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMNOTHING_STD,       ANIMSDIR "/s_merc/s_n_std.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMNOTHING_WALK,      ANIMSDIR "/s_merc/s_n_walk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMNOTHING_RUN,       ANIMSDIR "/s_merc/s_n_run.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMNOTHING_SWAT,      ANIMSDIR "/s_merc/s_n_swat.sti",    C_STRUCT,  0,                        8, -1),
	M(RGMNOTHING_CROUCH,    ANIMSDIR "/s_merc/s_n_crch.sti",    C_STRUCT,  0,                        8, -1),
	M(RGMHANDGUN_S_SHOT,    ANIMSDIR "/s_merc/s_n_shot.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMHANDGUN_C_SHOT,    ANIMSDIR "/s_merc/s_n_c_ai.sti",    C_STRUCT,  0,                        8, -1),
	M(RGMHANDGUN_PRONE,     ANIMSDIR "/s_merc/s_n_prne.sti",    P_STRUCT,  0,                        8, -1),
	M(RGMDIE_JFK,           ANIMSDIR "/s_merc/s_diejfk.sti",    F_STRUCT,  0,                        8, -1),
	M(RGMOPEN,              ANIMSDIR "/s_merc/s_open.sti",      S_STRUCT,  0,                        8, -1),
	M(RGMPICKUP,            ANIMSDIR "/s_merc/s_pickup.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMSTAB,              ANIMSDIR "/s_merc/s_stab.sti",      S_STRUCT,  0,                        8, -1),
	M(RGMSLICE,             ANIMSDIR "/s_merc/s_slice.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMCSTAB,             ANIMSDIR "/s_merc/s_c_stb.sti",     C_STRUCT,  0,                        8, -1),
	M(RGMMEDIC,             ANIMSDIR "/s_merc/s_medic.sti",     C_STRUCT,  0,                        8, -1),
	M(RGMDODGE,             ANIMSDIR "/s_merc/s_dodge.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMSTANDDWALAIM,      ANIMSDIR "/s_merc/s_dblsht.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMRAISE,             ANIMSDIR "/s_merc/s_raise.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMTHROW,             ANIMSDIR "/s_merc/s_lob.sti",       S_STRUCT,  0,                        8, -1),
	M(RGMLOB,               ANIMSDIR "/s_merc/s_throw.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMKICKDOOR,          ANIMSDIR "/s_merc/s_dr_kck.sti",    S_STRUCT,  0,                        4, -1),
	M(RGMRHIT,              ANIMSDIR "/s_merc/s_r_hit.sti",     S_STRUCT,  0,                        8, -1),
	M(RGM_SQUISH,           ANIMSDIR "/s_merc/a_squish.sti",    S_STRUCT,  0,                        8, -1),
	M(RGM_LOOK,             ANIMSDIR "/s_merc/a_look.sti",      S_STRUCT,  0,                        8, -1),
	M(RGM_PULL,             ANIMSDIR "/s_merc/a_pull.sti",      S_STRUCT,  0,                        8, -1),
	M(RGM_SPIT,             ANIMSDIR "/s_merc/a_spit.sti",      S_STRUCT,  0,                        8, -1),
	M(RGMWATER_R_WALK,      ANIMSDIR "/s_merc/sw_r_walk.sti",   S_STRUCT,  0,                        8, -1),
	M(RGMWATER_R_STD,       ANIMSDIR "/s_merc/sw_r_std.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMWATER_N_WALK,      ANIMSDIR "/s_merc/sw_n_walk.sti",   S_STRUCT,  0,                        8, -1),
	M(RGMWATER_N_STD,       ANIMSDIR "/s_merc/sw_n_std.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMWATER_DIE,         ANIMSDIR "/s_merc/sw_die.sti",      S_STRUCT,  0,                        8, -1),
	M(RGMWATER_N_AIM,       ANIMSDIR "/s_merc/sw_n_shot.sti",   S_STRUCT,  0,                        8, -1),
	M(RGMWATER_R_AIM,       ANIMSDIR "/s_merc/sw_sr_aim.sti",   S_STRUCT,  0,                        8, -1),
	M(RGMWATER_DBLSHT,      ANIMSDIR "/s_merc/sw_dblsht.sti",   S_STRUCT,  0,                        8, -1),
	M(RGMWATER_TRANS,       ANIMSDIR "/s_merc/sw_fall.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMDEEPWATER_TRED,    ANIMSDIR "/s_merc/s_tred.sti",      S_STRUCT,  0,                        8, -1),
	M(RGMDEEPWATER_SWIM,    ANIMSDIR "/s_merc/s_swim.sti",      S_STRUCT,  0,                        8, -1),
	M(RGMDEEPWATER_DIE,     ANIMSDIR "/s_merc/s_d_die.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMMCLIMB,            ANIMSDIR "/s_merc/s_mclimb.sti",    S_STRUCT,  0,                        3, -1),
	M(RGMHELIDROP,          ANIMSDIR "/s_merc/s_helidrp.sti",   S_STRUCT,  0,                        1, -1),
	M(RGMLOWKICK,           ANIMSDIR "/s_merc/k_lw_kick.sti",   S_STRUCT,  0,                        8, -1),
	M(RGMPUNCH,             ANIMSDIR "/s_merc/k_punch.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMSPINKICK,          ANIMSDIR "/s_merc/s_spnkck.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMSLEEP,             ANIMSDIR "/s_merc/s_sleep.sti",     P_STRUCT,  0,                        8, -1),
	M(RGMSHOOT_LOW,         ANIMSDIR "/s_merc/s_shtlo.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMCDBLSHOT,          ANIMSDIR "/s_merc/sc_dblsh.sti",    C_STRUCT,  0,                        8, -1),
	M(RGMHURTSTANDINGN,     ANIMSDIR "/s_merc/s_i_br_n.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMHURTSTANDINGR,     ANIMSDIR "/s_merc/s_i_br_r.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMHURTWALKINGN,      ANIMSDIR "/s_merc/s_i_wk_n.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMHURTWALKINGR,      ANIMSDIR "/s_merc/s_i_wk_r.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMHURTTRANS,         ANIMSDIR "/s_merc/s_i_tran.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMTHROWKNIFE,        ANIMSDIR "/s_merc/s_k_thro.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMBREATHKNIFE,       ANIMSDIR "/s_merc/s_knf_br.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMPISTOLBREATH,      ANIMSDIR "/s_merc/s_p_brth.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMCOWER,             ANIMSDIR "/s_merc/s_cower.sti",     C_STRUCT,  0,                        8, -1),
	M(RGMROCKET,            ANIMSDIR "/s_merc/s_law.sti",       S_STRUCT,  0,                        8, -1),
	M(RGMMORTAR,            ANIMSDIR "/s_merc/s_mortar.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMSIDESTEP,          ANIMSDIR "/s_merc/s_r_sdsp.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMDBLBREATH,         ANIMSDIR "/s_merc/s_dbl_br.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMPUNCHLOW,          ANIMSDIR "/s_merc/s_pch_lo.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMPISTOLSHOOTLOW,    ANIMSDIR "/s_merc/s_p_shlo.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMWATERTHROW,        ANIMSDIR "/s_merc/sw_lob.sti",      S_STRUCT,  0,                        8, -1),
	M(RGMRADIO,             ANIMSDIR "/s_merc/s_radio.sti",     S_STRUCT,  0,                        8, -1),
	M(RGMCRRADIO,           ANIMSDIR "/s_merc/s_c_rado.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMBURN,              ANIMSDIR "/s_merc/s_fire.sti",      S_STRUCT,  0,                        1, -1),
	M(RGMDWPRONE,           ANIMSDIR "/s_merc/s_db_prn.sti",    P_STRUCT,  0,                        8, -1),
	M(RGMDRUNK,             ANIMSDIR "/s_merc/s_r_drnk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMPISTOLDRUNK,       ANIMSDIR "/s_merc/s_n_drnk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMCROWBAR,           ANIMSDIR "/s_merc/s_crobar.sti",    S_STRUCT,  0,                        8, -1),
	M(RGMJUMPOVER,          ANIMSDIR "/s_merc/s_n_run.sti",     NO_STRUCT, 0,                        8, -1),


	M(BGMWALKING,           ANIMSDIR "/m_merc/m_r_walk.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMSTANDING,          ANIMSDIR "/m_merc/m_r_std.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMCROUCHING,         ANIMSDIR "/m_merc/m_r_c.sti",       C_STRUCT,  0,                        8, -1),
	M(BGMSNEAKING,          ANIMSDIR "/m_merc/m_r_swat.sti",    C_STRUCT,  0,                        8, -1),
	M(BGMRUNNING,           ANIMSDIR "/m_merc/m_r_run2.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMPRONE,             ANIMSDIR "/m_merc/m_r_prn.sti",     P_STRUCT,  0,                        8,  0),
	M(BGMSTANDAIM,          ANIMSDIR "/m_merc/m_sr_aim.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMHITHARD,           ANIMSDIR "/m_merc/m_diehd.sti",     FB_STRUCT, 0,                        8, -1),
	M(BGMHITSTAND,          ANIMSDIR "/m_merc/m_diefwd.sti",    F_STRUCT,  0,                        8, -1),
	M(BGMHITHARDBLOOD,      ANIMSDIR "/m_merc/m_diehdb.sti",    FB_STRUCT, 0,                        8, -1),
	M(RGMCROUCHAIM,         ANIMSDIR "/m_merc/m_cr_aim.sti",    C_STRUCT,  0,                        8, -1),
	M(BGMHITFALLBACK,       ANIMSDIR "/m_merc/m_diebac.sti",    FB_STRUCT, 0,                        8, -1),
	M(BGMROLLOVER,          ANIMSDIR "/m_merc/m_roll.sti",      P_STRUCT,  0,                        8, -1),
	M(BGMCLIMBROOF,         ANIMSDIR "/m_merc/m_climb.sti",     S_STRUCT,  0,                        4, -1),
	M(BGMFALL,              ANIMSDIR "/m_merc/m_fall.sti",      S_STRUCT,  0,                        4, -1),
	M(BGMFALLF,             ANIMSDIR "/m_merc/m_fallf.sti",     S_STRUCT,  0,                        4, -1),
	M(BGMHITCROUCH,         ANIMSDIR "/m_merc/m_c_die.sti",     C_STRUCT,  0,                        8, -1),
	M(BGMHITPRONE,          ANIMSDIR "/m_merc/m_p_die.sti",     P_STRUCT,  0,                        8, -1),
	M(BGMHOPFENCE,          ANIMSDIR "/m_merc/m_hop.sti",       NO_STRUCT, 0,                        4, -1),
	M(BGMPUNCH,             ANIMSDIR "/m_merc/m_punch.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMNOTHING_STD,       ANIMSDIR "/m_merc/m_n_std.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMNOTHING_WALK,      ANIMSDIR "/m_merc/m_n_walk.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMNOTHING_RUN,       ANIMSDIR "/m_merc/m_n_run.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMNOTHING_SWAT,      ANIMSDIR "/m_merc/m_n_swat.sti",    C_STRUCT,  0,                        8, -1),
	M(BGMNOTHING_CROUCH,    ANIMSDIR "/m_merc/m_n_crch.sti",    C_STRUCT,  0,                        8, -1),
	M(BGMHANDGUN_S_SHOT,    ANIMSDIR "/m_merc/m_n_shot.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMHANDGUN_C_SHOT,    ANIMSDIR "/m_merc/m_n_c_ai.sti",    C_STRUCT,  0,                        8, -1),
	M(BGMHANDGUN_PRONE,     ANIMSDIR "/m_merc/m_n_prne.sti",    P_STRUCT,  0,                        8, -1),
	M(BGMDIE_JFK,           ANIMSDIR "/m_merc/m_diejfk.sti",    F_STRUCT,  0,                        8, -1),
	M(BGMOPEN,              ANIMSDIR "/m_merc/m_open.sti",      S_STRUCT,  0,                        8, -1),
	M(BGMPICKUP,            ANIMSDIR "/m_merc/m_pickup.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMSTAB,              ANIMSDIR "/m_merc/m_stab.sti",      S_STRUCT,  0,                        8, -1),
	M(BGMSLICE,             ANIMSDIR "/m_merc/m_slice.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMCSTAB,             ANIMSDIR "/m_merc/m_c_stb.sti",     C_STRUCT,  0,                        8, -1),
	M(BGMMEDIC,             ANIMSDIR "/m_merc/m_medic.sti",     C_STRUCT,  0,                        8, -1),
	M(BGMDODGE,             ANIMSDIR "/m_merc/m_dodge.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMSTANDDWALAIM,      ANIMSDIR "/m_merc/m_dblsht.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMRAISE,             ANIMSDIR "/m_merc/m_raise.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMTHROW,             ANIMSDIR "/m_merc/m_throw.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMLOB,               ANIMSDIR "/m_merc/m_lob.sti",       S_STRUCT,  0,                        8, -1),
	M(BGMKICKDOOR,          ANIMSDIR "/m_merc/m_dr_kck.sti",    S_STRUCT,  0,                        4, -1),
	M(BGMRHIT,              ANIMSDIR "/m_merc/m_r_hit.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMSTANDAIM2,         ANIMSDIR "/m_merc/m_sr_am2.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMFLEX,              ANIMSDIR "/m_merc/m_flex.sti",      S_STRUCT,  0,                        8, -1),
	M(BGMSTRECH,            ANIMSDIR "/m_merc/m_strtch.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMSHOEDUST,          ANIMSDIR "/m_merc/m_shoedust.sti",  S_STRUCT,  0,                        8, -1),
	M(BGMHEADTURN,          ANIMSDIR "/m_merc/m_hedturn.sti",   S_STRUCT,  0,                        8, -1),
	M(BGMWATER_R_WALK,      ANIMSDIR "/m_merc/mw_r_wal.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMWATER_R_STD,       ANIMSDIR "/m_merc/mw_r_std.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMWATER_N_WALK,      ANIMSDIR "/m_merc/mw_n_wal.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMWATER_N_STD,       ANIMSDIR "/m_merc/mw_n_std.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMWATER_DIE,         ANIMSDIR "/m_merc/mw_die.sti",      S_STRUCT,  0,                        8, -1),
	M(BGMWATER_N_AIM,       ANIMSDIR "/m_merc/mw_n_sht.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMWATER_R_AIM,       ANIMSDIR "/m_merc/mw_sr_am.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMWATER_DBLSHT,      ANIMSDIR "/m_merc/mw_dbl.sti",      S_STRUCT,  0,                        8, -1),
	M(BGMWATER_TRANS,       ANIMSDIR "/m_merc/mw_fall.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMDEEPWATER_TRED,    ANIMSDIR "/m_merc/mw_tred.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMDEEPWATER_SWIM,    ANIMSDIR "/m_merc/mw_swim.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMDEEPWATER_DIE,     ANIMSDIR "/m_merc/mw_die2.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMHELIDROP,          ANIMSDIR "/m_merc/m_helidrp.sti",   S_STRUCT,  0,                        1, -1),
	M(BGMSLEEP,             ANIMSDIR "/m_merc/m_sleep.sti",     P_STRUCT,  0,                        8, -1),
	M(BGMSHOOT_LOW,         ANIMSDIR "/m_merc/m_shtlow.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMTHREATENSTAND,     ANIMSDIR "/m_merc/m_breth2.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMCDBLSHOT,          ANIMSDIR "/m_merc/mc_dblsh.sti",    C_STRUCT,  0,                        8, -1),
	M(BGMHURTSTANDINGN,     ANIMSDIR "/m_merc/m_i_br_n.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMHURTSTANDINGR,     ANIMSDIR "/m_merc/m_i_br_r.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMHURTWALKINGN,      ANIMSDIR "/m_merc/m_i_wk_n.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMHURTWALKINGR,      ANIMSDIR "/m_merc/m_i_wk_r.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMHURTTRANS,         ANIMSDIR "/m_merc/m_i_tran.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMTHROWKNIFE,        ANIMSDIR "/m_merc/m_k_thro.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMBREATHKNIFE,       ANIMSDIR "/m_merc/m_knf_br.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMPISTOLBREATH,      ANIMSDIR "/m_merc/m_p_brth.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMCOWER,             ANIMSDIR "/m_merc/m_cower.sti",     C_STRUCT,  0,                        8, -1),
	M(BGMRAISE2,            ANIMSDIR "/m_merc/m_raise2.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMROCKET,            ANIMSDIR "/m_merc/m_law.sti",       S_STRUCT,  0,                        8, -1),
	M(BGMMORTAR,            ANIMSDIR "/m_merc/m_mortar.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMSIDESTEP,          ANIMSDIR "/m_merc/m_r_sdsp.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMDBLBREATH,         ANIMSDIR "/m_merc/m_dbl_br.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMPUNCHLOW,          ANIMSDIR "/m_merc/m_pch_lo.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMPISTOLSHOOTLOW,    ANIMSDIR "/m_merc/m_p_shlo.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMWATERTHROW,        ANIMSDIR "/m_merc/mw_throw.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMWALK2,             ANIMSDIR "/m_merc/m_walk2.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMRUN2,              ANIMSDIR "/m_merc/m_r_run.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMIDLENECK,          ANIMSDIR "/m_merc/m_neck.sti",      S_STRUCT,  0,                        8, -1),
	M(BGMCROUCHTRANS,       ANIMSDIR "/m_merc/m_c_tran.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMRADIO,             ANIMSDIR "/m_merc/m_radio.sti",     S_STRUCT,  0,                        8, -1),
	M(BGMCRRADIO,           ANIMSDIR "/m_merc/m_c_rado.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMDWPRONE,           ANIMSDIR "/m_merc/m_db_prn.sti",    P_STRUCT,  0,                        8, -1),
	M(BGMDRUNK,             ANIMSDIR "/m_merc/m_r_drnk.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMPISTOLDRUNK,       ANIMSDIR "/m_merc/m_n_drnk.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMCROWBAR,           ANIMSDIR "/m_merc/m_crobar.sti",    S_STRUCT,  0,                        8, -1),
	M(BGMJUMPOVER,          ANIMSDIR "/m_merc/m_n_run.sti",     NO_STRUCT, 0,                        8, -1),


	M(RGFWALKING,           ANIMSDIR "/f_merc/f_r_walk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFSTANDING,          ANIMSDIR "/f_merc/f_breth2.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFCROUCHING,         ANIMSDIR "/f_merc/f_r_c.sti",       C_STRUCT,  0,                        8, -1),
	M(RGFSNEAKING,          ANIMSDIR "/f_merc/f_r_swat.sti",    C_STRUCT,  0,                        8, -1),
	M(RGFRUNNING,           ANIMSDIR "/f_merc/f_r_run.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFPRONE,             ANIMSDIR "/f_merc/f_r_prn.sti",     P_STRUCT,  0,                        8,  0),
	M(RGFSTANDAIM,          ANIMSDIR "/f_merc/f_sr_aim.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFHITHARD,           ANIMSDIR "/f_merc/f_diehd.sti",     FB_STRUCT, 0,                        8, -1),
	M(RGFHITSTAND,          ANIMSDIR "/f_merc/f_diefwd.sti",    F_STRUCT,  0,                        8, -1),
	M(RGFHITHARDBLOOD,      ANIMSDIR "/f_merc/f_diehdb.sti",    FB_STRUCT, 0,                        8, -1),
	M(RGFCROUCHAIM,         ANIMSDIR "/f_merc/f_cr_aim.sti",    C_STRUCT,  0,                        8, -1),
	M(RGFHITFALLBACK,       ANIMSDIR "/f_merc/f_diebac.sti",    F_STRUCT,  0,                        8, -1),
	M(RGFROLLOVER,          ANIMSDIR "/f_merc/f_roll.sti",      P_STRUCT,  0,                        8, -1),
	M(RGFCLIMBROOF,         ANIMSDIR "/f_merc/f_climb.sti",     S_STRUCT,  0,                        4, -1),
	M(RGFFALL,              ANIMSDIR "/f_merc/f_fall.sti",      S_STRUCT,  0,                        4, -1),
	M(RGFFALLF,             ANIMSDIR "/f_merc/f_fallf.sti",     S_STRUCT,  0,                        4, -1),
	M(RGFHITCROUCH,         ANIMSDIR "/f_merc/f_c_die.sti",     C_STRUCT,  0,                        8, -1),
	M(RGFHITPRONE,          ANIMSDIR "/f_merc/f_p_die.sti",     P_STRUCT,  0,                        8, -1),
	M(RGFHOPFENCE,          ANIMSDIR "/f_merc/f_hop.sti",       NO_STRUCT, 0,                        4, -1),
	M(RGFPUNCH,             ANIMSDIR "/f_merc/f_punch.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFNOTHING_STD,       ANIMSDIR "/f_merc/n_breth2.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFNOTHING_WALK,      ANIMSDIR "/f_merc/f_n_walk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFNOTHING_RUN,       ANIMSDIR "/f_merc/f_n_run.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFNOTHING_SWAT,      ANIMSDIR "/f_merc/f_n_swat.sti",    C_STRUCT,  0,                        8, -1),
	M(RGFNOTHING_CROUCH,    ANIMSDIR "/f_merc/f_n_crch.sti",    C_STRUCT,  0,                        8, -1),
	M(RGFHANDGUN_S_SHOT,    ANIMSDIR "/f_merc/f_n_shot.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFHANDGUN_C_SHOT,    ANIMSDIR "/f_merc/f_n_c_ai.sti",    C_STRUCT,  0,                        8, -1),
	M(RGFHANDGUN_PRONE,     ANIMSDIR "/f_merc/f_n_prne.sti",    P_STRUCT,  0,                        8, -1),
	M(RGFDIE_JFK,           ANIMSDIR "/f_merc/f_diejfk.sti",    F_STRUCT,  0,                        8, -1),
	M(RGFOPEN,              ANIMSDIR "/f_merc/f_open.sti",      S_STRUCT,  0,                        8, -1),
	M(RGFPICKUP,            ANIMSDIR "/f_merc/f_pickup.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFSTAB,              ANIMSDIR "/f_merc/f_stab.sti",      S_STRUCT,  0,                        8, -1),
	M(RGFSLICE,             ANIMSDIR "/f_merc/f_slice.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFCSTAB,             ANIMSDIR "/f_merc/f_c_stb.sti",     C_STRUCT,  0,                        8, -1),
	M(RGFMEDIC,             ANIMSDIR "/f_merc/f_medic.sti",     C_STRUCT,  0,                        8, -1),
	M(RGFDODGE,             ANIMSDIR "/f_merc/f_dodge.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFSTANDDWALAIM,      ANIMSDIR "/f_merc/f_dblsht.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFRAISE,             ANIMSDIR "/f_merc/f_raise.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFTHROW,             ANIMSDIR "/f_merc/f_throw.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFLOB,               ANIMSDIR "/f_merc/f_lob.sti",       S_STRUCT,  0,                        8, -1),
	M(RGFKICKDOOR,          ANIMSDIR "/f_merc/f_dr_kck.sti",    S_STRUCT,  0,                        4, -1),
	M(RGFRHIT,              ANIMSDIR "/f_merc/f_r_hit.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFCLEAN,             ANIMSDIR "/f_merc/a_clean.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFKICKSN,            ANIMSDIR "/f_merc/a_kicksn.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFALOOK,             ANIMSDIR "/f_merc/a_look.sti",      S_STRUCT,  0,                        8, -1),
	M(RGFWIPE,              ANIMSDIR "/f_merc/a_wipe.sti",      S_STRUCT,  0,                        8, -1),
	M(RGFWATER_R_WALK,      ANIMSDIR "/f_merc/fw_r_wlk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFWATER_R_STD,       ANIMSDIR "/f_merc/fw_r_std.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFWATER_N_WALK,      ANIMSDIR "/f_merc/fw_n_wlk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFWATER_N_STD,       ANIMSDIR "/f_merc/fw_n_std.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFWATER_DIE,         ANIMSDIR "/f_merc/fw_die.sti",      S_STRUCT,  0,                        8, -1),
	M(RGFWATER_N_AIM,       ANIMSDIR "/f_merc/fw_n_sht.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFWATER_R_AIM,       ANIMSDIR "/f_merc/fw_sr_ai.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFWATER_DBLSHT,      ANIMSDIR "/f_merc/fw_dbl.sti",      S_STRUCT,  0,                        8, -1),
	M(RGFWATER_TRANS,       ANIMSDIR "/f_merc/fw_fall.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFDEEPWATER_TRED,    ANIMSDIR "/f_merc/fw_tred.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFDEEPWATER_SWIM,    ANIMSDIR "/f_merc/fw_swim.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFDEEPWATER_DIE,     ANIMSDIR "/f_merc/fw_die2.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFHELIDROP,          ANIMSDIR "/f_merc/f_helidrp.sti",   S_STRUCT,  0,                        1, -1),
	M(RGFSLEEP,             ANIMSDIR "/f_merc/f_sleep.sti",     P_STRUCT,  0,                        8, -1),
	M(RGFSHOOT_LOW,         ANIMSDIR "/f_merc/f_shtlow.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFCDBLSHOT,          ANIMSDIR "/f_merc/fc_dblsh.sti",    C_STRUCT,  0,                        8, -1),
	M(RGFHURTSTANDINGN,     ANIMSDIR "/f_merc/f_i_br_n.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFHURTSTANDINGR,     ANIMSDIR "/f_merc/f_i_br_r.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFHURTWALKINGN,      ANIMSDIR "/f_merc/f_i_wk_n.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFHURTWALKINGR,      ANIMSDIR "/f_merc/f_i_wk_r.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFHURTTRANS,         ANIMSDIR "/f_merc/f_i_tran.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFTHROWKNIFE,        ANIMSDIR "/f_merc/f_k_thro.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFBREATHKNIFE,       ANIMSDIR "/f_merc/f_knf_br.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFPISTOLBREATH,      ANIMSDIR "/f_merc/f_p_brth.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFCOWER,             ANIMSDIR "/f_merc/f_cower.sti",     C_STRUCT,  0,                        8, -1),
	M(RGFROCKET,            ANIMSDIR "/f_merc/f_law.sti",       S_STRUCT,  0,                        8, -1),
	M(RGFMORTAR,            ANIMSDIR "/f_merc/f_mortar.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFSIDESTEP,          ANIMSDIR "/f_merc/f_r_sdsp.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFDBLBREATH,         ANIMSDIR "/f_merc/f_dbl_br.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFPUNCHLOW,          ANIMSDIR "/f_merc/f_pch_lo.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFPISTOLSHOOTLOW,    ANIMSDIR "/f_merc/f_p_shlo.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFWATERTHROW,        ANIMSDIR "/f_merc/fw_thrw.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFRADIO,             ANIMSDIR "/f_merc/f_radio.sti",     S_STRUCT,  0,                        8, -1),
	M(RGFCRRADIO,           ANIMSDIR "/f_merc/f_c_rado.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFSLAP,              ANIMSDIR "/f_merc/f_slap.sti",      S_STRUCT,  0,                        8, -1),
	M(RGFDWPRONE,           ANIMSDIR "/f_merc/f_db_prn.sti",    P_STRUCT,  0,                        8, -1),
	M(RGFDRUNK,             ANIMSDIR "/f_merc/f_r_drnk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFPISTOLDRUNK,       ANIMSDIR "/f_merc/f_n_drnk.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFCROWBAR,           ANIMSDIR "/f_merc/f_crobar.sti",    S_STRUCT,  0,                        8, -1),
	M(RGFJUMPOVER,          ANIMSDIR "/f_merc/f_n_run.sti",     NO_STRUCT, 0,                        8, -1),


	M(AFMONSTERSTANDING,    ANIMSDIR "/monsters/mn_breat.sti",  S_STRUCT,  0,                        8, -1),
	M(AFMONSTERWALKING,     ANIMSDIR "/monsters/mn_walk.sti",   S_STRUCT,  0,                        8, -1),
	M(AFMONSTERATTACK,      ANIMSDIR "/monsters/mn_attak.sti",  S_STRUCT,  0,                        8, -1),
	M(AFMONSTERCLOSEATTACK, ANIMSDIR "/monsters/m_attk2.sti",   S_STRUCT,  0,                        8, -1),
	M(AFMONSTERSPITATTACK,  ANIMSDIR "/monsters/m_spit.sti",    S_STRUCT,  0,                        8, -1),
	M(AFMONSTEREATING,      ANIMSDIR "/monsters/m_eat.sti",     S_STRUCT,  0,                        8, -1),
	M(AFMONSTERDIE,         ANIMSDIR "/monsters/mn_die1.sti",   S_STRUCT,  0,                        8, -1),
	M(AFMUP,                ANIMSDIR "/monsters/mn_up.sti",     S_STRUCT,  0,                        8, -1),
	M(AFMJUMP,              ANIMSDIR "/monsters/mn_jump.sti",   S_STRUCT,  0,                        8, -1),
	M(AFMMELT,              ANIMSDIR "/monsters/mn_melt.sti",   S_STRUCT,  0,                        8, -1),


	M(LVBREATH,             ANIMSDIR "/monsters/l_breath.sti",  S_STRUCT,  0,                        8, -1),
	M(LVDIE,                ANIMSDIR "/monsters/l_die.sti",     S_STRUCT,  0,                        8, -1),
	M(LVWALK,               ANIMSDIR "/monsters/l_walk.sti",    S_STRUCT,  0,                        8, -1),

	M(IBREATH,              ANIMSDIR "/monsters/i_breath.sti",  S_STRUCT,  0,                        8, -1),
	M(IWALK,                ANIMSDIR "/monsters/i_walk.sti",    S_STRUCT,  0,                        8, -1),
	M(IDIE,                 ANIMSDIR "/monsters/i_die.sti",     S_STRUCT,  0,                        8, -1),
	M(IEAT,                 ANIMSDIR "/monsters/i_eat.sti",     S_STRUCT,  0,                        8, -1),
	M(IATTACK,              ANIMSDIR "/monsters/i_attack.sti",  S_STRUCT,  0,                        8, -1),

	M(QUEENMONSTERSTANDING, ANIMSDIR "/monsters/qmn_breat.sti", S_STRUCT,  0,                        1, -1),
	M(QUEENMONSTERREADY,    ANIMSDIR "/monsters/q_ready.sti",   S_STRUCT,  0,                        1, -1),
	M(QUEENMONSTERSPIT_SW,  ANIMSDIR "/monsters/q_spit_sw.sti", S_STRUCT,  0,                        1, -1),
	M(QUEENMONSTERSPIT_E,   ANIMSDIR "/monsters/q_spit_e.sti",  S_STRUCT,  0,                        1, -1),
	M(QUEENMONSTERSPIT_NE,  ANIMSDIR "/monsters/q_spit_ne.sti", S_STRUCT,  0,                        1, -1),
	M(QUEENMONSTERSPIT_S,   ANIMSDIR "/monsters/q_spit_s.sti",  S_STRUCT,  0,                        1, -1),
	M(QUEENMONSTERSPIT_SE,  ANIMSDIR "/monsters/q_spit_se.sti", S_STRUCT,  0,                        1, -1),
	M(QUEENMONSTERDEATH,    ANIMSDIR "/monsters/q_die.sti",     S_STRUCT,  0,                        1, -1),
	M(QUEENMONSTERSWIPE,    ANIMSDIR "/monsters/q_swipe.sti",   S_STRUCT,  0,                        1, -1),

	M(FATMANSTANDING,       ANIMSDIR "/civs/ft_brth.sti",       S_STRUCT,  0,                        8, -1),
	M(FATMANWALKING,        ANIMSDIR "/civs/ft_walk.sti",       S_STRUCT,  0,                        8, -1),
	M(FATMANRUNNING,        ANIMSDIR "/civs/ft_run.sti",        S_STRUCT,  0,                        8, -1),
	M(FATMANDIE,            ANIMSDIR "/civs/ft_die.sti",        F_STRUCT,  0,                        8, -1),
	M(FATMANASS,            ANIMSDIR "/civs/ft_scrtc.sti",      S_STRUCT,  0,                        8, -1),
	M(FATMANACT,            ANIMSDIR "/civs/ft_act.sti",        S_STRUCT,  0,                        8, -1),
	M(FATMANCOWER,          ANIMSDIR "/civs/ft_cower.sti",      C_STRUCT,  0,                        8, -1),
	M(FATMANDIE2,           ANIMSDIR "/civs/ft_die2.sti",       F_STRUCT,  0,                        8, -1),
	M(FATMANCOWERHIT,       ANIMSDIR "/civs/f_cw_hit.sti",      C_STRUCT,  0,                        8, -1),

	M(MANCIVSTANDING,       ANIMSDIR "/civs/m_breath.sti",      S_STRUCT,  0,                        8, -1),
	M(MANCIVWALKING,        ANIMSDIR "/civs/m_walk.sti",        S_STRUCT,  0,                        8, -1),
	M(MANCIVRUNNING,        ANIMSDIR "/civs/m_run.sti",         S_STRUCT,  0,                        8, -1),
	M(MANCIVDIE,            ANIMSDIR "/civs/m_die.sti",         F_STRUCT,  0,                        8, -1),
	M(MANCIVACT,            ANIMSDIR "/civs/m_act.sti",         S_STRUCT,  0,                        8, -1),
	M(MANCIVCOWER,          ANIMSDIR "/civs/m_cower.sti",       C_STRUCT,  0,                        8, -1),
	M(MANCIVDIE2,           ANIMSDIR "/civs/m_die2.sti",        F_STRUCT,  0,                        8, -1),
	M(MANCIVSMACKED,        ANIMSDIR "/civs/m_smcked.sti",      S_STRUCT,  0,                        8, -1),
	M(MANCIVPUNCH,          ANIMSDIR "/civs/m_punch.sti",       S_STRUCT,  0,                        8, -1),
	M(MANCIVCOWERHIT,       ANIMSDIR "/civs/m_cw_hit.sti",      C_STRUCT,  0,                        8, -1),

	M(MINICIVSTANDING,      ANIMSDIR "/civs/mi_breath.sti",     S_STRUCT,  0,                        8, -1),
	M(MINICIVWALKING,       ANIMSDIR "/civs/mi_walk.sti",       S_STRUCT,  0,                        8, -1),
	M(MINICIVRUNNING,       ANIMSDIR "/civs/mi_run.sti",        S_STRUCT,  0,                        8, -1),
	M(MINICIVDIE,           ANIMSDIR "/civs/mi_die.sti",        F_STRUCT,  0,                        8, -1),
	M(MINISTOCKING,         ANIMSDIR "/civs/mi_stkng.sti",      S_STRUCT,  0,                        8, -1),
	M(MINIACT,              ANIMSDIR "/civs/mi_act.sti",        S_STRUCT,  0,                        8, -1),
	M(MINICOWER,            ANIMSDIR "/civs/mi_cower.sti",      C_STRUCT,  0,                        8, -1),
	M(MINIDIE2,             ANIMSDIR "/civs/mi_die2.sti",       F_STRUCT,  0,                        8, -1),
	M(MINICOWERHIT,         ANIMSDIR "/civs/s_cw_hit.sti",      C_STRUCT,  0,                        8, -1),

	M(DRESSCIVSTANDING,     ANIMSDIR "/civs/ds_breath.sti",     S_STRUCT,  0,                        8, -1),
	M(DRESSCIVWALKING,      ANIMSDIR "/civs/ds_walk.sti",       S_STRUCT,  0,                        8, -1),
	M(DRESSCIVRUNNING,      ANIMSDIR "/civs/ds_run.sti",        S_STRUCT,  0,                        8, -1),
	M(DRESSCIVDIE,          ANIMSDIR "/civs/ds_die.sti",        F_STRUCT,  0,                        8, -1),
	M(DRESSCIVACT,          ANIMSDIR "/civs/ds_act.sti",        S_STRUCT,  0,                        8, -1),
	M(DRESSCIVCOWER,        ANIMSDIR "/civs/ds_cower.sti",      C_STRUCT,  0,                        8, -1),
	M(DRESSCIVDIE2,         ANIMSDIR "/civs/ds_die2.sti",       F_STRUCT,  0,                        8, -1),
	M(DRESSCIVCOWERHIT,     ANIMSDIR "/civs/w_cw_hit.sti",      C_STRUCT,  0,                        8, -1),

	M(HATKIDCIVSTANDING,    ANIMSDIR "/civs/h_breath.sti",      S_STRUCT,  0,                        8, -1),
	M(HATKIDCIVWALKING,     ANIMSDIR "/civs/h_walk.sti",        S_STRUCT,  0,                        8, -1),
	M(HATKIDCIVRUNNING,     ANIMSDIR "/civs/h_run.sti",         S_STRUCT,  0,                        8, -1),
	M(HATKIDCIVDIE,         ANIMSDIR "/civs/h_die2.sti",        F_STRUCT,  0,                        8, -1),
	M(HATKIDCIVJFK,         ANIMSDIR "/civs/h_diejfk.sti",      S_STRUCT,  0,                        8, -1),
	M(HATKIDCIVYOYO,        ANIMSDIR "/civs/h_yoyo.sti",        S_STRUCT,  0,                        8, -1),
	M(HATKIDCIVACT,         ANIMSDIR "/civs/h_act.sti",         S_STRUCT,  0,                        8, -1),
	M(HATKIDCIVCOWER,       ANIMSDIR "/civs/h_cower.sti",       S_STRUCT,  0,                        8, -1),
	M(HATKIDCIVDIE2,        ANIMSDIR "/civs/h_die.sti",         F_STRUCT,  0,                        8, -1),
	M(HATKIDCIVCOWERHIT,    ANIMSDIR "/civs/h_cw_hit.sti",      C_STRUCT,  0,                        8, -1),
	M(HATKIDCIVSKIP,        ANIMSDIR "/civs/h_skip.sti",        C_STRUCT,  0,                        8, -1),

	M(KIDCIVSTANDING,       ANIMSDIR "/civs/k_breath.sti",      S_STRUCT,  0,                        8, -1),
	M(KIDCIVWALKING,        ANIMSDIR "/civs/k_walk.sti",        S_STRUCT,  0,                        8, -1),
	M(KIDCIVRUNNING,        ANIMSDIR "/civs/k_run.sti",         S_STRUCT,  0,                        8, -1),
	M(KIDCIVDIE,            ANIMSDIR "/civs/k_die2.sti",        F_STRUCT,  0,                        8, -1),
	M(KIDCIVJFK,            ANIMSDIR "/civs/k_diejfk.sti",      S_STRUCT,  0,                        8, -1),
	M(KIDCIVARMPIT,         ANIMSDIR "/civs/k_armpit.sti",      S_STRUCT,  0,                        8, -1),
	M(KIDCIVACT,            ANIMSDIR "/civs/k_act.sti",         S_STRUCT,  0,                        8, -1),
	M(KIDCIVCOWER,          ANIMSDIR "/civs/k_cower.sti",       S_STRUCT,  0,                        8, -1),
	M(KIDCIVDIE2,           ANIMSDIR "/civs/k_die.sti",         F_STRUCT,  0,                        8, -1),
	M(KIDCIVCOWERHIT,       ANIMSDIR "/civs/k_cw_hit.sti",      C_STRUCT,  0,                        8, -1),
	M(KIDCIVSKIP,           ANIMSDIR "/civs/k_skip.sti",        C_STRUCT,  0,                        8, -1),

	M(CRIPCIVSTANDING,      ANIMSDIR "/civs/cp_breth.sti",      S_STRUCT,  0,                        8, -1),
	M(CRIPCIVWALKING,       ANIMSDIR "/civs/cp_walk.sti",       S_STRUCT,  0,                        8, -1),
	M(CRIPCIVRUNNING,       ANIMSDIR "/civs/cp_run.sti",        S_STRUCT,  0,                        8, -1),
	M(CRIPCIVBEG,           ANIMSDIR "/civs/cp_beg.sti",        S_STRUCT,  0,                        8, -1),
	M(CRIPCIVDIE,           ANIMSDIR "/civs/cp_die.sti",        S_STRUCT,  0,                        8, -1),
	M(CRIPCIVDIE2,          ANIMSDIR "/civs/cp_die2.sti",       S_STRUCT,  0,                        8, -1),
	M(CRIPCIVKICK,          ANIMSDIR "/civs/cp_kick.sti",       S_STRUCT,  0,                        8, -1),

	M(COWSTANDING,          ANIMSDIR "/animals/c_breath.sti",   S_STRUCT,  0,                        8, -1),
	M(COWWALKING,           ANIMSDIR "/animals/c_walk.sti",     S_STRUCT,  0,                        8, -1),
	M(COWDIE,               ANIMSDIR "/animals/c_die.sti",      S_STRUCT,  0,                        8, -1),
	M(COWEAT,               ANIMSDIR "/animals/c_eat.sti",      S_STRUCT,  0,                        8, -1),

	M(CROWWALKING,          ANIMSDIR "/animals/cr_walk.sti",    S_STRUCT,  0,                        8, -1),
	M(CROWFLYING,           ANIMSDIR "/animals/cr_fly.sti",     S_STRUCT,  0,                        8, -1),
	M(CROWEATING,           ANIMSDIR "/animals/cr_eat.sti",     S_STRUCT,  0,                        8, -1),
	M(CROWDYING,            ANIMSDIR "/animals/cr_die.sti",     NO_STRUCT, 0,                        8, -1),

	M(CATBREATH,            ANIMSDIR "/animals/ct_breath.sti",  S_STRUCT,  0,                        8, -1),
	M(CATWALK,              ANIMSDIR "/animals/ct_walk.sti",    S_STRUCT,  0,                        8, -1),
	M(CATRUN,               ANIMSDIR "/animals/ct_run.sti",     S_STRUCT,  0,                        8, -1),
	M(CATREADY,             ANIMSDIR "/animals/ct_ready.sti",   S_STRUCT,  0,                        8, -1),
	M(CATHIT,               ANIMSDIR "/animals/ct_hit.sti",     S_STRUCT,  0,                        8, -1),
	M(CATDIE,               ANIMSDIR "/animals/ct_die.sti",     S_STRUCT,  0,                        8, -1),
	M(CATSWIPE,             ANIMSDIR "/animals/ct_swipe.sti",   S_STRUCT,  0,                        8, -1),
	M(CATBITE,              ANIMSDIR "/animals/ct_bite.sti",    S_STRUCT,  0,                        8, -1),

	M(ROBOTNWBREATH,        ANIMSDIR "/civs/j_r_bret.sti",      S_STRUCT,  0,                        8, -1),
	M(ROBOTNWWALK,          ANIMSDIR "/civs/j_r_walk.sti",      S_STRUCT,  0,                        8, -1),
	M(ROBOTNWHIT,           ANIMSDIR "/civs/j_r_hit.sti"  ,     S_STRUCT,  0,                        8, -1),
	M(ROBOTNWDIE,           ANIMSDIR "/civs/j_r_die.sti",       S_STRUCT,  0,                        8, -1),
	M(ROBOTNWSHOOT,         ANIMSDIR "/civs/j_r_shot.sti",      S_STRUCT,  0,                        8, -1),

	M(HUMVEE_BASIC,         ANIMSDIR "/vehicles/hummer2.sti",   S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(HUMVEE_DIE,           ANIMSDIR "/vehicles/hm_wrek.sti",   S_STRUCT,  0,                        2, -1),

	M(TANKNW_READY,         ANIMSDIR "/vehicles/tank_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKNW_SHOOT,         ANIMSDIR "/vehicles/tank_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKNW_DIE,           ANIMSDIR "/vehicles/tk_wrek.sti",   S_STRUCT,  0,                        1, -1),

	M(TANKNE_READY,         ANIMSDIR "/vehicles/tnk2_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKNE_SHOOT,         ANIMSDIR "/vehicles/tnk2_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKNE_DIE,           ANIMSDIR "/vehicles/tk2_wrek.sti",  S_STRUCT,  0,                        1, -1),

	M(ELDORADO_BASIC,       ANIMSDIR "/vehicles/eldrdo.sti",    S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(ELDORADO_DIE,         ANIMSDIR "/vehicles/hm_wrek.sti",   NO_STRUCT, 0,                        2, -1),

	M(ICECREAMTRUCK_BASIC,  ANIMSDIR "/vehicles/icecrm.sti",    S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(ICECREAMTRUCK_DIE,    ANIMSDIR "/vehicles/hm_wrek.sti",   NO_STRUCT, 0,                        2, -1),

	M(JEEP_BASIC,           ANIMSDIR "/vehicles/jeep.sti",      S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(JEEP_DIE,             ANIMSDIR "/vehicles/hm_wrek.sti",   NO_STRUCT, 0,                        2, -1),

	M(BODYEXPLODE,          ANIMSDIR "/s_merc/bod_blow.sti",    NO_STRUCT, 0,                        1, -1),

	// Added for the Infobox.sti merc preview picture -- see RGFHANDGUN_1H in
	// Animation_Data.h.
	M(RGFHANDGUN_1H,        ANIMSDIR "/f_merc/1_hnd_n.sti",     S_STRUCT,  0,                        8, -1),

	// Skyrider's helicopter in tactical: 8 directions (frames by
	// OneCDirection(), as its structures in HELI.JSD and the z-strips of a
	// multi-tile sprite), 2 pictures -- one for N/NE/S/NW, one for E/SE/SW/W
	M(HELICOPTER_BASIC,     ANIMSDIR "/vehicles/heli.sti",      S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),

	// Throw and rocket launcher from the crouched position, first aid in the
	// prone position (docs/additional-animations-plan.md)
	M(RGMCROUCHTHROW,       ANIMSDIR "/s_merc/s_cr_thr.sti",    C_STRUCT,  0,                        8, -1),
	M(RGMCROUCHROCKET,      ANIMSDIR "/s_merc/s_law_cr.sti",    C_STRUCT,  0,                        8, -1),
	M(RGMPRONEMEDIC,        ANIMSDIR "/s_merc/s_prn_med.sti",   P_STRUCT,  0,                        8, -1),
	M(BGMCROUCHTHROW,       ANIMSDIR "/m_merc/m_cr_thr.sti",    C_STRUCT,  0,                        8, -1),
	M(BGMCROUCHROCKET,      ANIMSDIR "/m_merc/m_law_cr.sti",    C_STRUCT,  0,                        8, -1),
	M(BGMPRONEMEDIC,        ANIMSDIR "/m_merc/m_prn_med.sti",   P_STRUCT,  0,                        8, -1),
	M(RGFCROUCHTHROW,       ANIMSDIR "/f_merc/f_cr_thr.sti",    C_STRUCT,  0,                        8, -1),
	M(RGFCROUCHROCKET,      ANIMSDIR "/f_merc/f_law_cr.sti",    C_STRUCT,  0,                        8, -1),
	M(RGFPRONEMEDIC,        ANIMSDIR "/f_merc/f_prn_med.sti",   P_STRUCT,  0,                        8, -1),

	// The player's tank: the hull turns while driving
	// (docs/tank-rotating-hull-plan.md) and the turret is a layer of its own
	// over it (docs/tank-hull-and-turret-layers-plan.md); the shot and the wreck
	// are still the files of TANK_NE
	M(TANKPL_READY,         ANIMSDIR "/vehicles/tnk3_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL_SHOOT,         ANIMSDIR "/vehicles/tnk2_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL_DIE,           ANIMSDIR "/vehicles/tk2_wrek.sti",  S_STRUCT,  0,                        1, -1),
	M(TANKPL_TURRET,        ANIMSDIR "/vehicles/tnk3_tur.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(HUMVEE_TURRET,        ANIMSDIR "/vehicles/hummer2_tur.sti", S_STRUCT, ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	// the classic player's tank, hull on the east-west axis
	// (docs/tank-two-axis-driving-plan.md); TANK_NW's files and structure
	M(TANKPL_READY_NW,      ANIMSDIR "/vehicles/tank_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL_SHOOT_NW,      ANIMSDIR "/vehicles/tank_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL_DIE_NW,        ANIMSDIR "/vehicles/tk_wrek.sti",   S_STRUCT,  0,                        1, -1),
	// the chopper motorbike (rendered from chopper_male.blend,
	// tools/blender/render_vehicle_32.py; the PNG replaces the missing STI)
	M(CHOPPER_M_BASIC,      ANIMSDIR "/vehicles/chopper_m_rot.sti", S_STRUCT, ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(RGMPRONETHROW,        ANIMSDIR "/s_merc/s_pr_thr.sti",    P_STRUCT,  0,                        8, -1),
	// the player's second tank (docs/four-tanks-plan.md): its hull and turret
	// names replaced from vehicles.json at the start, as TANKPL_*
	M(TANKPL2_READY,        ANIMSDIR "/vehicles/tnk2_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL2_SHOOT,        ANIMSDIR "/vehicles/tnk2_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL2_DIE,          ANIMSDIR "/vehicles/tk2_wrek.sti",  S_STRUCT,  0,                        1, -1),
	M(TANKPL2_TURRET,       ANIMSDIR "/vehicles/tnk3_tur.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL2_READY_NW,     ANIMSDIR "/vehicles/tank_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL2_SHOOT_NW,     ANIMSDIR "/vehicles/tank_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL2_DIE_NW,       ANIMSDIR "/vehicles/tk_wrek.sti",   S_STRUCT,  0,                        1, -1),
	// the player's third and fourth tanks (docs/four-tanks-plan.md), the same
	M(TANKPL3_READY,        ANIMSDIR "/vehicles/tnk4_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL3_SHOOT,        ANIMSDIR "/vehicles/tnk2_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL3_DIE,          ANIMSDIR "/vehicles/tk2_wrek.sti",  S_STRUCT,  0,                        1, -1),
	M(TANKPL3_TURRET,       ANIMSDIR "/vehicles/tnk4_tur.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL3_READY_NW,     ANIMSDIR "/vehicles/tank_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL3_SHOOT_NW,     ANIMSDIR "/vehicles/tank_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL3_DIE_NW,       ANIMSDIR "/vehicles/tk_wrek.sti",   S_STRUCT,  0,                        1, -1),
	M(TANKPL4_READY,        ANIMSDIR "/vehicles/tnk5_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL4_SHOOT,        ANIMSDIR "/vehicles/tnk2_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL4_DIE,          ANIMSDIR "/vehicles/tk2_wrek.sti",  S_STRUCT,  0,                        1, -1),
	M(TANKPL4_TURRET,       ANIMSDIR "/vehicles/tnk5_tur.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL4_READY_NW,     ANIMSDIR "/vehicles/tank_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL4_SHOOT_NW,     ANIMSDIR "/vehicles/tank_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL4_DIE_NW,       ANIMSDIR "/vehicles/tk_wrek.sti",   S_STRUCT,  0,                        1, -1),
	// the heavy minigunner (docs/heavy-gunner-engine-plan.md); the folder (its
	// size) from game.json heavy_gunner "graphics" in InitAnimationSystem
	M(HG_IDLE,              ANIMSDIR "/heavy_gunner/x1_3/hg_idle.sti", S_STRUCT, 0,                     8, -1),
	M(HG_WALK,              ANIMSDIR "/heavy_gunner/x1_3/hg_walk.sti", S_STRUCT, 0,                     8, -1),
	M(HG_FIRE,              ANIMSDIR "/heavy_gunner/x1_3/hg_fire.sti", S_STRUCT, 0,                     8, -1),
	M(M1025_BASIC,          ANIMSDIR "/vehicles/m1025.sti",     S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(M1025_TURRET,         ANIMSDIR "/vehicles/m1025_tur.sti", S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(M1025_DIE,            ANIMSDIR "/corpses/m1025_wreck.sti", S_STRUCT, ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(T55_DIE,              ANIMSDIR "/corpses/t55_wreck.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(M1A2_DIE,             ANIMSDIR "/corpses/m1a2_wreck.sti", S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(T90_DIE,              ANIMSDIR "/corpses/t90_wreck.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(M109_DIE,             ANIMSDIR "/corpses/m109_wreck.sti", S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(MSTA_DIE,             ANIMSDIR "/corpses/2s19_wreck.sti", S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	// the player's fifth tank, the M109A6 (docs/m109a6-paladin-pipeline-plan.md, E1)
	M(TANKPL5_READY,        ANIMSDIR "/vehicles/m109_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL5_SHOOT,        ANIMSDIR "/vehicles/tnk2_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL5_DIE,          ANIMSDIR "/vehicles/tk2_wrek.sti",  S_STRUCT,  0,                        1, -1),
	M(TANKPL5_TURRET,       ANIMSDIR "/vehicles/m109_tur.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL5_READY_NW,     ANIMSDIR "/vehicles/tank_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL5_SHOOT_NW,     ANIMSDIR "/vehicles/tank_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL5_DIE_NW,       ANIMSDIR "/vehicles/tk_wrek.sti",   S_STRUCT,  0,                        1, -1),
	// the player's sixth tank, the 2S19 Msta-S (docs/2s19-msta-pipeline-plan.md, E1)
	M(TANKPL6_READY,        ANIMSDIR "/vehicles/2s19_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL6_SHOOT,        ANIMSDIR "/vehicles/tnk2_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL6_DIE,          ANIMSDIR "/vehicles/tk2_wrek.sti",  S_STRUCT,  0,                        1, -1),
	M(TANKPL6_TURRET,       ANIMSDIR "/vehicles/2s19_tur.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL6_READY_NW,     ANIMSDIR "/vehicles/tank_rot.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TANKPL6_SHOOT_NW,     ANIMSDIR "/vehicles/tank_sht.sti",  S_STRUCT,  0,                        8, -1),
	M(TANKPL6_DIE_NW,       ANIMSDIR "/vehicles/tk_wrek.sti",   S_STRUCT,  0,                        1, -1),
	// the Tigr-M (docs/tigr-m-pipeline-plan.md, E1)
	M(TIGR_BASIC,           ANIMSDIR "/vehicles/tigr.sti",      S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TIGR_TURRET,          ANIMSDIR "/vehicles/tigr_tur.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(TIGR_DIE,             ANIMSDIR "/corpses/tigr_wreck.sti", S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	// the M923A2 truck (docs/m923a2-pipeline-plan.md, E1)
	M(M923_BASIC,           ANIMSDIR "/vehicles/m923.sti",      S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(M923_DIE,             ANIMSDIR "/corpses/m923_wreck.sti", S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	// the Ural-4320 truck (docs/ural-4320-pipeline-plan.md, E1)
	M(URAL_BASIC,           ANIMSDIR "/vehicles/ural.sti",      S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(URAL_DIE,             ANIMSDIR "/corpses/ural_wreck.sti", S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(AH64_BASIC,           ANIMSDIR "/vehicles/ah64.sti",      S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(AH64_GUN,             ANIMSDIR "/vehicles/ah64_gun.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(AH64_DIE,             ANIMSDIR "/corpses/ah64_wreck.sti", S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(MI24_BASIC,           ANIMSDIR "/vehicles/mi24.sti",      S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(MI24_GUN,             ANIMSDIR "/vehicles/mi24_gun.sti",  S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(MI24_DIE,             ANIMSDIR "/corpses/mi24_wreck.sti", S_STRUCT,  ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(MH47_BASIC,           ANIMSDIR "/vehicles/mh47.sti",       S_STRUCT, ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(MH47_GUN_L,           ANIMSDIR "/vehicles/mh47_gun_l.sti", S_STRUCT, ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(MH47_GUN_R,           ANIMSDIR "/vehicles/mh47_gun_r.sti", S_STRUCT, ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(MH47_DIE,             ANIMSDIR "/corpses/mh47_wreck.sti",  S_STRUCT, ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(MI26_BASIC,           ANIMSDIR "/vehicles/mi26.sti",       S_STRUCT, ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(MI26_DIE,             ANIMSDIR "/corpses/mi26_wreck.sti",  S_STRUCT, ANIM_DATA_FLAG_NOFRAMES,  8, -1),
	M(SU24_BASIC,           ANIMSDIR "/vehicles/su24.sti",       S_STRUCT, ANIM_DATA_FLAG_NOFRAMES, 32, -1),
	M(SU24_DIE,             ANIMSDIR "/corpses/su24_wreck.sti",  S_STRUCT, ANIM_DATA_FLAG_NOFRAMES,  8, -1),
};

#undef M


// each player's tank's surfaces (docs/four-tanks-plan.md)
struct PlayerTankSurfaces
{
	UINT8  body;
	UINT16 ready, shoot, die, turret, ready_nw, shoot_nw, die_nw;
};
static PlayerTankSurfaces const gPlayerTankSurfaces[] =
{
	{ TANK_PLAYER,  TANKPL_READY,  TANKPL_SHOOT,  TANKPL_DIE,  TANKPL_TURRET,  TANKPL_READY_NW,  TANKPL_SHOOT_NW,  TANKPL_DIE_NW  },
	{ TANK_PLAYER2, TANKPL2_READY, TANKPL2_SHOOT, TANKPL2_DIE, TANKPL2_TURRET, TANKPL2_READY_NW, TANKPL2_SHOOT_NW, TANKPL2_DIE_NW },
	{ TANK_PLAYER3, TANKPL3_READY, TANKPL3_SHOOT, TANKPL3_DIE, TANKPL3_TURRET, TANKPL3_READY_NW, TANKPL3_SHOOT_NW, TANKPL3_DIE_NW },
	{ TANK_PLAYER4, TANKPL4_READY, TANKPL4_SHOOT, TANKPL4_DIE, TANKPL4_TURRET, TANKPL4_READY_NW, TANKPL4_SHOOT_NW, TANKPL4_DIE_NW },
	{ TANK_PLAYER5, TANKPL5_READY, TANKPL5_SHOOT, TANKPL5_DIE, TANKPL5_TURRET, TANKPL5_READY_NW, TANKPL5_SHOOT_NW, TANKPL5_DIE_NW },
	{ TANK_PLAYER6, TANKPL6_READY, TANKPL6_SHOOT, TANKPL6_DIE, TANKPL6_TURRET, TANKPL6_READY_NW, TANKPL6_SHOOT_NW, TANKPL6_DIE_NW },
};


// the player's tank whose surface this is (NULL: none)
static PlayerTankSurfaces const* PlayerTankSurfacesOf(UINT16 const surface)
{
	for (PlayerTankSurfaces const& t : gPlayerTankSurfaces)
	{
		if (surface == t.ready || surface == t.shoot || surface == t.die || surface == t.turret ||
			surface == t.ready_nw || surface == t.shoot_nw || surface == t.die_nw)
		{
			return &t;
		}
	}
	return NULL;
}


struct AnimationStructureType
{
	const char* const   Filename;
	STRUCTURE_FILE_REF* pStructureFileRef;
};


#define ABCDEF(a, b, c, d, e, f)  \
{                                 \
	{ PATH_STRUCT a SUFFIX, NULL }, \
	{ PATH_STRUCT b SUFFIX, NULL }, \
	{ PATH_STRUCT c SUFFIX, NULL }, \
	{ PATH_STRUCT d SUFFIX, NULL }, \
	{ PATH_STRUCT e SUFFIX, NULL }, \
	{ PATH_STRUCT f SUFFIX, NULL }  \
}
#define AAAAAA(a)          ABCDEF(a, a, a, a, a, a)
#define AAAAAB(a, b)       ABCDEF(a, a, a, a, a, b)
#define AAABCA(a, b, c)    ABCDEF(a, a, a, b, c, a)
#define ABBCCC(a, b, c)    ABCDEF(a, b, b, c, c, c)
#define ABCCCD(a, b, c, d) ABCDEF(a, b, c, c, c, d)

static AnimationStructureType gAnimStructureDatabase[TOTALBODYTYPES][NUM_STRUCT_IDS] =
{
	ABCDEF("M_STAND",   "M_CROUCH", "M_PRONE", "M_FALL", "M_FALLBACK", "M_CROUCH"), // Normal Male
	ABCDEF("M_STAND",   "M_CROUCH", "M_PRONE", "M_FALL", "M_FALLBACK", "M_CROUCH"), // Big male
	ABCDEF("M_STAND",   "M_CROUCH", "M_PRONE", "M_FALL", "M_FALLBACK", "M_CROUCH"), // Stocky male
	ABCDEF("M_STAND",   "M_CROUCH", "M_PRONE", "M_FALL", "M_FALLBACK", "M_CROUCH"), // Reg Female
	AAAAAB("MN_BREAT",  "M_CROUCH"),                                                // Adult female creature
	AAAAAB("MN_BREAT",  "M_CROUCH"),                                                // Adult male creature
	AAAAAB("MN_BREAT",  "M_CROUCH"),                                                // Young Adult female creature
	AAAAAB("MN_BREAT",  "M_CROUCH"),                                                // Young Adult male creature
	AAAAAB("L_BREATH",  "M_CROUCH"),                                                // larvea creature
	AAAAAA("I_BREATH"),                                                             // infant creature
	AAAAAB("Q_READY",   "M_CROUCH"),                                                // Queen creature
	ABCDEF("M_STAND",   "M_CROUCH", "M_PRONE", "M_FALL", "M_FALLBACK", "M_CROUCH"), // Fat civ
	ABCDEF("M_STAND",   "M_CROUCH", "M_PRONE", "M_FALL", "M_FALLBACK", "M_CROUCH"), // man civ
	ABCDEF("M_STAND",   "M_CROUCH", "M_PRONE", "M_FALL", "M_FALLBACK", "M_CROUCH"), // miniskirt civ
	ABCDEF("M_STAND",   "M_CROUCH", "M_PRONE", "M_FALL", "M_FALLBACK", "M_CROUCH"), // dress civ
	ABBCCC("K_STAND",   "K_CROUCH", "M_PRONE"),                                     // kid civ
	ABBCCC("K_STAND",   "K_CROUCH", "M_PRONE"),                                     // hat kid civ
	AAABCA("M_CROUCH",  "M_FALL", "M_FALLBACK"),                                    // cripple civ
	AAAAAB("CW_BREATH", "M_CROUCH"),                                                // cow
	ABCCCD("CR_STAND",  "CR_CROUCH", "CR_PRONE", "M_CROUCH"),                       // crow
	AAAAAB("CT_BREATH", "M_CROUCH"),                                                // CAT
	AAAAAA("J_R_BRET"),                                                             // ROBOT1
	AAAAAB("HMMV",      "M_CROUCH"),                                                // vech 1 (HUMVEE: the classic Hummer, docs/m1025-separate-vehicle-plan.md)
	AAAAAB("TNK_SHT",   "M_CROUCH"),                                                // tank 1
	AAAAAB("TNK2_ROT",  "M_CROUCH"),                                                // tank 2
	AAAAAB("HMMV",      "M_CROUCH"),                                                // ELDORADO
	AAAAAB("HMMV",      "M_CROUCH"),                                                // ICECREAMTRUCK
	AAAAAB("HMMV",      "M_CROUCH"),                                                // JEEP
	AAAAAB("HELI",      "M_CROUCH"),                                                // HELICOPTERBODY
	AAAAAB("TNK3_ROT",  "M_CROUCH"),                                                // TANK_PLAYER (turns with the hull)
	AAAAAB("CHOP_ROT",  "M_CROUCH"),                                                // CHOPPER_M (turns with the bike, 3 tiles along)
	AAAAAB("TNK3_ROT",  "M_CROUCH"),                                                // TANK_PLAYER2 (from vehicles.json; classic: TANK_NE's)
	AAAAAB("TNK3_ROT",  "M_CROUCH"),                                                // TANK_PLAYER3 (the same)
	AAAAAB("TNK3_ROT",  "M_CROUCH"),                                                // TANK_PLAYER4 (the same)
	ABCDEF("M_STAND",   "M_CROUCH", "M_PRONE", "M_FALL", "M_FALLBACK", "M_CROUCH"), // HEAVYGUNNER (a big male's)
	AAAAAB("M1025",     "M_CROUCH"),                                                // M1025 (the 3D Hummer's 7 x 3, docs/m1025-separate-vehicle-plan.md)
	AAAAAB("TNK3_ROT",  "M_CROUCH"),                                                // TANK_PLAYER5 (from vehicles.json, as the other tanks)
	AAAAAB("TNK3_ROT",  "M_CROUCH"),                                                // TANK_PLAYER6 (from vehicles.json, as the other tanks)
	AAAAAB("TIGR",      "M_CROUCH"),                                                // TIGR_M (7 x 3, docs/tigr-m-pipeline-plan.md)
	AAAAAB("M923",      "M_CROUCH"),                                                // M923A2 (9 x 3, docs/m923a2-pipeline-plan.md)
	AAAAAB("URAL",      "M_CROUCH"),                                                // URAL4320 (9 x 3, docs/ural-4320-pipeline-plan.md)
	AAAAAB("AH64",      "M_CROUCH"),                                                // AH64D (by its shape, docs/ah-64d-apache-pipeline-plan.md)
	AAAAAB("MI24",      "M_CROUCH"),                                                // MI24V (the same, docs/mi-24v-hind-e-pipeline-plan.md)
	AAAAAB("MH47",      "M_CROUCH"),                                                // MH47E (the same, docs/mh-47e-chinook-pipeline-plan.md)
	AAAAAB("MI26",      "M_CROUCH"),                                                // MI26 (without its tail boom, docs/mi-26-halo-pipeline-plan.md)
	AAAAAB("SU24",      "M_CROUCH")                                                 // SU24M (without its wings, docs/su-24m-fencer-pipeline-plan.md)
};

#undef ABCCCD
#undef AAABCA
#undef ABBCCC
#undef AAAAAB
#undef AAAAAA
#undef ABCDEF
#undef SUFFIX
#undef PATH_STRUCT


// docs/tank-two-axis-driving-plan.md: TNK2_ROT.JSD moved one tile west, so the
// north-south hull's footprint is centred on the base tile like TNK_SHT.JSD's
#define TANK_CLASSIC_NS_STRUCTURE ANIMSDIR "/STRUCTDATA/TNKPL_NS.JSD"

static void LoadAnimationProfiles(void);
static bool WeaponClassFileUsable(UINT16 base_surface, char const* file, UINT8 extra_frames);


// docs/tank-wrecks-plan.md: a layered tank with a vehicles.json "wreck" dies as
// that picture and leaves it as its own corpse type (8 directions); the others
// the classic wreck
UINT16 TankWreckDieSurface(UINT8 const body)
{
	switch (TankWreckCorpse(body))
	{
		case T55_DEAD:  return T55_DIE;
		case M1A2_DEAD: return M1A2_DIE;
		case T90_DEAD:  return T90_DIE;
		case M109_DEAD: return M109_DIE;
		case MSTA_DEAD: return MSTA_DIE;
		default:        return INVALID_ANIMATION_SURFACE;
	}
}


void SetTankWreck(UINT8 const body, TankLook const* const look)
{
	UINT8  const corpse = TankWreckCorpse(body);
	UINT16 const die    = TankWreckDieSurface(body);
	if (corpse == NO_CORPSE || !look || !look->layers || look->wreck.empty()) return;
	std::strcpy(gAnimSurfaceDatabase[die].Filename, look->wreck.c_str());
	SetCorpseFileName(corpse, look->wreck);
	SetBodyAnimSurface(body, VEHICLE_DIE, die);
	gubAnimSurfaceCorpseID[body][STANDING] = corpse;
}


void InitAnimationSystem()
{
	INT32 cnt1, cnt2;

	LoadAnimationStateInstructions();
	InitAnimationSurfacesPerBodytype();
	// game.json weapon_class_animations: the classes switched on
	InitWeaponClassAnimationSurfaces(WeaponClassAnimationModel::enabledClasses(GCM->getWeaponClassAnimations(),
		gamepolicy(weapon_class_animations), gamepolicy(weapon_class_animations_classes)), WeaponClassFileUsable);
	LoadAnimationProfiles();

	// vehicles.json tank "graphics" of each player's tank (docs/four-tanks-plan.md):
	// "classic": the classic one-piece pictures and the fixed footprint of
	// TANK_NE (docs/tank-classic-graphics-switch-plan.md); "layers": its own hull
	// and turret pictures and footprint
	for (PlayerTankSurfaces const& t : gPlayerTankSurfaces)
	{
		TankLook const* const look = PlayerTankLook(t.body);
		if (!look || !look->layers)
		{
			std::strcpy(gAnimSurfaceDatabase[t.ready].Filename, gAnimSurfaceDatabase[TANKNE_READY].Filename);
		}
		else
		{
			std::strcpy(gAnimSurfaceDatabase[t.ready].Filename,  look->hull.c_str());
			std::strcpy(gAnimSurfaceDatabase[t.turret].Filename, look->turret.c_str());
		}
		SetTankWreck(t.body, look);
	}

	// the 3D cars' hull and turret pictures (docs/m1025-separate-vehicle-plan.md,
	// section 8, docs/tigr-m-pipeline-plan.md), the trucks' hulls (docs/m923a2-pipeline-plan.md),
	// the helicopters' hulls and guns (docs/helicopter-standard.md)
	for (UINT8 const type : { M1025_CAR, TIGR_CAR, M923_CAR, URAL_CAR, AH64_HELI, MI24_HELI, MH47_HELI, MI26_HELI, SU24_PLANE })
	{
		VehicleModel const* const car = GCM->getVehicle(type);
		UINT16 const hull = type == SU24_PLANE ? SU24_BASIC : type == MI26_HELI ? MI26_BASIC : type == MH47_HELI ? MH47_BASIC : type == MI24_HELI ? MI24_BASIC : type == AH64_HELI ? AH64_BASIC : type == URAL_CAR ? URAL_BASIC : type == M923_CAR ? M923_BASIC :
			type == TIGR_CAR ? TIGR_BASIC : M1025_BASIC;
		if (!car->hull.empty())   std::strcpy(gAnimSurfaceDatabase[hull].Filename, car->hull.c_str());
		// (the trucks have none: VehicleModel::validateData(); nor have the MH-47E and the Mi-26)
		UINT16 const turret = TankTurretSurface(hull);
		if (!car->turret.empty() && turret != INVALID_ANIMATION_SURFACE) std::strcpy(gAnimSurfaceDatabase[turret].Filename, car->turret.c_str());
		if (!car->helicopter_look) continue;
		for (HelicopterSideGun const& g : car->helicopter_look->side_guns)
		{
			UINT16 const surface = HelicopterSideGunSurface(hull, g.right);
			if (surface != INVALID_ANIMATION_SURFACE) std::strcpy(gAnimSurfaceDatabase[surface].Filename, g.picture.c_str());
		}
	}

	// the heavy minigunner's size: its pictures' folder (docs/heavy-gunner-engine-plan.md)
	for (UINT16 const hg : { HG_IDLE, HG_WALK, HG_FIRE })
	{
		ST::string const file = ST::format(ANIMSDIR "/heavy_gunner/{}/{}", gamepolicy(heavy_gunner_graphics),
			hg == HG_IDLE ? "hg_idle.sti" : hg == HG_WALK ? "hg_walk.sti" : "hg_fire.sti");
		if (file.size() >= sizeof(gAnimSurfaceDatabase[hg].Filename))
		{
			throw std::runtime_error(ST::format("heavy gunner file name too long: {}", file).to_std_string());
		}
		std::strcpy(gAnimSurfaceDatabase[hg].Filename, file.c_str());
	}

	// OK, Load all animation structures.....
	for ( cnt1 = 0; cnt1 < TOTALBODYTYPES; cnt1++ )
	{
		for ( cnt2 = 0; cnt2 < NUM_STRUCT_IDS; cnt2++ )
		{
			bool const player_tank = IsPlayerTankBody(UINT8(cnt1));
			bool const layers      = player_tank && PlayerTankInLayers(UINT8(cnt1));
			INT32 const body = player_tank && !layers ? TANK_NE : cnt1;
			ST::string Filename{gAnimStructureDatabase[body][cnt2].Filename};
			// the layered tank's own footprint in place of the table's
			if (layers && Filename == gAnimStructureDatabase[cnt1][S_STRUCT].Filename)
			{
				Filename = PlayerTankLook(UINT8(cnt1))->structure;
			}
			// the classic tank's north-south hull: its footprint centred on the base
			// tile (docs/tank-two-axis-driving-plan.md), when the file exists
			if (body != cnt1 && Filename == gAnimStructureDatabase[TANK_NE][S_STRUCT].Filename &&
				GCM->doesGameResExists(TANK_CLASSIC_NS_STRUCTURE))
			{
				Filename = TANK_CLASSIC_NS_STRUCTURE;
			}
			// the 3D cars' 7 x 3 footprint (docs/hummer-3d-pipeline-plan.md, H-B2),
			// the truck's 9 x 3; without the file the classic Hummer's HMMV.JSD
			if (IsModelVehicleBody(UINT8(cnt1)) && !GCM->doesGameResExists(Filename))
			{
				Filename = gAnimStructureDatabase[ELDORADO][cnt2].Filename;
			}

			if (GCM->doesGameResExists(Filename))
			{
				STRUCTURE_FILE_REF* pStructureFileRef = LoadStructureFile(Filename);

				// fix non-base prone tiles by making them all passable (#2116)
				if ((cnt1 >= REGMALE && cnt1 <= REGFEMALE) && cnt2 == P_STRUCT)
				{
					for (UINT8 dirIdx = 0; dirIdx < 8; dirIdx++)
					{
						DB_STRUCTURE_REF const* const pDBStructureRef = &pStructureFileRef->pDBStructureRef[dirIdx];
						DB_STRUCTURE_TILE** ppTile = pDBStructureRef->ppTile;
						UINT8 const n_tiles = pDBStructureRef->pDBStructure->ubNumberOfTiles;

						for (UINT8 tileIdx = 0; tileIdx < n_tiles; tileIdx++)
						{
							// if not a base tile
							if (ppTile[tileIdx]->sPosRelToBase != 0)
							{
								ppTile[tileIdx]->fFlags |= TILE_PASSABLE;
							}
						}
					}
				}

				gAnimStructureDatabase[ cnt1 ][ cnt2 ].pStructureFileRef = pStructureFileRef;
			}
		}
	}
}


static void DeleteAnimationProfiles(void);


// docs/weapon-class-animations-plan.md: the weapon class surfaces
static UINT16 gusNumWeaponClassSurfaces = 0;
static UINT16 gusWeaponClassBaseSurface[MAX_WEAPON_CLASS_ANIMATION_SURFACES];
static UINT8  gubWeaponClassExtraFrames[MAX_WEAPON_CLASS_ANIMATION_SURFACES];
// (weapon type, built-in surface) -> weapon class surface
static std::map<std::pair<UINT8, UINT16>, UINT16> gWeaponClassSurfaces;


UINT16 NumWeaponClassAnimationSurfaces()
{
	return gusNumWeaponClassSurfaces;
}


UINT8 AnimationSurfaceExtraFrames(UINT16 const surface)
{
	if (surface < NUMANIMATIONSURFACETYPES) return 0;
	UINT16 const i = surface - NUMANIMATIONSURFACETYPES;
	return i < gusNumWeaponClassSurfaces ? gubWeaponClassExtraFrames[i] : 0;
}


// docs/bullet-muzzle-start-plan.md: the muzzle points of the loaded surfaces
// with a muzzle file (only when game.json bullet_from_muzzle is 1)
static std::vector<MuzzlePoint> gMuzzlePoints[NUM_ANIMATION_SURFACES];


ST::string MuzzleFileName(char const* const animation_file)
{
	ST::string name = animation_file;
	if (name.size() > 4 && (name.ends_with(".sti", ST::case_insensitive) || name.ends_with(".png", ST::case_insensitive)))
	{
		name = name.substr(0, name.size() - 4);
	}
	return name + ".muzzle.json";
}


std::vector<MuzzlePoint> ParseMuzzlePoints(char const* const json, UINT32 const frames_per_dir, UINT32 const frames)
{
	JsonObject const root = JsonValue::deserialize(json).toObject();
	int const per_dir = root.GetInt("framesPerDirection");
	if (per_dir < 0 || UINT32(per_dir) != frames_per_dir)
	{
		throw std::runtime_error(ST::format("framesPerDirection {}, the animation has {}", per_dir, frames_per_dir).to_std_string());
	}
	std::vector<JsonValue> const list = root["muzzle"].toVec();
	if (list.size() != frames)
	{
		throw std::runtime_error(ST::format("{} muzzle points, the animation has {} frames", list.size(), frames).to_std_string());
	}
	std::vector<MuzzlePoint> points;
	points.reserve(frames);
	for (JsonValue const& v : list)
	{
		if (!v.isVec())
		{
			points.push_back({ 0, 0, false });
			continue;
		}
		std::vector<JsonValue> const xy = v.toVec();
		if (xy.size() != 2 || !xy[0].isInt() || !xy[1].isInt())
		{
			throw std::runtime_error(ST::format("muzzle point {} is not [x, y]", points.size()).to_std_string());
		}
		int const x = xy[0].toInt();
		int const y = xy[1].toInt();
		if (x < -1000 || x > 1000 || y < -1000 || y > 1000)
		{
			throw std::runtime_error(ST::format("muzzle point {} [{}, {}] is out of range", points.size(), x, y).to_std_string());
		}
		points.push_back({ INT16(x), INT16(y), true });
	}
	return points;
}


static void LoadMuzzlePoints(UINT16 const surface)
{
	std::vector<MuzzlePoint>& points = gMuzzlePoints[surface];
	points.clear();
	if (!gamepolicy(bullet_from_muzzle)) return;

	AnimationSurfaceType const& a = gAnimSurfaceDatabase[surface];
	ST::string const file = MuzzleFileName(a.Filename);
	if (!GCM->doesGameResExists(file)) return;
	try
	{
		AutoSGPFile f(GCM->openGameResForReading(file));
		points = ParseMuzzlePoints(f->readStringToEnd().c_str(), a.uiNumFramesPerDir, a.hVideoObject->SubregionCount());
		SLOGI("Muzzle points: {} for {}", file, a.Filename);
	}
	catch (std::exception const& e)
	{
		points.clear();
		SLOGW("Muzzle points: {} not used: {}", file, e.what());
	}
}


bool GetAnimationMuzzle(UINT16 const surface, UINT16 const frame, INT16& x, INT16& y)
{
	if (surface >= NUM_ANIMATION_SURFACES) return false;
	std::vector<MuzzlePoint> const& points = gMuzzlePoints[surface];
	if (frame >= points.size() || !points[frame].valid) return false;
	x = points[frame].x;
	y = points[frame].y;
	return true;
}


// The hull surfaces with a turret layer, and the body type whose structure
// gives the turret's z-strips (docs/hummer-turret-plan.md 4.1). A hull without
// a turret (INVALID_ANIMATION_SURFACE) has its own layers only: the shadow, the
// running gear and the lamps (docs/m923a2-pipeline-plan.md, E1).
struct TurretLayer
{
	UINT16 hull;
	UINT16 turret;
	UINT8  body;
};
static TurretLayer const gTurretLayers[] =
{
	{ TANKPL_READY,  TANKPL_TURRET,  TANK_PLAYER  },
	{ TANKPL2_READY, TANKPL2_TURRET, TANK_PLAYER2 },
	{ TANKPL3_READY, TANKPL3_TURRET, TANK_PLAYER3 },
	{ TANKPL4_READY, TANKPL4_TURRET, TANK_PLAYER4 },
	{ TANKPL5_READY, TANKPL5_TURRET, TANK_PLAYER5 },
	{ TANKPL6_READY, TANKPL6_TURRET, TANK_PLAYER6 },
	{ HUMVEE_BASIC,  HUMVEE_TURRET,  HUMVEE       },
	{ M1025_BASIC,   M1025_TURRET,   M1025        },
	{ TIGR_BASIC,    TIGR_TURRET,    TIGR_M       },
	{ M923_BASIC,    INVALID_ANIMATION_SURFACE, M923A2 },
	{ URAL_BASIC,    INVALID_ANIMATION_SURFACE, URAL4320 },
	// the gun under its nose, drawn below the hull (docs/ah-64d-apache-pipeline-plan.md, G1)
	{ AH64_BASIC,    AH64_GUN,       AH64D        },
	{ MI24_BASIC,    MI24_GUN,       MI24V        },
	// (the first of a hull is the one under its nose: none; docs/mh-47e-chinook-pipeline-plan.md, G1)
	{ MH47_BASIC,    INVALID_ANIMATION_SURFACE, MH47E },
	{ MH47_BASIC,    MH47_GUN_L,     MH47E        },
	{ MH47_BASIC,    MH47_GUN_R,     MH47E        },
	{ MI26_BASIC,    INVALID_ANIMATION_SURFACE, MI26 }, // unarmed (docs/mi-26-halo-pipeline-plan.md)
	{ SU24_BASIC,    INVALID_ANIMATION_SURFACE, SU24M }, // no gun (docs/su-24m-fencer-pipeline-plan.md)
};

// the guns in a helicopter's side windows: the left one, the right one
struct HelicopterSideGunSurfaces
{
	UINT16 hull;
	UINT16 left;
	UINT16 right;
};
static HelicopterSideGunSurfaces const gHelicopterSideGuns[] =
{
	{ MH47_BASIC, MH47_GUN_L, MH47_GUN_R },
};


UINT16 HelicopterSideGunSurface(UINT16 const hull_surface, bool const right)
{
	for (HelicopterSideGunSurfaces const& g : gHelicopterSideGuns)
	{
		if (g.hull == hull_surface) return right ? g.right : g.left;
	}
	return INVALID_ANIMATION_SURFACE;
}

// the structure of each loaded turret layer object (turret, flash, recoil)
static std::map<SGPVObject const*, STRUCTURE_FILE_REF const*> gTurretLayerStructure;


static bool IsHelicopterGunSurface(UINT16 const turret_surface)
{
	return std::any_of(std::begin(gTurretLayers), std::end(gTurretLayers),
		[&](TurretLayer const& l) { return l.turret == turret_surface && IsModelHelicopterBody(l.body); });
}


static STRUCTURE_FILE_REF const* TurretStructure(UINT16 const turret_surface)
{
	if (turret_surface == INVALID_ANIMATION_SURFACE) return NULL;
	for (TurretLayer const& l : gTurretLayers)
	{
		if (l.turret == turret_surface) return gAnimStructureDatabase[l.body][S_STRUCT].pStructureFileRef;
	}
	return NULL;
}


UINT16 BodyHullSurface(UINT8 const body)
{
	for (TurretLayer const& l : gTurretLayers)
	{
		if (l.body == body) return l.hull;
	}
	return INVALID_ANIMATION_SURFACE;
}


UINT16 BodyTurretSurface(UINT8 const body)
{
	for (TurretLayer const& l : gTurretLayers)
	{
		if (l.body == body) return l.turret;
	}
	return INVALID_ANIMATION_SURFACE;
}


UINT16 TankTurretSurface(UINT16 const hull_surface)
{
	for (TurretLayer const& l : gTurretLayers)
	{
		if (l.hull == hull_surface) return l.turret;
	}
	return INVALID_ANIMATION_SURFACE;
}


bool IsTurretlessHull(UINT16 const hull_surface)
{
	for (TurretLayer const& l : gTurretLayers)
	{
		if (l.hull == hull_surface) return l.turret == INVALID_ANIMATION_SURFACE;
	}
	return false;
}


// vehicles.json tank graphics / game.json hummer_turret: the turret layer over
// this hull is switched on (docs/tank-classic-graphics-switch-plan.md,
// docs/four-tanks-plan.md)
static bool TurretLayerOn(UINT16 const hull_surface)
{
	if (PlayerTankSurfaces const* const t = PlayerTankSurfacesOf(hull_surface))
	{
		return PlayerTankInLayers(t->body);
	}
	return hull_surface == HUMVEE_BASIC ? gamepolicy(hummer_turret) : true;
}


UINT16 VehicleTurretSurface(SOLDIERTYPE const& s, UINT16 const hull_surface)
{
	if (!TurretLayerOn(hull_surface)) return INVALID_ANIMATION_SURFACE;
	if (IsPlayerTankBody(s.ubBodyType)) return TankTurretSurface(hull_surface);
	if (IsHummerBody(s.ubBodyType) && HasVehicleTurret(s)) return TankTurretSurface(hull_surface);
	// a helicopter's gun (docs/ah-64d-apache-pipeline-plan.md, G1)
	// ... or the one of its two side guns that fires (docs/mh-47e-chinook-pipeline-plan.md, G2)
	if (HelicopterSideGun const* const side = HelicopterSideGunInHand(s)) return HelicopterSideGunSurface(hull_surface, side->right);
	if (IsModelHelicopterBody(s.ubBodyType)) return TankTurretSurface(hull_surface);
	return INVALID_ANIMATION_SURFACE;
}


UINT8 VehicleTurretDirection(SOLDIERTYPE const& s)
{
	// held by its travel lock it turns with the hull
	if (IsTankTurretHeld(s)) return s.ubHiResDirection % 32;
	return HasVehicleTurret(s) ? s.ubTurretDirection : s.ubHiResDirection % 32;
}


bool IsTwoAxisTank(SOLDIERTYPE const& s)
{
	return IsPlayerTankBody(s.ubBodyType) && !PlayerTankInLayers(s.ubBodyType);
}


UINT8 TankHullAxisOf(UINT8 const direction)
{
	switch (direction)
	{
		case NORTH: case SOUTH: return TANK_HULL_NS;
		case EAST:  case WEST:  return TANK_HULL_EW;
		default:                return TANK_HULL_NONE;
	}
}


UINT16 TankHullAxisSurface(SOLDIERTYPE const& s, UINT16 const surface)
{
	if (!IsTwoAxisTank(s) || s.ubHullAxis != TANK_HULL_EW) return surface;
	PlayerTankSurfaces const* const t = PlayerTankSurfacesOf(surface);
	if (!t) return surface;
	if (surface == t->ready) return t->ready_nw;
	if (surface == t->shoot) return t->shoot_nw;
	if (surface == t->die)   return t->die_nw;
	return surface;
}


STRUCTURE_FILE_REF const* TankHullAxisStructure(UINT8 const body, UINT8 const axis)
{
	return axis == TANK_HULL_EW ?
		gAnimStructureDatabase[TANK_NW][S_STRUCT].pStructureFileRef :
		gAnimStructureDatabase[body][S_STRUCT].pStructureFileRef;
}


UINT16 TankTurretFrame(UINT8 const hires_direction)
{
	return (hires_direction + 4) % 32;
}


ST::string TurretOffsetsFileName(char const* const turret_file)
{
	ST::string name = turret_file;
	if (name.size() > 4 && (name.ends_with(".sti", ST::case_insensitive) || name.ends_with(".png", ST::case_insensitive)))
	{
		name = name.substr(0, name.size() - 4);
	}
	return name + ".offsets.json";
}


std::vector<TurretOffset> ParseTurretOffsets(char const* const json, UINT32 const hull_frames)
{
	JsonObject const root = JsonValue::deserialize(json).toObject();
	std::vector<JsonValue> const list = root["offsets"].toVec();
	if (list.size() != hull_frames)
	{
		throw std::runtime_error(ST::format("{} offsets, the hull has {} frames", list.size(), hull_frames).to_std_string());
	}
	std::vector<TurretOffset> offsets;
	offsets.reserve(hull_frames);
	for (JsonValue const& v : list)
	{
		std::vector<JsonValue> const xy = v.isVec() ? v.toVec() : std::vector<JsonValue>{};
		if (xy.size() != 2 || !xy[0].isInt() || !xy[1].isInt())
		{
			throw std::runtime_error(ST::format("offset {} is not [x, y]", offsets.size()).to_std_string());
		}
		int const x = xy[0].toInt();
		int const y = xy[1].toInt();
		// (the Mi-24V's gun under its chin is 274 pixels from its middle)
		if (x < -400 || x > 400 || y < -400 || y > 400)
		{
			throw std::runtime_error(ST::format("offset {} [{}, {}] is out of range", offsets.size(), x, y).to_std_string());
		}
		offsets.push_back({ INT16(x), INT16(y) });
	}
	return offsets;
}


INT16 ParseTurretMuzzleReach(char const* const json)
{
	JsonObject const root = JsonValue::deserialize(json).toObject();
	if (!root.has("muzzle_reach")) return TANK_MUZZLE_REACH;
	JsonValue const v = root["muzzle_reach"];
	if (!v.isInt() || v.toInt() < 10 || v.toInt() > 200)
	{
		throw std::runtime_error("muzzle_reach is not a number of 10 to 200");
	}
	return INT16(v.toInt());
}


// The turret surfaces tried so far (loaded or not), their offsets, flashes
// (cannon, machine gun) and machine gun muzzle points
static bool                      gTurretTried[NUM_ANIMATION_SURFACES];
static std::vector<TurretOffset> gTurretOffsets[NUM_ANIMATION_SURFACES];
static INT16                     gTurretMuzzleReach[NUM_ANIMATION_SURFACES];  // 0: TANK_MUZZLE_REACH
static SGPVObject*               gTurretFlash[NUM_ANIMATION_SURFACES][2];
static SGPVObject*               gTurretRecoil[NUM_ANIMATION_SURFACES];  // <turret>_rcl, the barrel recoiling
static SGPVObject*               gTurretShtora[NUM_ANIMATION_SURFACES];  // <turret>_stg, the T-90's Shtora glow
// <hull>_trk, the running gear over the hull (docs/m1a2-abrams-pipeline-plan.md, G3)
static SGPVObject*               gHullTracks[NUM_ANIMATION_SURFACES];
static bool                      gHullTracksTried[NUM_ANIMATION_SURFACES];
// <hull>_str, the steering front wheels (docs/m923a2-pipeline-plan.md)
static SGPVObject*               gHullSteer[NUM_ANIMATION_SURFACES];
static bool                      gHullSteerTried[NUM_ANIMATION_SURFACES];
// <hull>_lgt, the lamps' glow over the hull (G4.2)
static SGPVObject*               gHullLights[NUM_ANIMATION_SURFACES];
static bool                      gHullLightsTried[NUM_ANIMATION_SURFACES];
// <hull>_lck, a howitzer's travel lock (docs/m109a6-paladin-pipeline-plan.md, E3)
static SGPVObject*               gHullLock[NUM_ANIMATION_SURFACES];
static bool                      gHullLockTried[NUM_ANIMATION_SURFACES];
// a helicopter's rotors and missiles (docs/ah-64d-apache-pipeline-plan.md, section 3)
static SGPVObject*               gHelicopterLayers[size_t(HelicopterLayer::NUM)][NUM_ANIMATION_SURFACES];
static bool                      gHelicopterLayersTried[size_t(HelicopterLayer::NUM)][NUM_ANIMATION_SURFACES];
static std::vector<MuzzlePoint>  gTurretMuzzle[NUM_ANIMATION_SURFACES];


static ST::string TurretLayerFileName(char const* const turret_file, char const* const suffix)
{
	ST::string name = turret_file;
	ST::string ext  = ".sti";
	if (name.size() > 4 && (name.ends_with(".sti", ST::case_insensitive) || name.ends_with(".png", ST::case_insensitive)))
	{
		ext  = name.substr(name.size() - 4);
		name = name.substr(0, name.size() - 4);
	}
	return name + suffix + ext;
}


ST::string TurretFlashFileName(char const* const turret_file, bool const machine_gun)
{
	return TurretLayerFileName(turret_file, machine_gun ? "_mgf" : "_fla");
}


ST::string TurretRecoilFileName(char const* const turret_file)
{
	return TurretLayerFileName(turret_file, "_rcl");
}


ST::string TurretShtoraFileName(char const* const turret_file)
{
	return TurretLayerFileName(turret_file, "_stg");
}


ST::string HullTracksFileName(char const* const hull_file)
{
	return TurretLayerFileName(hull_file, "_trk");
}


ST::string HullSteerFileName(char const* const hull_file)
{
	return TurretLayerFileName(hull_file, "_str");
}


ST::string HullLightsFileName(char const* const hull_file)
{
	return TurretLayerFileName(hull_file, "_lgt");
}


ST::string HullLockFileName(char const* const hull_file)
{
	return TurretLayerFileName(hull_file, "_lck");
}


ST::string VehicleShadowFileName(char const* const picture_file)
{
	return TurretLayerFileName(picture_file, "_shd");
}


// docs/vehicle-code-shadow-plan.md: the hull surfaces' shadow pictures, loaded
// when first wanted
static bool        gVehicleShadowTried[NUM_ANIMATION_SURFACES];
static SGPVObject* gVehicleShadow[NUM_ANIMATION_SURFACES];
// ... of a helicopter with its wheels folded
static bool        gWheelsUpShadowTried[NUM_ANIMATION_SURFACES];
static SGPVObject* gWheelsUpShadow[NUM_ANIMATION_SURFACES];


static SGPVObject* LoadVehicleShadow(ST::string const& file, UINT32 const frames)
{
	{ // a vehicle without its shadow has none (no error); the PNG wins over the STI
		ST::string const png = file.substr(0, file.size() - 4) + ".png";
		if (!GCM->doesGameResExists(file) && !GCM->doesGameResExists(png)) return NULL;
	}
	try
	{
		AutoSGPImage hImage(CreateImage(file, IMAGE_ALLDATA | IMAGE_ANIMATION_METADATA));
		hImage->fFlags |= IMAGE_NO_OUTLINE;
		AutoSGPVObject hVObject(AddVideoObjectFromHImage(hImage.get()));
		if (hVObject->IsRGBA())
		{
			throw std::runtime_error("a shadow picture must be a palette picture (tools/blender/pack_shadows.py)");
		}
		if (hVObject->SubregionCount() != frames)
		{
			throw std::runtime_error(ST::format("{} frames, expected {}",
				hVObject->SubregionCount(), frames).to_std_string());
		}
		SLOGI("Vehicle shadow: {} loaded", file);
		return hVObject.release();
	}
	catch (std::exception const& e)
	{
		SLOGE("Vehicle shadow: {} not loaded: {}", file, e.what());
		return NULL;
	}
}


static bool        gTurretShadowTried[NUM_ANIMATION_SURFACES];
static SGPVObject* gTurretShadow[NUM_ANIMATION_SURFACES];
// the joined shadows per hull surface, by hull frame << 32 | turret frame << 16 | gun frame
static std::map<uint64_t, VehicleShadowMask> gVehicleShadowMasks[NUM_ANIMATION_SURFACES];
// at most this many kept per hull surface (32 x 32 could be tens of MB)
static size_t const MAX_VEHICLE_SHADOW_MASKS = 256;


SGPVObject* GetVehicleTurretShadow(UINT16 const turret_surface)
{
	if (turret_surface >= NUMANIMATIONSURFACETYPES) return NULL;
	if (!gamepolicy(vehicle_code_shadow)) return NULL;
	if (gTurretShadowTried[turret_surface]) return gTurretShadow[turret_surface];
	if (!GetTankTurretObject(turret_surface)) return NULL;
	gTurretShadowTried[turret_surface] = true;
	gTurretShadow[turret_surface] = LoadVehicleShadow(
		VehicleShadowFileName(gAnimSurfaceDatabase[turret_surface].Filename), 32);
	return gTurretShadow[turret_surface];
}


// The elevating guns by their turret's surface (docs/m109a6-paladin-pipeline-plan.md, E2);
// a helicopter's, whose turret is the gun itself (docs/ah-64d-apache-pipeline-plan.md, G5)
struct TankGunLayer
{
	SGPVObject*             vo = NULL;
	bool                    is_turret = false; // vo is the turret surface's own
	SGPVObject*             shadow = NULL;
	bool                    shadow_tried = false;
	std::vector<double>     elevations; // degrees, one a step
	std::map<UINT16, INT16> tops;       // GetTankGunTop() by frame
	// its shot (E4)
	ST::string               file;
	STRUCTURE_FILE_REF const* sfr = NULL;
	std::vector<MuzzlePoint> muzzle;       // by gun frame
	SGPVObject*              recoil = NULL;
	std::vector<INT16>       recoil_rows;  // by step, -1: no recoil frames
	UINT16                   recoil_frames = 0; // of one shot
	UINT32                   recoil_ms = 0;
	std::vector<std::pair<UINT8, SGPVObject*>> flashes; // by step, the last used first
	size_t                   flashes_kept = TANK_GUN_FLASHES_KEPT;
	std::vector<UINT8>       no_flash;     // steps without a usable file
};
static TankGunLayer gTankGuns[NUM_ANIMATION_SURFACES];


std::vector<double> ParseGunElevations(char const* const json, UINT32 const steps, char const* const key)
{
	JsonObject const root = JsonValue::deserialize(json).toObject();
	std::vector<JsonValue> const list = root[key].toVec();
	if (list.empty() || list.size() != steps)
	{
		throw std::runtime_error(ST::format("{} elevations, the gun has {} a direction", list.size(), steps).to_std_string());
	}
	std::vector<double> elevations;
	for (JsonValue const& v : list)
	{
		if (!v.isDouble() && !v.isInt()) throw std::runtime_error("an elevation is not a number");
		double const e = v.isDouble() ? v.toDouble() : v.toInt();
		if (!(e >= -20 && e <= 90)) throw std::runtime_error(ST::format("elevation {} is not -20 to 90 degrees", e).to_std_string());
		if (!elevations.empty() && e <= elevations.back()) throw std::runtime_error("the elevations must rise");
		elevations.push_back(e);
	}
	return elevations;
}


std::vector<INT16> ParseGunRecoilRows(char const* const json, std::vector<double> const& elevations)
{
	JsonObject const root = JsonValue::deserialize(json).toObject();
	std::vector<INT16> rows;
	if (!root.has("recoilElevations")) return rows;
	rows.assign(elevations.size(), -1);
	INT16 row = 0;
	for (JsonValue const& v : root["recoilElevations"].toVec())
	{
		if (!v.isDouble() && !v.isInt()) throw std::runtime_error("a recoil elevation is not a number");
		double const e = v.isDouble() ? v.toDouble() : v.toInt();
		auto const it = std::find(elevations.begin(), elevations.end(), e);
		if (it == elevations.end()) throw std::runtime_error(ST::format("recoil elevation {} is no elevation of the gun", e).to_std_string());
		INT16& r = rows[it - elevations.begin()];
		if (r != -1) throw std::runtime_error(ST::format("recoil elevation {} twice", e).to_std_string());
		r = row++;
	}
	if (row == 0) throw std::runtime_error("no recoil elevations");
	return rows;
}


double GunElevationForDistance(std::vector<std::pair<double, double>> const& aim, double const tiles)
{
	if (aim.empty()) return 0;
	if (tiles <= aim.front().first) return aim.front().second;
	for (size_t i = 1; i < aim.size(); ++i)
	{
		if (tiles > aim[i].first) continue;
		double const t = (tiles - aim[i - 1].first) / (aim[i].first - aim[i - 1].first);
		return aim[i - 1].second + t * (aim[i].second - aim[i - 1].second);
	}
	return aim.back().second;
}


UINT8 NearestGunStep(std::vector<double> const& elevations, double const degrees)
{
	size_t best = 0;
	for (size_t i = 1; i < elevations.size(); ++i)
	{
		if (std::abs(elevations[i] - degrees) < std::abs(elevations[best] - degrees)) best = i;
	}
	return UINT8(best);
}


static TankGunLayer const* LoadedTankGun(UINT16 const turret_surface)
{
	if (turret_surface >= NUMANIMATIONSURFACETYPES) return NULL;
	if (!GetTankTurretObject(turret_surface)) return NULL; // loads the gun too
	TankGunLayer const& g = gTankGuns[turret_surface];
	return g.vo ? &g : NULL;
}


SGPVObject* GetTankGunObject(UINT16 const turret_surface)
{
	TankGunLayer const* const g = LoadedTankGun(turret_surface);
	return g ? g->vo : NULL;
}


UINT16 GetTankGunSteps(UINT16 const turret_surface)
{
	TankGunLayer const* const g = LoadedTankGun(turret_surface);
	return g ? UINT16(g->elevations.size()) : 0;
}


UINT16 TankGunFrame(UINT16 const turret_surface, UINT16 const turret_frame, UINT8 const step)
{
	UINT16 const steps = GetTankGunSteps(turret_surface);
	if (steps == 0) return 0;
	return UINT16(turret_frame * steps + std::min<UINT16>(step, steps - 1));
}


UINT16 VehicleTurretFrame(SOLDIERTYPE const& s, UINT16 const turret_surface)
{
	UINT16 const frame = TankTurretFrame(VehicleTurretDirection(s));
	// (a tank's gun is a layer of its own, its turret has one frame a direction)
	return IsModelHelicopterBody(s.ubBodyType) && GetTankGunSteps(turret_surface) != 0 ?
		TankGunFrame(turret_surface, frame, s.ubGunStep) : frame;
}


double GetTankGunElevation(UINT16 const turret_surface, UINT8 const step)
{
	TankGunLayer const* const g = LoadedTankGun(turret_surface);
	return g ? g->elevations[std::min<size_t>(step, g->elevations.size() - 1)] : 0;
}


UINT8 GetTankGunStepAt(UINT16 const turret_surface, double const degrees)
{
	TankGunLayer const* const g = LoadedTankGun(turret_surface);
	return g ? NearestGunStep(g->elevations, degrees) : 0;
}


UINT8 GetTankGunFireStepAt(UINT16 const turret_surface, double const degrees)
{
	TankGunLayer const* const g = LoadedTankGun(turret_surface);
	if (!g) return 0;
	if (g->recoil_rows.empty()) return NearestGunStep(g->elevations, degrees);
	INT32 best = -1;
	for (size_t i = 0; i != g->elevations.size(); ++i)
	{
		if (g->recoil_rows[i] < 0) continue;
		if (best < 0 || std::abs(g->elevations[i] - degrees) < std::abs(g->elevations[best] - degrees)) best = INT32(i);
	}
	return UINT8(std::max(best, 0));
}


SGPVObject* GetTankGunRecoil(UINT16 const turret_surface, UINT8 const step, UINT16 const turret_frame, UINT32& first, UINT16& frames)
{
	first  = 0;
	frames = 0;
	TankGunLayer const* const g = LoadedTankGun(turret_surface);
	if (!g || !g->recoil || step >= g->recoil_rows.size() || g->recoil_rows[step] < 0) return NULL;
	UINT32 const per_dir = g->recoil->SubregionCount() / 32;
	first  = turret_frame * per_dir + UINT32(g->recoil_rows[step]) * g->recoil_frames;
	frames = g->recoil_frames;
	return first + frames <= g->recoil->SubregionCount() ? g->recoil : NULL;
}


UINT32 GetTankGunRecoilMs(UINT16 const turret_surface)
{
	TankGunLayer const* const g = LoadedTankGun(turret_surface);
	return g ? g->recoil_ms : 0;
}


bool GetTankGunMuzzle(UINT16 const turret_surface, UINT8 const step, double& reach, double& up)
{
	TankGunLayer const* const g = LoadedTankGun(turret_surface);
	if (!g || step >= g->elevations.size() || g->muzzle.size() != g->elevations.size() * 32) return false;
	// turret frames 8 and 24: the barrel right and left on the screen, a world
	// unit along it 2 x sqrt 2 pixels wide; turned round, only the height is left
	size_t const steps = g->elevations.size();
	reach = 0;
	double y = 0;
	for (size_t k = 0; k != 32; ++k)
	{
		MuzzlePoint const& p = g->muzzle[k * steps + step];
		if (!p.valid) return false;
		if (k == 8)  reach += p.x;
		if (k == 24) reach -= p.x;
		y += p.y;
	}
	reach /= 2 * std::sqrt(8.0);
	up = -y / 32;
	return true;
}


SGPVObject* GetTankGunShadow(UINT16 const turret_surface)
{
	if (!gamepolicy(vehicle_code_shadow) || !LoadedTankGun(turret_surface)) return NULL;
	TankGunLayer& g = gTankGuns[turret_surface];
	if (!g.shadow_tried)
	{
		g.shadow_tried = true;
		for (TurretLayer const& l : gTurretLayers)
		{
			if (l.turret != turret_surface) continue;
			TankLook const* const look = PlayerTankLook(l.body);
			if (look) g.shadow = LoadVehicleShadow(VehicleShadowFileName(look->gun.c_str()), g.vo->SubregionCount());
			break;
		}
	}
	return g.shadow;
}


INT16 GetTankGunTop(UINT16 const turret_surface, UINT16 const gun_frame)
{
	if (!LoadedTankGun(turret_surface)) return INT16_MAX;
	TankGunLayer& g = gTankGuns[turret_surface];
	if (gun_frame >= g.vo->SubregionCount()) return INT16_MAX;
	auto const it = g.tops.find(gun_frame);
	if (it != g.tops.end()) return it->second;
	ETRLEObject const& e = g.vo->SubregionProperties(gun_frame);
	INT16 top = INT16_MAX;
	try
	{
		// (a full colour gun: its whole rectangle)
		std::vector<UINT8> const px = g.vo->IsRGBA() ? std::vector<UINT8>(size_t(e.usWidth) * e.usHeight, 1) :
			DecodeShadowFrame(g.vo->PixData(e), e.uiDataLength, e.usWidth, e.usHeight);
		for (UINT32 i = 0; i != px.size(); ++i)
		{
			if (!px[i] || std::abs(e.sOffsetX + INT32(i % e.usWidth)) > GUN_TOP_HALF_WIDTH) continue;
			top = INT16(e.sOffsetY + i / e.usWidth);
			break;
		}
	}
	catch (std::exception const& ex)
	{
		SLOGE("Tank gun: frame {}: {}", gun_frame, ex.what());
	}
	return g.tops[gun_frame] = top;
}


std::vector<UINT8> DecodeShadowFrame(UINT8 const* const data, UINT32 const size, UINT16 const w, UINT16 const h)
{
	std::vector<UINT8> px(size_t(w) * h, 0);
	UINT32 i = 0;
	for (UINT16 y = 0; y != h; ++y)
	{
		UINT32 x = 0;
		for (;;)
		{
			if (i >= size) throw std::runtime_error("the frame's data ends early");
			UINT8 const n = data[i++];
			if (n == 0) break;
			UINT32 const count = n & 0x7F;
			if (x + count > w) throw std::runtime_error("a row is wider than the frame");
			if (!(n & 0x80))
			{
				if (i + count > size) throw std::runtime_error("the frame's data ends early");
				for (UINT32 k = 0; k != count; ++k) px[size_t(y) * w + x + k] = data[i + k] ? 1 : 0;
				i += count;
			}
			x += count;
		}
	}
	return px;
}


VehicleShadowMask JoinShadowMasks(VehicleShadowMask const& a, VehicleShadowMask const& b, INT16 const bdx, INT16 const bdy)
{
	if (b.w == 0 || b.h == 0)
	{
		return a;
	}
	VehicleShadowMask bm = b;
	bm.x += bdx;
	bm.y += bdy;
	if (a.w == 0 || a.h == 0) return bm;
	INT32 const left   = std::min<INT32>(a.x, bm.x);
	INT32 const top    = std::min<INT32>(a.y, bm.y);
	INT32 const right  = std::max<INT32>(a.x + a.w, bm.x + bm.w);
	INT32 const bottom = std::max<INT32>(a.y + a.h, bm.y + bm.h);
	VehicleShadowMask m;
	m.x = INT16(left);
	m.y = INT16(top);
	m.w = UINT16(right - left);
	m.h = UINT16(bottom - top);
	m.px.assign(size_t(m.w) * m.h, 0);
	VehicleShadowMask const* const both[] = { &a, &bm };
	for (VehicleShadowMask const* s : both)
	{
		for (UINT16 y = 0; y != s->h; ++y)
		{
			UINT8* const row = &m.px[size_t(s->y - top + y) * m.w + (s->x - left)];
			for (UINT16 x = 0; x != s->w; ++x)
			{
				if (s->px[size_t(y) * s->w + x]) row[x] = 1;
			}
		}
	}
	return m;
}


static VehicleShadowMask FrameShadowMask(SGPVObject const* const vo, UINT16 const frame)
{
	VehicleShadowMask m;
	if (!vo || frame >= vo->SubregionCount()) return m;
	ETRLEObject const& e = vo->SubregionProperties(frame);
	m.x  = e.sOffsetX;
	m.y  = e.sOffsetY;
	m.w  = e.usWidth;
	m.h  = e.usHeight;
	m.px = DecodeShadowFrame(vo->PixData(e), e.uiDataLength, e.usWidth, e.usHeight);
	return m;
}


// The shadow of a helicopter's hull with its wheels folded: <hull>_air_shd; without it
// NULL, as without the hull's own shadow
static SGPVObject* GetWheelsUpShadow(UINT16 const hull_surface)
{
	if (!GetVehicleHullShadow(hull_surface)) return NULL;
	if (!gWheelsUpShadowTried[hull_surface])
	{
		gWheelsUpShadowTried[hull_surface] = true;
		ST::string const file = TurretLayerFileName(gAnimSurfaceDatabase[hull_surface].Filename, "_air");
		gWheelsUpShadow[hull_surface] = LoadVehicleShadow(VehicleShadowFileName(file.c_str()),
			gAnimSurfaceDatabase[hull_surface].hVideoObject->SubregionCount());
	}
	return gWheelsUpShadow[hull_surface];
}


VehicleShadowMask const* GetVehicleShadowMask(UINT16 const hull_surface, UINT16 const hull_frame,
	UINT16 const turret_surface, UINT16 const turret_frame, INT16 const turret_dx, INT16 const turret_dy, UINT16 const gun_frame, bool wheels_up)
{
	SGPVObject* hull = wheels_up ? GetWheelsUpShadow(hull_surface) : NULL;
	if (!hull)
	{
		wheels_up = false;
		hull      = GetVehicleHullShadow(hull_surface);
	}
	if (!hull || hull_frame >= hull->SubregionCount()) return NULL;
	SGPVObject* const turret = turret_surface != INVALID_ANIMATION_SURFACE ? GetVehicleTurretShadow(turret_surface) : NULL;
	SGPVObject* const gun = turret && gun_frame != 0xFFFF ? GetTankGunShadow(turret_surface) : NULL;
	uint64_t const key = uint64_t(wheels_up) << 48 | uint64_t(hull_frame) << 32 | UINT32(turret ? turret_frame : 0xFFFF) << 16 | (gun ? gun_frame : 0xFFFF);
	std::map<uint64_t, VehicleShadowMask>& cache = gVehicleShadowMasks[hull_surface];
	auto const it = cache.find(key);
	if (it != cache.end()) return &it->second;
	if (cache.size() >= MAX_VEHICLE_SHADOW_MASKS) cache.clear();
	try
	{
		VehicleShadowMask m = JoinShadowMasks(FrameShadowMask(hull, hull_frame),
			FrameShadowMask(turret, turret_frame), turret_dx, turret_dy);
		if (gun) m = JoinShadowMasks(m, FrameShadowMask(gun, gun_frame), turret_dx, turret_dy);
		return &(cache[key] = std::move(m));
	}
	catch (std::exception const& e)
	{
		SLOGE("Vehicle shadow: frame {} not drawn: {}", hull_frame, e.what());
		return NULL;
	}
}


SGPVObject* GetVehicleHullShadow(UINT16 const hull_surface)
{
	if (hull_surface >= NUMANIMATIONSURFACETYPES) return NULL;
	if (!gamepolicy(vehicle_code_shadow)) return NULL;
	// stage 2: the hulls with a turret layer switched on (the layered tanks
	// and the 3D Hummer, docs/hummer-3d-pipeline-plan.md H-B2: its shadow file;
	// without one, as the classic painted Hummer, none), and the hulls without a
	// turret (docs/m923a2-pipeline-plan.md, E1)
	if (!IsTurretlessHull(hull_surface) &&
		(TankTurretSurface(hull_surface) == INVALID_ANIMATION_SURFACE || !TurretLayerOn(hull_surface))) return NULL;
	if (gVehicleShadowTried[hull_surface]) return gVehicleShadow[hull_surface];
	SGPVObject const* const hull = gAnimSurfaceDatabase[hull_surface].hVideoObject;
	if (!hull) return NULL; // tried again when the hull is loaded
	gVehicleShadowTried[hull_surface] = true;
	gVehicleShadow[hull_surface] = LoadVehicleShadow(
		VehicleShadowFileName(gAnimSurfaceDatabase[hull_surface].Filename), hull->SubregionCount());
	return gVehicleShadow[hull_surface];
}


// A layer of 32 directions x N frames over the turret: a flash or the recoil
static SGPVObject* LoadTankTurretFlash(ST::string const& file, STRUCTURE_FILE_REF const* const sfr,
	char const* const what = "flash", UINT32 const whole = 32)
{
	{ // the STI or a PNG of its name (a PNG alone is enough)
		ST::string const png = file.ends_with(".sti", ST::case_insensitive) ? file.substr(0, file.size() - 4) + ".png" : file;
		if (!GCM->doesGameResExists(file) && !GCM->doesGameResExists(png)) return NULL;
	}
	try
	{
		AutoSGPImage hImage(CreateImage(file, IMAGE_ALLDATA | IMAGE_ANIMATION_METADATA));
		hImage->fFlags |= IMAGE_NO_OUTLINE;
		AutoSGPVObject hVObject(AddVideoObjectFromHImage(hImage.get()));
		UINT32 const n = hVObject->SubregionCount();
		if (n == 0 || n % whole != 0)
		{
			throw std::runtime_error(ST::format("{} frames, a {} has {} x N", n, what, whole).to_std_string());
		}
		// the z-strips of a frame cover at most 64 strips of 20 pixels
		// (VObject.h pbZChange; a wider frame fails an assertion in
		// Structure.cc): a layer's frames are cropped to their pixels
		for (UINT32 i = 0; i != n; ++i)
		{
			UINT16 const w = hVObject->SubregionProperties(i).usWidth;
			if (w > MAX_TANK_LAYER_FRAME_WIDTH)
			{
				throw std::runtime_error(ST::format("frame {} is {} pixels wide, at most {}",
					i, w, MAX_TANK_LAYER_FRAME_WIDTH).to_std_string());
			}
		}
		// the turret's z-strips: the same canvas
		if (sfr)
		{
			AddZStripInfoToVObject(hVObject.get(), sfr, TRUE, 0);
			gTurretLayerStructure[hVObject.get()] = sfr;
		}
		SLOGI("Tank turret: {} {} loaded, {} x {} frames", what, file, whole, n / whole);
		return hVObject.release();
	}
	catch (std::exception const& e)
	{
		SLOGE("Tank turret: {} {} not loaded: {}", what, file, e.what());
		return NULL;
	}
}


// The classic tank's flashes, over the whole tank picture: <hull file>_fla /
// _mgf, loaded when first wanted, with the hull axis' z-strips
// (docs/tank-firing-while-moving-plan.md, K2); also its lamps' glow
// <hull file>_lgt (docs/classic-tank-effects-plan.md, stage 2)
static bool gClassicFlashTried[NUM_ANIMATION_SURFACES];


static void LoadClassicTankFlashes(UINT16 const surface)
{
	if (gClassicFlashTried[surface]) return;
	gClassicFlashTried[surface] = true;
	PlayerTankSurfaces const* const t = PlayerTankSurfacesOf(surface);
	if (!t) return;
	UINT8 axis;
	if (surface == t->ready)         axis = TANK_HULL_NS;
	else if (surface == t->ready_nw) axis = TANK_HULL_EW;
	else return;
	if (PlayerTankInLayers(t->body)) return; // that hull has a turret layer
	char const* const file = gAnimSurfaceDatabase[surface].Filename;
	STRUCTURE_FILE_REF const* const sfr = TankHullAxisStructure(t->body, axis);
	for (int mg = 0; mg != 2; ++mg)
	{
		gTurretFlash[surface][mg] = LoadTankTurretFlash(TurretFlashFileName(file, mg != 0), sfr);
	}
	// its lamps' glow, one frame a picture frame (docs/classic-tank-effects-plan.md, stage 2)
	gHullLights[surface] = LoadTankTurretFlash(HullLightsFileName(file), sfr, "lamps");
}


SGPVObject* GetTankTurretFlash(UINT16 const surface, bool const machine_gun, UINT16& frames_per_dir)
{
	frames_per_dir = 0;
	if (surface >= NUMANIMATIONSURFACETYPES) return NULL;
	LoadClassicTankFlashes(surface);
	SGPVObject* const vo = gTurretFlash[surface][machine_gun ? 1 : 0];
	if (vo) frames_per_dir = UINT16(vo->SubregionCount() / 32);
	return vo;
}


INT32 TankTurretFlashFrame(UINT32 const first, UINT16 const per_dir, UINT32 const ms,
	std::function<UINT32(UINT32)> const& duration)
{
	UINT32 end = 0;
	for (UINT32 i = 0; i != per_dir; ++i)
	{
		end += duration(first + i);
		if (ms < end) return INT32(first + i);
	}
	return -1;
}


void FillZStripsAtDistance(DB_STRUCTURE const& s, ETRLEObject const& e, ZStripInfo& z)
{
	FillZStripInfo(s, e, z);
	INT32 constexpr strip = WORLD_TILE_X / 2;
	// the frame's edges from the vehicle's middle, as FillZStripInfo() counts them
	INT32 left = e.sOffsetX;
	if (s.fFlags & (STRUCTURE_MOBILE | STRUCTURE_CORPSE)) left += strip * (1 - s.bZTileOffsetX + s.bZTileOffsetY);
	left -= strip;
	INT32 const right = left + e.usWidth;
	if (right <= 0) // wholly to the left: its last strip is not the nearest one
	{
		z.bInitialZChange -= INT8(-right / strip);
	}
	else if (left >= 0) // wholly to the right: each strip farther than the one before
	{
		z.bInitialZChange = INT8(-(left / strip));
		std::fill_n(z.pbZChange, z.ubNumberOfZChanges, INT8(-1));
	}
}


void SetTankLayerZStrips(SGPVObject* const vo, UINT16 const frame, INT16 const z_index, INT16 const dx, bool const under_hull, INT16 const slot)
{
	INT16 const to = slot < 0 ? z_index : slot;
	if (!vo->ppZStripInfo || z_index < 0 || to >= vo->SubregionCount()) return;
	std::unique_ptr<ZStripInfo>& zi = vo->ppZStripInfo[to];
	if (!zi && slot < 0) return;
	auto const it = gTurretLayerStructure.find(vo);
	if (it == gTurretLayerStructure.end()) return;
	STRUCTURE_FILE_REF const* const sfr = it->second;
	if (!sfr || z_index >= sfr->usNumberOfStructures) return;
	DB_STRUCTURE const* const db = sfr->pDBStructureRef[z_index].pDBStructure;
	if (!db) return;
	// (AddZStripInfoToVObject() leaves the first one out with fewer frames than directions)
	if (!zi) zi = std::make_unique<ZStripInfo>();
	// the frame's rectangle from the hull's anchor
	ETRLEObject e = vo->SubregionProperties(frame);
	e.sOffsetX += dx;
	if (under_hull) FillZStripsAtDistance(*db, e, *zi);
	else FillZStripInfo(*db, e, *zi);
}


ST::string TankGunFlashFileName(char const* const gun_file, double const degrees)
{
	return TurretLayerFileName(gun_file, ST::format("_fla_{02d}", int(std::lround(degrees))).c_str());
}


static void DeleteTankLayer(SGPVObject* const vo)
{
	if (!vo) return;
	gTurretLayerStructure.erase(vo);
	DeleteVideoObject(vo);
}


SGPVObject* GetTankGunFlash(UINT16 const turret_surface, UINT8 const step, UINT16& frames_per_dir)
{
	frames_per_dir = 0;
	if (!LoadedTankGun(turret_surface)) return NULL;
	TankGunLayer& g = gTankGuns[turret_surface];
	if (step >= g.elevations.size() ||
		std::find(g.no_flash.begin(), g.no_flash.end(), step) != g.no_flash.end()) return NULL;
	auto it = std::find_if(g.flashes.begin(), g.flashes.end(),
		[step](std::pair<UINT8, SGPVObject*> const& f) { return f.first == step; });
	if (it == g.flashes.end())
	{
		// (the oldest goes first: the memory of only so many at a time)
		while (g.flashes.size() >= g.flashes_kept)
		{
			DeleteTankLayer(g.flashes.back().second);
			g.flashes.pop_back();
		}
		SGPVObject* const vo = LoadTankTurretFlash(TankGunFlashFileName(g.file.c_str(), g.elevations[step]), g.sfr);
		if (!vo)
		{
			g.no_flash.push_back(step);
			return NULL;
		}
		g.flashes.insert(g.flashes.begin(), { step, vo });
	}
	else if (it != g.flashes.begin())
	{
		std::rotate(g.flashes.begin(), it, it + 1);
	}
	SGPVObject* const vo = g.flashes.front().second;
	frames_per_dir = UINT16(vo->SubregionCount() / 32);
	return vo;
}


double TankRecoilShare(UINT32 const ms, UINT32 const back, UINT32 const hold, UINT32 const ret, UINT32 const bounce)
{
	if (ms < back)
	{
		double const p = 1.0 - double(ms) / back;
		return 1.0 - p * p;
	}
	if (ms < back + hold) return 1.0;
	UINT32 const t = ms - back - hold;
	if (t < ret)
	{
		double const p = double(t) / ret;
		double const out = p < 0.5 ? 2 * p * p : 1 - 2 * (1 - p) * (1 - p);
		return 1.0 - out;
	}
	// the bounce: past the rest place by bounce % and back, in ret / 2 ms
	UINT32 const b_ms = ret / 2;
	UINT32 const t2 = t - ret;
	if (bounce == 0 || t2 >= b_ms) return 0;
	return -(bounce / 100.0) * std::sin(3.14159265358979323846 * t2 / b_ms);
}


double TankRecoilDistance(UINT32 const ms, UINT32 const distance, UINT32 const back, UINT32 const hold, UINT32 const ret,
	UINT32 const bounce)
{
	if (distance == 0) return 0;
	return distance * TankRecoilShare(ms, back, hold, ret, bounce);
}


void TankRecoilScreenOffset(UINT8 const hires_direction, double const distance, INT16& dx, INT16& dy)
{
	// the barrel's way on the screen (tools/tank_placeholders turret_flashes.py screen_dir)
	double const a  = (hires_direction % 32) * (2 * 3.14159265358979323846 / 32);
	double const fx = std::sin(a);
	double const fy = -std::cos(a);
	double const sx = 20 * (fx - fy);
	double const sy = 10 * (fx + fy);
	double const n  = std::hypot(sx, sy);
	dx = INT16(std::lround(-distance * sx / n));
	dy = INT16(std::lround(-distance * sy / n));
}


// A layer over a layered tank's hull (<hull><suffix>), loaded when first
// wanted with the hull's footprint z-strips, as the turret's
static SGPVObject* GetHullLayer(UINT16 const hull_surface, SGPVObject* (&layers)[NUM_ANIMATION_SURFACES],
	bool (&tried)[NUM_ANIMATION_SURFACES], ST::string (*file_name)(char const*), char const* const what,
	UINT16& frames_per_dir, UINT32 const whole = 32)
{
	frames_per_dir = 0;
	if (hull_surface >= NUMANIMATIONSURFACETYPES) return NULL;
	if (!tried[hull_surface])
	{
		tried[hull_surface] = true;
		for (TurretLayer const& l : gTurretLayers)
		{
			if (l.hull != hull_surface) continue;
			STRUCTURE_FILE_REF const* const sfr = gAnimStructureDatabase[l.body][S_STRUCT].pStructureFileRef;
			layers[hull_surface] = LoadTankTurretFlash(file_name(gAnimSurfaceDatabase[hull_surface].Filename), sfr, what, whole);
			break;
		}
	}
	SGPVObject* const vo = layers[hull_surface];
	if (vo) frames_per_dir = UINT16(vo->SubregionCount() / 32);
	return vo;
}


SGPVObject* GetTankHullTracks(UINT16 const hull_surface, UINT16& frames_per_dir)
{
	return GetHullLayer(hull_surface, gHullTracks, gHullTracksTried, HullTracksFileName, "running gear", frames_per_dir);
}


SGPVObject* GetVehicleHullSteer(UINT16 const hull_surface, UINT16& frames_per_dir)
{
	return GetHullLayer(hull_surface, gHullSteer, gHullSteerTried, HullSteerFileName, "steering wheels", frames_per_dir);
}


SGPVObject* GetTankHullLights(UINT16 const hull_surface)
{
	// the classic tank's: loaded with its flashes
	if (hull_surface < NUMANIMATIONSURFACETYPES) LoadClassicTankFlashes(hull_surface);
	UINT16 per_dir;
	SGPVObject* const vo = GetHullLayer(hull_surface, gHullLights, gHullLightsTried, HullLightsFileName, "lamps", per_dir);
	return per_dir == 1 ? vo : NULL;
}


SGPVObject* GetTankHullLock(UINT16 const hull_surface)
{
	UINT16 per_dir;
	SGPVObject* const vo = GetHullLayer(hull_surface, gHullLock, gHullLockTried, HullLockFileName, "travel lock", per_dir);
	return per_dir == GUN_LOCK_PHASES ? vo : NULL;
}


namespace {

struct HelicopterLayerFile
{
	char const* suffix;
	char const* what;
	UINT32      whole;     // its frames are a multiple of this ...
	UINT32      exactly;   // ... or, not 0, exactly this many
	bool        for_alpha; // smeared: full colour, for its alpha
	ST::string (*file_name)(char const*);
};

HelicopterLayerFile const gHelicopterLayerFiles[size_t(HelicopterLayer::NUM)] =
{
	{ "_mro", "main rotor",          HELI_ROTOR_PHASES, HELI_ROTOR_PHASES, false, [](char const* const f) { return TurretLayerFileName(f, "_mro"); } },
	{ "_mrs", "smeared main rotor",  HELI_SMEAR_PHASES, 0,                 true,  [](char const* const f) { return TurretLayerFileName(f, "_mrs"); } },
	{ "_tro", "tail rotor",          32,                0,                 false, [](char const* const f) { return TurretLayerFileName(f, "_tro"); } },
	{ "_trs", "smeared tail rotor",  32,                0,                 true,  [](char const* const f) { return TurretLayerFileName(f, "_trs"); } },
	{ "_msl", "missiles",            32,                0,                 false, [](char const* const f) { return TurretLayerFileName(f, "_msl"); } },
	{ "_air", "hull with its wheels folded", 32,         32,                false, [](char const* const f) { return TurretLayerFileName(f, "_air"); } },
	{ "_dor", "sliding doors",       32,                32,                false, [](char const* const f) { return TurretLayerFileName(f, "_dor"); } },
	{ "_pyl", "rear pylon",          32,                32,                false, [](char const* const f) { return TurretLayerFileName(f, "_pyl"); } },
	{ "_rro", "rear rotor",          HELI_ROTOR_PHASES, HELI_ROTOR_PHASES, false, [](char const* const f) { return TurretLayerFileName(f, "_rro"); } },
	{ "_rrs", "smeared rear rotor",  HELI_SMEAR_PHASES, 0,                 true,  [](char const* const f) { return TurretLayerFileName(f, "_rrs"); } },
	{ "_rmp", "ramp",                32,                32,                false, [](char const* const f) { return TurretLayerFileName(f, "_rmp"); } },
	{ "_rmh", "hull with its ramp open", 2,                2,                 false, [](char const* const f) { return TurretLayerFileName(f, "_rmh"); } },
	{ "_rop", "operators at the ropes", 2,                2,                 false, [](char const* const f) { return TurretLayerFileName(f, "_rop"); } },
	{ "_rmx", "ramp's extensions",   2 * HELI_RAMP_EXTENSION_PHASES, 2 * HELI_RAMP_EXTENSION_PHASES, false, [](char const* const f) { return TurretLayerFileName(f, "_rmx"); } },
	{ "_cld", "far clamshell door",  32,                32,                false, [](char const* const f) { return TurretLayerFileName(f, "_cld"); } },
	{ "_cln", "near clamshell door", 32,                32,                false, [](char const* const f) { return TurretLayerFileName(f, "_cln"); } },
	{ "_wpn", "hanging weapons",     32,                32 * AEROPLANE_WEAPONS, false, [](char const* const f) { return TurretLayerFileName(f, "_wpn"); } },
	{ "_wps", "shadows of the weapons", 32,             32 << AEROPLANE_WEAPONS, false, [](char const* const f) { return TurretLayerFileName(f, "_wps"); } },
	{ "_noz", "flames in the nozzles", 32,              32 * AEROPLANE_NOZZLE_PHASES, true, [](char const* const f) { return TurretLayerFileName(f, "_noz"); } },
};

}


SGPVObject* GetHelicopterLayer(UINT16 const hull_surface, HelicopterLayer const layer)
{
	size_t const i = size_t(layer);
	if (hull_surface >= NUMANIMATIONSURFACETYPES || i >= size_t(HelicopterLayer::NUM)) return NULL;
	HelicopterLayerFile const& f = gHelicopterLayerFiles[i];
	bool const first = !gHelicopterLayersTried[i][hull_surface];
	UINT16 per_dir;
	SGPVObject* const vo = GetHullLayer(hull_surface, gHelicopterLayers[i], gHelicopterLayersTried[i], f.file_name, f.what, per_dir, f.whole);
	if (!vo || !first) return vo;
	UINT32 const n = vo->SubregionCount();
	if ((f.exactly == 0 || n == f.exactly) && n % f.whole == 0 && (!f.for_alpha || vo->IsRGBA())) return vo;
	SLOGE("Helicopter: {} of {}: {} frames{}, not used", f.what, gAnimSurfaceDatabase[hull_surface].Filename, n,
		f.for_alpha && !vo->IsRGBA() ? " without alpha" : "");
	gTurretLayerStructure.erase(vo);
	DeleteVideoObject(vo);
	return gHelicopterLayers[i][hull_surface] = NULL;
}


static SGPVObject* gHelicopterLaunchFlash[NUM_ANIMATION_SURFACES];
static bool        gHelicopterLaunchFlashTried[NUM_ANIMATION_SURFACES];


SGPVObject* GetHelicopterLaunchFlash(UINT16 const hull_surface, ST::string const& file, UINT16& frames_per_side)
{
	frames_per_side = 0;
	if (hull_surface >= NUMANIMATIONSURFACETYPES || file.empty()) return NULL;
	SGPVObject*& vo = gHelicopterLaunchFlash[hull_surface];
	if (!gHelicopterLaunchFlashTried[hull_surface])
	{
		gHelicopterLaunchFlashTried[hull_surface] = true;
		for (TurretLayer const& l : gTurretLayers)
		{
			if (l.hull != hull_surface) continue;
			vo = LoadTankTurretFlash(file, gAnimStructureDatabase[l.body][S_STRUCT].pStructureFileRef, "launch flash");
			break;
		}
		if (vo && vo->SubregionCount() % 64 != 0)
		{
			SLOGE("Helicopter: launch flash {}: {} frames, not 32 x 2 wings x N, not used", file, vo->SubregionCount());
			gTurretLayerStructure.erase(vo);
			DeleteVideoObject(vo);
			vo = NULL;
		}
	}
	if (vo) frames_per_side = UINT16(vo->SubregionCount() / 64);
	return vo;
}


SGPVObject* LoadVehicleFilm(ST::string const& file, UINT32 const frames)
{
	SGPVObject* const vo = LoadTankTurretFlash(file, NULL, "film", frames);
	if (vo && vo->SubregionCount() != frames)
	{
		SLOGE("Aeroplane: film {}: {} frames, not {}, not used", file, vo->SubregionCount(), frames);
		DeleteVideoObject(vo);
		return NULL;
	}
	return vo;
}


SGPVObject* LoadVehicleFilm(UINT16 const hull_surface, char const* const suffix, UINT32 const frames)
{
	if (hull_surface >= NUMANIMATIONSURFACETYPES) return NULL;
	return LoadVehicleFilm(TurretLayerFileName(gAnimSurfaceDatabase[hull_surface].Filename, suffix), frames);
}


static SGPVObject* gTakeOffFilms[size_t(TakeOffFilm::NUM)];


void LoadTakeOffFilm(UINT16 const hull_surface, TakeOffFilm const film)
{
	static struct { char const* suffix; UINT32 frames; } const files[size_t(TakeOffFilm::NUM)] =
	{
		{ "_swp_hul", 4 }, { "_swp_prt", 468 }, { "_swp_wpn", 1872 }, { "_swp_hsh", 4 }, { "_swp_psh", 468 }, { "_swp_wsh", 1872 },
		{ "_run_prt", 64 },
		{ "_rot_prt", 196 }, { "_rot_wpn", 784 }, { "_rot_psh", 196 }, { "_rot_wsh", 784 }, { "_rot_lgt", 196 },
		{ "_gup_hul", 4 }, { "_gup_prt", 244 }, { "_gup_wpn", 976 }, { "_gup_hsh", 4 }, { "_gup_psh", 244 }, { "_gup_wsh", 976 },
		{ "_ign", 64 }, { "_abn", 64 }, { "_arot", 196 }, { "_aup", 64 },
		{ "_irot", 196 }, { "_iup", 64 },
	};
	SGPVObject*& vo = gTakeOffFilms[size_t(film)];
	auto const& f = files[size_t(film)];
	if (!vo) vo = LoadVehicleFilm(hull_surface, f.suffix, f.frames);
}


SGPVObject* GetTakeOffFilm(TakeOffFilm const film)
{
	return gTakeOffFilms[size_t(film)];
}


void UnloadTakeOffFilms()
{
	for (SGPVObject*& vo : gTakeOffFilms)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
}


RotorShadowMask const* GetRotorShadowMask(SGPVObject const* const vo, UINT16 const frame)
{
	static RotorShadowMask m;
	if (!vo || frame >= vo->SubregionCount()) return NULL;
	ETRLEObject const& e = vo->SubregionProperties(frame);
	m.x = e.sOffsetX;
	m.y = e.sOffsetY;
	m.w = e.usWidth;
	m.h = e.usHeight;
	try
	{
		if (vo->IsRGBA())
		{
			size_t const n = size_t(m.w) * m.h;
			UINT8 const* const rgba = vo->RGBAData(e);
			m.share.resize(n);
			for (size_t i = 0; i != n; ++i) m.share[i] = rgba[i * 4 + 3];
		}
		else
		{
			m.share = DecodeShadowFrame(vo->PixData(e), e.uiDataLength, e.usWidth, e.usHeight);
			for (UINT8& s : m.share) s = s ? 255 : 0;
		}
	}
	catch (std::exception const& ex)
	{
		SLOGE("Helicopter: the rotor's shadow, frame {}: {}", frame, ex.what());
		return NULL;
	}
	return &m;
}


SGPVObject* GetTankTurretShtora(UINT16 const surface)
{
	if (surface >= NUMANIMATIONSURFACETYPES || !gamepolicy(tank_shtora_glow)) return NULL;
	SGPVObject* const vo = gTurretShtora[surface];
	return vo && vo->SubregionCount() == 32 ? vo : NULL;
}


SGPVObject* GetTankTurretRecoil(UINT16 const surface, UINT16& frames_per_dir)
{
	frames_per_dir = 0;
	if (surface >= NUMANIMATIONSURFACETYPES) return NULL;
	SGPVObject* const vo = gTurretRecoil[surface];
	if (vo) frames_per_dir = UINT16(vo->SubregionCount() / 32);
	return vo;
}


bool GetTankTurretMuzzle(UINT16 const surface, UINT16 const turret_frame, INT16& x, INT16& y)
{
	if (surface >= NUMANIMATIONSURFACETYPES) return false;
	std::vector<MuzzlePoint> const& points = gTurretMuzzle[surface];
	if (turret_frame >= points.size() || !points[turret_frame].valid) return false;
	x = points[turret_frame].x;
	y = points[turret_frame].y;
	return true;
}


// The elevating gun's muzzle points and recoil; without them it fires without
static void LoadTankGunShot(TankGunLayer& g, ST::string const& json, STRUCTURE_FILE_REF const* const sfr)
{
	try
	{
		g.muzzle = ParseMuzzlePoints(json.c_str(), UINT16(g.elevations.size()), g.vo->SubregionCount());
	}
	catch (std::exception const& e)
	{
		g.muzzle.clear();
		SLOGW("Tank gun: {}: muzzle points not used: {}", g.file, e.what());
	}
	try
	{
		std::vector<INT16> const rows = ParseGunRecoilRows(json.c_str(), g.elevations);
		if (rows.empty()) return;
		SGPVObject* const vo = LoadTankTurretFlash(TurretRecoilFileName(g.file.c_str()), sfr, "gun recoil");
		if (!vo) return;
		UINT32 const n       = UINT32(std::count_if(rows.begin(), rows.end(), [](INT16 const r) { return r >= 0; }));
		UINT32 const per_dir = vo->SubregionCount() / 32;
		if (per_dir % n != 0)
		{
			DeleteTankLayer(vo);
			throw std::runtime_error(ST::format("{} recoil frames a direction for {} elevations", per_dir, n).to_std_string());
		}
		g.recoil        = vo;
		g.recoil_rows   = rows;
		g.recoil_frames = UINT16(per_dir / n);
		for (UINT16 i = 0; i != g.recoil_frames; ++i) g.recoil_ms += vo->FrameDurationOr(i, TURRET_RECOIL_MS);
	}
	catch (std::exception const& e)
	{
		SLOGE("Tank gun: {}: recoil not used: {}", g.file, e.what());
	}
}


// The elevating gun of a turret surface, loaded with the turret (vehicles.json
// tank "gun"); its elevations are in <gun>.muzzle.json
static void LoadTankGun(UINT16 const surface, STRUCTURE_FILE_REF const* const sfr)
{
	TankLook const* look = NULL;
	for (TurretLayer const& l : gTurretLayers)
	{
		if (l.turret == surface && IsPlayerTankBody(l.body)) look = PlayerTankLook(l.body);
	}
	if (!look || look->gun.empty()) return;
	SGPVObject* const vo = LoadTankTurretFlash(look->gun, sfr, "gun");
	if (!vo)
	{
		SLOGE("Tank gun: {} not loaded, the turret has no gun", look->gun);
		return;
	}
	ST::string const file = MuzzleFileName(look->gun.c_str());
	try
	{
		UINT32 const steps = vo->SubregionCount() / 32;
		if (steps > 200) throw std::runtime_error("more than 200 elevations");
		AutoSGPFile f(GCM->openGameResForReading(file));
		ST::string const json = f->readStringToEnd();
		TankGunLayer& g = gTankGuns[surface];
		g.elevations = ParseGunElevations(json.c_str(), steps);
		g.vo   = vo;
		g.file = look->gun;
		g.sfr  = sfr;
		SLOGI("Tank gun: {}, {} elevations", look->gun, steps);
		LoadTankGunShot(g, json, sfr);
	}
	catch (std::exception const& e)
	{
		SLOGE("Tank gun: {} not used, the turret has no gun: {}", file, e.what());
		gTurretLayerStructure.erase(vo);
		DeleteVideoObject(vo);
	}
}


// A helicopter's gun, the turret surface itself: 32 directions x angles below the
// horizon ("angles" of <turret>.muzzle.json), its muzzle on each of these frames
// and its flash at each angle (docs/ah-64d-apache-pipeline-plan.md, G5)
static void LoadHelicopterGun(UINT16 const surface, STRUCTURE_FILE_REF const* const sfr)
{
	AnimationSurfaceType const& a = gAnimSurfaceDatabase[surface];
	UINT32 const steps = a.uiNumFramesPerDir;
	ST::string const file = MuzzleFileName(a.Filename);
	try
	{
		AutoSGPFile f(GCM->openGameResForReading(file));
		ST::string const json = f->readStringToEnd();
		std::vector<double> const angles = ParseGunElevations(json.c_str(), steps, "angles");
		if (angles.front() < 0) throw std::runtime_error("an angle above the horizon");
		gTurretMuzzle[surface] = ParseMuzzlePoints(json.c_str(), UINT16(steps), a.hVideoObject->SubregionCount());
		TankGunLayer& g = gTankGuns[surface];
		g.vo           = a.hVideoObject;
		g.is_turret    = true;
		g.elevations   = angles;
		g.file         = a.Filename;
		g.sfr          = sfr;
		g.flashes_kept = steps; // (small pictures, and the gun follows its target)
		SLOGI("Helicopter gun: {}, {} angles", a.Filename, steps);
	}
	catch (std::exception const& e)
	{
		SLOGW("Helicopter gun: {} not used, the gun stays level: {}", file, e.what());
	}
}


SGPVObject* GetTankTurretObject(UINT16 const surface)
{
	if (surface >= NUMANIMATIONSURFACETYPES) return NULL;
	AnimationSurfaceType& a = gAnimSurfaceDatabase[surface];
	if (a.hVideoObject || gTurretTried[surface]) return a.hVideoObject;
	gTurretTried[surface] = true;
	STRUCTURE_FILE_REF const* const sfr = TurretStructure(surface);
	bool const helicopter = IsHelicopterGunSurface(surface);
	{ // a vehicle without its turret file has no turret (no error)
		ST::string const png = ST::string(a.Filename).substr(0, std::strlen(a.Filename) - 4) + ".png";
		if (!GCM->doesGameResExists(a.Filename) && !GCM->doesGameResExists(png)) return NULL;
	}
	try
	{
		AutoSGPImage hImage(CreateImage(a.Filename, IMAGE_ALLDATA | IMAGE_ANIMATION_METADATA));
		hImage->fFlags |= IMAGE_NO_OUTLINE;
		AutoSGPVObject hVObject(AddVideoObjectFromHImage(hImage.get()));
		UINT32 const steps = hVObject->SubregionCount() / 32;
		if (hVObject->SubregionCount() != steps * 32 || steps == 0 || steps > (helicopter ? 90 : 1))
		{
			throw std::runtime_error(ST::format("{} frames, a turret has 32{}", hVObject->SubregionCount(),
				helicopter ? " for each angle of the gun" : "").to_std_string());
		}
		a.uiNumFramesPerDir = steps;
		a.uiNumDirections   = 32;

		// the z-strips of the hull's footprint: the turret lies on the hull
		if (sfr)
		{
			AddZStripInfoToVObject(hVObject.get(), sfr, TRUE, 0);
			gTurretLayerStructure[hVObject.get()] = sfr;
		}
		a.hVideoObject = hVObject.release();
		SLOGI("Tank turret: {} loaded", a.Filename);
	}
	catch (std::exception const& e)
	{
		SLOGE("Tank turret: {} not loaded: {}", a.Filename, e.what());
		return NULL;
	}

	std::vector<TurretOffset>& offsets = gTurretOffsets[surface];
	offsets.clear();
	gTurretMuzzleReach[surface] = 0;
	ST::string const file = TurretOffsetsFileName(a.Filename);
	if (GCM->doesGameResExists(file))
	{
		try
		{
			AutoSGPFile f(GCM->openGameResForReading(file));
			ST::string const json = f->readStringToEnd();
			offsets = ParseTurretOffsets(json.c_str(), 32);
			gTurretMuzzleReach[surface] = ParseTurretMuzzleReach(json.c_str());
			SLOGI("Tank turret: offsets {}, muzzle reach {}", file, gTurretMuzzleReach[surface]);
		}
		catch (std::exception const& e)
		{
			offsets.clear();
			gTurretMuzzleReach[surface] = 0;
			SLOGW("Tank turret: offsets {} not used: {}", file, e.what());
		}
	}

	for (int mg = 0; mg != 2; ++mg)
	{
		gTurretFlash[surface][mg] = LoadTankTurretFlash(TurretFlashFileName(a.Filename, mg != 0), sfr);
	}
	gTurretRecoil[surface] = LoadTankTurretFlash(TurretRecoilFileName(a.Filename), sfr, "recoil");
	gTurretShtora[surface] = LoadTankTurretFlash(TurretShtoraFileName(a.Filename), sfr, "Shtora glow");
	LoadTankGun(surface, sfr);

	std::vector<MuzzlePoint>& muzzle = gTurretMuzzle[surface];
	muzzle.clear();
	ST::string const muzzle_file = MuzzleFileName(a.Filename);
	if (helicopter) LoadHelicopterGun(surface, sfr);
	else if (GCM->doesGameResExists(muzzle_file))
	{
		try
		{
			AutoSGPFile f(GCM->openGameResForReading(muzzle_file));
			muzzle = ParseMuzzlePoints(f->readStringToEnd().c_str(), 1, 32);
			SLOGI("Tank turret: muzzle points {}", muzzle_file);
		}
		catch (std::exception const& e)
		{
			muzzle.clear();
			SLOGW("Tank turret: muzzle points {} not used: {}", muzzle_file, e.what());
		}
	}
	return a.hVideoObject;
}


void GetTankTurretOffset(UINT16 const surface, UINT16 const hull_frame, INT16& x, INT16& y)
{
	x = y = 0;
	if (surface >= NUMANIMATIONSURFACETYPES) return;
	std::vector<TurretOffset> const& offsets = gTurretOffsets[surface];
	if (hull_frame >= offsets.size()) return;
	x = offsets[hull_frame].x;
	y = offsets[hull_frame].y;
}


bool IsNightHour(UINT32 const hour, UINT8 const from_hour, UINT8 const to_hour)
{
	if (from_hour == to_hour) return false;
	if (from_hour < to_hour) return from_hour <= hour && hour < to_hour;
	return hour >= from_hour || hour < to_hour;
}


// docs/hummer-3d-pipeline-plan.md, H-G2: the Hummer drawn from its 3D model,
// since docs/m1025-separate-vehicle-plan.md M-2 the M1025 by its body; the Tigr-M
// and the 3D trucks too
bool IsModelVehicle(SOLDIERTYPE const& s)
{
	return IsModelVehicleBody(s.ubBodyType);
}


double TankBrightness(SOLDIERTYPE const& s, UINT16 const hull_surface)
{
	// its own brightness in vehicles.json (0: game.json's)
	double day, night;
	if (IsPlayerTankBody(s.ubBodyType))
	{
		// only the layered tank (its own art), not the classic pictures
		if (VehicleTurretSurface(s, hull_surface) == INVALID_ANIMATION_SURFACE) return 1;
		TankLook const* const l = PlayerTankLook(s.ubBodyType);
		day   = l ? l->day_brightness : 0;
		night = l ? l->night_brightness : 0;
	}
	else if (IsModelVehicle(s))
	{
		VehicleModel const* const v = GCM->getVehicle(GetVehicle(s.bVehicleID).ubVehicleType);
		day   = v->day_brightness;
		night = v->night_brightness;
	}
	else
	{
		return 1;
	}
	return VehicleBrightnessAt(GetWorldHour(), day, night);
}


double VehicleBrightnessAt(UINT32 const hour, double const day, double const night)
{
	if (gamepolicy(tank_night_mode) == GamePolicy::TANK_NIGHT_CLOCK &&
		IsNightHour(hour, gamepolicy(tank_night_from_hour), gamepolicy(tank_night_to_hour)))
	{
		return night ? night : gamepolicy(tank_night_brightness);
	}
	return day ? day : gamepolicy(tank_day_brightness);
}


double CorpseBrightness(UINT8 const corpse_type)
{
	// a new tank's wreck as the live tank's own brightness (docs/tank-wrecks-plan.md)
	for (UINT8 const body : { TANK_PLAYER, TANK_PLAYER3, TANK_PLAYER4, TANK_PLAYER5, TANK_PLAYER6 })
	{
		if (TankWreckCorpse(body) != corpse_type) continue;
		TankLook const* const l = PlayerTankLook(body);
		return VehicleBrightnessAt(GetWorldHour(), l ? l->day_brightness : 0, l ? l->night_brightness : 0);
	}
	UINT8 type;
	switch (corpse_type)
	{
		case M1025_DEAD: type = M1025_CAR; break;
		case TIGR_DEAD:  type = TIGR_CAR;  break;
		case M923_DEAD:  type = M923_CAR;  break;
		case URAL_DEAD:  type = URAL_CAR;  break;
		case AH64_DEAD:  type = AH64_HELI; break;
		case MI24_DEAD:  type = MI24_HELI; break;
		case MH47_DEAD:  type = MH47_HELI; break;
		case MI26_DEAD:  type = MI26_HELI; break;
		case SU24_DEAD:  type = SU24_PLANE; break;
		default:         return 1;
	}
	VehicleModel const* const v = GCM->getVehicle(type);
	return VehicleBrightnessAt(GetWorldHour(), v->day_brightness, v->night_brightness);
}


bool TankShadedByMapLight(SOLDIERTYPE const& s, UINT16 const hull_surface)
{
	if (gamepolicy(tank_night_mode) != GamePolicy::TANK_NIGHT_LIGHT) return false;
	if (IsModelVehicle(s)) return true;
	return IsPlayerTankBody(s.ubBodyType) && VehicleTurretSurface(s, hull_surface) != INVALID_ANIMATION_SURFACE;
}


UINT8 CharacterShadeLevel(UINT8 const tile_shade_level, bool const map_light)
{
	UINT8 const light = tile_shade_level & 0x0f;
	UINT8 const level = map_light ? light : UINT8(std::max(light - 2, DEFAULT_SHADE_LEVEL));
	return level | (tile_shade_level & 0x30);
}


INT16 GetTankMuzzleReach(UINT16 const surface)
{
	if (surface >= NUMANIMATIONSURFACETYPES || !gTurretMuzzleReach[surface]) return TANK_MUZZLE_REACH;
	return gTurretMuzzleReach[surface];
}


UINT16 BaseAnimationSurface(UINT16 const surface)
{
	if (surface < NUMANIMATIONSURFACETYPES) return surface;
	UINT16 const i = surface - NUMANIMATIONSURFACETYPES;
	return i < gusNumWeaponClassSurfaces ? gusWeaponClassBaseSurface[i] : surface;
}


UINT16 WeaponClassAnimationSurface(UINT16 const surface, UINT8 const weapon_type)
{
	if (weapon_type == NOT_GUN || gWeaponClassSurfaces.empty()) return surface;
	auto const it = gWeaponClassSurfaces.find({ weapon_type, surface });
	return it == gWeaponClassSurfaces.end() ? surface : it->second;
}


// Same path, with / or \ and any case
static bool SameAnimationFile(char const* const a, ST::string const& b)
{
	return ST::string(a).replace("\\", "/").compare_i(b.replace("\\", "/")) == 0;
}


void InitWeaponClassAnimationSurfaces(std::vector<WeaponClassAnimationModel> const& classes,
	std::function<bool(UINT16 base_surface, char const* file, UINT8 extra_frames)> const& isUsable)
{
	// forget the ones of an earlier start
	for (UINT16 i = 0; i != gusNumWeaponClassSurfaces; ++i)
	{
		AnimationSurfaceType& a = gAnimSurfaceDatabase[NUMANIMATIONSURFACETYPES + i];
		if (a.hVideoObject) DeleteVideoObject(a.hVideoObject);
		a = AnimationSurfaceType{};
		std::fill(std::begin(gbAnimUsageHistory[NUMANIMATIONSURFACETYPES + i]),
			std::end(gbAnimUsageHistory[NUMANIMATIONSURFACETYPES + i]), 0);
	}
	gusNumWeaponClassSurfaces = 0;
	gWeaponClassSurfaces.clear();

	for (WeaponClassAnimationModel const& c : classes)
	{
		for (size_t f = 0; f != c.files.size(); ++f)
		{
			auto const& [base_file, class_file] = c.files[f];
			UINT8 const extra = f < c.extraFrames.size() ? c.extraFrames[f] : 0;
			bool found = false;
			for (UINT16 base = 0; base != NUMANIMATIONSURFACETYPES; ++base)
			{
				if (!SameAnimationFile(gAnimSurfaceDatabase[base].Filename, base_file)) continue;
				found = true;
				// a fallback class only for the weapon types no normal class gave this file
				// (the normal classes come first, WeaponClassAnimationModel::enabledClasses())
				if (c.fallback && std::all_of(c.weaponTypes.begin(), c.weaponTypes.end(),
					[&](UINT8 const type) { return gWeaponClassSurfaces.count({ type, base }) != 0; }))
				{
					continue;
				}
				if (!isUsable(base, class_file.c_str(), extra))
				{
					SLOGW("Weapon class {}: {} is not used instead of {} (missing, cannot be loaded or other frames)",
						c.name, class_file, base_file);
					continue;
				}
				if (gusNumWeaponClassSurfaces == MAX_WEAPON_CLASS_ANIMATION_SURFACES)
				{
					SLOGE("Weapon class {}: more than {} class animation files, {} is not used",
						c.name, MAX_WEAPON_CLASS_ANIMATION_SURFACES, class_file);
					continue;
				}

				UINT16 const surface = NUMANIMATIONSURFACETYPES + gusNumWeaponClassSurfaces;
				AnimationSurfaceType& a = gAnimSurfaceDatabase[surface];
				a = gAnimSurfaceDatabase[base];
				a.ubName       = surface;
				std::fill(std::begin(a.Filename), std::end(a.Filename), '\0');
				std::strncpy(a.Filename, class_file.c_str(), sizeof(a.Filename) - 1);
				a.hVideoObject = NULL;
				a.bUsageCount  = 0;
				gubWeaponClassExtraFrames[gusNumWeaponClassSurfaces] = extra;
				gusWeaponClassBaseSurface[gusNumWeaponClassSurfaces++] = base;
				for (UINT8 const type : c.weaponTypes)
				{
					if (c.fallback)
					{
						gWeaponClassSurfaces.emplace(std::make_pair(type, base), surface);  // keeps a normal class's file
					}
					else
					{
						gWeaponClassSurfaces[{ type, base }] = surface;
					}
				}
				SLOGI("Weapon class {}: {} instead of {} (surface {})", c.name, class_file, base_file, surface);
			}
			if (!found)
			{
				SLOGE("Weapon class {}: {} is no animation file of the game", c.name, base_file);
			}
		}
	}
}


// The number of frames: the entries of the auxiliary data and the frames per
// direction of the first one
static std::pair<UINT32, UINT32> AnimationFileFrames(char const* const file, UINT16 const flags)
{
	AutoSGPImage const img(CreateImage(file, IMAGE_APPDATA | IMAGE_ANIMATION_METADATA | flags));
	if (!img->pAppData || img->uiAppDataSize < sizeof(AuxObjectData))
	{
		throw std::runtime_error(ST::format("{} has no animation data", file).to_std_string());
	}
	AuxObjectData const* const aux = reinterpret_cast<AuxObjectData const*>(static_cast<UINT8 const*>(img->pAppData));
	return { img->uiAppDataSize / UINT32(sizeof(AuxObjectData)), aux->ubNumberOfFrames };
}


// The game's check of a class file (A5, A8): it loads, and has the frames of the
// base file, plus extra_frames per direction after them
// (docs/dual-burst-simultaneous-plan.md, D2). Loads the animation data of both
// files once at start.
static bool WeaponClassFileUsable(UINT16 const base_surface, char const* const file, UINT8 const extra_frames)
{
	UINT16 flags = 0;
	switch (GetAnimationSurfaceColours(base_surface))
	{
		case AnimationColours::Palette:    flags = IMAGE_NEEDS_PALETTE; break;
		case AnimationColours::FullColour: flags = 0;                   break;
		case AnimationColours::ColourMask: flags = IMAGE_COLOUR_MASK;   break;
	}
	try
	{
		auto const base  = AnimationFileFrames(gAnimSurfaceDatabase[base_surface].Filename, flags);
		auto const other = AnimationFileFrames(file, flags);
		UINT32 const directions = base.second ? base.first / base.second : 0;
		std::pair<UINT32, UINT32> const expected{ base.first + directions * extra_frames, base.second + extra_frames };
		if (other != expected)
		{
			SLOGW("{}: {} frames, {} per direction; its base file {}: {}, {}, with {} extra frames per direction",
				file, other.first, other.second, gAnimSurfaceDatabase[base_surface].Filename, base.first, base.second,
				extra_frames);
			return false;
		}
		return true;
	}
	catch (std::exception const& e)
	{
		SLOGW("{}: {}", file, e.what());
		return false;
	}
}


void DeInitAnimationSystem()
{
	FOR_EACH(AnimationSurfaceType, i, gAnimSurfaceDatabase)
	{
		SGPVObject*& vo = i->hVideoObject;
		if (!vo) continue;
		DeleteVideoObject(vo);
		vo = 0;
	}
	std::fill(std::begin(gTurretTried), std::end(gTurretTried), false);
	std::fill(std::begin(gClassicFlashTried), std::end(gClassicFlashTried), false);
	for (auto& flashes : gTurretFlash)
	{
		for (SGPVObject*& vo : flashes)
		{
			if (vo) DeleteVideoObject(vo);
			vo = NULL;
		}
	}
	for (SGPVObject*& vo : gTurretRecoil)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	for (SGPVObject*& vo : gTurretShtora)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	for (SGPVObject*& vo : gHullTracks)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	std::fill(std::begin(gHullTracksTried), std::end(gHullTracksTried), false);
	for (SGPVObject*& vo : gHullSteer)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	std::fill(std::begin(gHullSteerTried), std::end(gHullSteerTried), false);
	for (SGPVObject*& vo : gHullLights)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	std::fill(std::begin(gHullLightsTried), std::end(gHullLightsTried), false);
	for (SGPVObject*& vo : gHullLock)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	std::fill(std::begin(gHullLockTried), std::end(gHullLockTried), false);
	for (size_t i = 0; i != size_t(HelicopterLayer::NUM); ++i)
	{
		for (SGPVObject*& vo : gHelicopterLayers[i])
		{
			if (vo) DeleteVideoObject(vo);
			vo = NULL;
		}
		std::fill(std::begin(gHelicopterLayersTried[i]), std::end(gHelicopterLayersTried[i]), false);
	}
	UnloadTakeOffFilms();
	for (SGPVObject*& vo : gHelicopterLaunchFlash)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	std::fill(std::begin(gHelicopterLaunchFlashTried), std::end(gHelicopterLaunchFlashTried), false);
	for (SGPVObject*& vo : gVehicleShadow)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	std::fill(std::begin(gVehicleShadowTried), std::end(gVehicleShadowTried), false);
	for (SGPVObject*& vo : gWheelsUpShadow)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	std::fill(std::begin(gWheelsUpShadowTried), std::end(gWheelsUpShadowTried), false);
	for (SGPVObject*& vo : gTurretShadow)
	{
		if (vo) DeleteVideoObject(vo);
		vo = NULL;
	}
	std::fill(std::begin(gTurretShadowTried), std::end(gTurretShadowTried), false);
	for (TankGunLayer& g : gTankGuns)
	{
		if (g.vo && !g.is_turret) DeleteVideoObject(g.vo);
		if (g.shadow) DeleteVideoObject(g.shadow);
		if (g.recoil) DeleteVideoObject(g.recoil);
		for (auto const& f : g.flashes) DeleteVideoObject(f.second);
		g = TankGunLayer{};
	}
	for (auto& masks : gVehicleShadowMasks) masks.clear();
	gTurretLayerStructure.clear();

	// Delete all animation structures
	// ATE: Don't delete here, will be deleted when the structure database is destoryed
#if 0 // XXX was commented out
	for (INT32 i = 0; i < TOTALBODYTYPES; ++i)
	{
		for (INT32 k = 0; k < 3; k++) // XXX 3 seems wrong, should be NUM_STRUCT_IDS?
		{
			STRUCTURE_FILE_REF*& sfr = gAnimStructureDatabase[i][k].pStructureFileRef;
			if (!sfr) continue;
			FreeStructureFile(sfr);
			sfr = 0;
		}
	}
#endif

	DeleteAnimationProfiles();
}


static STRUCTURE_FILE_REF* InternalGetAnimationStructureRef(const SOLDIERTYPE* const s, const UINT16 usSurfaceIndex, const UINT16 usAnimState, const BOOLEAN fUseAbsolute)
{
	INT8 bStructDataType;

	if ( usSurfaceIndex == INVALID_ANIMATION_SURFACE )
	{
		return( NULL );
	}

	bStructDataType = gAnimSurfaceDatabase[ usSurfaceIndex ].bStructDataType;

	if ( bStructDataType == NO_STRUCT )
	{
		return( NULL );
	}

	// ATE: Alright - we all hate exception coding but ness here...
	// return STANDING struct for these - which start standing but end prone
	// CJC August 14 2002: added standing burst hit to this list
	if (!fUseAbsolute)
	{
		switch (usAnimState)
		{
			case FALLFORWARD_FROMHIT_STAND:
			case GENERIC_HIT_STAND:
			case FALLFORWARD_FROMHIT_CROUCH:
			case STANDING_BURST_HIT:
				bStructDataType = S_STRUCT;
		}
	}

	// the classic tank's east-west hull has TANK_NW's footprint
	// (docs/tank-two-axis-driving-plan.md)
	if (PlayerTankSurfaces const* const t = PlayerTankSurfacesOf(usSurfaceIndex))
	{
		if (usSurfaceIndex == t->ready_nw || usSurfaceIndex == t->shoot_nw || usSurfaceIndex == t->die_nw)
		{
			return gAnimStructureDatabase[TANK_NW][bStructDataType].pStructureFileRef;
		}
	}

	return gAnimStructureDatabase[s->ubBodyType][bStructDataType].pStructureFileRef;
}


STRUCTURE_FILE_REF* GetAnimationStructureRef(const SOLDIERTYPE* const s, const UINT16 usSurfaceIndex, const UINT16 usAnimState)
{
	return InternalGetAnimationStructureRef(s, usSurfaceIndex, usAnimState, FALSE);
}


AnimationColours GetAnimationSurfaceColours(UINT16 const usSurfaceIndex)
{
	switch (BaseAnimationSurface(usSurfaceIndex))
	{
		// the adult creatures (GetBodyTypePaletteSubstitution(): .COL palettes)
		case AFMONSTERSTANDING:
		case AFMONSTERWALKING:
		case AFMONSTERATTACK:
		case AFMONSTERCLOSEATTACK:
		case AFMONSTERSPITATTACK:
		case AFMONSTEREATING:
		case AFMONSTERDIE:
		case AFMUP:
		case AFMJUMP:
		case AFMMELT:
			return AnimationColours::Palette;

		// infant and larva creatures: their palette colour changes touch no
		// pixel of their animations
		case LVBREATH:
		case LVDIE:
		case LVWALK:
		case IBREATH:
		case IWALK:
		case IDIE:
		case IEAT:
		case IATTACK:

		// GetBodyTypePaletteSubstitution() gives these body types the palette
		// of the animation.
		case QUEENMONSTERSTANDING:
		case QUEENMONSTERREADY:
		case QUEENMONSTERSPIT_SW:
		case QUEENMONSTERSPIT_E:
		case QUEENMONSTERSPIT_NE:
		case QUEENMONSTERSPIT_S:
		case QUEENMONSTERSPIT_SE:
		case QUEENMONSTERDEATH:
		case QUEENMONSTERSWIPE:
		case COWSTANDING:
		case COWWALKING:
		case COWDIE:
		case COWEAT:
		case CROWWALKING:
		case CROWFLYING:
		case CROWEATING:
		case CROWDYING:
		case CATBREATH:
		case CATWALK:
		case CATRUN:
		case CATREADY:
		case CATHIT:
		case CATDIE:
		case CATSWIPE:
		case CATBITE:
		case ROBOTNWBREATH:
		case ROBOTNWWALK:
		case ROBOTNWHIT:
		case ROBOTNWDIE:
		case ROBOTNWSHOOT:
		case HUMVEE_BASIC:
		case HUMVEE_DIE:
		case TANKNW_READY:
		case TANKNW_SHOOT:
		case TANKNW_DIE:
		case TANKNE_READY:
		case TANKNE_SHOOT:
		case TANKNE_DIE:
		case TANKPL_READY:
		case TANKPL_SHOOT:
		case TANKPL_DIE:
		case TANKPL_TURRET:
		case HUMVEE_TURRET:
		case TANKPL_READY_NW:
		case TANKPL_SHOOT_NW:
		case TANKPL_DIE_NW:
		case TANKPL2_READY:
		case TANKPL2_SHOOT:
		case TANKPL2_DIE:
		case TANKPL2_TURRET:
		case TANKPL2_READY_NW:
		case TANKPL2_SHOOT_NW:
		case TANKPL2_DIE_NW:
		case TANKPL3_READY:
		case TANKPL3_SHOOT:
		case TANKPL3_DIE:
		case TANKPL3_TURRET:
		case TANKPL3_READY_NW:
		case TANKPL3_SHOOT_NW:
		case TANKPL3_DIE_NW:
		case TANKPL4_READY:
		case TANKPL4_SHOOT:
		case TANKPL4_DIE:
		case TANKPL4_TURRET:
		case TANKPL4_READY_NW:
		case TANKPL4_SHOOT_NW:
		case TANKPL4_DIE_NW:
		case TANKPL5_READY:
		case TANKPL5_SHOOT:
		case TANKPL5_DIE:
		case TANKPL5_TURRET:
		case TANKPL5_READY_NW:
		case TANKPL5_SHOOT_NW:
		case TANKPL5_DIE_NW:
		case TANKPL6_READY:
		case TANKPL6_SHOOT:
		case TANKPL6_DIE:
		case TANKPL6_TURRET:
		case TANKPL6_READY_NW:
		case TANKPL6_SHOOT_NW:
		case TANKPL6_DIE_NW:
		case ELDORADO_BASIC:
		case ELDORADO_DIE:
		case ICECREAMTRUCK_BASIC:
		case ICECREAMTRUCK_DIE:
		case JEEP_BASIC:
		case JEEP_DIE:
		case M1025_BASIC:
		case M1025_TURRET:
		case M1025_DIE:
		case TIGR_BASIC:
		case TIGR_TURRET:
		case TIGR_DIE:
		case M923_BASIC:
		case M923_DIE:
		case URAL_BASIC:
		case URAL_DIE:
		case AH64_BASIC:
		case AH64_GUN:
		case AH64_DIE:
		case MI24_BASIC:
		case MI24_GUN:
		case MI24_DIE:
		case MH47_BASIC:
		case MH47_GUN_L:
		case MH47_GUN_R:
		case MH47_DIE:
		case MI26_BASIC:
		case MI26_DIE:
		case SU24_BASIC:
		case SU24_DIE:
		case T55_DIE:
		case M1A2_DIE:
		case T90_DIE:
		case M109_DIE:
		case MSTA_DIE:
		case HELICOPTER_BASIC:
		case CHOPPER_M_BASIC:
			return AnimationColours::FullColour;

		default:
			return AnimationColours::ColourMask;
	}
}


// 8 or 32 by the file; anything else keeps the table's value (and its warning)
static UINT32 VehicleSurfaceDirections(UINT32 const frames, UINT32 const table_directions)
{
	return frames == 8 || frames == 32 ? frames : table_directions;
}


void GetAnimationSurfacePalette(UINT16 const usSurfaceIndex, SGPPaletteEntry pal[256])
{
	AnimationSurfaceType const& a = gAnimSurfaceDatabase[usSurfaceIndex];
	SGPPaletteEntry const* src;
	AutoSGPImage original;
	if (!a.hVideoObject->IsRGBA())
	{
		src = a.hVideoObject->Palette();
	}
	else
	{
		// the STI itself: CreateImage() would try the PNG again; a weapon class
		// file has the palette of its base file
		char const* const sti = gAnimSurfaceDatabase[BaseAnimationSurface(usSurfaceIndex)].Filename;
		if (!GCM->doesGameResExists(sti))
		{
			// a full colour PNG with no STI under it (e.g. the chopper): a grey
			// ramp, the palette only gives the shade tables something to work on
			for (int i = 0; i < 256; ++i)
			{
				UINT8 const v = static_cast<UINT8>(i);
				pal[i] = SGPPaletteEntry{ v, v, v, 0 };
			}
			return;
		}
		original.reset(LoadSTCIFileToImage(sti, IMAGE_PALETTE));
		src = original->pPalette;
	}
	std::copy_n(src, 256, pal);
}


// Surface mamagement functions
void LoadAnimationSurface(UINT16 const usSoldierID, UINT16 const usSurfaceIndex, UINT16 const usAnimState)
{
	if (usSurfaceIndex >= NUMANIMATIONSURFACETYPES + NumWeaponClassAnimationSurfaces())
	{
		throw std::logic_error("Invalid surface index");
	}

	AnimationSurfaceType* const a = &gAnimSurfaceDatabase[usSurfaceIndex];

	// Check if surface is loaded
	if (a->hVideoObject != NULL)
	{
		// just increment usage counter ( below )
		SLOGD("Surface Database: Hit {}", usSurfaceIndex);
	}
	else
	{
		try
		{
			// Load into memory
			SLOGD("Surface Database: Loading {}", usSurfaceIndex);

			// Only the number of frames per direction is used from the aux data,
			// so a palettised PNG with an "animation" section may replace the file
			// (docs/png-images.md).
			// Full colour PNGs where the colours of the animation do not depend on
			// the palette, or with a colour mask where they do.
			UINT16 fullColour = 0;
			switch (GetAnimationSurfaceColours(usSurfaceIndex))
			{
				case AnimationColours::Palette:    fullColour = IMAGE_NEEDS_PALETTE; break;
				case AnimationColours::FullColour: fullColour = 0;                   break;
				case AnimationColours::ColourMask: fullColour = IMAGE_COLOUR_MASK;   break;
			}
			AutoSGPImage hImage(CreateImage(a->Filename, IMAGE_ALLDATA | IMAGE_ANIMATION_METADATA | fullColour));
			// Characters are never outlined
			hImage->fFlags |= IMAGE_NO_OUTLINE;
			AutoSGPVObject hVObject(AddVideoObjectFromHImage(hImage.get()));

			// Get aux data
			if (hImage->uiAppDataSize != hVObject->SubregionCount() * sizeof(AuxObjectData))
			{
				throw std::runtime_error("Invalid # of animations given");
			}

			// Valid auxiliary data, so get # of frames from data
			AuxObjectData const* const pAuxData = (AuxObjectData const*)(UINT8 const*)hImage->pAppData;
			a->uiNumFramesPerDir = pAuxData->ubNumberOfFrames;
			if (a->ubFlags & ANIM_DATA_FLAG_NOFRAMES)
			{
				// a vehicle: one picture per direction, whatever the file's tool wrote
				// (8 in many 8 direction files), and as many directions as the file has
				a->uiNumFramesPerDir = 1;
				a->uiNumDirections   = VehicleSurfaceDirections(hVObject->SubregionCount(), a->uiNumDirections);
			}

			// get structure data if any
			const STRUCTURE_FILE_REF* const pStructureFileRef = InternalGetAnimationStructureRef(ID2SOLDIER(usSoldierID), usSurfaceIndex, usAnimState, TRUE);
			if (pStructureFileRef != NULL)
			{
				INT16 sStartFrame = 0;
				UINT16 const base = BaseAnimationSurface(usSurfaceIndex);
				if (base == RGMPRONE)
				{
					sStartFrame = 5;
				}
				else if (base >= QUEENMONSTERSTANDING && base <= QUEENMONSTERSWIPE)
				{
					sStartFrame = -1;
				}

				AddZStripInfoToVObject(hVObject.get(), pStructureFileRef, TRUE, sStartFrame);
			}

			// Set video object index
			a->hVideoObject = hVObject.release();

			LoadMuzzlePoints(usSurfaceIndex);

			// the turret drawn over this hull is loaded with it
			// (docs/tank-hull-and-turret-layers-plan.md)
			{
				UINT16 const turret = TankTurretSurface(usSurfaceIndex);
				if (turret != INVALID_ANIMATION_SURFACE && TurretLayerOn(usSurfaceIndex)) GetTankTurretObject(turret);
			}

			// Determine if we have a problem with #frames + directions ( ie mismatch )
			if (a->uiNumDirections * a->uiNumFramesPerDir != a->hVideoObject->SubregionCount())
			{
				SLOGW("Surface Database: Surface {} has #frames mismatch.", usSurfaceIndex);
			}
		}
		catch (...)
		{
			SLOGE("Could not load animation file: {}", a->Filename);
			throw;
		}
	}

	// Increment usage count only if history for soldier is not yet set
	if (gbAnimUsageHistory[usSurfaceIndex][usSoldierID] == 0)
	{
		SLOGD("Surface Database: Incrementing Usage {} ( Soldier {} )", usSurfaceIndex, usSoldierID);
		// Increment usage count
		++a->bUsageCount;
		// Set history for particular sodlier
		++gbAnimUsageHistory[usSurfaceIndex][usSoldierID];
	}
}


bool AnimationSurfaceLockedBySoldier(UINT16 const usSoldierID, UINT16 const usSurfaceIndex)
{
	return gbAnimUsageHistory[usSurfaceIndex][usSoldierID] > 0;
}


void UnLoadAnimationSurface(const UINT16 usSoldierID, const UINT16 usSurfaceIndex, AnimationSurfaceCacheType const* const releasing)
{
	// Decrement usage flag, only if this soldier has it currently tagged
	INT8* const in_use = &gbAnimUsageHistory[usSurfaceIndex][usSoldierID];
	if (*in_use <= 0)
	{
		// Return warning that we have not actually loaded the surface previously
		SLOGW("Surface Database: Soldier has tried to unlock surface that he has not locked.");
		return;
	}
	*in_use = 0; // Set history for particular sodlier

	SLOGD("Surface Database: Decrementing Usage {} ( Soldier {} )", usSurfaceIndex, usSoldierID);

	AnimationSurfaceType* const a         = &gAnimSurfaceDatabase[usSurfaceIndex];
	INT16*                const use_count = &a->bUsageCount;
	--*use_count;

	SLOGD("Surface Database: MercUsage: {}, Global Usage: {}", *in_use, *use_count);

	if (*use_count < 0) *use_count = 0;

	// The count can be out of step with the soldiers really using the surface
	// (any path that loads or gives back a surface for the wrong soldier): a
	// surface still shown by an active soldier, or in his cache, is never
	// unloaded -- without it his animation stops and he isn't drawn. Those
	// soldiers hold it again, and the count is theirs.
	if (*use_count == 0)
	{
		FOR_EACH_SOLDIER(s)
		{
			// not the soldier whose cache gives it back (being freed or bumped)
			if (s->ubID >= MAX_NUM_SOLDIERS || &s->AnimCache == releasing) continue;
			if (s->usAnimSurface != usSurfaceIndex && !s->AnimCache.has(usSurfaceIndex)) continue;
			INT8& held = gbAnimUsageHistory[usSurfaceIndex][s->ubID];
			if (held == 0)
			{
				held = 1;
				++*use_count;
			}
		}
		if (*use_count != 0)
		{
			SLOGD("Surface Database: Surface {} kept, {} soldiers still use it", usSurfaceIndex, *use_count);
		}
	}

	// Delete if count reched zero
	if (*use_count == 0)
	{
		SLOGD("Surface Database: Unloading Surface: {}", usSurfaceIndex);
		SGPVObject** const vo = &a->hVideoObject;
		CHECKV(*vo != NULL);
		DeleteVideoObject(*vo);
		*vo = NULL;
	}
}


void ClearAnimationSurfacesUsageHistory( UINT16 usSoldierID )
{
	UINT32 cnt;

	for( cnt = 0; cnt < NUM_ANIMATION_SURFACES; cnt++ )
	{
		gbAnimUsageHistory[ cnt ][ usSoldierID ] = 0;
	}
}


static void LoadAnimationProfiles(void)
try
{
	AutoSGPFile f(GCM->openGameResForReading(ANIMPROFILEFILENAME));

	f->read(&gubNumAnimProfiles, sizeof(gubNumAnimProfiles));

	ANIM_PROF* const aps = new ANIM_PROF[gubNumAnimProfiles]{};
	gpAnimProfiles = aps;

	for (INT32 profile_idx = 0; profile_idx < gubNumAnimProfiles; ++profile_idx)
	{
		ANIM_PROF* const ap = &aps[profile_idx];
		for (INT32 direction_idx = 0; direction_idx < 8; ++direction_idx)
		{
			ANIM_PROF_DIR* const apd = &ap->Dirs[direction_idx];

			f->read(&apd->ubNumTiles, sizeof(UINT8));
			ANIM_PROF_TILE* const apts = new ANIM_PROF_TILE[apd->ubNumTiles]{};
			apd->pTiles = apts;

			for (INT32 tile_idx = 0; tile_idx < apd->ubNumTiles; ++tile_idx)
			{
				ANIM_PROF_TILE* const apt = &apts[tile_idx];
				f->read(&apt->usTileFlags, sizeof(UINT16));
				f->read(&apt->bTileX,      sizeof(INT8));
				f->read(&apt->bTileY,      sizeof(INT8));
			}
		}
	}
}
catch (...)
{
	SLOGE("Problems initializing Animation Profiles");
	throw;
}


static void DeleteAnimationProfiles(void)
{
	INT32 iProfileCount, iDirectionCount;
	ANIM_PROF_DIR *pProfileDir;

	// Loop profiles
	for ( iProfileCount = 0; iProfileCount < gubNumAnimProfiles; iProfileCount++ )
	{
		// Loop directions
		for ( iDirectionCount = 0; iDirectionCount < 8; iDirectionCount++ )
		{
			// Get prodile direction pointer
			pProfileDir = &( gpAnimProfiles[ iProfileCount ].Dirs[ iDirectionCount ] );

			// Free tile
			delete[] pProfileDir->pTiles;

		}
	}

	// Free profile data!
	delete[] gpAnimProfiles;

}


void ZeroAnimSurfaceCounts( )
{
	INT32 cnt;

	for ( cnt = 0; cnt < NUM_ANIMATION_SURFACES; cnt++ )
	{
		gAnimSurfaceDatabase[ cnt ].bUsageCount   = 0;
		// a turret layer is loaded once, outside the usage counts, with its
		// flashes, offsets and muzzle points: it stays (forgetting it here, with
		// gTurretTried still set, left a loaded game's vehicles without turrets)
		if (gTurretTried[cnt]) continue;
		gAnimSurfaceDatabase[ cnt ].hVideoObject  = NULL;
	}

	for (auto& i : gbAnimUsageHistory)
	{
		std::fill(std::begin(i), std::end(i), 0);
	}
}


#ifdef WITH_UNITTESTS
#include "DefaultContentManagerUT.h"
#include "Items.h"
#include "gtest/gtest.h"

// docs/weapon-class-animations-plan.md, stage 1
using WeaponClassAnimations = DefaultContentManagerUT::BaseTest;

TEST_F(WeaponClassAnimations, choiceByWeaponClass)
{
	InitAnimationSurfacesPerBodytype();
	InitWeaponClassAnimationSurfaces({}, [](UINT16, char const*, UINT8) { return true; });
	EXPECT_EQ(NumWeaponClassAnimationSurfaces(), 0);

	SOLDIERTYPE s{};
	s.ubBodyType  = REGMALE;
	s.usAnimState = AIM_RIFLE_STAND;
	CreateItem(cm->getWeaponByName("MP5K")->getItemIndex(), 100, &s.inv[HANDPOS]);
	UINT16 const smgBase = DetermineSoldierAnimationSurface(&s, AIM_RIFLE_STAND);
	ASSERT_NE(smgBase, INVALID_ANIMATION_SURFACE);
	ASSERT_LT(smgBase, NUMANIMATIONSURFACETYPES);
	// a two-handed SMG: the long gun file
	SOLDIERTYPE t = s;
	CreateItem(cm->getWeaponByName("THOMPSON")->getItemIndex(), 100, &t.inv[HANDPOS]);
	ASSERT_TRUE(GCM->getItem(t.inv[HANDPOS].usItem)->isTwoHanded());
	UINT16 const longBase = DetermineSoldierAnimationSurface(&t, AIM_RIFLE_STAND);
	ASSERT_NE(longBase, smgBase);

	WeaponClassAnimationModel smg;
	smg.name        = "SMG";
	smg.weaponTypes = { GUN_SMG };
	smg.files       = {
		{ ST::string(gAnimSurfaceDatabase[smgBase].Filename).to_upper(), "anims/s_merc/test_smg.sti" },
		{ gAnimSurfaceDatabase[longBase].Filename, "anims/s_merc/test_long_smg.sti" },
		{ "anims/s_merc/s_cr_aim.sti", "anims/s_merc/test_unusable.sti" },
		{ "anims/no_such_file.sti", "anims/s_merc/test_other.sti" }
	};
	InitWeaponClassAnimationSurfaces({ smg }, [](UINT16, char const* const file, UINT8)
	{
		return ST::string(file) != "anims/s_merc/test_unusable.sti";
	});
	// two class surfaces: the base files are those of one built-in surface each,
	// the unusable file and the unknown base file give none (A5)
	ASSERT_EQ(NumWeaponClassAnimationSurfaces(), 2);
	UINT16 const smgSurface = NUMANIMATIONSURFACETYPES;
	AnimationSurfaceType const& a = gAnimSurfaceDatabase[smgSurface];
	EXPECT_STREQ(a.Filename, "anims/s_merc/test_smg.sti");
	EXPECT_EQ(a.bStructDataType, gAnimSurfaceDatabase[smgBase].bStructDataType);
	EXPECT_EQ(a.uiNumDirections, gAnimSurfaceDatabase[smgBase].uiNumDirections);
	EXPECT_EQ(a.bProfile, gAnimSurfaceDatabase[smgBase].bProfile);
	EXPECT_EQ(a.hVideoObject, nullptr);
	EXPECT_EQ(BaseAnimationSurface(smgSurface), smgBase);
	EXPECT_EQ(BaseAnimationSurface(smgBase), smgBase);
	EXPECT_EQ(GetAnimationSurfaceColours(smgSurface), GetAnimationSurfaceColours(smgBase));

	// the SMG gets the class file, in every state of the base file
	EXPECT_EQ(DetermineSoldierAnimationSurface(&s, AIM_RIFLE_STAND), smgSurface);
	EXPECT_EQ(WeaponClassAnimationSurface(smgBase, GUN_SMG), smgSurface);
	EXPECT_EQ(WeaponClassAnimationSurface(smgBase, GUN_RIFLE), smgBase);
	EXPECT_EQ(WeaponClassAnimationSurface(smgBase, NOT_GUN), smgBase);

	// a two-handed SMG keeps the long gun file, even with an SMG class file for
	// it (A10)
	EXPECT_EQ(DetermineSoldierAnimationSurface(&t, AIM_RIFLE_STAND), longBase);
	EXPECT_EQ(WeaponClassAnimationSurface(longBase, GUN_SMG), NUMANIMATIONSURFACETYPES + 1);

	// another weapon class (a rifle) keeps its file
	CreateItem(cm->getWeaponByName("SKS")->getItemIndex(), 100, &s.inv[HANDPOS]);
	EXPECT_LT(DetermineSoldierAnimationSurface(&s, AIM_RIFLE_STAND), NUMANIMATIONSURFACETYPES);

	// a new start forgets them
	InitWeaponClassAnimationSurfaces({}, [](UINT16, char const*, UINT8) { return true; });
	EXPECT_EQ(NumWeaponClassAnimationSurfaces(), 0);
	EXPECT_EQ(WeaponClassAnimationSurface(smgBase, GUN_SMG), smgBase);
	EXPECT_EQ(BaseAnimationSurface(smgSurface), smgSurface);
}

// a vehicle has no picture for the side step and the walk backwards: it reverses
// in the state of its move, else it would vanish
TEST_F(WeaponClassAnimations, reverseMovementState)
{
	InitAnimationSurfacesPerBodytype();
	InitWeaponClassAnimationSurfaces({}, [](UINT16, char const*, UINT8) { return true; });

	SOLDIERTYPE s{};
	s.bLife       = 100;
	s.usAnimState = STANDING;
	for (UINT8 const body : { TANK_NW, TANK_NE, HUMVEE })
	{
		s.ubBodyType = body;
		EXPECT_EQ(ReverseMovementState(s, WALKING, false), WALKING);
		EXPECT_EQ(ReverseMovementState(s, WALKING, true), WALKING);
	}

	s.ubBodyType = REGMALE;
	EXPECT_EQ(ReverseMovementState(s, WALKING, false), WALK_BACKWARDS);
	EXPECT_EQ(ReverseMovementState(s, WALKING, true), SIDE_STEP);
	s.usAnimState = CROUCHING;
	EXPECT_EQ(ReverseMovementState(s, SWATTING, false), SWAT_BACKWARDS);
}


// docs/rocket-launcher-animations-plan.md, stage 2
TEST_F(WeaponClassAnimations, rocketLauncher)
{
	InitAnimationSurfacesPerBodytype();
	InitWeaponClassAnimationSurfaces({}, [](UINT16, char const*, UINT8) { return true; });

	SOLDIERTYPE rifle{};
	rifle.ubBodyType = REGMALE;
	rifle.bLife      = 100;
	CreateItem(cm->getWeaponByName("SKS")->getItemIndex(), 100, &rifle.inv[HANDPOS]);
	SOLDIERTYPE empty = rifle;
	DeleteObj(&empty.inv[HANDPOS]);
	SOLDIERTYPE law = rifle;
	CreateItem(cm->getWeaponByName("ROCKET_LAUNCHER")->getItemIndex(), 100, &law.inv[HANDPOS]);

	UINT16 const rifleWalk = DetermineSoldierAnimationSurface(&rifle, WALKING);
	UINT16 const emptyWalk = DetermineSoldierAnimationSurface(&empty, WALKING);
	UINT16 const emptySwat = DetermineSoldierAnimationSurface(&empty, SWATTING);
	UINT16 const shot      = DetermineSoldierAnimationSurface(&law, SHOOT_ROCKET);
	ASSERT_NE(rifleWalk, emptyWalk);
	// no class file: the empty hands as before (D3)
	EXPECT_EQ(DetermineSoldierAnimationSurface(&law, WALKING), emptyWalk);

	WeaponClassAnimationModel c;
	c.name        = "LAW";
	c.weaponTypes = { GUN_LAW };
	c.files       = { { gAnimSurfaceDatabase[rifleWalk].Filename, "anims/s_merc/test_walk_law.sti" } };
	InitWeaponClassAnimationSurfaces({ c }, [](UINT16, char const*, UINT8) { return true; });
	ASSERT_EQ(NumWeaponClassAnimationSurfaces(), 1);
	// the launcher in the hands where the class has the rifle file's replacement
	EXPECT_EQ(DetermineSoldierAnimationSurface(&law, WALKING), NUMANIMATIONSURFACETYPES);
	// a state without one: the empty hands; the shot keeps its file
	EXPECT_EQ(DetermineSoldierAnimationSurface(&law, SWATTING), emptySwat);
	EXPECT_EQ(DetermineSoldierAnimationSurface(&law, SHOOT_ROCKET), shot);
	// the rifle and the empty hands are not of the class
	EXPECT_EQ(DetermineSoldierAnimationSurface(&rifle, WALKING), rifleWalk);
	EXPECT_EQ(DetermineSoldierAnimationSurface(&empty, WALKING), emptyWalk);

	InitWeaponClassAnimationSurfaces({}, [](UINT16, char const*, UINT8) { return true; });
}

// docs/dual-burst-simultaneous-plan.md: a class file with the pair frames
TEST_F(WeaponClassAnimations, dualBurstPairs)
{
	InitAnimationSurfacesPerBodytype();
	WeaponClassAnimationModel c;
	c.name        = "SMG";
	c.weaponTypes = { GUN_SMG, GUN_M_PISTOL };
	c.files       = { { "anims/s_merc/s_dblsht.sti", "anims/s_merc/test_dblsht_smg.sti" },
	                  { "anims/s_merc/s_n_shot.sti", "anims/s_merc/test_n_shot_smg.sti" } };
	c.extraFrames = { DUAL_BURST_PAIR_FRAMES, 0 };
	std::vector<UINT8> asked;
	InitWeaponClassAnimationSurfaces({ c }, [&](UINT16, char const*, UINT8 const extra)
	{
		asked.push_back(extra);
		return true;
	});
	EXPECT_EQ(asked, (std::vector<UINT8>{ DUAL_BURST_PAIR_FRAMES, 0 }));
	ASSERT_EQ(NumWeaponClassAnimationSurfaces(), 2);
	UINT16 const pairs = NUMANIMATIONSURFACETYPES;
	EXPECT_EQ(AnimationSurfaceExtraFrames(pairs), DUAL_BURST_PAIR_FRAMES);
	EXPECT_EQ(AnimationSurfaceExtraFrames(pairs + 1), 0);
	EXPECT_EQ(AnimationSurfaceExtraFrames(BaseAnimationSurface(pairs)), 0);

	SOLDIERTYPE s{};
	s.ubBodyType     = REGMALE;
	s.usAnimSurface  = pairs;
	CreateItem(cm->getWeaponByName("MP5K")->getItemIndex(), 100, &s.inv[HANDPOS]);
	CreateItem(cm->getWeaponByName("MP5K")->getItemIndex(), 100, &s.inv[SECONDHANDPOS]);
	// two SMGs with the pair frames loaded fire in pairs
	EXPECT_TRUE(DualBurstInPairs(s));
	// not without the pair frames
	SOLDIERTYPE t = s;
	t.usAnimSurface = BaseAnimationSurface(pairs);
	EXPECT_FALSE(DualBurstInPairs(t));
	// two machine pistols too, an SMG with a machine pistol not (D6)
	t = s;
	CreateItem(cm->getWeaponByName("GLOCK_18")->getItemIndex(), 100, &t.inv[SECONDHANDPOS]);
	EXPECT_FALSE(DualBurstInPairs(t));
	CreateItem(cm->getWeaponByName("GLOCK_18")->getItemIndex(), 100, &t.inv[HANDPOS]);
	EXPECT_TRUE(DualBurstInPairs(t));
	// no gun in the second hand
	DeleteObj(&t.inv[SECONDHANDPOS]);
	EXPECT_FALSE(DualBurstInPairs(t));

	InitWeaponClassAnimationSurfaces({}, [](UINT16, char const*, UINT8) { return true; });
	EXPECT_EQ(AnimationSurfaceExtraFrames(pairs), 0);
}

TEST_F(WeaponClassAnimations, gameData)
{
	// weapon-class-animations.json (A7): the classes and their weapon types
	auto const& classes = GCM->getWeaponClassAnimations();
	ASSERT_EQ(classes.size(), 8u);
	EXPECT_EQ(classes[0].name, "SMG");
	EXPECT_EQ(classes[0].weaponTypes, std::vector<uint8_t>{ GUN_SMG });
	EXPECT_EQ(classes[1].name, "M_PISTOL");
	EXPECT_EQ(classes[1].weaponTypes, std::vector<uint8_t>{ GUN_M_PISTOL });
	EXPECT_EQ(classes[2].weaponTypes, std::vector<uint8_t>{ GUN_SHOTGUN });
	EXPECT_EQ(classes[3].name, "RIFLE");
	EXPECT_EQ(classes[3].weaponTypes, std::vector<uint8_t>{ GUN_RIFLE });
	EXPECT_EQ(classes[4].weaponTypes, std::vector<uint8_t>{ GUN_SN_RIFLE });
	EXPECT_EQ(classes[5].weaponTypes, std::vector<uint8_t>{ GUN_LMG });
	EXPECT_EQ(classes[6].weaponTypes, std::vector<uint8_t>{ GUN_LAW });
	EXPECT_EQ(classes[7].name, "DUAL_BURST");
	EXPECT_TRUE(classes[7].fallback);
	EXPECT_EQ(classes[7].weaponTypes, (std::vector<uint8_t>{ GUN_SMG, GUN_M_PISTOL }));
	for (size_t i = 0; i != 7; ++i) EXPECT_FALSE(classes[i].fallback) << classes[i].name.c_str();
	// the dual shot files with the pair frames (docs/dual-burst-simultaneous-plan.md)
	for (auto const& c : { classes[0], classes[1], classes[7] })
	{
		size_t pairs = 0;
		for (size_t f = 0; f != c.files.size(); ++f)
		{
			if (c.extraFrames[f] == DUAL_BURST_PAIR_FRAMES) ++pairs;
		}
		EXPECT_EQ(pairs, 12u) << c.name.c_str();     // regular male, big male, female: 4 each
	}
	// every base file is a file of the game
	for (auto const& c : classes)
	{
		for (auto const& f : c.files)
		{
			bool found = false;
			for (UINT16 i = 0; i != NUMANIMATIONSURFACETYPES; ++i)
			{
				if (f.first.compare_i(gAnimSurfaceDatabase[i].Filename) == 0) found = true;
			}
			EXPECT_TRUE(found) << c.name.c_str() << " " << f.first.c_str();
		}
	}

	// the fallback class only where no normal class gives the file
	// (docs/dual-burst-simultaneous-plan.md D9, D10)
	UINT16 dual = NUMANIMATIONSURFACETYPES;
	for (UINT16 i = 0; i != NUMANIMATIONSURFACETYPES; ++i)
	{
		if (ST::string("anims/s_merc/s_dblsht.sti").compare_i(gAnimSurfaceDatabase[i].Filename) == 0) dual = i;
	}
	ASSERT_NE(dual, NUMANIMATIONSURFACETYPES);
	auto const usable = [](UINT16, char const*, UINT8) { return true; };
	auto const fileOf = [&](UINT8 const type) {
		return ST::string(gAnimSurfaceDatabase[WeaponClassAnimationSurface(dual, type)].Filename).to_lower().replace("\\", "/");
	};
	InitWeaponClassAnimationSurfaces(WeaponClassAnimationModel::enabledClasses(classes, true, {}), usable);
	EXPECT_EQ(fileOf(GUN_SMG), "anims/s_merc/s_dblsht_smg.sti");
	EXPECT_EQ(fileOf(GUN_M_PISTOL), "anims/s_merc/s_dblsht_mpistol.sti");
	InitWeaponClassAnimationSurfaces(WeaponClassAnimationModel::enabledClasses(classes, true, { { "SMG", false } }), usable);
	EXPECT_EQ(fileOf(GUN_SMG), "anims/s_merc/s_dblsht_mpistol.sti");
	EXPECT_EQ(AnimationSurfaceExtraFrames(WeaponClassAnimationSurface(dual, GUN_SMG)), DUAL_BURST_PAIR_FRAMES);
	InitWeaponClassAnimationSurfaces(WeaponClassAnimationModel::enabledClasses(classes, false, {}), usable);
	EXPECT_EQ(fileOf(GUN_SMG), "anims/s_merc/s_dblsht_mpistol.sti");
	EXPECT_EQ(fileOf(GUN_M_PISTOL), "anims/s_merc/s_dblsht_mpistol.sti");
	EXPECT_EQ(fileOf(GUN_RIFLE), "anims/s_merc/s_dblsht.sti");
	InitWeaponClassAnimationSurfaces(WeaponClassAnimationModel::enabledClasses(classes, false, { { "DUAL_BURST", false } }), usable);
	EXPECT_EQ(fileOf(GUN_SMG), "anims/s_merc/s_dblsht.sti");
	InitWeaponClassAnimationSurfaces({}, usable);
}

TEST(AnimationData, TankTurretFlashFrame)
{
	// docs/tank-flash-frame-durations-plan.md: no durations = the fixed 60 ms steps
	auto const fixed = [](UINT32) { return 60u; };
	EXPECT_EQ(TankTurretFlashFrame(40, 4, 0, fixed), 40);
	EXPECT_EQ(TankTurretFlashFrame(40, 4, 59, fixed), 40);
	EXPECT_EQ(TankTurretFlashFrame(40, 4, 60, fixed), 41);
	EXPECT_EQ(TankTurretFlashFrame(40, 4, 239, fixed), 43);
	EXPECT_EQ(TankTurretFlashFrame(40, 4, 240, fixed), -1);
	// one duration for all frames (frameDuration): 20 frames of 15 ms
	auto const even = [](UINT32) { return 15u; };
	EXPECT_EQ(TankTurretFlashFrame(20, 20, 14, even), 20);
	EXPECT_EQ(TankTurretFlashFrame(20, 20, 15, even), 21);
	EXPECT_EQ(TankTurretFlashFrame(20, 20, 299, even), 39);
	EXPECT_EQ(TankTurretFlashFrame(20, 20, 300, even), -1);
	// per frame (durations): 10, 30, 20 ms
	auto const own = [](UINT32 const i) { return i == 3 ? 10u : i == 4 ? 30u : 20u; };
	EXPECT_EQ(TankTurretFlashFrame(3, 3, 9, own), 3);
	EXPECT_EQ(TankTurretFlashFrame(3, 3, 10, own), 4);
	EXPECT_EQ(TankTurretFlashFrame(3, 3, 39, own), 4);
	EXPECT_EQ(TankTurretFlashFrame(3, 3, 40, own), 5);
	EXPECT_EQ(TankTurretFlashFrame(3, 3, 60, own), -1);
	// no frames
	EXPECT_EQ(TankTurretFlashFrame(0, 0, 0, fixed), -1);
}

TEST(AnimationData, TankRecoil)
{
	// docs/tank-recoil-plan.md: 3 px, 60 ms back, 40 ms held, 300 ms return
	EXPECT_DOUBLE_EQ(TankRecoilDistance(0, 3, 60, 40, 300), 0.0);
	EXPECT_NEAR(TankRecoilDistance(30, 3, 60, 40, 300), 2.25, 1e-9);   // eased out
	EXPECT_DOUBLE_EQ(TankRecoilDistance(60, 3, 60, 40, 300), 3.0);
	EXPECT_DOUBLE_EQ(TankRecoilDistance(99, 3, 60, 40, 300), 3.0);
	EXPECT_NEAR(TankRecoilDistance(250, 3, 60, 40, 300), 1.5, 1e-9);   // half way back
	EXPECT_DOUBLE_EQ(TankRecoilDistance(400, 3, 60, 40, 300), 0.0);
	EXPECT_DOUBLE_EQ(TankRecoilDistance(5000, 3, 60, 40, 300), 0.0);
	EXPECT_DOUBLE_EQ(TankRecoilDistance(60, 0, 60, 40, 300), 0.0);     // off
	EXPECT_DOUBLE_EQ(TankRecoilDistance(0, 3, 0, 0, 0), 0.0);          // no times: none
	EXPECT_DOUBLE_EQ(TankRecoilDistance(0, 3, 0, 40, 0), 3.0);         // at once, held ...
	EXPECT_DOUBLE_EQ(TankRecoilDistance(40, 3, 0, 40, 0), 0.0);        // ... then gone

	// away from the barrel: north (up right on the screen) -> down left
	INT16 dx, dy;
	TankRecoilScreenOffset(0, 3, dx, dy);
	EXPECT_LT(dx, 0); EXPECT_GT(dy, 0);
	TankRecoilScreenOffset(4, 3, dx, dy);   // north-east: right -> left
	EXPECT_EQ(dx, -3); EXPECT_EQ(dy, 0);
	TankRecoilScreenOffset(12, 3, dx, dy);  // south-east: down -> up
	EXPECT_EQ(dx, 0); EXPECT_EQ(dy, -3);
	TankRecoilScreenOffset(20, 10, dx, dy); // south-west: left -> right
	EXPECT_EQ(dx, 10); EXPECT_EQ(dy, 0);
	TankRecoilScreenOffset(28, 3, dx, dy);  // north-west: up -> down
	EXPECT_EQ(dx, 0); EXPECT_EQ(dy, 3);
	TankRecoilScreenOffset(4, 0, dx, dy);
	EXPECT_EQ(dx, 0); EXPECT_EQ(dy, 0);
	TankRecoilScreenOffset(4, -1, dx, dy);  // the bounce: toward the barrel
	EXPECT_EQ(dx, 1); EXPECT_EQ(dy, 0);
}

TEST(AnimationData, TankRecoilBounce)
{
	// docs/m1a2-abrams-pipeline-plan.md, stage G2: 60 back, 40 held, 300
	// return, then 150 ms past the rest place by bounce %
	EXPECT_DOUBLE_EQ(TankRecoilShare(80, 60, 40, 300, 30), 1.0);
	EXPECT_NEAR(TankRecoilShare(250, 60, 40, 300, 30), 0.5, 1e-9);
	EXPECT_DOUBLE_EQ(TankRecoilShare(400, 60, 40, 300, 0), 0.0);       // no bounce: as before
	EXPECT_NEAR(TankRecoilShare(400, 60, 40, 300, 30), 0.0, 1e-9);     // the bounce starts
	EXPECT_NEAR(TankRecoilShare(475, 60, 40, 300, 30), -0.3, 1e-9);    // its middle
	EXPECT_LT(TankRecoilShare(450, 60, 40, 300, 30), 0.0);
	EXPECT_DOUBLE_EQ(TankRecoilShare(550, 60, 40, 300, 30), 0.0);      // over
	EXPECT_DOUBLE_EQ(TankRecoilShare(5000, 60, 40, 300, 30), 0.0);
	EXPECT_NEAR(TankRecoilDistance(475, 2, 60, 40, 300, 30), -0.6, 1e-9);
	EXPECT_DOUBLE_EQ(TankRecoilDistance(475, 0, 60, 40, 300, 30), 0.0); // off
}

TEST(AnimationData, VehicleSurfaceDirections)
{
	EXPECT_EQ(VehicleSurfaceDirections(8, 32), 8u);
	EXPECT_EQ(VehicleSurfaceDirections(32, 8), 32u);
	EXPECT_EQ(VehicleSurfaceDirections(88, 32), 32u);
	EXPECT_EQ(VehicleSurfaceDirections(1, 8), 8u);
}

// docs/m1025-separate-vehicle-plan.md M-2: the classic Hummer's footprint HMMV,
// the M1025's own 7 x 3 (docs/hummer-3d-pipeline-plan.md H-B2)
TEST(AnimationData, HummerStructure)
{
	EXPECT_STREQ(gAnimStructureDatabase[HUMVEE][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/HMMV.JSD");
	EXPECT_STREQ(gAnimStructureDatabase[ELDORADO][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/HMMV.JSD");
	EXPECT_STREQ(gAnimStructureDatabase[M1025][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/M1025.JSD");
	EXPECT_TRUE(IsHummerBody(HUMVEE));
	EXPECT_STREQ(gAnimStructureDatabase[TIGR_M][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/TIGR.JSD");
	EXPECT_TRUE(IsHummerBody(M1025));
	EXPECT_TRUE(IsHummerBody(TIGR_M));
	EXPECT_FALSE(IsHummerBody(ELDORADO));
	EXPECT_STREQ(gAnimStructureDatabase[M923A2][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/M923.JSD");
	EXPECT_FALSE(IsHummerBody(M923A2)); // no Hummer's roles, but a 3D model
	EXPECT_FALSE(IsModelCarBody(M923A2));
	EXPECT_TRUE(IsModelVehicleBody(M923A2));
	EXPECT_STREQ(gAnimStructureDatabase[URAL4320][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/URAL.JSD");
	EXPECT_FALSE(IsHummerBody(URAL4320));
	EXPECT_FALSE(IsModelCarBody(URAL4320));
	EXPECT_TRUE(IsModelVehicleBody(URAL4320));
	EXPECT_TRUE(IsModelTruckBody(M923A2));
	EXPECT_TRUE(IsModelTruckBody(URAL4320));
	EXPECT_FALSE(IsModelTruckBody(ICECREAMTRUCK));
	EXPECT_FALSE(IsModelTruckBody(TIGR_M));
	EXPECT_STREQ(gAnimStructureDatabase[AH64D][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/AH64.JSD");
	EXPECT_TRUE(IsModelHelicopterBody(AH64D));
	EXPECT_TRUE(IsModelVehicleBody(AH64D));
	EXPECT_FALSE(IsHummerBody(AH64D));
	EXPECT_FALSE(IsModelCarBody(AH64D));
	EXPECT_FALSE(IsModelTruckBody(AH64D));
	EXPECT_STREQ(gAnimStructureDatabase[MI24V][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/MI24.JSD");
	EXPECT_TRUE(IsModelHelicopterBody(MI24V));
	EXPECT_TRUE(IsModelVehicleBody(MI24V));
	EXPECT_FALSE(IsHummerBody(MI24V));
	EXPECT_STREQ(gAnimStructureDatabase[MH47E][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/MH47.JSD");
	EXPECT_TRUE(IsModelHelicopterBody(MH47E));
	EXPECT_TRUE(IsModelVehicleBody(MH47E));
	EXPECT_FALSE(IsHummerBody(MH47E));
	EXPECT_STREQ(gAnimStructureDatabase[MI26][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/MI26.JSD");
	EXPECT_TRUE(IsModelHelicopterBody(MI26));
	EXPECT_TRUE(IsModelVehicleBody(MI26));
	EXPECT_FALSE(IsHummerBody(MI26));
	EXPECT_STREQ(gAnimStructureDatabase[SU24M][S_STRUCT].Filename, ANIMSDIR "/STRUCTDATA/SU24.JSD");
	EXPECT_TRUE(IsModelHelicopterBody(SU24M));
	EXPECT_TRUE(IsModelAeroplaneBody(SU24M));
	EXPECT_FALSE(IsModelAeroplaneBody(MI26));
	EXPECT_FALSE(IsModelHelicopterBody(HELICOPTERBODY)); // Skyrider's
	EXPECT_FALSE(IsModelHelicopterBody(URAL4320));
	EXPECT_TRUE(IsModelVehicleBody(M1025));
	EXPECT_TRUE(IsModelVehicleBody(TIGR_M));
	EXPECT_FALSE(IsModelVehicleBody(HUMVEE));
}

// docs/m1025-separate-vehicle-plan.md M-2: the M1025's own files, its turret
// layer; its wreck's 8 direction picture (docs/hummer-wreck-plan.md)
TEST(AnimationData, M1025Files)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[HUMVEE_BASIC].Filename, ANIMSDIR "/vehicles/hummer2.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[M1025_BASIC].Filename, ANIMSDIR "/vehicles/m1025.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[M1025_TURRET].Filename, ANIMSDIR "/vehicles/m1025_tur.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[M1025_DIE].Filename, ANIMSDIR "/corpses/m1025_wreck.sti");
	EXPECT_EQ(gAnimSurfaceDatabase[M1025_BASIC].uiNumDirections, 32u);
	EXPECT_EQ(gAnimSurfaceDatabase[M1025_DIE].uiNumDirections, 8u);
	EXPECT_EQ(TankTurretSurface(M1025_BASIC), M1025_TURRET);
	EXPECT_EQ(TankTurretSurface(HUMVEE_BASIC), HUMVEE_TURRET);
	for (UINT16 const surface : { M1025_BASIC, M1025_TURRET, M1025_DIE })
	{
		EXPECT_EQ(GetAnimationSurfaceColours(surface), AnimationColours::FullColour);
	}
	SOLDIERTYPE s{};
	s.ubBodyType = HUMVEE;
	EXPECT_FALSE(IsModelVehicle(s));
	s.ubBodyType = M1025;
	EXPECT_TRUE(IsModelVehicle(s));
	EXPECT_EQ(CorpseBrightness(HUMMER_DEAD), 1.0);
}

// docs/tigr-m-pipeline-plan.md E1: the Tigr-M, its own hull and turret layer
TEST(AnimationData, TigrFiles)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[TIGR_BASIC].Filename, ANIMSDIR "/vehicles/tigr.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[TIGR_TURRET].Filename, ANIMSDIR "/vehicles/tigr_tur.sti");
	EXPECT_EQ(TankTurretSurface(TIGR_BASIC), TIGR_TURRET);
	EXPECT_EQ(BodyTurretSurface(TIGR_M), TIGR_TURRET);
	EXPECT_EQ(BodyHullSurface(TIGR_M), TIGR_BASIC);
	// E2: its wreck, 8 directions
	EXPECT_STREQ(gAnimSurfaceDatabase[TIGR_DIE].Filename, ANIMSDIR "/corpses/tigr_wreck.sti");
	EXPECT_STREQ(CorpseFileName(TIGR_DEAD), ANIMSDIR "/corpses/tigr_wreck.sti");
	EXPECT_EQ(gAnimSurfaceDatabase[TIGR_DIE].uiNumDirections, 8u);
	EXPECT_EQ(GetAnimationSurfaceColours(TIGR_DIE), AnimationColours::FullColour);
	EXPECT_TRUE(IsModelWreck(TIGR_DEAD));
	for (UINT16 const surface : { TIGR_BASIC, TIGR_TURRET })
	{
		EXPECT_EQ(gAnimSurfaceDatabase[surface].uiNumDirections, 32u);
		EXPECT_EQ(GetAnimationSurfaceColours(surface), AnimationColours::FullColour);
	}
	SOLDIERTYPE s{};
	s.ubBodyType = TIGR_M;
	EXPECT_TRUE(IsModelVehicle(s));
}

// docs/ah-64d-apache-pipeline-plan.md, G8: its own wreck, 8 directions
TEST(AnimationData, HelicopterWreck)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[AH64_DIE].Filename, ANIMSDIR "/corpses/ah64_wreck.sti");
	EXPECT_STREQ(CorpseFileName(AH64_DEAD), ANIMSDIR "/corpses/ah64_wreck.sti");
	EXPECT_EQ(gAnimSurfaceDatabase[AH64_DIE].uiNumDirections, 8u);
	EXPECT_EQ(GetAnimationSurfaceColours(AH64_DIE), AnimationColours::FullColour);
	EXPECT_TRUE(IsModelWreck(AH64_DEAD));
	// the Mi-24V: its own, too (docs/mi-24v-hind-e-pipeline-plan.md, G4)
	EXPECT_STREQ(CorpseFileName(MI24_DEAD), ANIMSDIR "/corpses/mi24_wreck.sti");
	EXPECT_STREQ(CorpseFileName(MI24_DEAD), gAnimSurfaceDatabase[MI24_DIE].Filename);
	EXPECT_EQ(gAnimSurfaceDatabase[MI24_DIE].uiNumDirections, 8u);
	EXPECT_EQ(GetAnimationSurfaceColours(MI24_DIE), AnimationColours::FullColour);
	EXPECT_TRUE(IsModelWreck(MI24_DEAD));
	// the MH-47E: its own, too (docs/mh-47e-chinook-pipeline-plan.md, G5)
	EXPECT_STREQ(CorpseFileName(MH47_DEAD), ANIMSDIR "/corpses/mh47_wreck.sti");
	EXPECT_STREQ(CorpseFileName(MH47_DEAD), gAnimSurfaceDatabase[MH47_DIE].Filename);
	EXPECT_EQ(gAnimSurfaceDatabase[MH47_DIE].uiNumDirections, 8u);
	EXPECT_EQ(GetAnimationSurfaceColours(MH47_DIE), AnimationColours::FullColour);
	EXPECT_TRUE(IsModelWreck(MH47_DEAD));
	// the Mi-26: its own, too (docs/mi-26-halo-pipeline-plan.md, G3)
	EXPECT_STREQ(CorpseFileName(MI26_DEAD), ANIMSDIR "/corpses/mi26_wreck.sti");
	EXPECT_STREQ(CorpseFileName(MI26_DEAD), gAnimSurfaceDatabase[MI26_DIE].Filename);
	EXPECT_EQ(gAnimSurfaceDatabase[MI26_DIE].uiNumDirections, 8u);
	EXPECT_EQ(GetAnimationSurfaceColours(MI26_DIE), AnimationColours::FullColour);
	EXPECT_TRUE(IsModelWreck(MI26_DEAD));
	// the Su-24M: its own, too (docs/su-24m-fencer-pipeline-plan.md, G6)
	EXPECT_STREQ(CorpseFileName(SU24_DEAD), ANIMSDIR "/corpses/su24_wreck.sti");
	EXPECT_STREQ(CorpseFileName(SU24_DEAD), gAnimSurfaceDatabase[SU24_DIE].Filename);
	EXPECT_EQ(gAnimSurfaceDatabase[SU24_DIE].uiNumDirections, 8u);
	EXPECT_EQ(GetAnimationSurfaceColours(SU24_DIE), AnimationColours::FullColour);
	EXPECT_TRUE(IsModelWreck(SU24_DEAD));
}


// docs/ural-4320-pipeline-plan.md E1: the second truck, as the M923A2
TEST(AnimationData, UralFiles)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[URAL_BASIC].Filename, ANIMSDIR "/vehicles/ural.sti");
	EXPECT_EQ(gAnimSurfaceDatabase[URAL_BASIC].uiNumDirections, 32u);
	EXPECT_EQ(GetAnimationSurfaceColours(URAL_BASIC), AnimationColours::FullColour);
	EXPECT_EQ(BodyHullSurface(URAL4320), URAL_BASIC);
	// E2: its wreck, 8 directions
	EXPECT_STREQ(gAnimSurfaceDatabase[URAL_DIE].Filename, ANIMSDIR "/corpses/ural_wreck.sti");
	EXPECT_STREQ(CorpseFileName(URAL_DEAD), ANIMSDIR "/corpses/ural_wreck.sti");
	EXPECT_EQ(gAnimSurfaceDatabase[URAL_DIE].uiNumDirections, 8u);
	EXPECT_EQ(GetAnimationSurfaceColours(URAL_DIE), AnimationColours::FullColour);
	EXPECT_TRUE(IsModelWreck(URAL_DEAD));
	EXPECT_EQ(BodyTurretSurface(URAL4320), INVALID_ANIMATION_SURFACE);
	EXPECT_TRUE(IsTurretlessHull(URAL_BASIC));
	SOLDIERTYPE s{};
	s.ubBodyType = URAL4320;
	EXPECT_TRUE(IsModelVehicle(s));
	EXPECT_FALSE(HasVehicleTurret(s));
	EXPECT_EQ(VehicleTurretSurface(s, URAL_BASIC), INVALID_ANIMATION_SURFACE);
}

// docs/ah-64d-apache-pipeline-plan.md G1: the helicopter, its hull and the gun under its nose
TEST(AnimationData, Ah64Files)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[AH64_BASIC].Filename, ANIMSDIR "/vehicles/ah64.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[AH64_GUN].Filename, ANIMSDIR "/vehicles/ah64_gun.sti");
	for (UINT16 const surface : { AH64_BASIC, AH64_GUN })
	{
		EXPECT_EQ(gAnimSurfaceDatabase[surface].uiNumDirections, 32u);
		EXPECT_EQ(GetAnimationSurfaceColours(surface), AnimationColours::FullColour);
	}
	EXPECT_EQ(BodyHullSurface(AH64D), AH64_BASIC);
	EXPECT_EQ(BodyTurretSurface(AH64D), AH64_GUN);
	EXPECT_EQ(TankTurretSurface(AH64_BASIC), AH64_GUN);
	EXPECT_FALSE(IsTurretlessHull(AH64_BASIC));
	SOLDIERTYPE s{};
	s.ubBodyType = AH64D;
	EXPECT_TRUE(IsModelVehicle(s));
	// without a gun ("gunItem", G5) the hull's way
	EXPECT_FALSE(HasVehicleTurret(s));
	EXPECT_EQ(VehicleTurretSurface(s, AH64_BASIC), AH64_GUN);
	s.ubHiResDirection = 9;
	EXPECT_EQ(VehicleTurretDirection(s), 9);
	// the layers by the hull's name, in the order of HelicopterLayer
	char const* const files[] = { "_mro", "_mrs", "_tro", "_trs", "_msl", "_air", "_dor", "_pyl", "_rro", "_rrs", "_rmp", "_rmh", "_rop", "_rmx", "_cld", "_cln", "_wpn", "_wps", "_noz" };
	ASSERT_EQ(std::size(files), size_t(HelicopterLayer::NUM));
	for (size_t i = 0; i != size_t(HelicopterLayer::NUM); ++i)
	{
		EXPECT_STREQ(gHelicopterLayerFiles[i].suffix, files[i]);
		EXPECT_EQ(gHelicopterLayerFiles[i].file_name("anims/vehicles/ah64.sti"), ST::format("anims/vehicles/ah64{}.sti", files[i]));
	}
	EXPECT_EQ(GetHelicopterLayer(INVALID_ANIMATION_SURFACE, HelicopterLayer::ROTOR), nullptr);
	EXPECT_EQ(GetRotorShadowMask(NULL, 0), nullptr);
}

// docs/mi-24v-hind-e-pipeline-plan.md G1: the second helicopter, as the AH-64D
TEST(AnimationData, Mi24Files)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[MI24_BASIC].Filename, ANIMSDIR "/vehicles/mi24.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[MI24_GUN].Filename, ANIMSDIR "/vehicles/mi24_gun.sti");
	for (UINT16 const surface : { MI24_BASIC, MI24_GUN })
	{
		EXPECT_EQ(gAnimSurfaceDatabase[surface].uiNumDirections, 32u);
		EXPECT_EQ(GetAnimationSurfaceColours(surface), AnimationColours::FullColour);
	}
	EXPECT_EQ(BodyHullSurface(MI24V), MI24_BASIC);
	EXPECT_EQ(BodyTurretSurface(MI24V), MI24_GUN);
	EXPECT_EQ(TankTurretSurface(MI24_BASIC), MI24_GUN);
	EXPECT_FALSE(IsTurretlessHull(MI24_BASIC));
	SOLDIERTYPE s{};
	s.ubBodyType = MI24V;
	EXPECT_TRUE(IsModelVehicle(s));
	EXPECT_EQ(VehicleTurretSurface(s, MI24_BASIC), MI24_GUN);
}

// docs/mh-47e-chinook-pipeline-plan.md G1: no gun under its nose, one in a window of each side
TEST(AnimationData, Mh47Files)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[MH47_BASIC].Filename, ANIMSDIR "/vehicles/mh47.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[MH47_GUN_L].Filename, ANIMSDIR "/vehicles/mh47_gun_l.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[MH47_GUN_R].Filename, ANIMSDIR "/vehicles/mh47_gun_r.sti");
	for (UINT16 const surface : { MH47_BASIC, MH47_GUN_L, MH47_GUN_R })
	{
		EXPECT_EQ(gAnimSurfaceDatabase[surface].uiNumDirections, 32u);
		EXPECT_EQ(GetAnimationSurfaceColours(surface), AnimationColours::FullColour);
	}
	EXPECT_EQ(BodyHullSurface(MH47E), MH47_BASIC);
	EXPECT_EQ(BodyTurretSurface(MH47E), INVALID_ANIMATION_SURFACE);
	EXPECT_TRUE(IsTurretlessHull(MH47_BASIC));
	EXPECT_EQ(HelicopterSideGunSurface(MH47_BASIC, false), MH47_GUN_L);
	EXPECT_EQ(HelicopterSideGunSurface(MH47_BASIC, true), MH47_GUN_R);
	EXPECT_EQ(HelicopterSideGunSurface(MI24_BASIC, true), INVALID_ANIMATION_SURFACE);
	EXPECT_TRUE(IsHelicopterGunSurface(MH47_GUN_L));
	EXPECT_TRUE(IsHelicopterGunSurface(MH47_GUN_R));
	SOLDIERTYPE s{};
	s.ubBodyType = MH47E;
	EXPECT_TRUE(IsModelVehicle(s));
	EXPECT_FALSE(HasVehicleTurret(s));
	EXPECT_EQ(VehicleTurretSurface(s, MH47_BASIC), INVALID_ANIMATION_SURFACE);
}

// docs/mi-26-halo-pipeline-plan.md G1: no gun at all
TEST(AnimationData, Mi26Files)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[MI26_BASIC].Filename, ANIMSDIR "/vehicles/mi26.sti");
	EXPECT_EQ(gAnimSurfaceDatabase[MI26_BASIC].uiNumDirections, 32u);
	EXPECT_EQ(GetAnimationSurfaceColours(MI26_BASIC), AnimationColours::FullColour);
	EXPECT_EQ(BodyHullSurface(MI26), MI26_BASIC);
	EXPECT_EQ(BodyTurretSurface(MI26), INVALID_ANIMATION_SURFACE);
	EXPECT_TRUE(IsTurretlessHull(MI26_BASIC));
	EXPECT_STREQ(gAnimSurfaceDatabase[SU24_BASIC].Filename, ANIMSDIR "/vehicles/su24.sti");
	EXPECT_EQ(BodyHullSurface(SU24M), SU24_BASIC);
	EXPECT_TRUE(IsTurretlessHull(SU24_BASIC));
	for (bool const right : { false, true }) EXPECT_EQ(HelicopterSideGunSurface(MI26_BASIC, right), INVALID_ANIMATION_SURFACE);
	SOLDIERTYPE s{};
	s.ubBodyType = MI26;
	EXPECT_TRUE(IsModelVehicle(s));
	EXPECT_FALSE(HasVehicleTurret(s));
	EXPECT_EQ(VehicleTurretSurface(s, MI26_BASIC), INVALID_ANIMATION_SURFACE);
	// its pictures are up to 1175 pixels wide: a frame of the widest allowed one fits the z-strips
	EXPECT_LE(MAX_TANK_LAYER_FRAME_WIDTH / 20 + 2, lengthof(ZStripInfo::pbZChange));
	EXPECT_GE(MAX_TANK_LAYER_FRAME_WIDTH, 1175);
}

// docs/m923a2-pipeline-plan.md E1: the truck, a hull with its own layers and no turret
TEST(AnimationData, M923Files)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[M923_BASIC].Filename, ANIMSDIR "/vehicles/m923.sti");
	EXPECT_EQ(gAnimSurfaceDatabase[M923_BASIC].uiNumDirections, 32u);
	EXPECT_EQ(GetAnimationSurfaceColours(M923_BASIC), AnimationColours::FullColour);
	EXPECT_EQ(BodyHullSurface(M923A2), M923_BASIC);
	// E3: its wreck, 8 directions
	EXPECT_STREQ(gAnimSurfaceDatabase[M923_DIE].Filename, ANIMSDIR "/corpses/m923_wreck.sti");
	EXPECT_STREQ(CorpseFileName(M923_DEAD), ANIMSDIR "/corpses/m923_wreck.sti");
	EXPECT_EQ(gAnimSurfaceDatabase[M923_DIE].uiNumDirections, 8u);
	EXPECT_EQ(GetAnimationSurfaceColours(M923_DIE), AnimationColours::FullColour);
	EXPECT_TRUE(IsModelWreck(M923_DEAD));
	EXPECT_EQ(BodyTurretSurface(M923A2), INVALID_ANIMATION_SURFACE);
	EXPECT_EQ(TankTurretSurface(M923_BASIC), INVALID_ANIMATION_SURFACE);
	EXPECT_TRUE(IsTurretlessHull(M923_BASIC));
	// the vehicles with a turret, and those without any layer, are drawn as before
	for (UINT16 const surface : std::initializer_list<UINT16>{ TANKPL_READY, TANKPL6_READY, HUMVEE_BASIC, M1025_BASIC, TIGR_BASIC,
		TIGR_TURRET, TANKNE_READY, ICECREAMTRUCK_BASIC, CHOPPER_M_BASIC, AH64_BASIC, INVALID_ANIMATION_SURFACE })
	{
		EXPECT_FALSE(IsTurretlessHull(surface));
	}
	SOLDIERTYPE s{};
	s.ubBodyType = M923A2;
	EXPECT_TRUE(IsModelVehicle(s));
	EXPECT_FALSE(HasVehicleTurret(s));
	EXPECT_EQ(VehicleTurretSurface(s, M923_BASIC), INVALID_ANIMATION_SURFACE);
}

// docs/tank-wrecks-plan.md: the new tanks' wrecks, their dying pictures and corpses
TEST(AnimationData, TankWrecks)
{
	EXPECT_STREQ(gAnimSurfaceDatabase[T55_DIE].Filename, ANIMSDIR "/corpses/t55_wreck.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[M1A2_DIE].Filename, ANIMSDIR "/corpses/m1a2_wreck.sti");
	EXPECT_STREQ(gAnimSurfaceDatabase[T90_DIE].Filename, ANIMSDIR "/corpses/t90_wreck.sti");
	for (UINT16 const surface : { T55_DIE, M1A2_DIE, T90_DIE, M109_DIE, MSTA_DIE })
	{
		EXPECT_EQ(gAnimSurfaceDatabase[surface].uiNumDirections, 8u);
		EXPECT_EQ(GetAnimationSurfaceColours(surface), AnimationColours::FullColour);
	}
	EXPECT_EQ(TankWreckCorpse(TANK_PLAYER), T55_DEAD);
	EXPECT_EQ(TankWreckCorpse(TANK_PLAYER2), NO_CORPSE);
	EXPECT_EQ(TankWreckCorpse(TANK_PLAYER3), M1A2_DEAD);
	EXPECT_EQ(TankWreckCorpse(TANK_PLAYER4), T90_DEAD);
	EXPECT_EQ(TankWreckCorpse(TANK_PLAYER5), M109_DEAD);
	EXPECT_EQ(TankWreckCorpse(TANK_PLAYER6), MSTA_DEAD);
	EXPECT_EQ(TankWreckDieSurface(TANK_PLAYER), T55_DIE);
	EXPECT_EQ(TankWreckDieSurface(TANK_PLAYER2), INVALID_ANIMATION_SURFACE);
	EXPECT_EQ(TankWreckDieSurface(TANK_PLAYER3), M1A2_DIE);
	EXPECT_EQ(TankWreckDieSurface(TANK_PLAYER4), T90_DIE);
	EXPECT_EQ(TankWreckDieSurface(TANK_PLAYER5), M109_DIE);
	EXPECT_EQ(TankWreckDieSurface(TANK_PLAYER6), MSTA_DIE);
	for (UINT8 const c : { M1025_DEAD, T55_DEAD, M1A2_DEAD, T90_DEAD, M109_DEAD, MSTA_DEAD }) EXPECT_TRUE(IsModelWreck(c));
	for (UINT8 const c : { TANK1_DEAD, TANK2_DEAD, HUMMER_DEAD, HELI_DEAD }) EXPECT_FALSE(IsModelWreck(c));
	EXPECT_STREQ(CorpseFileName(T55_DEAD), ANIMSDIR "/corpses/t55_wreck.sti");
	EXPECT_STREQ(CorpseFileName(M1A2_DEAD), ANIMSDIR "/corpses/m1a2_wreck.sti");
	EXPECT_STREQ(CorpseFileName(T90_DEAD), ANIMSDIR "/corpses/t90_wreck.sti");
	EXPECT_STREQ(CorpseFileName(M109_DEAD), ANIMSDIR "/corpses/m109_wreck.sti");
	EXPECT_STREQ(CorpseFileName(MSTA_DEAD), ANIMSDIR "/corpses/2s19_wreck.sti");

	// a look with a wreck: the body dies as it and leaves its corpse; without one, the classic wreck
	TankLook look{};
	look.body   = TANK_PLAYER3;
	look.layers = true;
	SetTankWreck(TANK_PLAYER3, &look);
	EXPECT_EQ(gubAnimSurfaceCorpseID[TANK_PLAYER3][STANDING], TANK2_DEAD);
	look.wreck = ANIMSDIR "/corpses/m1a2_wreck_brown.sti";
	SetTankWreck(TANK_PLAYER3, &look);
	EXPECT_EQ(BodyAnimSurface(TANK_PLAYER3, VEHICLE_DIE), M1A2_DIE);
	EXPECT_EQ(gubAnimSurfaceCorpseID[TANK_PLAYER3][STANDING], M1A2_DEAD);
	EXPECT_STREQ(gAnimSurfaceDatabase[M1A2_DIE].Filename, ANIMSDIR "/corpses/m1a2_wreck_brown.sti");
	EXPECT_STREQ(CorpseFileName(M1A2_DEAD), ANIMSDIR "/corpses/m1a2_wreck_brown.sti");
	// back as shipped
	look.wreck = ANIMSDIR "/corpses/m1a2_wreck.sti";
	SetTankWreck(TANK_PLAYER3, &look);
	InitAnimationSurfacesPerBodytype();
	EXPECT_EQ(gubAnimSurfaceCorpseID[TANK_PLAYER3][STANDING], TANK2_DEAD);
	EXPECT_EQ(CorpseBrightness(TANK2_DEAD), 1.0);
	// M-3: both Hummers' rules (turret, roles, panel) by their type
	EXPECT_TRUE(IsHummerVehicleType(HUMMER));
	EXPECT_TRUE(IsHummerVehicleType(M1025_CAR));
	EXPECT_TRUE(IsHummerVehicleType(TIGR_CAR));
	EXPECT_FALSE(IsModelCarType(HUMMER));
	EXPECT_FALSE(IsHummerVehicleType(JEEP_CAR));
	EXPECT_FALSE(IsHummerVehicleType(M923_CAR));
	EXPECT_FALSE(IsModelCarType(M923_CAR));
	EXPECT_TRUE(IsModelVehicleType(M923_CAR));
	EXPECT_FALSE(IsHummerVehicleType(URAL_CAR));
	EXPECT_FALSE(IsModelCarType(URAL_CAR));
	EXPECT_TRUE(IsModelVehicleType(URAL_CAR));
	EXPECT_TRUE(IsModelTruckType(M923_CAR));
	EXPECT_TRUE(IsModelTruckType(URAL_CAR));
	EXPECT_FALSE(IsModelTruckType(ICE_CREAM_TRUCK));
	EXPECT_TRUE(IsModelVehicleType(TIGR_CAR));
	EXPECT_FALSE(IsModelVehicleType(ICE_CREAM_TRUCK));
	EXPECT_TRUE(IsModelHelicopterType(AH64_HELI));
	EXPECT_TRUE(IsModelVehicleType(AH64_HELI));
	EXPECT_TRUE(IsModelHelicopterType(MI24_HELI));
	EXPECT_TRUE(IsModelVehicleType(MI24_HELI));
	EXPECT_FALSE(IsHummerVehicleType(MI24_HELI));
	EXPECT_TRUE(IsModelHelicopterType(MH47_HELI));
	EXPECT_TRUE(IsModelVehicleType(MH47_HELI));
	EXPECT_FALSE(IsHummerVehicleType(MH47_HELI));
	EXPECT_TRUE(IsModelHelicopterType(MI26_HELI));
	EXPECT_TRUE(IsModelVehicleType(MI26_HELI));
	EXPECT_FALSE(IsHummerVehicleType(MI26_HELI));
	EXPECT_TRUE(IsModelAeroplaneType(SU24_PLANE));
	EXPECT_TRUE(IsModelVehicleType(SU24_PLANE));
	EXPECT_FALSE(IsModelAeroplaneType(MI26_HELI));
	EXPECT_FALSE(IsModelHelicopterType(HELICOPTER)); // Skyrider's
	EXPECT_FALSE(IsHummerVehicleType(AH64_HELI));
	EXPECT_FALSE(IsModelCarType(AH64_HELI));
	EXPECT_FALSE(IsModelTruckType(AH64_HELI));
}

#endif


#ifdef WITH_UNITTESTS
// docs/bullet-muzzle-start-plan.md
TEST(BulletMuzzle, muzzleFile)
{
	EXPECT_EQ(MuzzleFileName("anims/s_merc/s_n_shot_smg.sti"), "anims/s_merc/s_n_shot_smg.muzzle.json");
	EXPECT_EQ(MuzzleFileName("ANIMS/S_MERC/S_N_SHOT.STI"), "ANIMS/S_MERC/S_N_SHOT.muzzle.json");

	auto const points = ParseMuzzlePoints(R"({ "framesPerDirection": 2,
		"muzzle": [ [1, -2], null, [-30, 40], [0, 0] ] })", 2, 4);
	ASSERT_EQ(points.size(), 4u);
	EXPECT_TRUE(points[0].valid);
	EXPECT_EQ(points[0].x, 1);
	EXPECT_EQ(points[0].y, -2);
	EXPECT_FALSE(points[1].valid);
	EXPECT_EQ(points[2].x, -30);

	EXPECT_THROW(ParseMuzzlePoints(R"({ "framesPerDirection": 3, "muzzle": [ [1, 2], [1, 2] ] })", 2, 2), std::runtime_error);
	EXPECT_THROW(ParseMuzzlePoints(R"({ "framesPerDirection": 2, "muzzle": [ [1, 2] ] })", 2, 2), std::runtime_error);
	EXPECT_THROW(ParseMuzzlePoints(R"({ "framesPerDirection": 1, "muzzle": [ [1] ] })", 1, 1), std::runtime_error);
	EXPECT_THROW(ParseMuzzlePoints(R"({ "framesPerDirection": 1, "muzzle": [ [5000, 1] ] })", 1, 1), std::runtime_error);

	INT16 x, y;
	EXPECT_FALSE(GetAnimationMuzzle(0, 0, x, y));
	EXPECT_FALSE(GetAnimationMuzzle(NUM_ANIMATION_SURFACES, 0, x, y));
}

TEST(TankHullAxis, directions)
{
	// docs/tank-two-axis-driving-plan.md: world north-south = the screen's NE-SW
	EXPECT_EQ(TankHullAxisOf(NORTH), TANK_HULL_NS);
	EXPECT_EQ(TankHullAxisOf(SOUTH), TANK_HULL_NS);
	EXPECT_EQ(TankHullAxisOf(EAST),  TANK_HULL_EW);
	EXPECT_EQ(TankHullAxisOf(WEST),  TANK_HULL_EW);
	EXPECT_EQ(TankHullAxisOf(NORTHEAST), TANK_HULL_NONE);
	EXPECT_EQ(TankHullAxisOf(NORTHWEST), TANK_HULL_NONE);
	EXPECT_EQ(TankHullAxisOf(SOUTHEAST), TANK_HULL_NONE);
	EXPECT_EQ(TankHullAxisOf(SOUTHWEST), TANK_HULL_NONE);
}


TEST(TankTurret, gunElevations)
{
	// docs/m109a6-paladin-pipeline-plan.md, E2
	std::vector<double> const e = ParseGunElevations("{ \"elevations\": [0, 4.5, 8] }", 3);
	ASSERT_EQ(e.size(), 3u);
	EXPECT_DOUBLE_EQ(e[1], 4.5);
	EXPECT_EQ(NearestGunStep(e, -5), 0);
	EXPECT_EQ(NearestGunStep(e, 7), 2);
	EXPECT_EQ(NearestGunStep(e, 90), 2);
	EXPECT_EQ(NearestGunStep({}, 10), 0);
	EXPECT_THROW(ParseGunElevations("{ \"elevations\": [0, 4] }", 3), std::runtime_error);
	EXPECT_THROW(ParseGunElevations("{ \"elevations\": [0, 0] }", 2), std::runtime_error);
	EXPECT_THROW(ParseGunElevations("{ \"elevations\": [0, 100] }", 2), std::runtime_error);
	// a helicopter's gun, degrees below the horizon (docs/ah-64d-apache-pipeline-plan.md, G5)
	std::vector<double> const down = ParseGunElevations("{ \"angles\": [0.0, 11.0, 22.0] }", 3, "angles");
	ASSERT_EQ(down.size(), 3u);
	EXPECT_EQ(NearestGunStep(down, 17), 2);
	EXPECT_EQ(NearestGunStep(down, 16), 1);
	EXPECT_EQ(BodyTurretSurface(TANK_PLAYER5), TANKPL5_TURRET);
	EXPECT_EQ(BodyTurretSurface(TANK_PLAYER6), TANKPL6_TURRET);
	EXPECT_EQ(BodyTurretSurface(REGMALE), INVALID_ANIMATION_SURFACE);
	EXPECT_EQ(GetTankGunSteps(INVALID_ANIMATION_SURFACE), 0);
	EXPECT_EQ(TankGunFrame(INVALID_ANIMATION_SURFACE, 5, 3), 0);
	EXPECT_EQ(GetTankGunTop(INVALID_ANIMATION_SURFACE, 0), INT16_MAX);
}


TEST(TankTurret, gunShot)
{
	// docs/m109a6-paladin-pipeline-plan.md, E4
	std::vector<double> const e = { 0, 4, 8, 12, 16 };
	EXPECT_TRUE(ParseGunRecoilRows("{}", e).empty());
	EXPECT_EQ(ParseGunRecoilRows("{ \"recoilElevations\": [0, 8, 16.0] }", e), (std::vector<INT16>{ 0, -1, 1, -1, 2 }));
	EXPECT_THROW(ParseGunRecoilRows("{ \"recoilElevations\": [0, 9] }", e), std::runtime_error);
	EXPECT_THROW(ParseGunRecoilRows("{ \"recoilElevations\": [0, 0] }", e), std::runtime_error);
	EXPECT_THROW(ParseGunRecoilRows("{ \"recoilElevations\": [] }", e), std::runtime_error);

	std::vector<std::pair<double, double>> const aim = { { 5, 0 }, { 25, 40 }, { 45, 72 } };
	EXPECT_DOUBLE_EQ(GunElevationForDistance(aim, 1), 0);
	EXPECT_DOUBLE_EQ(GunElevationForDistance(aim, 15), 20);
	EXPECT_DOUBLE_EQ(GunElevationForDistance(aim, 25), 40);
	EXPECT_DOUBLE_EQ(GunElevationForDistance(aim, 35), 56);
	EXPECT_DOUBLE_EQ(GunElevationForDistance(aim, 100), 72);
	EXPECT_DOUBLE_EQ(GunElevationForDistance({}, 10), 0);

	EXPECT_EQ(TankGunFlashFileName("anims/vehicles/m109_gun.sti", 8), "anims/vehicles/m109_gun_fla_08.sti");
	EXPECT_EQ(TankGunFlashFileName("anims/vehicles/m109_gun.sti", 72), "anims/vehicles/m109_gun_fla_72.sti");

	// without a gun layer
	UINT16 const none = INVALID_ANIMATION_SURFACE;
	UINT32 first;
	UINT16 frames;
	double reach, up;
	EXPECT_EQ(GetTankGunFireStepAt(none, 40), 0);
	EXPECT_EQ(GetTankGunRecoil(none, 0, 0, first, frames), nullptr);
	EXPECT_EQ(GetTankGunRecoilMs(none), 0u);
	EXPECT_EQ(GetTankGunFlash(none, 0, frames), nullptr);
	EXPECT_FALSE(GetTankGunMuzzle(none, 0, reach, up));
}


// the travel lock's whole way there or back, as RaiseTankGunOnItsOwn() plays it
// (docs/m109a6-paladin-pipeline-plan.md, E3): the elevation steps of the Paladin
static void PlayGunLock(UINT8& phase, bool const lock, UINT8& gun, UINT8 const wanted, int ticks, UINT8 const travel = 2, UINT8 const clear = 4)
{
	while (ticks-- > 0)
	{
		UINT8 const before = phase;
		gun   = NextGunStep(gun, GunStepWithLock(phase, lock, wanted, travel, clear));
		phase = NextGunLockPhase(phase, lock, true, gun, travel, clear);
		ASSERT_LE(std::abs(phase - before), 1);
		// the pictures' rule (B4): the clamp round the tube at 8 degrees, the frame
		// folding below it at 16
		if (phase < 2) { ASSERT_EQ(gun, travel); }
		if (phase > 2 && phase < GUN_LOCK_FOLDED) { ASSERT_EQ(gun, clear); }
	}
}


TEST(TankTurret, gunLock)
{
	UINT8 phase = 0;
	UINT8 gun   = 2;
	PlayGunLock(phase, true, gun, 10, 20); // locked: stays, whatever the gun wants
	EXPECT_EQ(phase, 0);
	EXPECT_EQ(gun, 2);
	PlayGunLock(phase, false, gun, 10, 40); // unlocked, the gun goes where it should
	EXPECT_EQ(phase, GUN_LOCK_FOLDED);
	EXPECT_EQ(gun, 10);
	// its sounds (E6): the clamp opening and closing, the frame on the deck
	EXPECT_TRUE(GunLockPhaseSounds(0, 1));
	EXPECT_FALSE(GunLockPhaseSounds(1, 2));
	EXPECT_TRUE(GunLockPhaseSounds(GUN_LOCK_FOLDED - 1, GUN_LOCK_FOLDED));
	EXPECT_FALSE(GunLockPhaseSounds(GUN_LOCK_FOLDED, GUN_LOCK_FOLDED - 1));
	EXPECT_TRUE(GunLockPhaseSounds(1, 0));
	PlayGunLock(phase, true, gun, 10, 40);  // and back
	EXPECT_EQ(phase, 0);
	EXPECT_EQ(gun, 2);
	// turned round at any moment
	for (int t = 0; t != 25; ++t)
	{
		PlayGunLock(phase, false, gun, 18, t);
		PlayGunLock(phase, true, gun, 18, 60);
		EXPECT_EQ(phase, 0) << t;
		EXPECT_EQ(gun, 2) << t;
		PlayGunLock(phase, false, gun, 0, 60);
		PlayGunLock(phase, true, gun, 0, t);
		PlayGunLock(phase, false, gun, 0, 60);
		EXPECT_EQ(phase, GUN_LOCK_FOLDED) << t;
		EXPECT_EQ(gun, 0) << t;
		PlayGunLock(phase, true, gun, 0, 60);
	}
	// the 2S19's: level in its lock, out of the fork at 8 degrees
	// (docs/2s19-msta-pipeline-plan.md, B4, E2)
	phase = 0;
	gun   = 0;
	for (int t = 0; t != 25; ++t)
	{
		PlayGunLock(phase, false, gun, 18, t, 0, 2);
		PlayGunLock(phase, true, gun, 18, 60, 0, 2);
		EXPECT_EQ(phase, 0) << t;
		EXPECT_EQ(gun, 0) << t;
	}
	PlayGunLock(phase, false, gun, 0, 60, 0, 2); // unlocked for a level shot
	EXPECT_EQ(phase, GUN_LOCK_FOLDED);
	EXPECT_EQ(gun, 0);
	// the frame waits for the turret to face forward
	EXPECT_EQ(NextGunLockPhase(GUN_LOCK_FOLDED, true, false, 4, 2, 4), GUN_LOCK_FOLDED);
	EXPECT_EQ(NextGunLockPhase(GUN_LOCK_FOLDED, true, true, 4, 2, 4), GUN_LOCK_FOLDED - 1);
	EXPECT_EQ(HullLockFileName("anims/vehicles/m109_rot.sti"), "anims/vehicles/m109_rot_lck.sti");
	EXPECT_EQ(BodyHullSurface(TANK_PLAYER5), TANKPL5_READY);
	EXPECT_EQ(BodyHullSurface(TANK_PLAYER6), TANKPL6_READY);
}


// docs/ah-64d-apache-pipeline-plan.md, G5: a layer under the hull is behind it everywhere
TEST(TankTurret, stripsUnderTheHull)
{
	DB_STRUCTURE s{};
	s.fFlags = STRUCTURE_MOBILE;
	// the depth of a frame's column, in strips below the vehicle's middle
	auto const depth = [](ZStripInfo const& z, INT32 const column)
	{
		INT32 at = z.bInitialZChange;
		for (INT32 i = 0, end = z.ubFirstZStripWidth; column >= end; ++i, end += WORLD_TILE_X / 2) at += z.pbZChange[i];
		return at;
	};
	ETRLEObject hull{};
	hull.sOffsetX = -233;
	hull.usWidth  = 470;
	ZStripInfo below{};
	FillZStripInfo(s, hull, below);
	for (INT16 const width : { 30, 47, 60, 95 })
	{
		for (INT16 x = -230; x + width <= 230; ++x)
		{
			ETRLEObject layer{};
			layer.sOffsetX = x;
			layer.usWidth  = width;
			ZStripInfo z{};
			FillZStripsAtDistance(s, layer, z);
			for (INT32 c = 0; c != width; ++c) ASSERT_EQ(depth(z, c), depth(below, x + 233 + c)) << x << " " << width << " " << c;
		}
	}
}


TEST(TankTurret, offsets)
{
	EXPECT_EQ(TankTurretSurface(TANKPL_READY), TANKPL_TURRET);
	EXPECT_EQ(TankTurretSurface(TANKPL_SHOOT), INVALID_ANIMATION_SURFACE);
	EXPECT_EQ(TankTurretSurface(TANKNE_READY), INVALID_ANIMATION_SURFACE);
	EXPECT_EQ(TankTurretSurface(HUMVEE_BASIC), HUMVEE_TURRET);   // docs/hummer-turret-plan.md
	EXPECT_EQ(TankTurretSurface(HUMVEE_DIE), INVALID_ANIMATION_SURFACE);
	EXPECT_EQ(TankTurretFrame(0), 4);   // north
	EXPECT_EQ(TankTurretFrame(28), 0);  // north-west, the first frame
	EXPECT_EQ(TankTurretFrame(31), 3);
	EXPECT_EQ(TurretOffsetsFileName("anims/vehicles/tnk3_tur.sti"), "anims/vehicles/tnk3_tur.offsets.json");
	EXPECT_EQ(TurretFlashFileName("anims/vehicles/tnk3_tur.sti", false), "anims/vehicles/tnk3_tur_fla.sti");
	EXPECT_EQ(TurretFlashFileName("anims/vehicles/tnk3_tur.sti", true), "anims/vehicles/tnk3_tur_mgf.sti");
	EXPECT_EQ(TurretFlashFileName("ANIMS/VEHICLES/TNK3_TUR.PNG", true), "ANIMS/VEHICLES/TNK3_TUR_mgf.PNG");
	EXPECT_EQ(TurretRecoilFileName("anims/vehicles/tnk3_tur.sti"), "anims/vehicles/tnk3_tur_rcl.sti");
	EXPECT_EQ(TurretShtoraFileName("anims/vehicles/tnk5_tur.sti"), "anims/vehicles/tnk5_tur_stg.sti");  // docs/t90-pipeline-plan.md
	EXPECT_EQ(HullTracksFileName("anims/vehicles/tnk4_rot.sti"), "anims/vehicles/tnk4_rot_trk.sti");
	EXPECT_EQ(HullSteerFileName("anims/vehicles/m923.sti"), "anims/vehicles/m923_str.sti");
	EXPECT_EQ(HullLightsFileName("anims/vehicles/tnk4_rot.sti"), "anims/vehicles/tnk4_rot_lgt.sti");
	// the classic tank's pictures (docs/classic-tank-effects-plan.md, stage 2)
	EXPECT_EQ(HullLightsFileName("ANIMS/VEHICLES/TNK2_ROT.STI"), "ANIMS/VEHICLES/TNK2_ROT_lgt.STI");

	auto const offsets = ParseTurretOffsets(R"({ "offsets": [ [1, -2], [0, 0], [-30, 40] ] })", 3);
	ASSERT_EQ(offsets.size(), 3u);
	EXPECT_EQ(offsets[0].x, 1);
	EXPECT_EQ(offsets[0].y, -2);
	EXPECT_EQ(offsets[2].x, -30);
	EXPECT_EQ(offsets[2].y, 40);

	EXPECT_THROW(ParseTurretOffsets(R"({ "offsets": [ [1, 2] ] })", 2), std::runtime_error);
	EXPECT_THROW(ParseTurretOffsets(R"({ "offsets": [ [1, 2], null ] })", 2), std::runtime_error);
	EXPECT_THROW(ParseTurretOffsets(R"({ "offsets": [ [1] ] })", 1), std::runtime_error);
	EXPECT_THROW(ParseTurretOffsets(R"({ "offsets": [ [500, 1] ] })", 1), std::runtime_error);
	EXPECT_EQ(ParseTurretOffsets(R"({ "offsets": [ [-274, 2] ] })", 1)[0].x, -274); // the Mi-24V's

	EXPECT_EQ(ParseTurretMuzzleReach(R"({ "offsets": [] })"), TANK_MUZZLE_REACH);
	EXPECT_EQ(ParseTurretMuzzleReach(R"({ "offsets": [], "muzzle_reach": 70 })"), 70);
	EXPECT_THROW(ParseTurretMuzzleReach(R"({ "muzzle_reach": 5 })"), std::runtime_error);
	EXPECT_THROW(ParseTurretMuzzleReach(R"({ "muzzle_reach": "far" })"), std::runtime_error);
	EXPECT_EQ(GetTankMuzzleReach(INVALID_ANIMATION_SURFACE), TANK_MUZZLE_REACH);
}

TEST(TankNight, hours)
{
	// 21:00-07:00, across midnight
	EXPECT_FALSE(IsNightHour(20, 21, 7));
	EXPECT_TRUE(IsNightHour(21, 21, 7));
	EXPECT_TRUE(IsNightHour(0, 21, 7));
	EXPECT_TRUE(IsNightHour(6, 21, 7));
	EXPECT_FALSE(IsNightHour(7, 21, 7));
	EXPECT_FALSE(IsNightHour(12, 21, 7));
	// within one day
	EXPECT_TRUE(IsNightHour(1, 0, 5));
	EXPECT_FALSE(IsNightHour(5, 0, 5));
	EXPECT_FALSE(IsNightHour(23, 0, 5));
	// equal: never
	EXPECT_FALSE(IsNightHour(21, 21, 21));

	// the characters' rule: 2 lighter, not darker than the default; the map's light: as the tile
	EXPECT_EQ(CharacterShadeLevel(12, false), 10);
	EXPECT_EQ(CharacterShadeLevel(5, false), DEFAULT_SHADE_LEVEL);
	EXPECT_EQ(CharacterShadeLevel(1, false), DEFAULT_SHADE_LEVEL);
	EXPECT_EQ(CharacterShadeLevel(12, true), 12);
	EXPECT_EQ(CharacterShadeLevel(1, true), 1);
	EXPECT_EQ(CharacterShadeLevel(0x20 | 12, false), 0x20 | 10);
	EXPECT_EQ(CharacterShadeLevel(0x20 | 12, true), 0x20 | 12);

	RGBAShade const d = DarkenedRGBAShade(RGBA_SHADE_WHITE, 0.25);
	EXPECT_EQ(d.scaleR, 64);
	EXPECT_EQ(d.scaleB, 64);
	EXPECT_EQ(d.minG, 64);
	// brighter than the original: clamped
	RGBAShade const b = DarkenedRGBAShade(RGBA_SHADE_WHITE, 1.5);
	EXPECT_EQ(b.scaleR, 384);
	EXPECT_EQ(b.minR, 255);

	INT16 x = 5, y = 5;
	GetTankTurretOffset(NUM_ANIMATION_SURFACES, 0, x, y);
	EXPECT_EQ(x, 0);
	EXPECT_EQ(y, 0);
}
#endif
