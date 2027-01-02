#include "c3.h"
#include "battleviewwindow.h"

#include "aui_control.h"
#include "ctp2_Static.h"
#include "ctp2_button.h"
#include "c3_icon.h"
#include "c3ui.h"
#include "aui_uniqueid.h"
#include "aui_ldl.h"
#include "aui_stringtable.h"
#include "aui_blitter.h"
#include "pixelutils.h"
#include "primitives.h"
#include "tileset.h"
#include "tiledmap.h"
#include "battleviewactor.h"
#include "battleview.h"
#include "battle.h"
#include "World.h"                  // g_theWorld
#include "director.h"               // g_director
#include "CTP2Combat.h"
#include "GameEventManager.h"
#include "SelItem.h"
#include "network.h"
#include "TerrainRecord.h"
#include "soundmanager.h"
#include "Unit.h"
#include "UnitData.h"
#include "UnitRecord.h"
#include "GameSettings.h"
#include "StrDB.h"
#include "aui_tipwindow.h"

#include "ldl_data.hpp"
#include "ldl_file.hpp"

extern C3UI		*g_c3ui;
extern sint32	g_modalWindow;

extern StringDB	*g_theStringDB;

BattleViewWindow			*g_battleViewWindow = NULL;


// ---------------------------------------------------------------------------
// Battle statistics block.
//
// All the numbers are the values the combat engine uses:
//   UnitData::GetOffense() / GetDefense() / GetRanged()
//   Unit::GetFirepower(), UnitRecord::GetArmor(), Unit::GetHP(),
//   UnitData::CalculateTotalHP()
// The army rows are sums over the units.  "Hit chance" and "Damage" are
// averages over the units (the engine resolves individual duels; sums of the
// two sides would be wrong).
// ---------------------------------------------------------------------------
namespace
{
	const char * const k_battleStatKeys[k_BV_STAT_COUNT] =
	{
		"str_ldl_BV_UNITS",
		"str_ldl_BV_HP",
		"str_ldl_BV_ATTACK",
		"str_ldl_BV_DEFENSE",
		"str_ldl_BV_RANGED",
		"str_ldl_BV_COUNTER",
		"str_ldl_BV_FIREPOWER",
		"str_ldl_BV_ARMOR",
		"str_ldl_BV_HIT",
		"str_ldl_BV_DAMAGE"
	};

	const char * const k_battleStatTipKeys[k_BV_STAT_COUNT] =
	{
		"str_ldl_BV_UNITS_TIP",
		"str_ldl_BV_HP_TIP",
		"str_ldl_BV_ATTACK_TIP",
		"str_ldl_BV_DEFENSE_TIP",
		"str_ldl_BV_RANGED_TIP",
		"str_ldl_BV_COUNTER_TIP",
		"str_ldl_BV_FIREPOWER_TIP",
		"str_ldl_BV_ARMOR_TIP",
		"str_ldl_BV_HIT_TIP",
		"str_ldl_BV_DAMAGE_TIP"
	};

	struct BattleStatNumbers
	{
		sint32	units;
		double	hp;
		double	maxHp;
		double	attack;
		double	defense;
		double	ranged;
		double	counter;
		double	firepower;
		double	armor;
		double	hitChance;
		double	damage;
	};

	struct BattleStatUnit
	{
		double	attack;
		double	defense;
		double	ranged;
		double	counterAttack;
		double	hp;
		double	maxHp;
		double	firepower;
		double	armor;
	};

	// DeductHP marks a unit dead once its HP drops below this value and
	// leaves the fractional HP in the Unit.  (See CombatUnit::DeductHP.)
	double const kBattleStatDeadHp = 0.99999;

	const MBCHAR *BattleStatLabel(sint32 index)
	{
		return g_theStringDB->GetNameStr(k_battleStatKeys[index]);
	}

	int BattleStatRound(double value)
	{
		return static_cast<int>(value + 0.5);
	}

	void BattleStatFillUnit(const Unit &u, const Unit &opponent, BattleStatUnit &n)
	{
		n.attack    = u.GetData()->GetOffense(opponent);
		n.defense   = u.GetData()->GetDefense(opponent);
		n.ranged    = u.GetData()->GetRanged(opponent);
		n.counterAttack = u.GetData()->GetDefCounterAttack(opponent);
		n.hp        = u.GetHP();
		n.maxHp     = u.AccessData()->CalculateTotalHP();
		n.firepower = u.GetFirepower();
		n.armor     = u.GetDBRec()->GetArmor();
	}

	// Chance for one unit to hit the given opponent.  The defending side
	// uses the counter-attack formula under NewCombat; in old combat both
	// sides use the normal attack formula.
	double BattleStatHitChance(BattleStatUnit const &u,
	                           BattleStatUnit const &opponent,
	                           bool defending)
	{
		double attack = u.attack;
		double defense = opponent.defense;

		if (defending && g_theGameSettings->IsNewCombat())
		{
			attack = u.counterAttack;
			defense = opponent.attack;
		}

		double const denom = attack + defense;
		return (attack > 0.0 && denom > 0.0) ? attack / denom : 0.0;
	}

	aui_TipWindow *BattleStatTipWindow(aui_Control *control)
	{
		if (control == NULL)
		{
			return NULL;
		}
		aui_TipWindow *tipwin = static_cast<aui_TipWindow *>(control->GetTipWindow());
		if (tipwin == NULL)
		{
			AUI_ERRCODE errcode = AUI_ERRCODE_OK;
			tipwin = new aui_TipWindow(&errcode, aui_UniqueId(), "DefaultTipWindow");
			if (!AUI_NEWOK(tipwin, errcode))
			{
				return NULL;
			}
			aui_Ldl::Remove(tipwin);
			control->SetTipWindow(tipwin);
		}
		return tipwin;
	}

	void BattleStatWrapText(const MBCHAR *text, MBCHAR *out, size_t outSize)
	{
		if (outSize == 0)
		{
			return;
		}
		out[0] = 0;
		if (text == NULL)
		{
			return;
		}
		size_t pos = 0;
		size_t lineLen = 0;
		const MBCHAR *p = text;
		while (*p != 0)
		{
			if (*p == '\n')
			{
				if (pos + 2 >= outSize) break;
				out[pos++] = '\n';
				out[pos] = 0;
				lineLen = 0;
				++p;
				continue;
			}
			while (*p == ' ') ++p;
			if (*p == 0) break;
			const MBCHAR *word = p;
			while (*p != 0 && *p != ' ' && *p != '\n') ++p;
			size_t const wordLen = static_cast<size_t>(p - word);
			if (lineLen > 0 && lineLen + 1 + wordLen > 62)
			{
				if (pos + 2 >= outSize) break;
				out[pos++] = '\n';
				out[pos] = 0;
				lineLen = 0;
			}
			size_t const needed = (lineLen > 0 ? 1 : 0) + wordLen;
			if (pos + needed + 1 >= outSize) break;
			if (lineLen > 0)
			{
				out[pos++] = ' ';
				++lineLen;
			}
			memcpy(out + pos, word, wordLen);
			pos += wordLen;
			lineLen += wordLen;
		}
		out[pos] = 0;
	}

	void BattleStatSetTip(aui_Control *control, const MBCHAR *title, const MBCHAR *body)
	{
		if (control == NULL)
		{
			return;
		}
		MBCHAR wrapped[2048];
		MBCHAR tip[2400];
		BattleStatWrapText(body, wrapped, sizeof(wrapped));
		if (title != NULL && *title != 0)
		{
			snprintf(tip, sizeof(tip), "%s\n%s", title, wrapped);
		}
		else
		{
			snprintf(tip, sizeof(tip), "%s", wrapped);
		}
		aui_TipWindow *tipwin = BattleStatTipWindow(control);
		if (tipwin != NULL)
		{
			tipwin->SetTipText(tip);
		}
	}

	// Labels and static tips never change; set them once when the window is
	// created instead of rebuilding 36 tooltips on every battle update.
	void BattleStatInitLabels(ctp2_Static * const label[k_BV_STAT_COUNT],
	                          ctp2_Static * const value[k_BV_STAT_COUNT])
	{
		MBCHAR buf[64];

		for (sint32 i = 0; i < k_BV_STAT_COUNT; ++i)
		{
			const MBCHAR *title = BattleStatLabel(i);
			const MBCHAR *tip = g_theStringDB->GetNameStr(k_battleStatTipKeys[i]);

			if (label[i] != NULL)
			{
				snprintf(buf, sizeof(buf), "%s:", title);
				label[i]->SetText(buf);
				BattleStatSetTip(label[i], title, tip);
			}
			if (value[i] != NULL)
			{
				BattleStatSetTip(value[i], title, tip);
			}
		}
	}

	void BattleStatFillSummary(ctp2_Static * const value[k_BV_STAT_COUNT],
	                           const BattleStatNumbers &s)
	{
		MBCHAR buf[64];

		if (value[k_BV_STAT_UNITS] != NULL)
		{
			snprintf(buf, sizeof(buf), "%d", s.units);
			value[k_BV_STAT_UNITS]->SetText(buf);
		}
		if (value[k_BV_STAT_HP] != NULL)
		{
			snprintf(buf, sizeof(buf), "%d/%d", BattleStatRound(s.hp), BattleStatRound(s.maxHp));
			value[k_BV_STAT_HP]->SetText(buf);
		}
		if (value[k_BV_STAT_ATTACK] != NULL)
		{
			snprintf(buf, sizeof(buf), "%.1f", s.attack);
			value[k_BV_STAT_ATTACK]->SetText(buf);
		}
		if (value[k_BV_STAT_DEFENSE] != NULL)
		{
			snprintf(buf, sizeof(buf), "%.1f", s.defense);
			value[k_BV_STAT_DEFENSE]->SetText(buf);
		}
		if (value[k_BV_STAT_RANGED] != NULL)
		{
			snprintf(buf, sizeof(buf), "%.1f", s.ranged);
			value[k_BV_STAT_RANGED]->SetText(buf);
		}
		if (value[k_BV_STAT_COUNTER] != NULL)
		{
			snprintf(buf, sizeof(buf), "%.1f", s.counter);
			value[k_BV_STAT_COUNTER]->SetText(buf);
		}
		if (value[k_BV_STAT_FIREPOWER] != NULL)
		{
			snprintf(buf, sizeof(buf), "%.1f", s.firepower);
			value[k_BV_STAT_FIREPOWER]->SetText(buf);
		}
		if (value[k_BV_STAT_ARMOR] != NULL)
		{
			snprintf(buf, sizeof(buf), "%.1f", s.armor);
			value[k_BV_STAT_ARMOR]->SetText(buf);
		}
		if (value[k_BV_STAT_HIT] != NULL)
		{
			snprintf(buf, sizeof(buf), "%d%%", BattleStatRound(s.hitChance));
			value[k_BV_STAT_HIT]->SetText(buf);
		}
		if (value[k_BV_STAT_DAMAGE] != NULL)
		{
			snprintf(buf, sizeof(buf), "%.1f", s.damage);
			value[k_BV_STAT_DAMAGE]->SetText(buf);
		}
	}
}


void battleview_ExitButtonActionCallback( aui_Control *control, uint32 action, uint32 data, Cookie cookie )
{

	if ( action != (uint32)AUI_BUTTON_ACTION_EXECUTE ) return;

	AUI_ERRCODE auiErr = g_c3ui->RemoveWindow(g_battleViewWindow->Id());
	Assert( auiErr == AUI_ERRCODE_OK );
	if ( auiErr != AUI_ERRCODE_OK ) return;

	RemoveBattleViewAction	*actionObj = new RemoveBattleViewAction(g_theCurrentBattle && g_battleViewWindow && g_battleViewWindow->GetBattleView() &&
																	g_battleViewWindow->GetBattleView()->IsCurrentBattle(g_theCurrentBattle->GetBattle()));
	g_c3ui->AddAction(actionObj);

}

void battleview_RetreatButtonActionCallback(aui_Control *control, uint32 action,
											uint32 data, Cookie cookie)
{

	if(action != (uint32)AUI_BUTTON_ACTION_EXECUTE)
		return;

	control->Enable(false);

	if(g_theCurrentBattle)
		g_theCurrentBattle->Retreat();
}


void RemoveBattleViewAction::Execute(aui_Control *control, uint32 action, uint32 data)
{

	if(g_theCurrentBattle && m_killBattle)
		g_theCurrentBattle->KillBattle();


	g_gevManager->GotUserInput();




	BattleViewWindow::Cleanup();
}


void BattleViewWindow::Initialize()
{
	AUI_ERRCODE		errcode;

	if (g_battleViewWindow)
		Cleanup();

	g_battleViewWindow = new BattleViewWindow( &errcode, aui_UniqueId(), "BattleViewWindow", 16,
											AUI_WINDOW_TYPE_POPUP);

	g_modalWindow++;

	Assert(g_battleViewWindow != NULL);
}


void BattleViewWindow::Cleanup(void)
{
	if (g_battleViewWindow) {
		g_c3ui->RemoveWindow(g_battleViewWindow->Id());

		delete g_battleViewWindow;
		g_battleViewWindow = NULL;
	}

	g_modalWindow--;

	g_director->ExternalActionFinished(DEA_BATTLE_WINDOW);
}


BattleViewWindow::BattleViewWindow
(
	AUI_ERRCODE *   retval,
	uint32          id,
	const MBCHAR *  ldlBlock,
	sint32          bpp,
	AUI_WINDOW_TYPE type
)
:
	C3Window                (retval, id, ldlBlock, bpp, type),
	m_battleView            (NULL),
//	RECT					m_battleViewRect;
	m_topBorder             (NULL),
    m_leftBorder            (NULL),
    m_rightBorder           (NULL),
    m_bottomBorder          (NULL),
    m_exitButton            (NULL),
    m_retreatButton         (NULL),
    m_titleText             (NULL),
    m_attackersText         (NULL),
    m_attackersName         (NULL),
    m_attackersFlag         (NULL),
    m_defendersText         (NULL),
    m_defendersName         (NULL),
    m_defendersFlag         (NULL),
    m_terrainBonusText      (NULL),
    m_terrainBonusValue     (NULL),
    m_cityBonusText         (NULL),
    m_cityBonusValue        (NULL),
    m_citylandattackBonusText (NULL),
    m_citylandattackBonusValue (NULL),
    m_cityairattackBonusText (NULL),
    m_cityairattackBonusValue (NULL),
    m_cityseaattackBonusText (NULL),
    m_cityseaattackBonusValue (NULL),
    m_cityName              (NULL),
    m_fortBonusText         (NULL),
    m_fortBonusValue        (NULL),
    m_fortBonusImage        (NULL),
    m_fortifiedBonusText    (NULL),
    m_fortifiedBonusValue   (NULL)
{
	for (int s = 0; s < 2; ++s)
	{
		m_statHeader[s] = NULL;
		for (int i = 0; i < k_BV_STAT_COUNT; ++i)
		{
			m_statLabel[s][i] = NULL;
			m_statValue[s][i] = NULL;
		}
		for (int i = 0; i < k_BV_MAX_UNIT_ROWS; ++i)
		{
			m_statUnit[s][i] = NULL;
		}
	}
	m_statLegend = NULL;
	m_statRetreatInfo = NULL;

	InitCommonLdl(ldlBlock);
}

BattleViewWindow::~BattleViewWindow()
{
	delete m_battleView;
	delete m_topBorder;
	delete m_leftBorder;
	delete m_rightBorder;
	delete m_bottomBorder;
	delete m_exitButton;
	delete m_retreatButton;
	delete m_titleText;
	delete m_attackersText;
	delete m_attackersName;
	delete m_attackersFlag;
	delete m_defendersText;
	delete m_defendersName;
	delete m_defendersFlag;
	delete m_terrainBonusText;
	delete m_terrainBonusValue;
	delete m_cityBonusText;
	delete m_cityBonusValue;
	delete m_citylandattackBonusText;
	delete m_citylandattackBonusValue;
	delete m_cityairattackBonusText;
	delete m_cityairattackBonusValue;
	delete m_cityseaattackBonusText;
	delete m_cityseaattackBonusValue;
	delete m_cityName;
	delete m_fortBonusText;
	delete m_fortBonusValue;
	delete m_fortBonusImage;
	delete m_fortifiedBonusText;
	delete m_fortifiedBonusValue;

	for (int s = 0; s < 2; ++s)
	{
		delete m_statHeader[s];
		for (int i = 0; i < k_BV_STAT_COUNT; ++i)
		{
			delete m_statLabel[s][i];
			delete m_statValue[s][i];
		}
		for (int i = 0; i < k_BV_MAX_UNIT_ROWS; ++i)
		{
			delete m_statUnit[s][i];
		}
	}
	delete m_statLegend;
	delete m_statRetreatInfo;

	Assert(this == g_battleViewWindow);
	if (this == g_battleViewWindow)
	{
		g_battleViewWindow = NULL;
	}
}

AUI_ERRCODE BattleViewWindow::InitCommonLdl(const MBCHAR *ldlBlock)
{
	MBCHAR			buttonBlock[ k_AUI_LDL_MAXBLOCK + 1 ];
	AUI_ERRCODE		errcode;

	m_battleView = new BattleView();
	Assert(m_battleView != NULL);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "TitleText");
	m_titleText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_titleText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "AttackersText");
	m_attackersText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_attackersText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "AttackersName");
	m_attackersName = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_attackersName);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "AttackersFlag");
	m_attackersFlag = new c3_Icon(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_attackersFlag);
	m_attackersFlag->SetMapIcon( MAPICON_FLAG );

	sprintf(buttonBlock, "%s.%s", ldlBlock, "DefendersText");
	m_defendersText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_defendersText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "DefendersName");
	m_defendersName = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_defendersName);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "DefendersFlag");
	m_defendersFlag = new c3_Icon(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_defendersFlag);
	m_defendersFlag->SetMapIcon( MAPICON_FLAG );

	sprintf(buttonBlock, "%s.%s", ldlBlock, "TerrainBonusText");
	m_terrainBonusText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_terrainBonusText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "TerrainBonusValue");
	m_terrainBonusValue = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_terrainBonusValue);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "CityBonusText");
	m_cityBonusText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_cityBonusText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "CityBonusValue");
	m_cityBonusValue = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_cityBonusValue);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "CityLandAttackBonusText");
	m_citylandattackBonusText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_citylandattackBonusText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "CityLandAttackBonusValue");
	m_citylandattackBonusValue = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_citylandattackBonusValue);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "CityAirAttackBonusText");
	m_cityairattackBonusText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_cityairattackBonusText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "CityAirAttackBonusValue");
	m_cityairattackBonusValue = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_cityairattackBonusValue);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "CitySeaAttackBonusText");
	m_cityseaattackBonusText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_cityseaattackBonusText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "CitySeaAttackBonusValue");
	m_cityseaattackBonusValue = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_cityseaattackBonusValue);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "CityName");
	m_cityName = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_cityName);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "FortBonusText");
	m_fortBonusText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_fortBonusText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "FortBonusValue");
	m_fortBonusValue = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_fortBonusValue);

	m_fortBonusImage = NULL;

	sprintf(buttonBlock, "%s.%s", ldlBlock, "FortifiedBonusText");
	m_fortifiedBonusText = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_fortifiedBonusText);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "FortifiedBonusValue");
	m_fortifiedBonusValue = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_fortifiedBonusValue);

	// Battle statistics block: header, nine summary fields and up to twelve
	// unit rows per side.
	{
		static const char * const fieldSuffix[k_BV_STAT_COUNT] =
		{
			"Units", "HP", "Attack", "Defense", "Ranged",
			"Counter", "Firepower", "Armor", "Hit", "Damage"
		};

		for (int side = 0; side < 2; ++side)
		{
			const char * const sideName = (side == 0) ? "Attacker" : "Defender";

			sprintf(buttonBlock, "%s.Stat%sHeader", ldlBlock, sideName);
			m_statHeader[side] = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
			Assert(m_statHeader[side]);

			for (int j = 0; j < k_BV_STAT_COUNT; ++j)
			{
				sprintf(buttonBlock, "%s.Stat%s%s", ldlBlock, sideName, fieldSuffix[j]);
				m_statLabel[side][j] = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
				Assert(m_statLabel[side][j]);

				sprintf(buttonBlock, "%s.Stat%s%sValue", ldlBlock, sideName, fieldSuffix[j]);
				m_statValue[side][j] = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
				Assert(m_statValue[side][j]);
			}

			for (int j = 0; j < k_BV_MAX_UNIT_ROWS; ++j)
			{
				sprintf(buttonBlock, "%s.Stat%sUnit%d", ldlBlock, sideName, j);
				m_statUnit[side][j] = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
				Assert(m_statUnit[side][j]);
			}
		}

		sprintf(buttonBlock, "%s.StatLegend", ldlBlock);
		m_statLegend = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
		Assert(m_statLegend);

		sprintf(buttonBlock, "%s.StatRetreatInfo", ldlBlock);
		m_statRetreatInfo = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
		Assert(m_statRetreatInfo);

		for (int side = 0; side < 2; ++side)
		{
			BattleStatInitLabels(m_statLabel[side], m_statValue[side]);
		}
	}

	sprintf(buttonBlock, "%s.%s", ldlBlock, "ExitButton");
	m_exitButton = new ctp2_Button(&errcode, aui_UniqueId(), buttonBlock,
		battleview_ExitButtonActionCallback);
	Assert(m_exitButton != NULL);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "RetreatButton");
	m_retreatButton = new ctp2_Button(&errcode, aui_UniqueId(), buttonBlock,
		battleview_RetreatButtonActionCallback);
	Assert(m_retreatButton != NULL);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "TopBorder");
	m_topBorder = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_topBorder);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "LeftBorder");
	m_leftBorder = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_leftBorder);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "RightBorder");
	m_rightBorder = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_rightBorder);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "BottomBorder");
	m_bottomBorder = new ctp2_Static(&errcode, aui_UniqueId(), buttonBlock);
	Assert(m_bottomBorder);

	sprintf(buttonBlock, "%s.%s", ldlBlock, "BattleViewArea");

	ldl_datablock *block = aui_Ldl::GetLdl()->FindDataBlock( buttonBlock );
	Assert(block);
	if (!block) return AUI_ERRCODE_OK;

	if ( block->GetAttributeType( k_AUI_LDL_HABSPOSITION ) == ATTRIBUTE_TYPE_INT )	{
		m_battleViewRect.left = block->GetInt( k_AUI_LDL_HABSPOSITION );
	}

	if ( block->GetAttributeType( k_AUI_LDL_VABSPOSITION ) == ATTRIBUTE_TYPE_INT )	{
		m_battleViewRect.top = block->GetInt( k_AUI_LDL_VABSPOSITION );
	}

	if ( block->GetAttributeType( k_AUI_LDL_HABSSIZE ) == ATTRIBUTE_TYPE_INT )	{
		m_battleViewRect.right = m_battleViewRect.left + block->GetInt( k_AUI_LDL_HABSSIZE );
	}

	if ( block->GetAttributeType( k_AUI_LDL_VABSSIZE ) == ATTRIBUTE_TYPE_INT )	{
		m_battleViewRect.bottom = m_battleViewRect.top + block->GetInt( k_AUI_LDL_VABSSIZE );
	}

	errcode = aui_Ldl::SetupHeirarchyFromRoot( ldlBlock );

	return AUI_ERRCODE_OK;
}

// Shrink the top information area to the number of unit rows actually in
// use.  The battle map keeps its 336 px height; the dialog gets shorter
// instead of leaving a large empty block when a side has only a few units.
void BattleViewWindow::LayoutBattleStats(sint32 maxUnits)
{
	if (maxUnits < 1)
	{
		maxUnits = 1;
	}
	if (maxUnits > k_BV_MAX_UNIT_ROWS)
	{
		maxUnits = k_BV_MAX_UNIT_ROWS;
	}

	sint32 const top = 261 + (maxUnits - 1) * 14;

	if (m_topBorder != NULL)
	{
		m_topBorder->Resize(Width(), top);
	}
	if (m_leftBorder != NULL)
	{
		m_leftBorder->Move(0, top);
		m_leftBorder->Resize(17, 353);
	}
	if (m_rightBorder != NULL)
	{
		m_rightBorder->Move(735, top);
		m_rightBorder->Resize(17, 353);
	}
	if (m_bottomBorder != NULL)
	{
		m_bottomBorder->Move(17, top + 336);
	}
	if (m_cityName != NULL)
	{
		m_cityName->Move(520, top + 85);
	}

	m_battleViewRect.top = top;
	m_battleViewRect.bottom = top + 336;

	Resize(Width(), top + 353);
}

void BattleViewWindow::SetupBattle(Battle *battle)
{
	if(!m_battleView)
		return;
	if(!battle)
		return;
	if(!g_theCurrentBattle)
		return;

	if (g_theCurrentBattle->GetAttacker() ==
		    g_selected_item->GetVisiblePlayer()
	    && !g_network.IsActive()
	   )
	{
		m_retreatButton->Show();
		m_retreatButton->Enable(true);
	}
	else
	{
		m_retreatButton->Hide();
	}

	sint32 maxUnits = 0;
	for (sint32 side = 0; side < 2; ++side)
	{
		sint32 count = 0;
		for (sint32 i = 0; i < k_BV_MAX_UNIT_ROWS; ++i)
		{
			BattleViewActor *actor = (side == 1) ? battle->GetDefender(i)
			                                     : battle->GetAttacker(i);
			if (actor == NULL)
			{
				continue;
			}
			Unit const u = actor->GetUnitID();
			if (!u.IsValid() || u.GetHP() < kBattleStatDeadHp)
			{
				continue;
			}
			++count;
		}
		if (count > maxUnits)
		{
			maxUnits = count;
		}
	}
	LayoutBattleStats(maxUnits);

	RECT battleRect = m_battleViewRect;
	OffsetRect(&battleRect, -battleRect.left, -battleRect.top);

	m_battleView->Initialize(battleRect);
	m_battleView->SetBattle(battle);

	sint32	terrainType = battle->GetTerrainType();
	sint32  attackerTerrain = battle->GetAttackersTerrainType();

	AUI_ERRCODE	errcode = AUI_ERRCODE_OK;
	aui_StringTable	*table = new aui_StringTable(&errcode, "BattleViewTerrainTable");
	Assert(errcode == AUI_ERRCODE_OK);
	const MBCHAR *imageName = NULL;

	const TerrainRecord *defTerrRec = g_theTerrainDB->Get(terrainType);
	const TerrainRecord *attackTerrRec = g_theTerrainDB->Get(attackerTerrain);

	bool useSplit = false;

	if(!defTerrRec->GetMovementTypeSea() && attackTerrRec->GetMovementTypeSea()) {
		useSplit = true;
		imageName = "UPBG006.TGA";
	} else {
		imageName = table->GetString(terrainType);
	}

	aui_Image *image = g_c3ui->LoadImage(imageName);
	Assert(image);
	if(image)
		m_battleView->SetBackgroundImage(image);

	delete table;

	double bonus = battle->GetTerrainBonus();
	MBCHAR s[k_MAX_NAME_LEN];
	sprintf(s, "+%d%%", (sint32)(bonus * 100.0));
	m_terrainBonusValue->SetText(s);

	if(battle->GetCityImage() != -1) {

		aui_StringTable	*cityTable = new aui_StringTable(&errcode, "BattleViewCityTable");
		Assert(errcode == AUI_ERRCODE_OK);
		Assert(cityTable);

		aui_Image *cityImage = g_c3ui->LoadImage(useSplit ? "UPBO006.tga" : cityTable->GetString(terrainType));
		m_battleView->SetCityImage(cityImage);
		delete cityTable;

		m_cityName->SetFittedText(battle->GetCityName());
		m_cityName->Show();

	} else {

		m_cityName->Hide();

	}

	bonus = battle->GetCityBonus();
	sprintf(s, "+%d", (sint32)bonus);
	m_cityBonusValue->SetText(s);

	bonus = battle->GetCityLandAttackBonus();
	sprintf(s, "+%d", (sint32)bonus);
	m_citylandattackBonusValue->SetText(s);

	bonus = battle->GetCityAirAttackBonus();
	sprintf(s, "+%d", (sint32)bonus);
	m_cityairattackBonusValue->SetText(s);

	bonus = battle->GetCitySeaAttackBonus();
	sprintf(s, "+%d", (sint32)bonus);
	m_cityseaattackBonusValue->SetText(s);

	bonus = battle->GetFortBonus();
	sprintf(s, "+%d%%", (sint32)(bonus * 100.0));
	m_fortBonusValue->SetText(s);

	bonus = battle->GetFortifiedBonus();
	sprintf(s, "+%d%%", (sint32)(bonus * 100.0));
	m_fortifiedBonusValue->SetText(s);

	m_attackersFlag->SetColor( battle->GetAttackersColor() );
	m_defendersFlag->SetColor( battle->GetDefendersColor() );

	MBCHAR name[_MAX_PATH];
	battle->GetAttackersName(name);
	m_attackersName->SetText(name);
	battle->GetDefendersName(name);
	m_defendersName->SetText(name);

	if(g_soundManager) {
		g_soundManager->TerminateAllLoopingSounds(SOUNDTYPE_SFX);
		g_soundManager->TerminateAllLoopingSounds(SOUNDTYPE_VOICE);
	}

	SetupBattleStats(battle);
}

// Fill the "Battle Statistics" fields of the battle view window.  The numbers
// are the same values the combat code uses (see the helper block at the top
// of this file).
void BattleViewWindow::SetupBattleStats(Battle *battle)
{
	if (battle == NULL)
	{
		return;
	}

	// Collect the units that are still alive; the dead ones stay in the
	// Battle arrays as NULL (or with 0 HP until the death event is played).
	BattleViewActor *actors[2][k_BV_MAX_UNIT_ROWS];
	sint32 counts[2] = { 0, 0 };
	for (sint32 side = 0; side < 2; ++side)
	{
		for (sint32 i = 0; i < k_BV_MAX_UNIT_ROWS; ++i)
		{
			BattleViewActor *actor = (side == 1) ? battle->GetDefender(i)
			                                     : battle->GetAttacker(i);
			if (actor == NULL)
			{
				continue;
			}
			Unit const u = actor->GetUnitID();
			if (!u.IsValid() || u.GetHP() < kBattleStatDeadHp)
			{
				continue;
			}
			actors[side][counts[side]++] = actor;
		}
	}

	if (counts[0] == 0 || counts[1] == 0)
	{
		// The battle is over: one side is gone. Keep the last values instead
		// of blanking the whole block, but the retreat estimate no longer
		// applies.
		if (m_statRetreatInfo != NULL)
		{
			m_statRetreatInfo->Hide();
		}
		return;
	}

	Unit lead[2];
	for (sint32 side = 0; side < 2; ++side)
	{
		if (counts[side] > 0)
		{
			lead[side] = actors[side][0]->GetUnitID();
		}
	}

	BattleStatUnit unitStats[2][k_BV_MAX_UNIT_ROWS];
	bool unitPresent[2][k_BV_MAX_UNIT_ROWS];
	memset(unitPresent, 0, sizeof(unitPresent));

	for (sint32 side = 0; side < 2; ++side)
	{
		if (!lead[1 - side].IsValid())
		{
			continue;
		}

		for (sint32 i = 0; i < counts[side]; ++i)
		{
			BattleStatFillUnit(actors[side][i]->GetUnitID(), lead[1 - side], unitStats[side][i]);
			unitPresent[side][i] = true;
		}
	}

	BattleStatNumbers sideStats[2];
	memset(sideStats, 0, sizeof(sideStats));

	for (sint32 side = 0; side < 2; ++side)
	{
		double hitSum = 0.0;
		double damageSum = 0.0;

		for (sint32 i = 0; i < k_BV_MAX_UNIT_ROWS; ++i)
		{
			if (!unitPresent[side][i])
			{
				continue;
			}

			BattleStatUnit const &u = unitStats[side][i];
			BattleStatUnit const &opp = unitStats[1 - side][0];
			sideStats[side].units++;
			sideStats[side].hp        += u.hp;
			sideStats[side].maxHp     += u.maxHp;
			sideStats[side].attack    += u.attack;
			sideStats[side].defense   += u.defense;
			sideStats[side].ranged    += u.ranged;
			sideStats[side].counter   += u.counterAttack;
			sideStats[side].firepower += u.firepower;
			sideStats[side].armor     += u.armor;
			hitSum    += BattleStatHitChance(u, opp, side == 1);
			damageSum += (opp.armor > 0.0) ? u.firepower / opp.armor : 0.0;
		}

		if (sideStats[side].units > 0)
		{
			sideStats[side].hitChance = 100.0 * hitSum / sideStats[side].units;
			sideStats[side].damage = damageSum / sideStats[side].units;
		}
	}

	for (sint32 side = 0; side < 2; ++side)
	{
		BattleStatFillSummary(m_statValue[side], sideStats[side]);
	}

	const MBCHAR *unitTipFormat = g_theStringDB->GetNameStr("str_ldl_BV_UNIT_TIP");

	for (sint32 side = 0; side < 2; ++side)
	{
		for (sint32 i = 0; i < k_BV_MAX_UNIT_ROWS; ++i)
		{
			ctp2_Static *ctrl = m_statUnit[side][i];
			if (ctrl == NULL)
			{
				continue;
			}

			if (!unitPresent[side][i])
			{
				ctrl->SetText("");
				ctrl->Hide();
				continue;
			}

			ctrl->Show();

			Unit const u = actors[side][i]->GetUnitID();
			BattleStatUnit const &us = unitStats[side][i];

			double const oppArmor = unitStats[1 - side][0].armor;
			int const hit = BattleStatRound(100.0 * BattleStatHitChance(us, unitStats[1 - side][0], side == 1));
			double const dmg = (oppArmor > 0.0) ? us.firepower / oppArmor : 0.0;

			MBCHAR buf[512];
			snprintf(buf, sizeof(buf), "%s  A%d D%d R%d HP%d/%d F%d Arm%d",
			         u.GetName(),
			         BattleStatRound(us.attack), BattleStatRound(us.defense),
			         BattleStatRound(us.ranged), BattleStatRound(us.hp),
			         BattleStatRound(us.maxHp), BattleStatRound(us.firepower),
			         BattleStatRound(us.armor));
			ctrl->SetText(buf);

			if (unitTipFormat != NULL)
			{
				snprintf(buf, sizeof(buf), unitTipFormat,
				         u.GetName(),
				         BattleStatRound(us.attack), BattleStatRound(us.defense),
				         BattleStatRound(us.ranged), BattleStatRound(us.counterAttack),
				         BattleStatRound(us.hp), BattleStatRound(us.maxHp),
				         BattleStatRound(us.firepower), BattleStatRound(us.armor), hit, dmg);
				BattleStatSetTip(ctrl, NULL, buf);
			}
		}
	}

	// What the attacker would lose by retreating: the defender gets one free
	// shot (ranged units + front-line counter-attacks) and then the battle ends.
	if (m_statRetreatInfo != NULL)
	{
		bool const showRetreat = (g_theCurrentBattle != NULL) &&
			(g_theCurrentBattle->GetAttacker() == g_selected_item->GetVisiblePlayer()) &&
			!g_theCurrentBattle->IsRetreating() &&
			!g_network.IsActive();

		if (showRetreat)
		{
			double retreatHp = 0.0;
			double retreatUnits = 0.0;
			sint32 retreatShooters = 0;
			g_theCurrentBattle->EstimateRetreatLoss(retreatHp, retreatUnits, retreatShooters);

			MBCHAR buf[512];
			const MBCHAR *fmt = g_theStringDB->GetNameStr("str_ldl_BV_RETREAT_LOSS");
			if (fmt != NULL)
			{
				snprintf(buf, sizeof(buf), fmt, retreatShooters, retreatHp, retreatUnits);
				m_statRetreatInfo->SetText(buf);
			}
			m_statRetreatInfo->Show();
			BattleStatSetTip(m_statRetreatInfo, NULL,
			                 g_theStringDB->GetNameStr("str_ldl_BV_RETREAT_LOSS_TIP"));
		}
		else
		{
			m_statRetreatInfo->Hide();
		}
	}
}

void BattleViewWindow::UpdateBattle(Battle *battle)
{

	if(!m_battleView)
		return;
	if(!battle)
		return;

	m_battleView->UpdateBattle(battle);
	SetupBattleStats(battle);
}

void BattleViewWindow::EndBattle()
{

	m_retreatButton->Enable(false);
}

void BattleViewWindow::RemoveActor(BattleViewActor *actor)
{
	Assert(m_battleView);
	if (!m_battleView) return;
	m_battleView->RemoveActor(actor);
}


AUI_ERRCODE BattleViewWindow::DrawThis(aui_Surface *surface, sint32 x, sint32 y)
{

	if ( IsHidden() ) return AUI_ERRCODE_OK;

	C3Window::DrawThis(surface, x, y);

	if (!surface) surface = TheSurface();

	RECT rect = {0, 0, Width(), Height()};

	rect = m_battleViewRect;
	OffsetRect(&rect, -rect.left, -rect.top);

	if (m_battleView && m_battleView->GetBattleSurface())
	{
		// ctp2-redux: the battle is drawn in map pixels (see BattleView::Initialize)
		aui_Surface * battle = m_battleView->GetBattleSurface();
		battle->SetScale(g_tileScale);
		g_c3ui->TheBlitter()->Blt(surface, m_battleViewRect.left, m_battleViewRect.top,
			battle, &rect, k_AUI_BLITTER_FLAG_COPY);
		battle->SetScale(1);
	}

	m_dirtyList->AddRect( &rect );

	rect = m_battleViewRect;
	InflateRect(&rect, 5, 5);
	primitives_BevelRect16( surface, &rect, 5,1, 16, 16 );

	m_dirtyList->AddRect( &rect );

	return AUI_ERRCODE_OK;
}




AUI_ERRCODE BattleViewWindow::Idle(void)
{
	if(!g_tiledMap) {

		return AUI_ERRCODE_OK;
	}

	g_director->UpdateTimingClock();

	Refresh();

	return AUI_ERRCODE_OK;
}

#define k_BATTLE_VIEW_FRAME_TIME		50

void BattleViewWindow::Refresh(void)
{
	if(!m_battleView)
		return;

	static uint32 lastUpdate = 0;

	if (GetTickCount() > (lastUpdate + k_BATTLE_VIEW_FRAME_TIME)) {
		m_battleView->Process();

		lastUpdate = GetTickCount();

		m_battleView->UpdateDisplay();

		ShouldDraw(TRUE);
	}
}

void BattleViewWindow::GetAttackerPos(sint32 column, sint32 row, sint32 *x, sint32 *y)
{
	Assert(m_battleView);

	if (m_battleView)
		m_battleView->GetAttackerPos(column, row, x, y);
}

void BattleViewWindow::GetDefenderPos(sint32 column, sint32 row, sint32 *x, sint32 *y)
{
	Assert(m_battleView);

	if (m_battleView)
		m_battleView->GetDefenderPos(column, row, x, y);
}
